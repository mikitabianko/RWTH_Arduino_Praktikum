#include <Arduino.h>
#include <Adafruit_SSD1306.h>

#define WIDTH 128
#define HEIGH 64

const int buttonPin = 4;

unsigned long startMillis;  
unsigned long currentMillis;

int arr[WIDTH];
int pos = 0;

Adafruit_SSD1306 display(WIDTH, HEIGH, &Wire, -1);

void draw() {
  for (int i = 0; i < WIDTH; ++i) { 
    if(arr[(pos + i) % WIDTH] != -1) display.drawPixel(i, HEIGH - arr[(pos + i) % WIDTH], WHITE);
  }
}

void setup() {
  Serial.begin(9600);
  for (int i = 0; i < WIDTH; ++i) arr[i] = -1;

  while (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C));

  display.clearDisplay();
  display.display();
}

void loop() { 
  currentMillis = millis();  
  if (currentMillis - startMillis >= 0)  {
    // auto test = micros();
    int pot = max(4 * analogRead(2) / HEIGH, 1);
    // test = micros() - test; //  24

    arr[pos] = pot;
    pos = (pos + 1) % 128;

    display.clearDisplay();
    draw();
    display.display();
    startMillis = currentMillis;
    // test = micros() - test; // 20350
    // Serial.println(test);  
  }
}