#ifndef SEAWEED_H
#define SEAWEED_H

#include <TFT_eSPI.h>

#define GRASS       0x05A5
#define GRASS2      0x07C8

class Seaweed {

public:
  void draw(
    TFT_eSprite &tile,
    int originX,
    int originY,
    int x,
    int height,
    float phase
  );
};

#endif