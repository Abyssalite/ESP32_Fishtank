#include <TFT_eSPI.h>
#include <math.h>
#include "Fish.h"
#include "Seaweed.h"
#include "Bubbles.h"

TFT_eSPI tft = TFT_eSPI();

TFT_eSprite tile = TFT_eSprite(&tft);
Seaweed seaweed;
Fish fish(&tft);
Bubbles bubbles;

#define DISPLAY_ENABLE 3
#define DISPLAY_ROTATION 3

#define TILE_W 64
#define TILE_H 60
#define TILE_COLS 5
#define TILE_ROWS 4

#define WATER       0x0A48
#define WATER_LIGHT 0x1D0D
#define SAND        0xD5A9

#define FRAME_INTERVAL 50

bool dirty[TILE_COLS][TILE_ROWS];

unsigned long lastFrame = 0;
unsigned long startTime = 0;

bool ready = false;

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
// BACKGROUND FOR ONE TILE
// --------------------------------------------------

void drawBackgroundTile(int originX, int originY) {
  tile.fillSprite(WATER);

  // Seaweed
  seaweed.draw(tile, originX, originY, 25, 55, 0.3f);
  seaweed.draw(tile, originX, originY, 75, 38, 0.8f);
  seaweed.draw(tile, originX, originY, 245, 50, 0.5f);
  seaweed.draw(tile, originX, originY, 295, 65, 1.0f);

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
// RENDER ONE DIRTY TILE
// --------------------------------------------------

void renderTile(int col, int row, float t) {
  int originX = col * TILE_W;
  int originY = row * TILE_H;

  // Restore original scenery
  drawBackgroundTile(originX, originY);

  // Draw current fish
  fish.drawOnTile(tile, originX, originY);

  // Draw current bubbles
  bubbles.drawOnTile(tile, originX, originY, t);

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
  randomSeed(micros());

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

  if (!fish.begin()) {
    Serial.println("Fish allocation failed");
    return;
  }

  startTime = millis();
  lastFrame = startTime;

  fish.start(startTime);
  bubbles.begin();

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
  bubbles.saveOldPositions(t);

  // Update animation
  fish.update();
  bubbles.update(dt);

  // Animate fish tail
  bool tailChanged = fish.updateTail(now);

  // Clear dirty tiles
  clearDirtyTiles();

  // Mark old and new fish positions
  markDirtyRegion(
    fish.oldX(),
    fish.oldY(),
    FISH_RADIUS
  );

  markDirtyRegion(
    fish.x(),
    fish.y(),
    FISH_RADIUS
  );

  // Mark bubbles' old and new positions
  for (int i = 0; i < bubbles.numBubbles(); i++) {
    // Old position
    markDirtyRegion(
      bubbles.oldX(i),
      bubbles.oldY(i),
      bubbles.radius(i) + 5
    );

    float newX = bubbles.x(i) +
      sinf(t * 2.0f + bubbles.phase(i)) * 4.0f;

    markDirtyRegion(
      newX,
      bubbles.y(i),
      bubbles.radius(i) + 5
    );
  }

  // Ensure tail animation is redrawn
  if (tailChanged) {
    markDirtyRegion(
      fish.x(),
      fish.y(),
      FISH_RADIUS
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
