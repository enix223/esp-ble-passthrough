#include <Arduino.h>

#include "bridge_app.h"

BridgeApp app;

void setup()
{
  app.begin();
}

void loop()
{
  app.poll();
  delay(2);
}
