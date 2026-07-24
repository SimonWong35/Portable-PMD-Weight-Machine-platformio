#ifndef COMMON_TYPES_H
#define COMMON_TYPES_H

#include <Arduino.h>






// Message Types
enum MsgType : uint8_t 
{
    MSG_Ping = 0,
    MSG_SENSOR = 1,
    MSG_POLL = 2
};

// Data Structure for Sensor Readings
typedef struct 
{
    uint8_t node_id;
    float value;     // Weight
    uint32_t ts_ms;  // Timestamp
} SensorPayload;

// Data Structure for incoming packets
typedef struct 
{
    uint8_t mac[6];
    MsgType type;
    uint8_t data[200]; // Buffer for payload
    uint8_t len;
} IncomingMessage;

#endif