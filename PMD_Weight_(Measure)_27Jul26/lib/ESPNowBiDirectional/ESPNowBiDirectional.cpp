#include "ESPNowBiDirectional.h"
#include "Logger.h" // Assuming Logger.h is available
#include <cstdio>
#include <string.h>

ESPNowBiDirectional* ESPNowBiDirectional::_instance = nullptr;

ESPNowBiDirectional::ESPNowBiDirectional()
{
    _instance = this;
}

// -------------------------------------------------------
// Utility: Print MAC in human readable format
// -------------------------------------------------------
void ESPNowBiDirectional::printMACWithLabel(const char* label, const uint8_t mac[6])
{
    char macs[18];
    snprintf(macs, sizeof(macs),
             "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    Logger::debug("%s %s", label, macs);
}

// -------------------------------------------------------
// Initialization
// -------------------------------------------------------
bool ESPNowBiDirectional::begin()
{
    // Set Wi-Fi to Station mode
    WiFi.mode(WIFI_STA);

    // Set the specific channel before initializing ESP-NOW
    esp_err_t wifi_err = esp_wifi_set_channel(ESPNOW_CHANNEL, WIFI_SECOND_CHAN_NONE);
    if (wifi_err != ESP_OK)
    {
        Logger::error("[ESPNOW] Failed to set channel: %d", wifi_err);
        return false;
    }

    uint8_t localMAC[6];
    esp_wifi_get_mac(WIFI_IF_STA, localMAC);
    printMACWithLabel("[ESPNOW] Local MAC:", localMAC);

    if (esp_now_init() != ESP_OK)
    {
        Logger::error("[ESPNOW] init failed");
        return false;
    }

    esp_now_register_recv_cb(onRecv);
    esp_now_register_send_cb(onSent);
    Logger::debug("[ESPNOW] initialized on Channel %d", ESPNOW_CHANNEL);
    return true;
}

// -------------------------------------------------------
// Peer Management
// -------------------------------------------------------

bool ESPNowBiDirectional::addPeer(const uint8_t mac[6])
{
    esp_now_peer_info_t peerInfo;
    memset(&peerInfo, 0, sizeof(peerInfo));
    memcpy(peerInfo.peer_addr, mac, 6);
    peerInfo.channel = ESPNOW_CHANNEL;
    peerInfo.encrypt = false;

    esp_err_t add_err = esp_now_add_peer(&peerInfo);

    if (add_err == ESP_OK)
    {
        printMACWithLabel("[ESPNOW] Peer added:", mac);
        return true;
    }
    else if (add_err == ESP_ERR_ESPNOW_EXIST)
    {
        printMACWithLabel("[ESPNOW] Peer already exists:", mac);
        return true;
    }
    else
    {
        Logger::error("[ESPNOW] Failed to add peer. Error: %d", add_err);
        return false;
    }
}

// -------------------------------------------------------
// Send / Receive
// -------------------------------------------------------

bool ESPNowBiDirectional::sendPacket(const uint8_t mac[6], const espnow_packet_t& pkt)
{
    printMACWithLabel("[ESPNOW][SEND] to:", mac);

    for (int i = 0; i < ESPNOW_MAX_SEND_RETRY; ++i)
    {
        esp_err_t res = esp_now_send(mac, (const uint8_t*)&pkt, sizeof(pkt));
        if (res == ESP_OK)
        {
            Logger::debug("[ESPNOW] Send scheduled successfully.");
            return true;
        }
        else if (res == ESP_ERR_ESPNOW_NOT_INIT) {
            Logger::error("[ESPNOW] Send failed: ESPNOW not initialized.");
            return false;
        }
        else if (res == ESP_ERR_ESPNOW_ARG) {
            Logger::error("[ESPNOW] Send failed: Invalid argument (MAC/peer not added?).");
            return false;
        }
        vTaskDelay(pdMS_TO_TICKS(20)); // Short delay before retry
    }
    Logger::error("[ESPNOW] Send failed after all retries.");
    return false;
}

void ESPNowBiDirectional::setReceiveCallback(ReceiveCallback cb)
{
    receiveCb = cb;
}

// -------------------------------------------------------
// ISR Callbacks (Run in Wi-Fi Task Context)
// -------------------------------------------------------

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
// ESP-IDF v5.x: recv info struct carries source MAC
void ESPNowBiDirectional::onRecv(const esp_now_recv_info_t* recv_info, const uint8_t* data, int len)
{
    if (!_instance) return;
    const uint8_t* mac = recv_info->src_addr;
#else
// ESP-IDF v4.x: MAC passed directly
void ESPNowBiDirectional::onRecv(const uint8_t* mac, const uint8_t* data, int len)
{
    if (!_instance) return;
#endif

    printMACWithLabel("[ESPNOW][RX] from:", mac);

    if (len != sizeof(espnow_packet_t))
    {
        Logger::debug("[ESPNOW][RX] Invalid packet length");
        return;
    }

    espnow_packet_t pkt;
    memcpy(&pkt, data, sizeof(pkt));

    if (_instance->receiveCb)
    {
        uint8_t mac6[6];
        memcpy(mac6, mac, 6);
        _instance->receiveCb(mac6, pkt);
    }
}

#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
// ESP-IDF v5.x: tx_info struct carries destination MAC
void ESPNowBiDirectional::onSent(const wifi_tx_info_t* tx_info, esp_now_send_status_t status)
{
    if (status != ESP_NOW_SEND_SUCCESS)
        printMACWithLabel("[ESPNOW][TX] Status: FAIL to:", tx_info->des_addr);
}
#else
// ESP-IDF v4.x: MAC passed directly
void ESPNowBiDirectional::onSent(const uint8_t* mac_addr, esp_now_send_status_t status)
{
    if (status != ESP_NOW_SEND_SUCCESS)
        printMACWithLabel("[ESPNOW][TX] Status: FAIL to:", mac_addr);
}
#endif
