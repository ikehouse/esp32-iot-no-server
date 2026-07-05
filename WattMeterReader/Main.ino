//#define DEBUG

#ifdef DEBUG
#include "TestServo.h"
#endif

void setup() {
#ifdef DEBUG
  setupServo();
#else
  setupNormal();
#endif
}


void loop() {
#ifdef DEBUG
  loopServo();
#else
  loopNormal();
#endif
}
