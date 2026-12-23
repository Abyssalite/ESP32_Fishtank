
#include <TFT_eSPI.h>
#include <SPI.h>
#include <esp_system.h>
#include <math.h>

TFT_eSPI tft = TFT_eSPI();

TFT_eSprite canvas = TFT_eSprite(&tft);

// Pre-rendered fish symbols
TFT_eSprite fishRight = TFT_eSprite(&tft);
TFT_eSprite fishLeft  = TFT_eSprite(&tft);

#define SCREEN_W 320
#define SCREEN_H 240

#define DISPLAY_ENABLE 3

#define UPDATE_PERIOD 50
#define BUBBLE_COUNT 8

#define BUFFER_W 80
#define BUFFER_H 40

// Aquarium colors
#define WATER       0x0190
#define WATER_LIGHT 0x04B5
#define FISH_COLOR  0xFFE0
#define BUBBLE      0x7DFF
#define SAND        0xD5A5
#define PLANT       0x07E0
#define WHITE       0xFFFF
#define TRANSPARENT 0x0001

const char* symbolRight = "|><))0>";
const char* symbolLeft  = "<0((><|";

// Fish movement
float fishX = 20;
float fishY = 95;

float fishVX = 1.8f;
float fishVY = 0.4f;
float targetVY = 0.4f;

bool facingRight = true;

int fishWidth;
int fishHeight;

// Animation timers
uint32_t lastFrame = 0;
uint32_t lastSteer = 0;

// ------------------------------------------------
// Structures
// ------------------------------------------------

struct Rect {
  int x;
  int y;
  int w;
  int h;
};

struct Bubble {
  float x;
  float y;
  float speed;
  float phase;
  int radius;
};

Bubble bubbles[BUBBLE_COUNT];

// ------------------------------------------------
// Rectangle utilities
// ------------------------------------------------

Rect unite(Rect a, Rect b) {
  int x = min(a.x, b.x);
  int y = min(a.y, b.y);

  int right = max(a.x + a.w, b.x + b.w);
  int bottom = max(a.y + a.h, b.y + b.h);

  return {x, y, right - x, bottom - y};
}

Rect fishBounds() {
  return {
    (int)fishX,
    (int)fishY,
    fishWidth,
    fishHeight
  };
}

Rect bubbleBounds(const Bubble &b) {
  int r = b.radius + 1;

  return {
    (int)b.x - r,
    (int)b.y - r,
    r * 2 + 1,
    r * 2 + 1
  };
}

// ------------------------------------------------
// Static aquarium background
// Coordinates are relative to the screen.
// ox and oy are the buffer's screen position.
// ------------------------------------------------

template <typename Display>
void drawBackground(Display &d, int ox, int oy) {

  // Water surface
  d.drawFastHLine(
    -ox, -oy, SCREEN_W, WATER_LIGHT
  );

  // Fixed water details
  for (int i = 0; i < 30; i++) {
    int x = (i * 73 + 19) % SCREEN_W;
    int y = 15 + (i * 47 + 11) % 190;

    d.drawPixel(x - ox, y - oy, WATER_LIGHT);
  }

  // Sand
  d.fillRect(
    -ox, 215 - oy,
    SCREEN_W, 25, SAND
  );

  // Fixed sand texture
  for (int i = 0; i < 60; i++) {
    int x = (i * 73 + 19) % SCREEN_W;
    int y = 216 + (i * 13 + 7) % 24;

    d.drawPixel(x - ox, y - oy, 0xC484);
  }

  // Seaweed
  for (int i = 0; i < 5; i++) {
    int x = 25 + i * 65;

    d.drawLine(
      x - ox, 218 - oy,
      x - 8 - ox, 195 - oy, PLANT
    );

    d.drawLine(
      x - 8 - ox, 195 - oy,
      x - 3 - ox, 175 - oy, PLANT
    );

    d.drawLine(
      x - ox, 218 - oy,
      x + 10 - ox, 192 - oy, PLANT
    );

    d.drawLine(
      x + 10 - ox, 192 - oy,
      x + 7 - ox, 180 - oy, PLANT
    );

    d.drawLine(
      x - ox, 218 - oy,
      x - ox, 185 - oy, PLANT
    );
  }
}

// ------------------------------------------------
// Bubble drawing
// ------------------------------------------------

void drawBubble(const Bubble &b, int ox, int oy) {
  int x = (int)b.x - ox;
  int y = (int)b.y - oy;

  canvas.drawCircle(x, y, b.radius, BUBBLE);
  canvas.drawPixel(x - 1, y - 1, WHITE);
}

void resetBubble(Bubble &b) {
  b.x = random(5, SCREEN_W - 5);
  b.y = random(190, 211);

  b.speed = random(7, 17) / 10.0f;
  b.radius = random(2, 5);
  b.phase = random(0, 628) / 100.0f;
}

void initBubbles() {
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    resetBubble(bubbles[i]);

    // Start bubbles at different heights
    bubbles[i].y = random(8, 211);
  }
}

// ------------------------------------------------
// Render a dirty rectangle
// ------------------------------------------------

void renderTile(int x, int y, int w, int h) {

  // Restore the background in the buffer
  canvas.fillSprite(WATER);
  drawBackground(canvas, x, y);

  // Draw current bubbles
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    drawBubble(bubbles[i], x, y);
  }

  // Draw current fish on top
  if (facingRight) {
    fishRight.pushToSprite(
      &canvas,
      (int)fishX - x,
      (int)fishY - y,
      TRANSPARENT
    );
  } else {
    fishLeft.pushToSprite(
      &canvas,
      (int)fishX - x,
      (int)fishY - y,
      TRANSPARENT
    );
  }

  // Transfer only the required part of the buffer
  canvas.pushSprite(x, y, 0, 0, w, h);
}

void refresh(Rect r) {

  // Clip rectangle to screen boundaries
  int x1 = max(0, r.x);
  int y1 = max(0, r.y);

  int x2 = min(SCREEN_W, r.x + r.w);
  int y2 = min(SCREEN_H, r.y + r.h);

  // Split large rectangles into buffer-sized tiles
  for (int y = y1; y < y2; y += BUFFER_H) {
    for (int x = x1; x < x2; x += BUFFER_W) {

      int w = min(BUFFER_W, x2 - x);
      int h = min(BUFFER_H, y2 - y);

      renderTile(x, y, w, h);
    }
  }
}

// ------------------------------------------------
// Fish movement
// ------------------------------------------------

void moveFish(uint32_t now) {

  // Gradually choose a new swimming angle
  if (now - lastSteer >= 1800) {
    lastSteer = now;

    targetVY = random(-10, 11) / 10.0f;
  }

  // Smooth vertical velocity changes
  fishVY += (targetVY - fishVY) * 0.06f;

  fishX += fishVX;
  fishY += fishVY;

  // Right boundary
  if (fishX >= SCREEN_W - fishWidth) {
    fishX = SCREEN_W - fishWidth;
    fishVX = -fabsf(fishVX);
    facingRight = false;
  }

  // Left boundary
  if (fishX <= 0) {
    fishX = 0;
    fishVX = fabsf(fishVX);
    facingRight = true;
  }

  // Top boundary
  if (fishY <= 5) {
    fishY = 5;
    fishVY = fabsf(fishVY);
    targetVY = fabsf(targetVY);
  }

  // Bottom boundary
  if (fishY + fishHeight >= SCREEN_H - 25) {
    fishY = SCREEN_H - fishHeight - 25;
    fishVY = -fabsf(fishVY);
    targetVY = -fabsf(targetVY);
  }
}

// ------------------------------------------------
// Animation update
// ------------------------------------------------

void updateAquarium(uint32_t now) {

  Rect oldFish = fishBounds();
  Rect oldBubbles[BUBBLE_COUNT];

  bool respawned[BUBBLE_COUNT] = {};

  // Save previous bubble positions
  for (int i = 0; i < BUBBLE_COUNT; i++) {
    oldBubbles[i] = bubbleBounds(bubbles[i]);
  }

  // Update all objects before rendering
  moveFish(now);

  for (int i = 0; i < BUBBLE_COUNT; i++) {
    Bubble &b = bubbles[i];

    b.y -= b.speed;

    // Slight horizontal wobble
    b.x += sinf(b.phase) * 0.35f;
    b.phase += 0.18f;

    b.x = constrain(
      b.x,
      (float)b.radius + 1,
      (float)SCREEN_W - b.radius - 1
    );

    if (b.y < 5) {
      resetBubble(b);
      respawned[i] = true;
    }
  }

  // Restore old fish area and draw new fish
  refresh(unite(oldFish, fishBounds()));

  // Restore old and new bubble areas
  for (int i = 0; i < BUBBLE_COUNT; i++) {

    Rect current = bubbleBounds(bubbles[i]);

    if (respawned[i]) {
      // Avoid refreshing a long rectangle
      // when a bubble jumps back to the bottom
      refresh(oldBubbles[i]);
      refresh(current);
    } else {
      refresh(unite(oldBubbles[i], current));
    }
  }
}

// ------------------------------------------------
// Fish sprite initialization
// ------------------------------------------------

bool initFishSprites() {

  tft.setTextFont(2);

  fishWidth = max(
    tft.textWidth(symbolRight),
    tft.textWidth(symbolLeft)
  );

  fishHeight = tft.fontHeight(2);

  fishRight.setColorDepth(16);
  fishLeft.setColorDepth(16);

  if (!fishRight.createSprite(fishWidth, fishHeight))
    return false;

  if (!fishLeft.createSprite(fishWidth, fishHeight))
    return false;

  fishRight.fillSprite(TRANSPARENT);
  fishRight.setTextFont(2);
  fishRight.setTextColor(FISH_COLOR, TRANSPARENT);
  fishRight.drawString(symbolRight, 0, 0);

  fishLeft.fillSprite(TRANSPARENT);
  fishLeft.setTextFont(2);
  fishLeft.setTextColor(FISH_COLOR, TRANSPARENT);
  fishLeft.drawString(symbolLeft, 0, 0);

  return true;
}

// ------------------------------------------------
// Setup
// ------------------------------------------------

void setup() {

  Serial.begin(115200);

  pinMode(DISPLAY_ENABLE, OUTPUT);
  digitalWrite(DISPLAY_ENABLE, HIGH);

  randomSeed(esp_random());

  tft.init();
  tft.setRotation(3);

  canvas.setColorDepth(8);

  if (!canvas.createSprite(BUFFER_W, BUFFER_H)
      || !initFishSprites()) {

    Serial.println("Sprite allocation failed");

    while (true) {
      delay(1000);
    }
  }

  initBubbles();

  // Draw the complete aquarium once
  refresh({0, 0, SCREEN_W, SCREEN_H});

  lastFrame = millis();
  lastSteer = lastFrame;

  Serial.println("Aquarium started!");
}

// ------------------------------------------------
// Main loop
// ------------------------------------------------

void loop() {

  uint32_t now = millis();

  if (now - lastFrame >= UPDATE_PERIOD) {
    lastFrame = now;
    updateAquarium(now);
  }
}
