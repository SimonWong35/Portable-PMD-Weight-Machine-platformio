
#ifndef ESPNOW_BIDIRECTIONAL_H
#define ESPNOW_BIDIRECTIONAL_H

#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_wifi.h>
#include <esp_idf_version.h>
#include <functional>

// Use a fixed channel for reliability
#ifndef ESPNOW_CHANNEL
    #define ESPNOW_CHANNEL          1
#endif

#define ESPNOW_MAX_SEND_RETRY       1

// Packet Types:
// 0 = Request (Master -> Slave)
// 1 = Response (Slave -> Master)
typedef struct __attribute__((packed))
{
    uint8_t type;
    uint8_t slaveID;    // 0..N-1
    uint16_t value;
    // uint32_t value;          /// !!!!!!!!!!
} espnow_packet_t;

class ESPNowBiDirectional
{
    public:
        // Callback function type for received packets
        using ReceiveCallback = std::function<void(const uint8_t mac[6], const espnow_packet_t& pkt)>;

        ESPNowBiDirectional();

        // Initializes Wi-Fi and ESP-NOW
        bool begin();

        // Adds a peer for sending. Essential for Slaves to add the Master.
        bool addPeer(const uint8_t mac[6]);

        // Sends a packet to a registered peer
        bool sendPacket(const uint8_t mac[6], const espnow_packet_t& pkt);

        // Sets the function to be called on packet reception
        void setReceiveCallback(ReceiveCallback cb);

    private:
        ReceiveCallback receiveCb;

        static ESPNowBiDirectional* _instance;

        // ESP-NOW Callbacks: signatures differ between ESP-IDF v4.x and v5.x
#if ESP_IDF_VERSION >= ESP_IDF_VERSION_VAL(5, 0, 0)
        static void onRecv(const esp_now_recv_info_t* recv_info, const uint8_t* data, int len);
        static void onSent(const wifi_tx_info_t* tx_info, esp_now_send_status_t status);
#else
        static void onRecv(const uint8_t* mac, const uint8_t* data, int len);
        static void onSent(const uint8_t* mac_addr, esp_now_send_status_t status);
#endif

        // Utility
        static void printMACWithLabel(const char* label, const uint8_t mac[6]);
};

#endif // ESPNOW_BIDIRECTIONAL_H
