#include <Arduino.h>
#include "SystemManager.h"

// The SystemManager instance handles ALL initialization and running logic
SystemManager systemManager;

void setup() 
{
  // Initialize the entire system (hardware, LVGL, ESP-NOW, Master SM)
  systemManager.begin();
}

void loop() 
{
  // Run the main LVGL loop and timer handler
  systemManager.loop();
}

