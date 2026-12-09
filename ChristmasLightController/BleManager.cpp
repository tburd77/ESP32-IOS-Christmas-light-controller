#include "BleManager.h"
#include "BleConfig.h"
#include "ws2811.h"
#include "Storage.h"
#include "StoredData.h"
#include "DeviceID.h"
/* ===============================
   Globals (BLE owns these)
   =============================== */

BLECharacteristic* txCharacteristic = nullptr;
bool deviceConnected = false;
const int NUM_OBJECTS = sizeof(objects) / sizeof(objects[0]);
StoredData slotA;
StoredData slotB;

// Settings are saved to flash 1 s after the last command, not on every
// command (dragging a slider sends several commands a second).
static volatile bool savePending = false;
static volatile uint32_t lastCommandMs = 0;
const uint32_t SAVE_DELAY_MS = 1000;

int indexOf(const String& target) {
    for (int i = 0; i < NUM_OBJECTS; i++) {
        if (objects[i] == target) {
            return i;
        }
    }
    return -1;
}

/* Current effect and color of both channels, sent to the app when it
   connects: "STATE 0 <effect> r g b;1 <effect> r g b"
   (an unknown effect is reported as Rainbow, which is what loop() runs) */
String stateMessage() {
  String name0 = (lightShow0 < NUM_OBJECTS) ? objects[lightShow0] : String("Rainbow");
  String name1 = (lightShow1 < NUM_OBJECTS) ? objects[lightShow1] : String("Rainbow");
  char buf[96];
  snprintf(buf, sizeof(buf), "STATE 0 %s %d %d %d;1 %s %d %d %d",
           name0.c_str(), rgbColor0.r, rgbColor0.g, rgbColor0.b,
           name1.c_str(), rgbColor1.r, rgbColor1.g, rgbColor1.b);
  return String(buf);
}
    
/* ===============================
   Callbacks
   =============================== */

class ServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer*) override {
    deviceConnected = true;
    Serial.println("iOS connected");
  }
  void onDisconnect(BLEServer*) override {
    deviceConnected = false;
    Serial.println("iOS disconnected");
    BLEDevice::startAdvertising();
  }
};

class RxCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *pChar) {
    String value = pChar->getValue();
    if (value.length()) {
      Serial.print("Received: ");
      Serial.println(value.c_str());

    String cmd = String(value.c_str());
    cmd.trim();    

    String reply;
    if (cmd == "Hello ESP32 from IOS") {
      // The app just connected: tell it what each channel is showing
      reply = stateMessage();
    } else {
      parseCommand(cmd);
      reply = "Hello IOS from ESP32";
    }
      Serial.print("Reply: ");
      Serial.println(reply);
      txCharacteristic->setValue(reply);
      txCharacteristic->notify();
    }
  }
};

/* ===============================
   BLE Init
   =============================== */

void bleInit() {
  BLEDevice::init(GAP_NAME);
  BLEDevice::setMTU(BLE_MTU_SIZE);

  BLEServer* server = BLEDevice::createServer();
  server->setCallbacks(new ServerCallbacks());

  BLEService* service =
    server->createService(SERVICE_UUID);

  // RX (write)
  BLECharacteristic* rxChar =
    service->createCharacteristic(
      CHAR_RX_UUID,
      BLECharacteristic::PROPERTY_WRITE
    );
  rxChar->setCallbacks(new RxCallbacks());

  // TX (notify)
  txCharacteristic =
    service->createCharacteristic(
      CHAR_TX_UUID,
      BLECharacteristic::PROPERTY_NOTIFY
    );
  txCharacteristic->addDescriptor(new BLE2902());


  // Device ID (read-only)
  BLECharacteristic* idChar =
    service->createCharacteristic(
      CHAR_ID_UUID,
      BLECharacteristic::PROPERTY_READ
    );
    
    
  idChar->setValue(UNIQUE_DEVICE_ID);

  service->start();

//BLEAdvertisementData adv;
//adv.setManufacturerData(BLE_ADVERTISING_NAME);
//BLEDevice::getAdvertising()->setAdvertisementData(adv);
//adv->start();



BLEAdvertisementData adv;
//adv.setManufacturerData(std::string(BLE_ADVERTISING_NAME));
adv.setManufacturerData(BLE_ADVERTISING_NAME);
BLEAdvertising *advertising = BLEDevice::getAdvertising();
advertising->setAdvertisementData(adv);
advertising->start();   

//BLEAdvertisementData adv;
//adv.setName(advertisingName);   // Visible in scan
//BLEDevice::getAdvertising()->setAdvertisementData(adv);


  //BLEAdvertising* adv = BLEDevice::getAdvertising();
  //adv->addServiceUUID(SERVICE_UUID);
  //adv->start();

  Serial.println("ESP32 BLE ready");

    if (!loadStoredData(slotA, slotB)) {
    Serial.println("No saved data — writing defaults");
    saveStoredData(defaultsA, defaultsB);
    slotA = defaultsA;
    slotB = defaultsB;
  }

  // A saved name that isn't in the effects list falls back to Rainbow (1)
  int saved0 = indexOf(slotA.showName);
  int saved1 = indexOf(slotB.showName);
  lightShow0 = (saved0 >= 0) ? saved0 : 1;
  lightShow1 = (saved1 >= 0) ? saved1 : 1;

  rgbColor0 = slotA.color;
  rgbColor1 = slotB.color;

  //not used
  objects[lightShow0].toCharArray(slotA.showName, sizeof(slotA.showName));
  objects[lightShow1].toCharArray(slotB.showName, sizeof(slotB.showName));
  String fromStr = "No Data";
  fromStr.toCharArray(slotA.str2, sizeof(slotA.str2));
  fromStr.toCharArray(slotB.str2, sizeof(slotB.str2));
  slotA.brightness = 150;
  slotB.brightness = 150;

  saveStoredData(slotA, slotB);

   Serial.println("Slot A:");
  Serial.println(slotA.showName);
  Serial.println(slotA.str2);
  Serial.println(slotA.brightness);
  Serial.printf("Color: %d %d %d\n",
                slotA.color.r, slotA.color.g, slotA.color.b);

  Serial.println("Slot B:");
  Serial.println(slotB.showName);
  Serial.println(slotB.str2);
  Serial.println(slotB.brightness);
  Serial.printf("Color: %d %d %d\n",
                slotB.color.r, slotB.color.g, slotB.color.b);
}

/* ===============================
   Public API
   =============================== */

void bleSend(const uint8_t* data, size_t len) {
  if (!deviceConnected || !txCharacteristic) return;
  txCharacteristic->setValue(data, len);
  txCharacteristic->notify();
}

bool bleIsConnected() {
  return deviceConnected;
}

void parseCommand(const String& cmd) {
    String mutableCmd = cmd;
    Serial.println("Parsing");
    Serial.println(mutableCmd);
    int channel = 3;

    if (mutableCmd.startsWith("0")) {
      channel = 0;
    }else if (mutableCmd.startsWith("1")){
      channel = 1;
    }

    if (channel != 3) {

      int spaceIndex = mutableCmd.indexOf(' ');
      if (spaceIndex != -1) {
            mutableCmd.remove(0, spaceIndex + 1);
      }
      Serial.println(mutableCmd);
      if (mutableCmd.startsWith("RGB ")) {
        int r, g, b;

        if (sscanf(mutableCmd.c_str(), "RGB %d %d %d", &r, &g, &b) == 3) {
          r = constrain(r, 0, 255);
          g = constrain(g, 0, 255);
          b = constrain(b, 0, 255);
          Serial.println("command is a rgb");

          if (channel == 0) {
              lightShow0 = 0;
              rgbColor0 = CRGB(r, g, b);
          }else {
              lightShow1 = 0;
              rgbColor1 = CRGB(r, g, b);
          }
        } else {
          Serial.println("Parse error");   // keep the current effect and color
        }
      }else {
          // "<Effect>" or "<Effect> r g b" (color for Chase, LarsonScanner, Sparkle, Twinkle)
          String name = mutableCmd;
          int sp = mutableCmd.indexOf(' ');
          if (sp != -1) {
            name = mutableCmd.substring(0, sp);
            int r, g, b;
            if (sscanf(mutableCmd.c_str() + sp + 1, "%d %d %d", &r, &g, &b) == 3) {
              CRGB c = CRGB(constrain(r, 0, 255), constrain(g, 0, 255), constrain(b, 0, 255));
              if (channel == 0) {
                rgbColor0 = c;
              } else {
                rgbColor1 = c;
              }
            }
          }
          if (channel == 0) {
             lightShow0 =  indexOf(name);
          }else {
             lightShow1 =  indexOf(name);
          }

      }

      if (lightShow0 < NUM_OBJECTS) {
          objects[lightShow0].toCharArray(slotA.showName, sizeof(slotA.showName));
      }
      if (lightShow1 < NUM_OBJECTS) {
          objects[lightShow1].toCharArray(slotB.showName, sizeof(slotB.showName));
      }
      slotA.color = rgbColor0;
      slotB.color = rgbColor1;
 
      // save later, from loop(), once the commands stop (see bleSaveIfIdle)
      lastCommandMs = millis();
      savePending = true;
    }

    Serial.println("lightShow0 = ");
        Serial.println(lightShow0);
        Serial.println("lightShow1 = ");
        Serial.println(lightShow1);
}

/* Called from loop(): writes the settings to flash once no command has
   arrived for SAVE_DELAY_MS. */
void bleSaveIfIdle() {
  if (savePending && millis() - lastCommandMs >= SAVE_DELAY_MS) {
    savePending = false;
    saveStoredData(slotA, slotB);
  }
}
