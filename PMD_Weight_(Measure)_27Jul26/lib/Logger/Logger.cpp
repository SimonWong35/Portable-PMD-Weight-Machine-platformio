#include "Logger.h"

LogLevel Logger::_currentLevel = LOG_LEVEL_INFO;
SemaphoreHandle_t Logger::_mutex = nullptr;

void Logger::begin(LogLevel level, unsigned long baud) 
{
    Serial.begin(baud);
    _currentLevel = level;
    _mutex = xSemaphoreCreateMutex(); // Initialize mutex here
}

void Logger::setLogLevel(LogLevel level) 
{
    _currentLevel = level;
}