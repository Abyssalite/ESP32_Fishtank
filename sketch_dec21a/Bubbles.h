#ifndef BUBBLE_H
#define BUBBLE_H

#include <TFT_eSPI.h>

#define SCREEN_W 320
#define SCREEN_H 240
#define NUM_BUBBLES 7

class Bubbles {

private:
  struct Bubble {
    float x;
    float y;
    float speed;
    float phase;
    int radius;
  };

  Bubble bubble[NUM_BUBBLES];
  float bubbleOldX[NUM_BUBBLES];
  float bubbleOldY[NUM_BUBBLES];
  void resetBubble(int i, bool randomY);

public:
  void begin();
  void saveOldPositions(float t);
  void update(float dt);
  void markDirty(float t);
  void drawOnTile(
    TFT_eSprite &tile,
    int originX,
    int originY,
    float t
  );

  int numBubbles();
  float x(int i);
  float y(int i);
  float oldX(int i);
  float oldY(int i);
  float radius(int i);
  float phase(int i);
};

#endif