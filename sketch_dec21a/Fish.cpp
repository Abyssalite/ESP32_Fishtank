#include "Fish.h"

Fish::Fish(TFT_eSPI *display) : sprite(display) {}

void Fish::drawArtwork() {
  sprite.fillSprite(TRANSPARENT);

  int tailOffset = tailFrame ? -2 : 2;

  // Tail
  sprite.fillTriangle(
    flipFish ? 32 : 15, 16,
    flipFish ? 44 : 3, 5 + tailOffset,
    flipFish ? 44 : 3, 27 + tailOffset,
    TFT_ORANGE
  );

  // Upper fin
  sprite.fillTriangle(
    flipFish ? 29 : 18, 11,
    flipFish ? 23 : 24, 3,
    flipFish ? 14 : 33, 11,
    TFT_ORANGE
  );

  // Lower fin
  sprite.fillTriangle(
    flipFish ? 29 : 18, 21,
    flipFish ? 23 : 24, 30,
    flipFish ? 14 : 33, 21,
    TFT_ORANGE
  );

  // Body
  sprite.fillEllipse(
    flipFish ? 20 : 27, 16,
    15, 9,
    TFT_YELLOW
  );

  // Highlight
  sprite.fillEllipse(
    flipFish ? 18 : 29, 13,
    8, 2,
    TFT_LIGHTGREY
  );

  // Side fin
  sprite.fillTriangle(
    flipFish ? 20 : 27, 13,
    flipFish ? 27 : 20, 17,
    flipFish ? 20 : 27, 20,
    TFT_ORANGE
  );

  // Eye
  sprite.fillCircle(
    flipFish ? 11 : 36, 13,
    3, TFT_WHITE
  );

  sprite.fillCircle(
    flipFish ? 10 : 37, 13,
    1, TFT_BLACK
  );

  // Mouth
  sprite.drawLine(
    flipFish ? 7 : 40, 18,
    flipFish ? 5 : 42, 17,
    TFT_BLACK
  );

  sprite.setPivot(FISH_W / 2, FISH_H / 2);
}


bool Fish::begin() {
  sprite.setColorDepth(16);

  if (!sprite.createSprite(FISH_W, FISH_H)) {
    return false;
  }

  drawArtwork();
  return true;
}

void Fish::chooseNewTarget() {
  targetX = random(40, 281);
  targetY = random(40, 201);
  fishSpeed = random(12, 24) / 10.0f;
}

void Fish::start(unsigned long now) {
  lastTailChange = now;

  chooseNewTarget();
  nextTargetTime = millis() + 3000;
}

void Fish::update() {
  if (millis() > nextTargetTime) {
    chooseNewTarget();
    nextTargetTime = millis() + random(3000, 6000);
  }

  // Save old position
  oldFishX = fishX;
  oldFishY = fishY;

  float dx = targetX - fishX;
  float dy = targetY - fishY;

  float distance = sqrtf(dx * dx + dy * dy);

  if (distance > fishSpeed) {
    fishAngle = atan2f(dy, dx) * 180.0f / PI;
    flipFish = (fishAngle > 90 || fishAngle < -90);

    fishX += (dx / distance) * fishSpeed;
    fishY += (dy / distance) * fishSpeed;
  } else {
    fishX = targetX;
    fishY = targetY;
  }
}

bool Fish::updateTail(unsigned long now) {
  if (now - lastTailChange >= 180) {
    lastTailChange = now;
    tailFrame = !tailFrame;

    drawArtwork();
    return true;
  }
  return false;
}

void Fish::drawOnTile(
  TFT_eSprite &tile,
  int originX,
  int originY
) {
  if (
    fishX + FISH_RADIUS < originX ||
    fishX - FISH_RADIUS >= originX + TILE_W ||
    fishY + FISH_RADIUS < originY ||
    fishY - FISH_RADIUS >= originY + TILE_H
  ) {
    return;
  }

  tile.setPivot(
    (int)fishX - originX,
    (int)fishY - originY
  );

  sprite.pushRotated(
    &tile,
    (int16_t)roundf(
      flipFish ? fishAngle - 180 : fishAngle
    ),
    TRANSPARENT
  );
}

float Fish::x() { return fishX; }
float Fish::y() { return fishY; }
float Fish::oldX() { return oldFishX; }
float Fish::oldY() { return oldFishY; }