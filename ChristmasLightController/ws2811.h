#pragma once
#include <FastLED.h>


#define LED_PIN_1 5
#define NUM_LEDS_1 100
extern CRGB leds1[NUM_LEDS_1];


#define LED_PIN_2 18
#define NUM_LEDS_2 100
extern CRGB leds2[NUM_LEDS_2];


#define NUM_EFFECTS 18
extern String objects[NUM_EFFECTS];

extern uint8_t lightShow0;
extern uint8_t lightShow1;

extern CRGB rgbColor0;
extern CRGB rgbColor1;
// --------------------
#define BRIGHTNESS 150      // 0-255 overall brightness
#define LED_VOLTS 5
#define MAX_MILLIAMPS 3000  // total for BOTH strings: set to what your 5 V supply can deliver

void fadeInOutRGB(uint8_t channel, unsigned long now);
void rgb(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void rainbow(uint8_t channel);
void chase(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void larsonScanner(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void paletteCrossfade(uint8_t channel);
void fire2012(uint8_t channel);
void sparkle(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void twinkle(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void fadeStep(uint8_t channel);
void initLedTimers();
void randomColor(uint8_t channel);

// ---- New effects ----
void candyCane(uint8_t channel);
void xmasTwinkle(uint8_t channel);
void redGreen(uint8_t channel);
void breathe(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void colorWipe(uint8_t channel);
void theaterChase(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void snowfall(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);
void confetti(uint8_t channel);
void swapColors(uint8_t channel, uint8_t r, uint8_t g, uint8_t b);


