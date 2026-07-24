#ifndef SYSTEM_MANAGER_H
#define SYSTEM_MANAGER_H

#include <Arduino.h>
#include <lvgl.h>
#include <LovyanGFX.hpp>
#include "config.h"
#include "CST820.h"
#include "ESPNowBiDirectional.h"
#include "MasterStateMachine.h"
#include "LVGLButtonQueue.h"

// ====================================================================
// External Class Definitions (Common Hardware/Display Code)
// ====================================================================
// Pin definitions and screen settings are in include/config.h

// Display Setup for ST7789 on ESP32
class LGFX_JustDisplay : public lgfx::LGFX_Device 
{
    lgfx::Panel_ST7789 _panel;
    lgfx::Bus_SPI _bus;

    public:
        LGFX_JustDisplay(void);
};

// ====================================================================
// Global Declarations for Static Callback Access
// ====================================================================

// Declare the external global LGFX instance (defined in SystemManager.cpp)
extern LGFX_JustDisplay tftInstance;

class SystemManager 
{
    public:
        // Constructor
        SystemManager();

        // Primary setup function
        void begin();

        // Main loop function to be called from Arduino's loop()
        void loop();
        
        // Member access to the touch controller (used by the static callback via global pointer)
        CST820 touch;

    private:
        // --- Library Instances ---
        // The tft pointer now points to the global tftInstance
        LGFX_JustDisplay* tft; 
        ESPNowBiDirectional* espNow;
        MasterStateMachine* masterSM;
        
        // --- LVGL Objects ---
        lv_obj_t* totalWeightLabel;
        lv_obj_t* masterButton;

        // --- LVGL Callbacks (must be static) ---
        static void lv_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* color_p);
        static void touchpad_read_cb(lv_indev_t* indev, lv_indev_data_t* data);
        static void on_button_event(lv_event_t* e);
        
        // --- Master SM Callback (member function) ---
        void updateMasterDisplay(uint32_t totalWeight, uint16_t values[NUM_SLAVES], bool responses[NUM_SLAVES]);

        // --- Helper Functions ---
        void initHardwareAndLVGL();
        void createUI();

        unsigned long lastLvTick;
};

#endif // SYSTEM_MANAGER_H
