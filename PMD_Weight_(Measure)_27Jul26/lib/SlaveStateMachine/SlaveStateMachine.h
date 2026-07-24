#ifndef SLAVE_STATE_MACHINE_H
#define SLAVE_STATE_MACHINE_H

#include "config.h"
#include "LEDStatus.h" 
#include "ESPNowBiDirectional.h"
#include "ButtonWakeEXT0.h" 
#include "WeightSensor.h"
#include "OLEDDisplay.h"



// Define Message Types based on Master's implementation
#define MSG_TYPE_REQUEST    0
#define MSG_TYPE_RESPONSE   1

class SlaveStateMachine 
{
    public:
        enum State 
        {
            INIT,
            IDLE,
            READING,
            CALIBRATING, // Matches the error message suggestion
            PREPARE_SLEEP
        };

        SlaveStateMachine(  ButtonWakeEXT0          &btn, 
                            ESPNowBiDirectional     &radio, 
                            LEDStatus               &led, 
                            WeightSensor            &scale,
                            OLEDDisplay             &display);

        void begin(uint8_t mySlaveId, const uint8_t masterMac[6]);
        void update(); 


    private:
        ButtonWakeEXT0          &_btn;
        ESPNowBiDirectional     &_radio;
        LEDStatus               &_led;
        WeightSensor            &_scale;
        OLEDDisplay             &_display;

        State _state;
        uint8_t _slaveId;
        uint8_t _masterMac[6];
        uint32_t _stateTimer = 0; 

        // Used to store the MAC of the requesting device for the response
        uint8_t _lastRequesterMac[6]; 
        bool _requestReceived = false;

        // Static instance for button callbacks
        static SlaveStateMachine *instance;

        // Internal Helpers
        void enterState(State s);
        void registerMasterPeer(const uint8_t masterMac[6]);
        
        // Callbacks
        static void onShortPress();
        static void onLongPress();
        void handleShortPress();
        void handleLongPress();
        
        // Radio Callback - this is the critical entry point for Master requests
        void onDataReceived(const uint8_t mac[6], const espnow_packet_t& pkt);
};

#endif
