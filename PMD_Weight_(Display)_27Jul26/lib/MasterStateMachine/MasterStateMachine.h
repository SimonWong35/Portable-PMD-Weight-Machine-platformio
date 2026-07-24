#ifndef MASTER_STATE_MACHINE_H
#define MASTER_STATE_MACHINE_H

#include <Arduino.h>
#include <functional>               // Required for std::function
#include "ESPNowBiDirectional.h"
#include "LVGLButtonQueue.h"        // Include the queue header

class MasterStateMachine 
{
    public:
        // Callback type for the main loop to push results back to the UI thread
        using DisplayUpdateCallback = std::function<void(uint32_t totalWeight, uint16_t values[4], bool responses[4])>;
        
        // Constructor now accepts the ESPNow instance and the UI update callback
        MasterStateMachine(ESPNowBiDirectional* e, DisplayUpdateCallback cb);
        
        void begin();             // init (register callbacks + create task)
        void taskLoop();          // main loop (called by FreeRTOS task)

    private:
        enum class State 
        {
            IDLE = 0,
            BROADCASTING,
            RECEIVING,
            STATE_DISPLAY
        };

        ESPNowBiDirectional* espnow;
        DisplayUpdateCallback displayCallback; // Function to update LVGL UI
        State state;

        // Configuration for 4 slave devices
        static const uint8_t NUM_SLAVES = 4;
        static const uint8_t slaveMACs[NUM_SLAVES][6];

        uint16_t sensorValues[NUM_SLAVES];
        bool gotResponse[NUM_SLAVES];

        uint32_t lastBroadcastMs;
        uint8_t retriesDone;

        void changeState(State s);
        void handleIdle();
        void handleBroadcasting();
        void handleReceiving();
        void handleDisplay();

        // ESP-NOW Receive handler (called asynchronously from ESP-NOW task)
        void onPacket(const uint8_t mac[6], const espnow_packet_t& pkt);
};

#endif // MASTER_STATE_MACHINE_H