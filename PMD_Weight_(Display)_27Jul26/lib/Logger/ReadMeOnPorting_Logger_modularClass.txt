ReadMeOnPorting_Logger_modularClass
-----------------------------------

Step 1 : Add the Logger folder under lib folder.
-----------------------------------------------

platformio_project/
src/
  ├── main.cpp
  ├── Sensor.cpp
  └── Sensor.h
lib/
  └── Logger/       (Optional helper module)
      ├── Logger.cpp
      └── Logger.h



Step 2 : Add few statements in main.cpp
--------------------------------------------------------------

#include "Logger.h"

void setup() 
{

    
  // --------- Logger configuration --------------
  Logger::begin(LOG_LEVEL_DEBUG);   // LOG_LEVEL_DEBUG
  Logger::info("🔧 ESP32 MultiTasking firmware [" __FILE__ "] : " __DATE__ " " __TIME__);
  delay(200);      
}

void loop() 
{
    int sensorValue = analogRead(A0);
    Logger::debug("Sensor value: %d (Raw: 0x%04X)", sensorValue, sensorValue);
    delay(1000);
}


Step 4 : use Logger function in other files 
----------------------------------------------
#include "Logger.h"

void function()
{
	-------------
	Logger::debug("Sensor value: %d (Raw: 0x%04X)", sensorValue, sensorValue);

}

