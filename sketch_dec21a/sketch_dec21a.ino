#include <TFT_eSPI.h>
#include <math.h>

TFT_eSPI tft = TFT_eSPI();

TFT_eSprite tile = TFT_eSprite(&tft);
TFT_eSprite fish = TFT_eSprite(&tft);

// --------------------------------------------------
// DISPLAY CONFIGURATION
// --------------------------------------------------

#define DISPLAY_ENABLE 3

#define SCREEN_W 320
#define SCREEN_H 240

#define TILE_W 64
#define TILE_H 60

#define TILE_COLS 5
#define TILE_ROWS 4

#define FISH_W 48
#define FISH_H 32

#define FISH_RADIUS 32

// RGB565 transparent colour
#define TRANSPARENT TFT_MAGENTA
#define DISPLAY_ROTATION 3

// --------------------------------------------------
// COLOURS
// --------------------------------------------------

#define WATER       0x0A48
#define WATER_LIGHT 0x1D0D
#define SAND        0xD5A9
#define GRASS       0x05A5
#define GRASS2      0x07C8

// --------------------------------------------------
// ANIMATION
// --------------------------------------------------

#define FRAME_INTERVAL 50

bool dirty[TILE_COLS][TILE_ROWS];

unsigned long lastFrame = 0;
unsigned long startTime = 0;

float fishX = 160.0f;
float fishY = 105.0f;
float targetX = 80.0f;
float targetY = 80.0f;
float fishSpeed = 1.2f;
float fishAngle = 0.0f;

unsigned long nextTargetTime = 0;

bool tailFrame = false;
unsigned long lastTailChange = 0;

bool flipFish = false;
bool ready = false;

// --------------------------------------------------
// BUBBLES
// --------------------------------------------------

#define NUM_BUBBLES 7

struct Bubble {
  float x;
  float y;
  float speed;
  float phase;
  int radius;
};

Bubble bubbles[NUM_BUBBLES];
// Save old bubble positions
float oldBubbleX[NUM_BUBBLES];
float oldBubbleY[NUM_BUBBLES];

// --------------------------------------------------
// RANDOM FISH DESTINATION
// --------------------------------------------------

void chooseNewFishTarget() {
  targetX = random(40, 281);
  targetY = random(40, 201);
  fishSpeed = random(12, 24) / 10.0;
}

// --------------------------------------------------
// MARK DIRTY TILES
// --------------------------------------------------

void clearDirtyTiles() {
  for (int x = 0; x < TILE_COLS; x++) {
    for (int y = 0; y < TILE_ROWS; y++) {
      dirty[x][y] = false;
    }
  }
}

void markDirtyRegion(float cx, float cy, int radius) {
  int minX = (int)floorf((cx - radius) / TILE_W);
  int maxX = (int)floorf((cx + radius) / TILE_W);

  int minY = (int)floorf((cy - radius) / TILE_H);
  int maxY = (int)floorf((cy + radius) / TILE_H);

  if (minX < 0) minX = 0;
  if (minY < 0) minY = 0;

  if (maxX >= TILE_COLS) maxX = TILE_COLS - 1;
  if (maxY >= TILE_ROWS) maxY = TILE_ROWS - 1;

  for (int x = minX; x <= maxX; x++) {
    for (int y = minY; y <= maxY; y++) {
      dirty[x][y] = true;
    }
  }
}

// --------------------------------------------------
// BACKGROUND SEAWEED
// --------------------------------------------------

void drawSeaweed(
  int originX,
  int originY,
  int x,
  int height,
  float phase
) {
  int baseY = 224;

  for (int i = 0; i < 3; i++) {
    int previousX = x + (i - 1) * 5;
    int previousY = baseY;

    for (int j = 1; j <= 12; j++) {
      float p = j / 12.0f;
      int newX = x + (i - 1) * 5 +
        (int)(sinf(p * 4.0f + phase + i) * 8.0f * p);
      int newY = baseY - (int)(height * p);

      tile.drawLine(
        previousX - originX,
        previousY - originY,
        newX - originX,
        newY - originY,
        i == 1 ? GRASS2 : GRASS
      );

      tile.drawLine(
        previousX + 1 - originX,
        previousY - originY,
        newX + 1 - originX,
        newY - originY,
        i == 1 ? GRASS2 : GRASS
      );

      previousX = newX;
      previousY = newY;
    }
  }
}

// --------------------------------------------------
// BACKGROUND FOR ONE TILE
// --------------------------------------------------

void drawBackgroundTile(int originX, int originY) {
  tile.fillSprite(WATER);

  // Seaweed
  drawSeaweed(originX, originY, 25, 55, 0.3f);
  drawSeaweed(originX, originY, 75, 38, 0.8f);
  drawSeaweed(originX, originY, 245, 50, 0.5f);
  drawSeaweed(originX, originY, 295, 65, 1.0f);

  // Sand
  for (int x = 0; x < TILE_W; x++) {
    int screenX = originX + x;
    int sandY = 224 + (int)(3.0f * sinf(screenX * 0.06f));
    int localY = sandY - originY;

    if (localY < 0) localY = 0;

    if (localY < TILE_H) {
      tile.drawFastVLine(
        x,
        localY,
        TILE_H - localY,
        SAND
      );
    }
  }

  // Stones
  tile.fillEllipse(
    45 - originX,
    227 - originY,
    7, 3,
    TFT_DARKGREY
  );

  tile.fillEllipse(
    175 - originX,
    229 - originY,
    9, 3,
    TFT_DARKGREY
  );

  tile.fillEllipse(
    275 - originX,
    226 - originY,
    5, 2,
    TFT_DARKGREY
  );
}

// --------------------------------------------------
// FISH SPRITE
// --------------------------------------------------

void drawFishSprite(bool tail) {
  fish.fillSprite(TRANSPARENT);
  int tailOffset = tail ? -2 : 2;

  // Tail
  fish.fillTriangle(
    flipFish ? 32 : 15, 16,
    flipFish ? 44 : 3, 5 + tailOffset,
    flipFish ? 44 : 3, 27 + tailOffset,
    TFT_ORANGE
  );

  // Upper fin
  fish.fillTriangle(
    flipFish ? 29 : 18, 11,
    flipFish ? 23 : 24, 3,
    flipFish ? 14 : 33, 11,
    TFT_ORANGE
  );

  // Lower fin
  fish.fillTriangle(
    flipFish ? 29 : 18, 21,
    flipFish ? 23 : 24, 30,
    flipFish ? 14 : 33, 21,
    TFT_ORANGE
  );

  // Main body
  fish.fillEllipse(
    flipFish ? 20 : 27, 16,
    15, 9,
    TFT_YELLOW
  );

  // Highlight
  fish.fillEllipse(
    flipFish ? 18 : 29, 13,
    8, 2,
    TFT_LIGHTGREY
  );

  // Side fin
  fish.fillTriangle(
    flipFish ? 20 : 27, 13,
    flipFish ? 27 : 20, 17,
    flipFish ? 20 : 27, 20,
    TFT_ORANGE
  );

  // Eye
  fish.fillCircle(flipFish ? 11 : 36, 13, 3, TFT_WHITE);
  fish.fillCircle(flipFish ? 10 : 37, 13, 1, TFT_BLACK);

  // Mouth
  fish.drawLine(flipFish ? 7 : 40, 18, flipFish ? 5 : 42, 17, TFT_BLACK);

  // Rotation centre
  fish.setPivot(FISH_W / 2, FISH_H / 2);
}

// --------------------------------------------------
// BUBBLES
// --------------------------------------------------

void resetBubble(int i, bool randomY) {
  bubbles[i].x = random(10, SCREEN_W - 10);
  bubbles[i].y = randomY ? random(10, 220) : 220;

  bubbles[i].speed = random(12, 30) / 10.0f;
  bubbles[i].phase = random(0, 628) / 100.0f;
  bubbles[i].radius = random(2, 5);
}

void updateBubbles(float dt) {
  for (int i = 0; i < NUM_BUBBLES; i++) {
    bubbles[i].y -= bubbles[i].speed * 25.0f * dt;
    if (bubbles[i].y < -5) {
      resetBubble(i, false);
    }
  }
}

void drawBubblesOnTile(int originX, int originY, float t) {
  for (int i = 0; i < NUM_BUBBLES; i++) {
    Bubble &b = bubbles[i];

    int bx = (int)(
      b.x + sinf(t * 2.0f + b.phase) * 4.0f
    );

    int by = (int)b.y;
    int localX = bx - originX;
    int localY = by - originY;

    tile.drawCircle(
      localX,
      localY,
      b.radius,
      TFT_CYAN
    );

    tile.drawPixel(
      localX - 1,
      localY - 1,
      TFT_WHITE
    );
  }
}

// --------------------------------------------------
// FISH MOVEMENT
// --------------------------------------------------

void updateFish() {
  // Choose new destination occasionally
  if (millis() > nextTargetTime) {
    chooseNewFishTarget();
    nextTargetTime = millis() + random(3000, 6000);
  }

  // Move fish towards destination
  float dx = targetX - fishX;
  float dy = targetY - fishY;
  float distance = sqrt(dx * dx + dy * dy);

  if (distance > fishSpeed) {
    fishAngle = atan2(dy, dx) * 180.0 / PI;
    flipFish = (fishAngle > 90 || fishAngle < -90);
    
    fishX += (dx / distance) * fishSpeed;
    fishY += (dy / distance) * fishSpeed;
  } else {
    fishX = targetX;
    fishY = targetY;
  }
}

// --------------------------------------------------
// DRAW FISH ON TILE
// --------------------------------------------------

void drawFishOnTile(int originX, int originY) {
  // Is the rotated fish close enough to this tile?
  if (
    fishX + FISH_RADIUS < originX ||
    fishX - FISH_RADIUS >= originX + TILE_W ||
    fishY + FISH_RADIUS < originY ||
    fishY - FISH_RADIUS >= originY + TILE_H
  ) {
    return;
  }

  // Set the fish centre relative to this tile
  tile.setPivot(
    (int)fishX - originX,
    (int)fishY - originY
  );

  // Draw rotated fish
  if (flipFish) {
    fish.pushRotated(
      &tile,
      (int16_t)roundf(fishAngle - 180),
      TRANSPARENT
    );
  } else {
    fish.pushRotated(
      &tile,
      (int16_t)roundf(fishAngle),
      TRANSPARENT
    );
  }
}

// --------------------------------------------------
// RENDER ONE DIRTY TILE
// --------------------------------------------------

void renderTile(int col, int row, float t) {
  int originX = col * TILE_W;
  int originY = row * TILE_H;

  // Restore original scenery
  drawBackgroundTile(originX, originY);

  // Draw current fish
  drawFishOnTile(originX, originY);

  // Draw current bubbles
  drawBubblesOnTile(originX, originY, t);

  // Transfer completed tile to TFT
  tile.pushSprite(originX, originY);
}

// --------------------------------------------------
// RENDER ALL TILES (INITIAL DISPLAY)
// --------------------------------------------------

void renderAllTiles(float t) {
  for (int row = 0; row < TILE_ROWS; row++) {
    for (int col = 0; col < TILE_COLS; col++) {
      renderTile(col, row, t);
    }
  }
}

// --------------------------------------------------
// SETUP
// --------------------------------------------------

void setup() {
  Serial.begin(115200);

  pinMode(DISPLAY_ENABLE, OUTPUT);
  digitalWrite(DISPLAY_ENABLE, HIGH);

  tft.init();
  tft.setRotation(DISPLAY_ROTATION);
  tft.fillScreen(TFT_BLACK);

  // Create small background tile
  tile.setColorDepth(16);

  if (!tile.createSprite(TILE_W, TILE_H)) {
    Serial.println("Tile allocation failed");
    return;
  }

  // Create fish sprite
  fish.setColorDepth(16);

  if (!fish.createSprite(FISH_W, FISH_H)) {
    Serial.println("Fish allocation failed");
    return;
  }

  // Initialise fish artwork
  drawFishSprite(tailFrame);
  chooseNewFishTarget();

  nextTargetTime = millis() + 3000;
  randomSeed(micros());

  // Initialise bubbles
  for (int i = 0; i < NUM_BUBBLES; i++) {
    resetBubble(i, true);
  }

  startTime = millis();
  lastFrame = startTime;
  lastTailChange = startTime;

  // Initial scene
  renderAllTiles(0);
  ready = true;

  Serial.println("Aquarium ready");
}

// --------------------------------------------------
// MAIN LOOP
// --------------------------------------------------

void loop() {
  if (!ready) return;

  unsigned long now = millis();

  if (now - lastFrame < FRAME_INTERVAL) {
    return;
  }

  float dt = (now - lastFrame) / 1000.0f;
  lastFrame = now;

  // Avoid a large movement after a delayed frame
  if (dt > 0.1f) dt = 0.1f;

  float t = (now - startTime) / 1000.0f;

  // Save old position
  float oldFishX = fishX;
  float oldFishY = fishY;

  for (int i = 0; i < NUM_BUBBLES; i++) {
    oldBubbleX[i] = bubbles[i].x +
      sinf(t * 2.0f + bubbles[i].phase) * 4.0f;
    oldBubbleY[i] = bubbles[i].y;
  }

  // Update animation
  updateFish();
  updateBubbles(dt);

  // Animate fish tail
  if (now - lastTailChange >= 180) {
    lastTailChange = now;
    tailFrame = !tailFrame;
    drawFishSprite(tailFrame);
  }

  // Start collecting dirty tiles
  clearDirtyTiles();

  // Old and new fish areas
  markDirtyRegion(oldFishX, oldFishY, FISH_RADIUS);
  markDirtyRegion(fishX, fishY, FISH_RADIUS);

  // Old and new bubble areas
  for (int i = 0; i < NUM_BUBBLES; i++) {
    markDirtyRegion(
      oldBubbleX[i],
      oldBubbleY[i],
      bubbles[i].radius + 5
    );

    float newBubbleX = bubbles[i].x + sinf(t * 2.0f + bubbles[i].phase) * 4.0f;

    markDirtyRegion(
      newBubbleX,
      bubbles[i].y,
      bubbles[i].radius + 5
    );
  }

  // Only update affected tiles
  for (int row = 0; row < TILE_ROWS; row++) {
    for (int col = 0; col < TILE_COLS; col++) {
      if (dirty[col][row]) {
        renderTile(col, row, t);
      }
    }
  }
}
