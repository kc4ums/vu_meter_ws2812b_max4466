#include <FastLED.h>

#define NUM_LEDS 60      // Number of LEDs in WS2812B strip (adjust as needed)
#define DATA_PIN 6       // Data pin for WS2812B strip
#define MIC_PIN A0       // MAX4466 microphone connected to analog pin A0
#define SAMPLE_WINDOW 50 // Sample window width in mS (50 mS = 20Hz)
#define PEAK_FALL 20     // Rate of peak falling dot (adjust for slower/faster decay)

CRGB leds[NUM_LEDS];

unsigned int peakToPeak = 0;   // peak-to-peak level
unsigned int signalMax = 0;
unsigned int signalMin = 1023;
static byte peak = 0;          // Used for falling dot

void setup() {
  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS);
  FastLED.setBrightness(50); // Set brightness (0-255, adjust as needed)
}

void loop() {
  // Reset signal min/max
  signalMax = 0;
  signalMin = 1023;

  // Collect samples over the window
  unsigned long startMillis = millis();
  while (millis() - startMillis < SAMPLE_WINDOW) {
    unsigned int sample = analogRead(MIC_PIN);
    if (sample < 1024) {  // Toss out spurious readings
      if (sample > signalMax) {
        signalMax = sample;  // Save max
      }
      if (sample < signalMin) {
        signalMin = sample;  // Save min
      }
    }
  }

  // Calculate peak-to-peak amplitude
  peakToPeak = signalMax - signalMin;

  // Map amplitude to number of LEDs (adjust 0 and 700 based on your mic calibration; MAX4466 typically peaks around 500-800)
  int ledLevel = map(peakToPeak, 0, 700, 0, NUM_LEDS);
  ledLevel = constrain(ledLevel, 0, NUM_LEDS);

  // Update peak if higher, else decay
  if (ledLevel > peak) {
    peak = ledLevel;
  }

  // Clear the strip
  FastLED.clear();

  // Light up LEDs with color gradient: green (low), yellow (mid), red (high)
  for (int i = 0; i < NUM_LEDS; i++) {
    if (i < peak) {
      if (i < NUM_LEDS / 3) {
        leds[i] = CRGB::Green;  // Low levels: Green
      } else if (i < 2 * NUM_LEDS / 3) {
        leds[i] = CRGB::Yellow; // Mid levels: Yellow
      } else {
        leds[i] = CRGB::Red;    // High levels: Red
      }
    }
  }

  // Decay the peak
  static unsigned long lastPeakUpdate = 0;
  if (millis() - lastPeakUpdate > PEAK_FALL) {
    if (peak > 0) peak--;
    lastPeakUpdate = millis();
  }

  FastLED.show();
}
