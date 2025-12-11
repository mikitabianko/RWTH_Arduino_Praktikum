#include <Arduino.h>
#include <Adafruit_SSD1306.h>

#define WIDTH 128
#define HEIGH 64

const int buttonPin = 4;

unsigned long startMillis;  
unsigned long currentMillis;
unsigned int selected = -1;
bool isActive[10];

typedef struct {
  int X, Y;
} Point;

typedef struct {
  float f, r;
} PolarPoint;

Adafruit_SSD1306 display(128, 64, &Wire, -1);

void drawCoordinateSystem(Point pSystem, uint16_t color = WHITE) { // a
  for (int i = 0; i < WIDTH; ++i) {
    display.drawPixel(i, pSystem.Y, color);
  }
  for (int i = 0; i < HEIGH; ++i) {
    display.drawPixel(pSystem.X, i, color);
  }
}

Point toPointFromPolar(PolarPoint p) {
  return {cos(p.f) * p.r, sin(p.f) * p.r};
}

void drawCross(Point pSystem, Point p, uint16_t color = WHITE) { // b*
  display.drawPixel(pSystem.X + p.X, pSystem.Y - p.Y, color);
  display.drawPixel(pSystem.X + p.X + 1, pSystem.Y - p.Y + 1, color);
  display.drawPixel(pSystem.X + p.X + 1, pSystem.Y - p.Y - 1, color);
  display.drawPixel(pSystem.X + p.X - 1, pSystem.Y - p.Y + 1, color);
  display.drawPixel(pSystem.X + p.X - 1, pSystem.Y - p.Y - 1, color);
}

void drawPoint(Point pSystem, Point p, uint16_t color = WHITE) { // b
  display.drawPixel(pSystem.X + p.X, pSystem.Y - p.Y, color);
}

void drawPolarCross(Point pSystem, PolarPoint p, uint16_t color = WHITE) { // c
  drawCross(pSystem, toPointFromPolar(p), color);
}

void drawPolarPoint(Point pSystem, PolarPoint p, uint16_t color = WHITE) { // c
  drawPoint(pSystem, toPointFromPolar(p), color);
}

void drawVector(Point pSystem, Point begin, float angle, float lenght, uint16_t color = WHITE) { // e
  Point end = toPointFromPolar({angle, lenght});
  display.drawLine(pSystem.X + begin.X, pSystem.Y - begin.Y, pSystem.X + begin.X + end.X, pSystem.Y - begin.Y - end.Y, color);
}

void drawVectorFromSource(Point pSystem, float angle, float lenght, uint16_t color = WHITE) { // d
  drawVector(pSystem, {0, 0}, angle, lenght, color);
}

void drawCirle(Point pSystem, Point p, float r, uint16_t color = WHITE) { // g
  display.drawCircle(pSystem.X + p.X, pSystem.Y - p.Y, r, color);
}

void drawCirleFromSource(Point pSystem, float r, uint16_t color = WHITE) { // e
  drawCirle(pSystem, {0, 0}, r, color);
}

bool pointInArc(int x, int y, float c1, float s1, float c2, float s2) {
    float cp1 = c1 * y - s1 * x;   
    float cp2 = x * s2 - y * c2;   

    return (cp1 >= 0 && cp2 >= 0);
}

void drawSegment(Point pSystem, Point p, float a1, float a2, float r, uint16_t color = WHITE) {
  int x = 0;
  int y = r;
  float d = 1.25 - r; 
    
  float c1 = cos(a1), s1 = sin(a1);
  float c2 = cos(a2), s2 = sin(a2);

  while (x <= y)
  {
      if (pointInArc(-x, -y, c1, s1, c2, s2))    drawPoint(pSystem, {p.X + x, p.Y + y}, color); 
      if (pointInArc(-x, y, c1, s1, c2, s2))   drawPoint(pSystem, {p.X + x, p.Y - y}, color); 
      if (pointInArc(x, -y, c1, s1, c2, s2))     drawPoint(pSystem, {p.X - x, p.Y + y}, color); 
      if (pointInArc(x, y, c1, s1, c2, s2))    drawPoint(pSystem, {p.X - x, p.Y - y}, color); 
      if (pointInArc(-y, -x, c1, s1, c2, s2))    drawPoint(pSystem, {p.X + y, p.Y + x}, color); 
      if (pointInArc(-y, x, c1, s1, c2, s2))   drawPoint(pSystem, {p.X + y, p.Y - x}, color); 
      if (pointInArc(y, -x, c1, s1, c2, s2))     drawPoint(pSystem, {p.X - y, p.Y + x}, color); 
      if (pointInArc(y, x, c1, s1, c2, s2))    drawPoint(pSystem, {p.X - y, p.Y - x}, color);  
        
      if (d < 0) {
          d += (2 * x) + 3; 
      }
      else {
          d = d + (2 * (x - y)) + 5; 
          y = y - 1;
      }
      x = x + 1;
  }  
}

void drawSegmentFromSource(Point pSystem, float a1, float a2, float r, uint16_t color = WHITE) {
  drawSegment(pSystem, {0, 0}, a1, a2, r, color);
}

void drawPart(Point pSystem, int ind, bool selected = false, uint16_t color = WHITE) {
  float f = 0.05;
  float a1 = M_PI / 2 - (M_PI * ind) / 5;
  float a2 = M_PI / 2 - (M_PI * (ind + 1)) / 5;

  drawSegmentFromSource(pSystem, a1 - f, a2 + f, 31, color);
  drawSegmentFromSource(pSystem, a1 - f, a2 + f, 20, color);
  if (selected) {
    for (int i = 21; i < 31; ++i) drawSegmentFromSource(pSystem, a1 - f, a2 + f, i, color);
  } 
  if (selected && color == BLACK) {
    drawSegmentFromSource(pSystem, a1 - f, a2 + f, 31, WHITE);
    drawSegmentFromSource(pSystem, a1 - f, a2 + f, 20, WHITE);
  }

  drawVector(pSystem, toPointFromPolar({a1 - f, 21}), a1 - f, 11, color);
  drawVector(pSystem, toPointFromPolar({a2 + f, 21}), a2 + f, 11, color);
}

void draw() {
  Point pSystem = {WIDTH / 2, HEIGH / 2};

  for (int i = 0; i < 10; ++i) {
    drawPart(pSystem, i, i == selected, isActive[i] == 0 ? BLACK : WHITE);
  }

  
}

void setup() {
  pinMode(buttonPin, INPUT_PULLUP);
  for (int i = 0; i < 10; ++i) isActive[i] = 1;

  while (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C));
  
  display.clearDisplay();

  display.display();
}

void loop() { 
  currentMillis = millis();  
  if (currentMillis - startMillis >= 150)  {
    int buttonState = digitalRead(buttonPin);
    int pot = min(10 * (1023 - analogRead(0)) / 1024, 9);

    if (pot != selected) {
      selected = pot;
      display.clearDisplay();
      draw();
      display.display();
    }

    if (buttonState == HIGH) {
      isActive[selected] ^= 1;
      selected = -1;
    }

    startMillis = currentMillis;  
  }
}