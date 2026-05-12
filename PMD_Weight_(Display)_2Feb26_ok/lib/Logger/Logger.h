#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>

enum LogLevel 
{
    LOG_LEVEL_ERROR,
    LOG_LEVEL_INFO,
    LOG_LEVEL_DEBUG
};

class Logger 
{
	public:
			static void begin(LogLevel level = LOG_LEVEL_INFO, unsigned long baud = 115200);
			static void setLogLevel(LogLevel level);

			template<typename... Args>
			static void error(const char* format, Args... args) 
			{
					logInternal(LOG_LEVEL_ERROR, "[ERROR] ", format, args...);
			}

			template<typename... Args>
			static void info(const char* format, Args... args) 
			{
					logInternal(LOG_LEVEL_INFO, "[INFO]  ", format, args...);
			}

			template<typename... Args>
			static void debug(const char* format, Args... args) 
			{
					logInternal(LOG_LEVEL_DEBUG, "[DEBUG] ", format, args...);
			}

	private:
			static LogLevel _currentLevel;
			static SemaphoreHandle_t _mutex;
			static constexpr size_t BUFFER_SIZE = 256;

			template<typename... Args>
			static void logInternal(LogLevel level, const char* prefix, const char* format, Args... args) 
			{
					if (level > _currentLevel || _mutex == nullptr) return;

					if (xSemaphoreTake(_mutex, portMAX_DELAY) == pdTRUE) 
					{
							char buffer[BUFFER_SIZE];
							char* ptr = buffer;

							// Timestamp
							ptr += snprintf(ptr, BUFFER_SIZE - (ptr - buffer), "[%lums] ", millis());

							// Prefix
							ptr += snprintf(ptr, BUFFER_SIZE - (ptr - buffer), "%s", prefix);

							// User message (key fix: use snprintf with args... directly)
							int remaining = BUFFER_SIZE - (ptr - buffer);
							int msgLen = snprintf(ptr, remaining, format, args...);

							if (msgLen > 0 && msgLen < remaining) 
							{
									Serial.println(buffer);
							} 
							else 
							{
									Serial.println("[LOG TRUNCATED]");
							}

							xSemaphoreGive(_mutex);
					}
			}
};