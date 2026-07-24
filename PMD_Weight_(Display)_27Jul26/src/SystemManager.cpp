#include "SystemManager.h"
#include <SPI.h>
#include "Logger.h"
#include <functional> // Required for std::bind

// --- Global Instances for Static Callback Access ---
#define DRAW_BUF_SIZE           (SCREEN_WIDTH * SCREEN_HEIGHT / 10 * (LV_COLOR_DEPTH / 8))
static uint32_t draw_buf[DRAW_BUF_SIZE / 4];

// Define the global LGFX instance (declared extern in the header)
LGFX_JustDisplay tftInstance;

// Global pointer to the SystemManager instance for static functions to access members
static SystemManager* instancePtr = nullptr; 


// --- LGFX Implementation (ST7789) ---
LGFX_JustDisplay::LGFX_JustDisplay(void) 
{
    { // SPI config
        auto cfg = _bus.config();
        cfg.spi_host   = VSPI_HOST;
        cfg.spi_mode   = 0;
        cfg.freq_write = TFT_SPI_FREQ_WRITE;
        cfg.freq_read  = TFT_SPI_FREQ_READ;
        cfg.spi_3wire  = false;
        cfg.use_lock   = true;
        cfg.dma_channel = 1;
        cfg.pin_sclk   = TFT_SCLK_PIN;
        cfg.pin_mosi   = TFT_MOSI_PIN;
        cfg.pin_miso   = -1;
        cfg.pin_dc     = TFT_DC_PIN;
        _bus.config(cfg);
        _panel.setBus(&_bus);
    }
    { // Panel config
        auto cfg = _panel.config();
        cfg.pin_cs         = TFT_CS_PIN;
        cfg.pin_rst        = -1; // Assuming hardware handles reset, or it's not wired
        cfg.pin_busy       = -1;
        cfg.panel_width    = 240;
        cfg.panel_height   = 320;
        cfg.offset_rotation= 0;
        cfg.dummy_read_pixel = 8;
        cfg.dummy_read_bits  = 1;
        cfg.readable       = false;
        cfg.invert         = false;
        cfg.rgb_order      = 0;
        cfg.dlen_16bit     = false;
        cfg.bus_shared     = true;
        _panel.config(cfg);
    }
    setPanel(&_panel);
}


// --- SystemManager Implementation ---

SystemManager::SystemManager()
    : tft(nullptr), 
      touch(I2C_SDA, I2C_SCL, TP_RST, TP_INT), // Initialize CST820 member
      espNow(nullptr), 
      masterSM(nullptr), 
      totalWeightLabel(nullptr), 
      masterButton(nullptr),
      lastLvTick(0)
{
    // Set the global instance pointer to 'this' for static callbacks
    instancePtr = this; 
}

void SystemManager::begin()
{
    Logger::begin(LOG_LEVEL_DEBUG);
    Logger::info("🔧 Portable PMD Weight machine (Master) firmware [" __FILE__ "] : " __DATE__ " " __TIME__ );
    delay(200);

    initLVGLButtonQueue(); 
    
    // 1. Initialize Hardware and LVGL
    initHardwareAndLVGL();
    
    // 2. Initialize ESP-NOW
    espNow = new ESPNowBiDirectional();
    espNow->begin();
    
    // 3. Initialize Master State Machine
    using namespace std::placeholders;
    // Bind the member function to the current instance for the callback
    MasterStateMachine::DisplayUpdateCallback cb = 
        std::bind(&SystemManager::updateMasterDisplay, this, _1, _2, _3);

    masterSM = new MasterStateMachine(espNow, cb);
    masterSM->begin();
    Logger::debug("Master State Machine started");
    
    // 4. Create LVGL UI
    createUI();
}

void SystemManager::loop()
{
    if (millis() - lastLvTick > LVGL_TICK_PERIOD) 
    {
        lv_tick_inc(LVGL_TICK_PERIOD);
        lastLvTick = millis();
    }
    lv_timer_handler();
    delay(5);
}

// --- Helper Functions Implementation ---

void SystemManager::initHardwareAndLVGL()
{
    // Backlight
    pinMode(TFT_BACKLIGHT_PIN, OUTPUT);
    digitalWrite(TFT_BACKLIGHT_PIN, HIGH);

    // Display init: Use the global instance
    tft = &tftInstance; 
    tft->init();
    tft->setRotation(DISPLAY_ROTATION);

    // Touch init: The member instance 'touch' is initialized in the constructor
    touch.begin();
    Logger::debug("🔍 Touch Chip ID: 0x%02X\n", touch.readChipID());

    // LVGL init
    lv_init();

    // Display driver
    static lv_display_t* disp = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
    lv_display_set_flush_cb(disp, lv_flush_cb);
    lv_display_set_buffers(disp, (void*)draw_buf, NULL, sizeof(draw_buf), LV_DISPLAY_RENDER_MODE_PARTIAL);

    // Input device (touch)
    lv_indev_t* indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, touchpad_read_cb);

    // Set background color 
    lv_obj_set_style_bg_color(lv_screen_active(), lv_color_hex(0xDFDDDD), LV_PART_MAIN);
}

void SystemManager::createUI()
{
    // Create Top label 
    lv_obj_t* TopLabel = lv_label_create(lv_screen_active());
    lv_label_set_text(TopLabel, "TP Portable PMD Weight Machine (MASTER) v1.0");
    lv_obj_set_width(TopLabel, 250);
    lv_obj_set_style_text_align(TopLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(TopLabel, 40, 20);

    // Create centered button
    masterButton = lv_button_create(lv_screen_active()); 
    lv_obj_center(masterButton);
    lv_obj_add_event_cb(masterButton, on_button_event, LV_EVENT_ALL, NULL);

    lv_obj_t* label = lv_label_create(masterButton);
    lv_label_set_text(label, "Start Weight Reading");
    lv_obj_center(label);
    
    // Create the persistent label to show total weight
    totalWeightLabel = lv_label_create(lv_screen_active()); 
    lv_label_set_text(totalWeightLabel, "Press Button to Start");
    lv_obj_set_width(totalWeightLabel, 250);
    lv_obj_set_style_text_align(totalWeightLabel, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align_to(totalWeightLabel, masterButton, LV_ALIGN_OUT_BOTTOM_MID, 0, 20); 
}


// --- LVGL Callback Implementations ---

// Static LVGL flush callback (Uses the global tftInstance)
void SystemManager::lv_flush_cb(lv_display_t* disp, const lv_area_t* area, uint8_t* color_p) 
{
    tftInstance.pushImage(area->x1, area->y1,
                          area->x2 - area->x1 + 1,
                          area->y2 - area->y1 + 1,
                          (lgfx::rgb565_t*)color_p);
    lv_display_flush_ready(disp);
}


// Static Touch input for LVGL (Uses the global instancePtr to access the member 'touch')
void SystemManager::touchpad_read_cb(lv_indev_t* indev, lv_indev_data_t* data) 
{
    if (!instancePtr) return; 

    uint16_t rawX, rawY;
    
    if (instancePtr->touch.getTouch(&rawX, &rawY)) 
    {
        data->state = LV_INDEV_STATE_PRESSED;
        // Apply rotation/mirroring for the display
        data->point.x = rawY;
        data->point.y = 240 - rawX; 
    } 
    else 
    {
        data->state = LV_INDEV_STATE_RELEASED;
    }
}


// Static Button event callback: Sends event to Master SM task
void SystemManager::on_button_event(lv_event_t* e) 
{
    if (lv_event_get_code(e) == LV_EVENT_CLICKED) 
    {
        if (lvglButtonQueue) 
        {
            ButtonEvent ev = ButtonEvent::CLICKED;
            // Send the event without blocking
            xQueueSendFromISR(lvglButtonQueue, &ev, NULL);
        }
    }
}


// --- Master State Machine Callback Implementation ---

// This function runs in the MasterStateMachine's task context
void SystemManager::updateMasterDisplay(uint32_t totalWeight, uint16_t values[NUM_SLAVES], bool responses[NUM_SLAVES])
{
    // Only proceed if the system manager instance is valid
    if (!instancePtr) return;

    // Define the data structure to pass to the LVGL task
    struct DisplayData
    {
        uint32_t totalWeight;
        uint16_t values[NUM_SLAVES];
        bool responses[NUM_SLAVES];
        lv_obj_t* labelPtr; // Pass the LVGL object pointer
    };
    
    DisplayData* data = new DisplayData();
    data->totalWeight = totalWeight;
    memcpy(data->values, values, sizeof(data->values));
    memcpy(data->responses, responses, sizeof(data->responses));
    data->labelPtr = instancePtr->totalWeightLabel;
    
    // Schedule the UI update on the LVGL core
    lv_async_call([](void* p) 
    {
        DisplayData* d = static_cast<DisplayData*>(p);
        
        if (d->labelPtr) 
        {
            char printMessage[200];

            // 1. Total Weight (raw sum is in centi-kg, divide by 100 to get kg)
            sprintf(printMessage, "TOTAL WEIGHT: %.2f kg\n", d->totalWeight / 100.0f);

            // 2. Individual Slave Status (each value is also centi-kg)
            for(int i = 0; i < NUM_SLAVES; i++)
            {
                sprintf(printMessage + strlen(printMessage), "S%d: %.2f kg (%s)\n",
                    i + 1,
                    d->responses[i] ? d->values[i] / 100.0f : 0.0f,
                    d->responses[i] ? "OK" : "NO RX");
            }
            lv_label_set_text(d->labelPtr, printMessage);
        }
        
        delete d; // Clean up the heap-allocated data
    }, data);
}
