#include <iostream>
#include <string>

#include "pico/stdlib.h"
#include "http_client.h"

#define WOKWI 0
#include "wifi_config.h"

using namespace std;

#define SERVER "http://baggage-rush.m-a-rhode.workers.dev"
#define WOKWI_ID "CET2411-01"
#define PLAYER_NAME "YourName"

const unsigned int HEARTBEAT_INTERVAL = 30000;

// ==================================================
// BUTTON
// ==================================================

// Add BUTTON class here


// ==================================================
// MAIN
// ==================================================

int main()
{
    stdio_init_all();
    sleep_ms(2000);

    if (!connectWiFi(WIFI_SSID, WIFI_PASSWORD, WIFI_AUTH))
        return -1;

    HTTPClient http;
    string url;

    // Application code goes here

    while (true)
    {
        sleep_ms(10);
    }
}
