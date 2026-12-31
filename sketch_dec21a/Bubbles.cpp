#include "Bubbles.h"

void Bubbles::resetBubble(int i, bool randomY) {
  bubble[i].x = random(10, SCREEN_W - 10);
  bubble[i].y = randomY ? random(10, 220) : 220;
  bubble[i].speed = random(12, 30) / 10.0f;
  bubble[i].phase = random(0, 628) / 100.0f;
  bubble[i].radius = random(2, 5);
}

void Bubbles::begin() {
  for (int i = 0; i < NUM_BUBBLES; i++) {
    resetBubble(i, true);
  }
}

void Bubbles::saveOldPositions(float t) {
  for (int i = 0; i < NUM_BUBBLES; i++) {
    bubbleOldX[i] = bubble[i].x +
      sinf(t * 2.0f + bubble[i].phase) * 4.0f;

    bubbleOldY[i] = bubble[i].y;
  }
}

void Bubbles::update(float dt) {
  for (int i = 0; i < NUM_BUBBLES; i++) {
    bubble[i].y -= bubble[i].speed * 25.0f * dt;

    if (bubble[i].y < -5) {
      resetBubble(i, false);
    }
  }
}

void Bubbles::drawOnTile(
  TFT_eSprite &tile,
  int originX,
  int originY,
  float t
) {
  for (int i = 0; i < NUM_BUBBLES; i++) {
    Bubble &b = bubble[i];

    int bx = (int)(b.x + sinf(t * 2.0f + b.phase) * 4.0f);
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

int Bubbles::numBubbles() { return NUM_BUBBLES; }
float Bubbles::x(int i) { return bubble[i].x; }
float Bubbles::y(int i) { return bubble[i].y; }
float Bubbles::oldX(int i) { return bubbleOldX[i]; }
float Bubbles::oldY(int i) { return bubbleOldY[i]; }
float Bubbles::radius(int i) { return bubble[i].radius; }
float Bubbles::phase(int i) { return bubble[i].phase; }