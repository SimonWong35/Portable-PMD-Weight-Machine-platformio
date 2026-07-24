ReadMeOnPorting_OLEDDisplay_modularClass
---------------------------------------------------

Step 1 : Add the OLEDDisplay folder under lib folder.
-----------------------------------------------

platformio_project/
src/
  ├── main.cpp
  ├── Sensor.cpp
  └── Sensor.h
lib/
  └── OLEDDisplay/       
      ├── OLEDDisplay.cpp
      └── OLEDDisplay.h



Step 2 : Example Usage (main.cpp):
--------------------------------------------------------------
#include <Arduino.h>
#include "OLEDDisplay.h"

OLEDDisplay oled;

void setup() 
{
    Serial.begin(115200);
    if(!oled.begin()) 
    {
        Serial.println("OLED initialization failed!");
        while(1);
    }
    
    // Simple message
    oled.displayMessage("System Initializing...", 1, 0, 0);
    delay(2000);
    
    // Centered message
    oled.displayCenteredMessage("Ready!");
    delay(2000);
    
    // Wrapped text
    oled.wrapAndDisplayMessage("This is a long message that will automatically wrap to multiple lines on the OLED display.");
    delay(2000);
    
    // Scrolling text
    oled.scrollMessage("<< Scrolling Message Demo >> ");
}

void loop() 
{
    // Animated text wrap example
    static int yPos = 0;
    oled.display_->clearDisplay();
    oled.wrapAndDisplayMessage("Real-time text wrapping example: " + String(millis()));
    delay(100);
}


Usage Patterns:
--------------------------------------------------------------
// Quick message display
oled.displayMessage("Alert!", 2); // Large text

// Centered status message
oled.displayCenteredMessage("Connected", 2);

// Scrolling status banner
oled.scrollMessage("Network Status: Online | Temp: 25°C | Humidity: 45% ");

// Multi-line wrapped text
oled.wrapAndDisplayMessage("This is a very long message that will automatically wrap to fit the screen dimensions without manual line breaks.");

// Combined graphics and text
oled.drawBitmap(0, 0, myBitmap, 32, 32, SSD1306_WHITE);
oled.displayMessage("Icon", 1, 40, 16);
























