#include "OLEDDisplay.h"
#include <cstdarg>

OLEDDisplay::OLEDDisplay(uint8_t i2cAddress, int sdaPin, int sclPin,
                       int screenWidth, int screenHeight) :
    i2cAddress_(i2cAddress),
    sdaPin_(sdaPin),
    sclPin_(sclPin),
    screenWidth_(screenWidth),
    screenHeight_(screenHeight),
    display_(new Adafruit_SSD1306(screenWidth, screenHeight, &Wire, -1)) 
{
}

OLEDDisplay::~OLEDDisplay() 
{
    delete display_;
}

bool OLEDDisplay::begin() 
{
    if (!initialized_) 
    {
        Wire.begin(sdaPin_, sclPin_);
        initialized_ = display_->begin(SSD1306_SWITCHCAPVCC, i2cAddress_);
        if (initialized_) 
        {
            display_->clearDisplay();
            display_->display();
            display_->cp437(true);
        }
    }
    return initialized_;
}

void OLEDDisplay::clear() 
{
    if (initialized_) display_->clearDisplay();
}

void OLEDDisplay::display() 
{
    if (initialized_) display_->display();
}

void OLEDDisplay::setTextSize(uint8_t size) 
{
    if (initialized_ && size >= 1 && size <= 4) 
    {
        display_->setTextSize(size);
    }
}

void OLEDDisplay::setTextColor(uint16_t color) 
{
    if (initialized_) display_->setTextColor(color);
}

void OLEDDisplay::setCursor(int16_t x, int16_t y) 
{
    if (initialized_) display_->setCursor(x, y);
}

void OLEDDisplay::print(const String& text) 
{
    if (initialized_) display_->print(text);
}

void OLEDDisplay::print(const char* text) 
{
    if (initialized_) display_->print(text);
}

void OLEDDisplay::printf(const char* format, ...) 
{
    if (!initialized_) return;
    
    char buffer[128];
    va_list args;
    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    
    display_->print(buffer);
}



void OLEDDisplay::displayMessage(const String& message, uint8_t textSize,
                               int16_t x, int16_t y, bool clearDisplay) 
{
    if (!initialized_) return;
    
    if (clearDisplay) clear();
    
    setTextSize(textSize);
    setTextColor(SSD1306_WHITE);
    
    // x == -1  →  auto-centre horizontally based on text length and size
    if (x == -1) x = (screenWidth_ - (int16_t)(message.length() * CHAR_WIDTH * textSize)) / 2;
    if (x < 0)   x = 0;
    if (y == -1) y = 0;
    
    setCursor(x, y);
    print(message);
    display();
}



void OLEDDisplay::displayCenteredMessage(const String& message, uint8_t textSize) 
{
    if (!initialized_) return;

    clear();
    setTextSize(textSize);
    setTextColor(SSD1306_WHITE);

    int16_t x, y;
    calculateTextPosition(message, textSize, x, y);
    setCursor(x, y);
    print(message);
    display();
}

void OLEDDisplay::scrollMessage(const String& message, uint16_t scrollDurationMs, bool continuous) 
{
    if (!initialized_) return;

    clear();
    setTextSize(1);
    setTextColor(SSD1306_WHITE);
    setCursor(0, 0);
    print(message);
    display();

    if (continuous) 
    {
        display_->startscrollleft(0x00, 0x0F);
    } 
    else 
    {
        scrollStartTime_ = millis();
        scrollDuration_ = scrollDurationMs;
        display_->startscrollleft(0x00, 0x0F);
    }
}


void OLEDDisplay::stopScroll() 
{
    if (initialized_) display_->stopscroll();
}


void OLEDDisplay::wrapAndDisplayMessage(const String& message, uint8_t lineSpacing) 
{
    if (!initialized_) return;

    String wrapped = message;
    handleTextWrapping(wrapped, 1, screenHeight_ / lineSpacing);
    
    clear();
    setTextSize(1);
    setTextColor(SSD1306_WHITE);
    
    int16_t yPos = 0;
    int startIdx = 0;
    
    while (true) 
    {
        int endIdx = wrapped.indexOf('\n', startIdx);
        if (endIdx == -1) break;
        
        setCursor(0, yPos);
        print(wrapped.substring(startIdx, endIdx));
        yPos += lineSpacing;
        
        if (yPos >= screenHeight_) break;
        startIdx = endIdx + 1;
    }
    display();
}

void OLEDDisplay::calculateTextPosition(const String& text, uint8_t textSize, int16_t& x, int16_t& y) const 
{
    const uint8_t charWidth = CHAR_WIDTH * textSize;
    const uint8_t lineHeight = CHAR_HEIGHT * textSize;
    
    x = (screenWidth_ - (text.length() * charWidth)) / 2;
    y = (screenHeight_ - lineHeight) / 2;
    
    x = x < 0 ? 0 : x;
    y = y < 0 ? 0 : y;
}

void OLEDDisplay::handleTextWrapping(String& message, uint8_t textSize, uint8_t maxLines) const 
{
    const uint8_t maxCharsPerLine = screenWidth_ / (CHAR_WIDTH * textSize);
    uint16_t currentLine = 1;
    uint16_t currentIndex = 0;

    while (currentIndex < message.length() && currentLine < maxLines) 
    {
        uint16_t wrapPosition = currentIndex + maxCharsPerLine;
        if (wrapPosition >= message.length()) break;

        uint16_t spaceIndex = message.lastIndexOf(' ', wrapPosition);
        
        if (spaceIndex == -1 || spaceIndex < currentIndex) 
        {
            message = message.substring(0, wrapPosition) + "\n" + message.substring(wrapPosition);
            currentIndex = wrapPosition + 1;
        } 
        else 
        {
            message.setCharAt(spaceIndex, '\n');
            currentIndex = spaceIndex + 1;
        }
        currentLine++;
    }
}

// Drawing functions implementation
void OLEDDisplay::drawPixel(int16_t x, int16_t y, uint16_t color) 
{
    if (initialized_) display_->drawPixel(x, y, color);
}

void OLEDDisplay::drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) 
{
    if (initialized_) display_->drawLine(x0, y0, x1, y1, color);
}

void OLEDDisplay::drawRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) 
{
    if (initialized_) display_->drawRect(x, y, w, h, color);
}

void OLEDDisplay::fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) 
{
    if (initialized_) display_->fillRect(x, y, w, h, color);
}

void OLEDDisplay::drawCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) 
{
    if (initialized_) display_->drawCircle(x0, y0, r, color);
}

void OLEDDisplay::fillCircle(int16_t x0, int16_t y0, int16_t r, uint16_t color) 
{
    if (initialized_) display_->fillCircle(x0, y0, r, color);
}

void OLEDDisplay::drawBitmap(int16_t x, int16_t y, const uint8_t* bitmap,
                           int16_t w, int16_t h, uint16_t color) 
{
    if (initialized_) display_->drawBitmap(x, y, bitmap, w, h, color);
}
