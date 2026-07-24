#include "MasterStateMachine.h"
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <string.h>
#include "Logger.h" 
#include "LVGLButtonQueue.h" 

// Definition of the global queue handle (defined here to match the header's external declaration)
QueueHandle_t lvglButtonQueue = nullptr; 


// Slave MAC addresses (MUST be defined here)
const uint8_t MasterStateMachine::slaveMACs[NUM_SLAVES][6] = 
{
    //{0xFC,0xE8,0xC0,0xE0,0xD2,0x5C},
    {0xFC,0xE8,0xC0,0xE2,0x0B,0x10},
    {0xF8,0xB3,0xB7,0x7A,0x18,0x44},
    {0xF8,0xB3,0xB7,0x7A,0x25,0x3C},
    {0xF8,0xB3,0xB7,0x7B,0xDB,0x78}
};

static const uint32_t MASTER_TASK_STACK = 8192;
static TaskHandle_t masterTaskHandle = nullptr;

// Constructor signature changed to match header
MasterStateMachine::MasterStateMachine(ESPNowBiDirectional* e, DisplayUpdateCallback cb)
: espnow(e), displayCallback(cb), state(State::IDLE), lastBroadcastMs(0), retriesDone(0)
{
    memset(sensorValues, 0, sizeof(sensorValues));
    memset(gotResponse, 0, sizeof(gotResponse));
}

void MasterStateMachine::begin() 
{
    // Register the member function as the receive callback using a capturing lambda
    espnow->setReceiveCallback([this](const uint8_t mac[6], const espnow_packet_t& pkt){ this->onPacket(mac, pkt); });

    // Register all slaves as peers for targeted communication
    for (uint8_t i = 0; i < NUM_SLAVES; i++) 
    {
        espnow->addPeer(slaveMACs[i]);
    }
    
    // Create pinned FreeRTOS task on core 1 (APP_CPU)
    xTaskCreatePinnedToCore(    [](void* pv){ 
                                    static_cast<MasterStateMachine*>(pv)->taskLoop(); 
                                    vTaskDelete(nullptr); 
                                },
                                "MasterSM",
                                MASTER_TASK_STACK,
                                this,
                                3,
                                &masterTaskHandle,
                                1
    );
}

void MasterStateMachine::taskLoop() 
{
    // Main state machine loop; runs on core 1
    while (true) 
    {
        switch (state) 
        {
            case State::IDLE:           handleIdle();           break;
            case State::BROADCASTING:   handleBroadcasting();   break;
            case State::RECEIVING:      handleReceiving();      break;
            case State::STATE_DISPLAY:  handleDisplay();        break;
        }
        vTaskDelay(pdMS_TO_TICKS(20)); // Small tick delay
    }
}

void MasterStateMachine::changeState(State s) 
{
    state = s;
}

void MasterStateMachine::handleIdle() 
{
    ButtonEvent ev;
    
    // Check the global LVGL button queue for a click event
    if (lvglButtonQueue && xQueueReceive(lvglButtonQueue, &ev, 0) == pdPASS) 
    {
        if (ev == ButtonEvent::CLICKED) 
        {
             Logger::debug("[SM] IDLE -> BROADCASTING (LVGL Click)");
             changeState(State::BROADCASTING);
        }
    }
}

void MasterStateMachine::handleBroadcasting() 
{
    Logger::debug("[SM] BROADCASTING: send requests to slaves");

    // reset trackers
    for (uint8_t i=0;i<NUM_SLAVES;i++) 
    { 
        gotResponse[i]=false; 
        sensorValues[i]=0; 
    }
    retriesDone = 0;

    // Send request to all slaves
    for (uint8_t i=0;i<NUM_SLAVES;i++) 
    {
        espnow_packet_t pkt;
        pkt.type = 0;      // Request
        pkt.slaveID = i;   // Slave index
        pkt.value = 0;
        bool ok = espnow->sendPacket(slaveMACs[i], pkt);
        if (!ok) 
        {
            Logger::error("[SM] warning: sendPacket failed for slave %d", i);
        }
    }

    lastBroadcastMs = millis();
    changeState(State::RECEIVING);
}


void MasterStateMachine::handleReceiving() 
{
    // check if all responses arrived
    bool all = true;
    for (uint8_t i=0;i<NUM_SLAVES;i++) if (!gotResponse[i]) { all=false; break; }

    if (all) 
    {
        Logger::debug("[SM] All responses received -> STATE_DISPLAY");
        changeState(State::STATE_DISPLAY);
        return;
    }

    // timeout handling and retry
    // 20 samples at 40SPS = 500ms reading time; use 2000ms to ensure the
    // slave has finished reading and the response has arrived before retrying.
    const uint32_t RESPONSE_TIMEOUT = 2000; // ms
    const uint8_t MAX_RETRIES = 3;

    if (millis() - lastBroadcastMs > RESPONSE_TIMEOUT) 
    {
        if (retriesDone < MAX_RETRIES) 
        {
            Logger::debug("[SM] Response timeout - retry %d", retriesDone+1);
            // re-request only missing slaves
            for (uint8_t i=0;i<NUM_SLAVES;i++)
            {
                if (!gotResponse[i]) 
                {
                    espnow_packet_t pkt;
                    pkt.type = 0;
                    pkt.slaveID = i;
                    pkt.value = 0;
                    espnow->sendPacket(slaveMACs[i], pkt);
                }
            }
            retriesDone++;
            lastBroadcastMs = millis();
        } 
        else 
        {
            Logger::debug("[SM] Retries exhausted -> STATE_DISPLAY");
            changeState(State::STATE_DISPLAY);
        }
    }
}

void MasterStateMachine::handleDisplay() 
{
    // sum up values and log
    uint32_t sum = 0;
    for (uint8_t i=0;i<NUM_SLAVES;i++) 
    {
        if (gotResponse[i]) 
        {
            Logger::debug("[SM] Slave %d -> %u", i+1, sensorValues[i]);
            sum += sensorValues[i];
        } 
        else 
        {
            Logger::debug("[SM] Slave %d -> NO RESPONSE", i+1);
        }
    }
    Logger::debug("[SM] TOTAL = %u", sum);

    // Call the callback to update the LVGL UI
    if (displayCallback) 
    {
        // Pass the result data to the main thread via the callback
        displayCallback(sum, sensorValues, gotResponse); 
    }

    // small pause before returning to idle
    vTaskDelay(pdMS_TO_TICKS(800));
    changeState(State::IDLE);
}


void MasterStateMachine::onPacket(const uint8_t mac[6], const espnow_packet_t& pkt) 
{
    // only accept response packets (type==1)
    if (pkt.type != 1) return;
    
    // Validate slaveID
    if (pkt.slaveID >= NUM_SLAVES) return;

    // store value and mark response
    sensorValues[pkt.slaveID] = pkt.value;
    gotResponse[pkt.slaveID] = true;
    Logger::debug("[SM] recv from slave %d value=%u", pkt.slaveID + 1, pkt.value);
}
