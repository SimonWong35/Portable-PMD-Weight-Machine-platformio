#include <Arduino.h>
#include <WiFi.h>
#include "soc/rtc.h"
#include "config.h"
#include "ButtonWakeEXT0.h"
#include "LEDStatus.h"
#include "ESPNowBiDirectional.h"
#include "SlaveStateMachine.h"
#include "Logger.h"
#include "WeightSensor.h"
#include "OLEDDisplay.h"





// ---------------------- Class object instantiation -----------------------------------
ButtonWakeEXT0          wakeBtn(GPIO_NUM_33, ButtonWakeEXT0::WakeLow);
ESPNowBiDirectional     radio;
LEDStatus               ledStatus(GREEN_LED_PIN, RED_LED_PIN, true, true); 
WeightSensor            myScale(LOADCELL_DOUT_PIN, LOADCELL_SCK_PIN, EEPROM_ADDR);
OLEDDisplay             display; // Uses default pins 21/22
SlaveStateMachine       slaveMachine(wakeBtn, radio, ledStatus, myScale, display);


// --- App Task ---
void appTask(void *pvParameters) 
{
    // Initialize Machine: Pass this slave's ID and the Master's MAC
    slaveMachine.begin(MY_SLAVE_ID, MASTER_MAC);

    for(;;) 
    {
        slaveMachine.update();
        vTaskDelay(pdMS_TO_TICKS(20)); // 10ms yield required for Watchdog and multitasking
    }
}


void setup() 
{
    // --------- Logger configuration --------------
    Logger::begin(LOG_LEVEL_DEBUG);   // LOG_LEVEL_DEBUG
    Logger::info("🔧 [Main] [setup] : ESP-Now Slave firmware [" __FILE__ "] : " __DATE__ " " __TIME__);
    // rtc_cpu_freq_config_t config;
    // rtc_clk_cpu_freq_get_config(&config);
    // rtc_clk_cpu_freq_to_config(RTC_CPU_FREQ_80M, &config);
    // rtc_clk_cpu_freq_set_config_fast(&config);


    // 1. Init Radio
    if (!radio.begin()) 
    {
        Logger::error("[Main] [setup] : ESPNow Init Failed - Restarting");
        delay(1000); 
        ESP.restart();
    }

    // 2. Start LED Task
    ledStatus.begin();
    ledStatus.setGreenPattern(LEDStatus::G_POWER_UP);

    Wire.begin(DEFAULT_SDA_PIN, DEFAULT_SCL_PIN); // SDA=23, SCL=22 per config.h
    Wire.setClock(400000); //Qwiic Scale is capable of running at 400kHz if desired
    delay(100); // allow I2C bus and NAU7802 power to stabilise before begin()


    // 3. Start Weight sensor.
    if (myScale.begin() == false) //begin performs an internal calibration. We will overwrite this with readSystemSettings
    {
        Logger::error("[Main] [setup] : NAU7802 (Qwiic) initialization failed. Please check wiring. Restarting...");
        delay(1000); 
        while (1);
    }    

    #if defined(USE_NAU7802)
        myScale.setSampleRate(NAU7802_CFG_SAMPLE_RATE); // Set in config.h (NAU7802_SPS_Values enum)
        myScale.setGain(NAU7802_CFG_GAIN);           // Set in config.h (NAU7802_Gain_Values enum)
        myScale.setLDO(NAU7802_LDO_3V0);       // 3.0V is the best choice for Qwiic

        // Library note: "AFE must be re-calibrated any time gain, SPS, or channel is changed."
        // begin() calibrated at default GAIN_128/SPS_80/LDO_3V3 — recalibrate at our settings.
        myScale.calibrateAFE();
    #endif

    // Restore calibration factor + zero offset from EEPROM.
    // Mirrors readSystemSettings() in Example7_ExternalCalibration.
    // Must be called after hardware configuration (setSampleRate/setGain/setLDO/calibrateAFE).
    myScale.loadSettings();

    if (myScale.isConnected())
    {
        #if defined(USE_NAU7802)
            Logger::info("[Main] [setup] : NAU7802 (Qwiic) and Load Cell detected successfully.");
        #else
            Logger::info("[Main] [setup] : HX711 and Load Cell detected successfully.");
        #endif

        if (myScale.isCalibrated())
            Logger::info("[Main] [setup] : Calibration data loaded from EEPROM.");
        else
            Logger::info("[Main] [setup] : Scale NOT calibrated. Long-press button to calibrate.");
    }
    else
    {
        Logger::error("[Main] [setup] : CRITICAL ERROR: Sensor not found or wiring fault.");
    }

    // 4. Start Display hardware
    display.begin();
    display.displayCenteredMessage("System Ready", 1);

    // 5. Create Main Logic Task
    xTaskCreate(    appTask,      
                    "AppTask",    
                    4096,         
                    NULL,         
                    1,            
                    NULL          
                );


    Logger::info("[Main] [setup] : Setup completed");
}


void loop() 
{
    vTaskDelete(NULL); 
}