#include "WifiManager.h"
#include "secrets.h"
#include <Arduino.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include "WebHandlers.h"

const char *HOSTNAME = "Porch Light Controller";

void initWifi()
{
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    WiFi.setHostname(HOSTNAME);

    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        printf(".");
    }

    while (!MDNS.begin("porchlight"))
    {
        delay(500);
        printf(".");
    }

    MDNS.addService("_http", "_tcp", WEB_SERVER_PORT);
}
