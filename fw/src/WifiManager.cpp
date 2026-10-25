#include "WifiManager.h"
#include "secrets.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <cstdint>
#include "WebHandlers.h"

const char *HOSTNAME = "Porch Light Controller";

static const uint32_t WIFI_LOOP_INTERVAL = 500;
static const uint32_t WIFI_CONNECT_TIMEOUT = 15000; // retry begin() after 15 s
static uint32_t lastRunTime = 0;
static uint32_t connectStartTime = 0;
static bool connected = false;

static bool startMDNS()
{
    if (!MDNS.begin("porchlight"))
        return false;

    MDNS.addService("_http", "_tcp", WEB_SERVER_PORT);
    return true;
}

static void beginConnect()
{
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    connectStartTime = millis();
}

void initWifi()
{
    // hostname must be set before begin() to take effect
    WiFi.setHostname(HOSTNAME);
    // loopWifi() owns reconnection
    WiFi.setAutoReconnect(false);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        printf(".");
    }

    while (!startMDNS())
    {
        delay(500);
        printf(".");
    }

    connected = true;
}

void loopWifi()
{
    if (millis() - lastRunTime < WIFI_LOOP_INTERVAL)
        return;
    lastRunTime = millis();

    bool isConnected = WiFi.status() == WL_CONNECTED;

    if (connected)
    {
        if (isConnected)
            return;

        // connection dropped
        printf("WiFi disconnected, reconnecting\n");
        connected = false;
        beginConnect();
        return;
    }

    if (isConnected)
    {
        // reconnected, re-announce mDNS. on failure stay disconnected and
        // retry next tick rather than blocking the loop
        MDNS.end();
        if (!startMDNS())
            return;
        printf("WiFi reconnected\n");
        connected = true;
        return;
    }

    if (millis() - connectStartTime >= WIFI_CONNECT_TIMEOUT)
    {
        printf("WiFi reconnect timed out, retrying\n");
        beginConnect();
    }
}
