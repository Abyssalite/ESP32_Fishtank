#include "Seaweed.h"

void Seaweed::draw(
  TFT_eSprite &tile,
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