#include <string.h>
#include <esp_now.h> 
#include "SlaveStateMachine.h"
#include "Logger.h"
#include "config.h"


SlaveStateMachine* SlaveStateMachine::instance = nullptr;

// Define the timeout constant (20 seconds in milliseconds)
// static const uint32_t IDLE_TIMEOUT_MS = 20000; 

SlaveStateMachine::SlaveStateMachine(
        ButtonWakeEXT0      &btn,
        ESPNowBiDirectional &radio,
        LEDStatus           &led,
        WeightSensor        &scale,
        OLEDDisplay         &display)
        : _btn(btn), _radio(radio), _led(led), _scale(scale), _display(display), _state(INIT)
{
    instance = this;
}


void SlaveStateMachine::begin(uint8_t mySlaveId, const uint8_t masterMac[6]) 
{
    _slaveId = mySlaveId;
    memcpy(_masterMac, masterMac, 6);
    
    _btn.begin(SlaveStateMachine::onShortPress, SlaveStateMachine::onLongPress);
    
    // Setup Radio Callback
    _radio.setReceiveCallback([this](const uint8_t mac[6], const espnow_packet_t& pkt) 
    {
        this->onDataReceived(mac, pkt);
    });

    // Register Master as a peer (needed to send the response)
    _radio.addPeer(_masterMac);

    enterState(IDLE);
}

void SlaveStateMachine::registerMasterPeer(const uint8_t masterMac[6])
{
    esp_now_peer_info_t peerInfo;
    memset(&peerInfo, 0, sizeof(peerInfo));
    memcpy(peerInfo.peer_addr, masterMac, 6);
    peerInfo.channel = ESPNOW_CHANNEL; 
    peerInfo.encrypt = false;

    // --- Peer Registration Check ---
    esp_err_t add_err = esp_now_add_peer(&peerInfo);

    if (add_err == ESP_OK) 
    {
        Logger::info("Master peer added for response");
    } 
    else if (add_err == ESP_ERR_ESPNOW_EXIST) 
    {
        Logger::info("Master peer already registered.");
    } 
    else 
    {
        Logger::error("Failed to add Master peer. Error code: %d", add_err);
    }
}



void SlaveStateMachine::update() 
{
    _btn.update(); 
    switch (_state) 
    {
        case IDLE:
            if (_requestReceived) 
            { 
                _requestReceived = false; 
                enterState(READING); 
            }
            // Check for 40 second idle timeout
            else if (millis() - _stateTimer >= IDLE_TIMEOUT_MS) 
            {
                Logger::info("IDLE timeout (%u ms) reached. Entering PREPARE_SLEEP.", IDLE_TIMEOUT_MS);
                enterState(PREPARE_SLEEP);
            }
            vTaskDelay(pdMS_TO_TICKS(10));
            break;

        case READING:
            _led.setRedPattern(LEDStatus::R_SENSOR_READ);
            _display.clear();
            if (_scale.isConnected())
            {
                // Mirror Example7 loop(): getWeight(allowNegative=true, avgWeights)
                float currentWeight = _scale.getWeight(SAMPLES_FOR_WEIGHT);
                Logger::info("[SlaveStateMachine][update]: Weight = %.2f kg", currentWeight);

                // Both lines centred horizontally (x=-1). Vertical layout on 64px screen:
                //   "Weight"   size-2 (16px)  y=14 → bottom 30
                //   value      size-2 (16px)  y=34 → bottom 50   block centre = 32 ✓
                _display.displayMessage("Weight", TEXT_SIZE_2, -1, 14, CLEAR_DISPLAY);
                _display.displayMessage(String(currentWeight, 2) + " kg", TEXT_SIZE_2, -1, 34, NO_CLEAR_DISPLAY);

                if (!_scale.isCalibrated())
                {
                    Logger::info("[SlaveStateMachine][update]: Scale not calibrated. Long-press to calibrate.");
                    _display.displayMessage("Not calibrated!", TEXT_SIZE_1, -1, 50, NO_CLEAR_DISPLAY);
                }

                espnow_packet_t pkt;
                pkt.type    = MSG_TYPE_RESPONSE;
                pkt.slaveID = _slaveId;
                // Encode as kg * 100 to preserve 2 decimal places in a uint16_t.
                // e.g. 10.25 kg -> 1025. Master decodes: value / 100.0 = kg.
                // Range: 0 to 655.35 kg (uint16_t max 65535 / 100).
                pkt.value   = (uint16_t)roundf(currentWeight * 100.0f);

                if (_radio.sendPacket(_lastRequesterMac, pkt))
                {
                    Logger::info("[SlaveStateMachine][update]: Response sent. Weight = %.2f kg, packet value = %u (%.2f kg)", currentWeight, pkt.value, pkt.value / 100.0f);
                }
                else
                {
                    Logger::error("[SlaveStateMachine][update]: Response send failed.");
                }

                enterState(IDLE);
            }
            else
            {
                Logger::error("[SlaveStateMachine][update]: Sensor not connected during READING.");
                enterState(IDLE);
            }
            _led.setRedPattern(LEDStatus::R_OFF);
            break;

        case CALIBRATING:
            // Vertical layout on 64px screen (all size-1 = 8px tall):
            //   "Calibration"  y=20 → bottom 28
            //   sub-message    y=36 → bottom 44   block centre = 32 ✓
            //   result status  y=52 → bottom 60
            _display.clear();
            _display.displayMessage("Calibration", TEXT_SIZE_1, -1, 20, CLEAR_DISPLAY);
            // x=-1 auto-centres. Keep scale empty for all 7s (5s wait + ~2s tare).
            _display.displayMessage("No load: 7s", TEXT_SIZE_1, -1, 36, NO_CLEAR_DISPLAY);

            Logger::debug("[SlaveStateMachine][update]: Tare - remove all weights from scale. Waiting 5s then measuring for 2s.");
            vTaskDelay(pdMS_TO_TICKS(5000));
            _scale.tare(); // calculateZeroOffset(64 samples ~2s)
            Logger::debug("[SlaveStateMachine][update]: Tare done. zeroOffset captured.");

            _display.displayMessage("Calibration", TEXT_SIZE_1, -1, 20, CLEAR_DISPLAY);
            // Keep weight stable for all 7s (5s wait + ~2s calibration).
            _display.displayMessage("10kg load: 7s", TEXT_SIZE_1, -1, 36, NO_CLEAR_DISPLAY);
            Logger::debug("[SlaveStateMachine][update]: Place %.1f kg on scale now. Waiting 5s then measuring for 2s.", KNOWN_WEIGHT);

            vTaskDelay(pdMS_TO_TICKS(5000));
            _scale.calibrate(KNOWN_WEIGHT);

            // Mirrors recordSystemSettings() in Example7_ExternalCalibration:
            // saves BOTH calibration factor AND zero offset to EEPROM in one commit.
            _scale.saveSettings();
            Logger::info("[SlaveStateMachine][update]: Calibration done. calFactor=%.4f", _scale.getCalibrationFactor());
            if (fabsf(_scale.getCalibrationFactor()) < 1.0f)
            {
                Logger::error("[SlaveStateMachine][update]: WARNING: calFactor near zero - was weight on scale?");
                _display.displayMessage("Cal FAILED!", TEXT_SIZE_1, -1, 44, NO_CLEAR_DISPLAY);
            }
            else
            {
                _display.displayMessage("Cal complete!", TEXT_SIZE_1, -1, 52, NO_CLEAR_DISPLAY);
            }

            _led.setRedPattern(LEDStatus::R_OFF); 
            enterState(IDLE);
            break;

        case PREPARE_SLEEP:
            if (millis() - _stateTimer > TIME_TO_SLEEP_MS) 
            {
                _btn.enterDeepSleep();
            }
            break;
            
        default:
            enterState(IDLE);
            break;
    }
}



void SlaveStateMachine::enterState(State s) 
{
    _state = s;
    _stateTimer = millis(); 
    switch(s) 
    {
        case IDLE: 
            _led.setGreenPattern(LEDStatus::G_HEARTBEAT); 
            //_led.setRedPattern(LEDStatus::R_OFF); // Clear red
            break;
        case READING: 
            _led.setRedPattern(LEDStatus::R_SENSOR_READ); 
            _led.setGreenPattern(LEDStatus::G_HEARTBEAT); 
            break;
        case CALIBRATING: 
            _led.setRedPattern(LEDStatus::R_SENSOR_CAL); 
            _led.setGreenPattern(LEDStatus::G_HEARTBEAT); 
            break;
        case PREPARE_SLEEP: 
            _led.setRedPattern(LEDStatus::R_DEEP_SLEEP); 
            break;
    }
}

// --- Callbacks ---
void SlaveStateMachine::onShortPress() { if (instance) instance->handleShortPress(); }
void SlaveStateMachine::onLongPress() { if (instance) instance->handleLongPress(); }

void SlaveStateMachine::handleShortPress() 
{
    if (_state == IDLE) 
    {
        Logger::info("Manual read triggered.");
        memcpy(_lastRequesterMac, _masterMac, 6); 
        enterState(READING);
    }
}

void SlaveStateMachine::handleLongPress() 
{
    enterState(CALIBRATING);
}

void SlaveStateMachine::onDataReceived(const uint8_t mac[6], const espnow_packet_t& pkt)
{
    // Important: Any action here (receiving a request) should also reset the idle timer.
    // Since we call enterState(READING) after this, and then enterState(IDLE) after READING,
    // the timer is naturally reset. We must ensure that simply receiving a packet
    // in IDLE doesn't cause a false state change if we are close to the timeout.

    if (pkt.type == MSG_TYPE_REQUEST)
    {
        // Ignore retry requests that arrive while we are already taking a reading.
        // Without this guard, a retry from the master (fired ~500ms after the initial
        // request, matching the sensor reading time) would cause a second reading after
        // the first response is sent, making the slave OLED and master display show
        // different values.
        if (_state == READING)
        {
            Logger::debug("Request ignored: already in READING state.");
            return;
        }

        Logger::info("Master Request received. Preparing response...");
        memcpy(_lastRequesterMac, mac, 6);
        _requestReceived = true;
    }
}