
#include <TFT_eSPI.h>
#include <SPI.h>

TFT_eSPI tft = TFT_eSPI();

#define SCREEN_W 320
#define SCREEN_H 240
#define DISPLAY_ENABLE 3
#define UPDATE_TFT_PERIOD 50
#define UPDATE_DETAIL_PERIOD 10000

#define MODE_BUTTON 4
#define MODE_DELAY 20

// colors
#define WATER       0x0190
#define WATER_LIGHT 0x04B5
#define FISH_COLOR  0xFFE0
#define BUBBLE      0x7DFF
#define SAND        0xD5A5
#define PLANT       0x07E0
#define WHITE       0xFFFF

String fishSymbol = "|><))0>";
int fishX = 20;
int fishY = 95;
int fishSpeed = 2;
int fishWidth;
int fishHeight = 32;

#define BUBBLE_COUNT 8

struct Bubble {
  int x;
  int y;
  int speed;
  int radius;
};

uint32_t DISPLAY_ON_PERIOD = 600000;
volatile bool canSetInterrupt = true;
unsigned long modePress = 0;
unsigned long updateTftTimer = 0;
unsigned long updateDetailTimer = 0;
unsigned long now = 0;

Bubble bubbles[BUBBLE_COUNT];

bool debounceMode(uint8_t btn) {
  //if (isHigh) return false;
  if (canSetInterrupt) {
    modePress = millis();
    canSetInterrupt = false;
  }
  if (millis() - modePress > MODE_DELAY) {
    canSetInterrupt = true;
    modePress = 0;
    return !digitalRead(btn);
  }
  return false;                                                                    
}

void IRAM_ATTR modeButtonISR() {
  if (debounceMode(MODE_BUTTON)) {
  }
}

void drawAquarium() {
  tft.fillScreen(WATER);

  // Water surface
  tft.drawFastHLine(0, 0, SCREEN_W, WATER_LIGHT);

  // Sand
  tft.fillRect(0, 215, SCREEN_W, 25, SAND);

  // Sand texture
  for (int i = 0; i < 45; i++) {
    int x = random(0, SCREEN_W);
    int y = random(216, 239);

    tft.drawPixel(x, y, 0xC484);
  }
}

void drawDetail() {
  // water details
  for (int i = 0; i < 15; i++) {
    int x = random(0, SCREEN_W);
    int y = random(35, 205);

    tft.drawPixel(x, y, WATER_LIGHT);
  }

  // Seaweed
  for (int i = 0; i < 5; i++) {
    int x = 25 + i * 65;

    tft.drawLine(x, 218, x - 8, 195, PLANT);
    tft.drawLine(x - 8, 195, x - 3, 175, PLANT);

    tft.drawLine(x, 218, x + 10, 192, PLANT);
    tft.drawLine(x + 10, 192, x + 7, 180, PLANT);

    tft.drawLine(x, 218, x, 185, PLANT);
  }
}

void initBubbles() {

  for (int i = 0; i < BUBBLE_COUNT; i++) {

    bubbles[i].x = random(5, SCREEN_W - 5);
    bubbles[i].y = random(5, 205);
    bubbles[i].speed = random(1, 3);
    bubbles[i].radius = random(2, 5);
  }
}

void updateBubbles() {

  for (int i = 0; i < BUBBLE_COUNT; i++) {

    Bubble &b = bubbles[i];

    // Remove old bubble
    tft.fillCircle(
      b.x,
      b.y,
      b.radius + 1,
      WATER
    );

    // Move upwards
    b.y -= b.speed;

    // Reset at the top
    if (b.y < 6) {

      b.x = random(5, SCREEN_W - 5);
      b.y = random(185, 210);

      b.speed = random(1, 3);
      b.radius = random(2, 5);
    }

    // Draw bubble
    tft.drawCircle(
      b.x,
      b.y,
      b.radius,
      BUBBLE
    );

    // Bubble reflection
    tft.drawPixel(
      b.x - 1,
      b.y - 1,
      WHITE
    );
  }
}

void updateFish() {
  // clear old draw line
  tft.fillRect(
    fishX,
    fishY ,
    abs(fishSpeed),
    fishHeight,
    WATER
  );
  tft.fillRect(
    fishX + fishWidth - abs(fishSpeed),
    fishY ,
    abs(fishSpeed),
    fishHeight,
    WATER
  );
  fishX += fishSpeed;

  // Reverse at right edge
  if (fishX + fishWidth >= SCREEN_W - 5) {
    tft.fillRect(
      fishX,
      fishY ,
      fishWidth,
      fishHeight,
      WATER
    );
    fishSpeed = -2;
    fishY = random(10, 160);
    fishSymbol = "<0((><|";
  }

  // Reverse at left edge
  if (fishX <= 5) {
    tft.fillRect(
      fishX,
      fishY,
      fishWidth,
      fishHeight,
      WATER
    );
    fishSpeed = 2;
    fishY = random(10, 160);
    fishSymbol = "|><))0>";
  }

  // Draw fish symbol
  tft.setTextFont(2);
  tft.setTextColor(FISH_COLOR, WATER);

  tft.drawString(
    fishSymbol,
    fishX,
    fishY
  );
}

// ------------------------------------------------
// Setup
// ------------------------------------------------

void setup() {

  Serial.begin(115200);
  pinMode(DISPLAY_ENABLE, OUTPUT);
  digitalWrite(DISPLAY_ENABLE, HIGH);

  randomSeed(analogRead(9));

  tft.init();
  tft.setRotation(1);
  tft.setSwapBytes(true);

  tft.setTextFont(2);
  fishWidth = tft.textWidth(fishSymbol);

  pinMode(MODE_BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(MODE_BUTTON), modeButtonISR, FALLING);

  drawAquarium();
  drawDetail();
  initBubbles();

  Serial.println("ESP32 started!");
}

void loop() {
  now = millis();

  if (now - updateTftTimer >= UPDATE_TFT_PERIOD) {
      updateTftTimer = now;
      updateBubbles();
      updateFish();
  }

  if (now - updateDetailTimer >= UPDATE_DETAIL_PERIOD) {
      updateDetailTimer = now;
      drawDetail();
  }
}
