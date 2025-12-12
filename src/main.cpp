#include <Arduino.h>
#include <Adafruit_SSD1306.h>
#include "arduinoFFT.h"

// ---
#define WIDTH 128
#define HEIGHT 64
#define OLED_ADDR 0x3C

Adafruit_SSD1306 display(WIDTH, HEIGHT, &Wire, -1);
// ---
const uint16_t kNumSamples = 256;
const double kSampleRate = 44000.0;

double vReal[kNumSamples];
double vImag[kNumSamples];

ArduinoFFT<double> FFT = ArduinoFFT<double>(vReal, vImag, kNumSamples, kSampleRate);
// ---
#define N 128
#define targetFrequenciesCount 3

const int targetFrequencies[targetFrequenciesCount] = { 941, 1477, 2670 };
float precalcCoeffs[targetFrequenciesCount];
float magnitudes[targetFrequenciesCount];
int16_t goertzelBuffer[N];
// --- 
int plotBuffer[WIDTH];
int plotPos = 0;
// ---
const int buttonPin = 4;
int mode = 0;

unsigned long lastButtonCheck = 0;
const unsigned long kButtonInterval = 150;
// ---
unsigned long lastUpdate = 0;
const unsigned long kUpdateInterval = 30;
// ---
#define SCL_INDEX 0x00
#define SCL_TIME 0x01
#define SCL_FREQUENCY 0x02
#define SCL_PLOT 0x03

void clearPlot() {
  for (int i = 0; i < WIDTH; ++i) {
    plotBuffer[i] = -1;
  }
}

inline float goertzel(const int16_t* samples, float coeff) {
  float s_prev = 0.0;
  float s_prev2 = 0.0;

  for (int i = 0; i < N; i++) {
    float s = samples[i] + coeff * s_prev - s_prev2;
    s_prev2 = s_prev;
    s_prev = s;
  }

  // return s_prev * s_prev + s_prev2 * s_prev2 - (coeff * s_prev * s_prev2);
  return sqrtf(s_prev * s_prev + s_prev2 * s_prev2 - coeff * s_prev * s_prev2);
}

void drawFFT(double* data, uint16_t size) {
  data[0] = data[1] = 0;

  double maxValue = 1.0;
  for (uint16_t i = 0; i < size; i++)
    if (data[i] > maxValue) maxValue = data[i];

  for (uint16_t i = 0; i < size; i++) {
    double normalized = data[i] / maxValue;
    int height = normalized * (HEIGHT - 1);

    display.drawLine(i, HEIGHT - 1, i, HEIGHT - 1 - height, WHITE);
  }
}

void drawPlot() {
  for (int i = 0; i < WIDTH; i++) {
    int index = (plotPos + i) % WIDTH;
    int value = plotBuffer[index];

    if (value != -1)
      display.drawPixel(i, HEIGHT - value, WHITE);
  }
}

void pushPlotValue(int value) {
  plotBuffer[plotPos] = value;
  plotPos = (plotPos + 1) % WIDTH;
}

void handleButton() {
  unsigned long now = millis();
  if (now - lastButtonCheck < kButtonInterval)
    return;

  if (digitalRead(buttonPin) == HIGH) {
    mode = (mode + 1) % 3;
    clearPlot();
  }

  lastButtonCheck = now;
}

void handleFFTMode() {
  for (uint16_t i = 0; i < kNumSamples; ++i) {
    vReal[i] = analogRead(2);
    vImag[i] = 0.0;
  }

  FFT.windowing(FFTWindow::Hamming, FFTDirection::Forward);
  FFT.compute(FFTDirection::Forward);
  FFT.complexToMagnitude();

  unsigned long now = millis();
  if (now - lastUpdate >= kUpdateInterval) {
    display.clearDisplay();
    display.setTextSize(1);    
    display.setTextColor(WHITE); 
    display.setCursor(0, 0);    
    display.print("Major Peak:");
    display.print(FFT.majorPeak());
    drawFFT(vReal, kNumSamples >> 1);
    display.display();

    lastUpdate = now;
  }
}

void handleWaveformMode() {
  int amplitude = max(4 * analogRead(2) / HEIGHT, 1);
  pushPlotValue(amplitude);

  unsigned long now = millis();
  if (now - lastUpdate >= kUpdateInterval) {
    display.clearDisplay();
    drawPlot();
    display.display();
    lastUpdate = now;
  }
}

void handleGoertzelMode() {
  for (uint16_t i = 0; i < kNumSamples; ++i) {
    vReal[i] = analogRead(2);
    vImag[i] = 0.0;
  }

  for (uint16_t i = 0; i < N; i++)
    {
      goertzelBuffer[i] = analogRead(2);
    }

    for (int i = 0; i < targetFrequenciesCount; ++i) {
      magnitudes[i] = min(goertzel(goertzelBuffer, precalcCoeffs[i]) / 5e2, 64);
    }
    plotBuffer[plotPos] = magnitudes[0];
    plotBuffer[(plotPos + 84) % WIDTH] = magnitudes[1];
    plotBuffer[(plotPos + 42) % WIDTH] = magnitudes[2];
    plotPos = (plotPos + 1) % WIDTH;

    unsigned long now = millis();
    if (now - lastUpdate >= kUpdateInterval) {

      display.clearDisplay();
      display.setTextSize(1);    
      display.setTextColor(WHITE); 
      display.setCursor(0, 0);    
      display.print("f:");
      display.print(targetFrequencies[2]);
      display.setCursor(42, 0);    
      display.print("f:");
      display.print(targetFrequencies[1]);
      display.setCursor(84, 0);    
      display.print("f:");
      display.print(targetFrequencies[0]);

      drawPlot();
      display.display();
      lastUpdate = now;
  }
}

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);

  clearPlot();

  for (int i = 0; i < targetFrequenciesCount; ++i) {
    // precalcCoeffs[i] = 2.0 * cos((2.0 * PI * targetFrequencies[i]) / N);
    float fk = targetFrequencies[i];
    int k = round(N * fk / kSampleRate);
    float omega = (2.0 * PI * k) / N;
    precalcCoeffs[i] = 2.0 * cos(omega);
  }

  while (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR));

  display.clearDisplay();
  display.display();
}

void loop() { 
  handleButton();

  switch (mode) {
      case 0: handleFFTMode(); break;
      case 1: handleWaveformMode(); break;
      case 2: handleGoertzelMode(); break;
  }
}