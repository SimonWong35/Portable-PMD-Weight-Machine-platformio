#pragma once

#include <Adafruit_SSD1306.h>
#include <Wire.h>
#include <Arduino.h>
#include "config.h"


class OLEDDisplay 
{
    public:
        // static constexpr uint8_t DEFAULT_I2C_ADDRESS    = 0x3C;
        // static constexpr int DEFAULT_SDA_PIN            = 21;
        // static constexpr int DEFAULT_SCL_PIN            = 22;
        // static constexpr int DEFAULT_WIDTH              = 128;
        // static constexpr int DEFAULT_HEIGHT             = 64;
        // static constexpr uint8_t CHAR_WIDTH             = 6;
        // static constexpr uint8_t CHAR_HEIGHT            = 8;

        OLEDDisplay(uint8_t i2cAddress = DEFAULT_I2C_ADDRESS,
                int sdaPin = DEFAULT_SDA_PIN,
                int sclPin = DEFAULT_SCL_PIN,
                int screenWidth = DEFAULT_WIDTH,
                int screenHeight = DEFAULT_HEIGHT);
        
        OLEDDisplay(const OLEDDisplay&) = delete;
        OLEDDisplay& operator=(const OLEDDisplay&) = delete;

        ~OLEDDisplay();

        bool begin();
        bool isReady() const { return initialized_; }

        void clear();
        void display();
        
        void setTextSize(uint8_t size);
        void setTextColor(uint16_t color);
        void setCursor(int16_t x, int16_t y);
        void print(const String& text);
        void print(const char* text);
        void printf(const char* format, ...);

        void displayMessage(const String& message, 
                        uint8_t textSize = 1,
                        int16_t x = -1,
                        int16_t y = -1,
                        bool clearDisplay = true);
        
        void displayCenteredMessage(const String& message, 
                                uint8_t textSize = 1);
        
        void scrollMessage(const String& message, 
                        uint16_t scrollDurationMs = 2000,
                        bool continuous = false);
        void stopScroll();

        void wrapAndDisplayMessage(const String& message, 
                                uint8_t lineSpacing = CHAR_HEIGHT);

        // Drawing functions
        void drawPixel(int16_t x, int16_t y, uint16_t color);
        void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color);
        void drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
        void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color);
        void drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
        void fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color);
        void drawBitmap(int16_t x, int16_t y, const uint8_t* bitmap,
                    int16_t w, int16_t h, uint16_t color);

    private:
        Adafruit_SSD1306* display_;
        uint8_t i2cAddress_;
        int sdaPin_;
        int sclPin_;
        int screenWidth_;
        int screenHeight_;
        bool initialized_ = false;
        uint32_t scrollStartTime_ = 0;
        uint16_t scrollDuration_ = 0;
        bool scrolling_ = false;

        void safeDisplayUpdate();
        void calculateTextPosition(const String& text, 
                                uint8_t textSize,
                                int16_t& x, 
                                int16_t& y) const;
        void handleTextWrapping(String& message, 
                            uint8_t textSize,
                            uint8_t maxLines) const;
};