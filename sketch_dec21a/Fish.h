#ifndef FISH_H
#define FISH_H

#include <TFT_eSPI.h>

#define TILE_W 64
#define TILE_H 60

#define FISH_W 48
#define FISH_H 32
#define FISH_RADIUS 32
#define TRANSPARENT TFT_MAGENTA

class Fish {

private:
  TFT_eSprite sprite;

  float fishX = 160.0f;
  float fishY = 105.0f;
  float oldFishX = 0.0f;
  float oldFishY = 0.0f;

  float targetX = 80.0f;
  float targetY = 80.0f;

  float fishSpeed = 1.2f;
  float fishAngle = 0.0f;

  unsigned long nextTargetTime = 0;
  unsigned long lastTailChange = 0;

  bool tailFrame = false;
  bool flipFish = false;

  void drawArtwork();

public:
  Fish(TFT_eSPI *display);
  bool begin();
  void chooseNewTarget();
  void start(unsigned long now);
  void update();
  bool updateTail(unsigned long now);
  void drawOnTile(
    TFT_eSprite &tile,
    int originX,
    int originY
  );
  
  float x();
  float y();
  float oldX();
  float oldY();
};

#endif