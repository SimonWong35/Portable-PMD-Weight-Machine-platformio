#ifndef SYSTEM_MANAGER_H
#define SYSTEM_MANAGER_H

#include <Arduino.h>
#include <lvgl.h>
#include <LovyanGFX.hpp>
#include "CST820.h"
#include "ESPNowBiDirectional.h"
#include "MasterStateMachine.h"
#include "LVGLButtonQueue.h"

// ====================================================================
// External Class Definitions (Common Hardware/Display Code)
// ====================================================================

// JC2432W328 Pin Definitions
#define I2C_SDA                 33
#define I2C_SCL                 32
#define TP_RST                  25
#define TP_INT                  21

#define SCREEN_WIDTH            320
#define SCREEN_HEIGHT           240
#define LVGL_TICK_PERIOD        5
// DRAW_BUF_SIZE calculation needs to be available in the implementation file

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
        void updateMasterDisplay(uint32_t totalWeight, uint16_t values[4], bool responses[4]);

        // --- Helper Functions ---
        void initHardwareAndLVGL();
        void createUI();

        unsigned long lastLvTick;
};

#endif // SYSTEM_MANAGER_H
