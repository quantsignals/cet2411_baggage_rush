#include <iostream>
#include <string>

#include "pico/stdlib.h"
#include "http_client.h"

#define WOKWI 0
#include "wifi_config.h"

using namespace std;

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

    // Retrieve current time

    url = "http://worldtime.timezone.io/api/timezone/America/New_York.txt";

    cout << url << endl;

    if (!http.begin(url))
        return -1;

    if (!http.GET())
        return -1;

    while (!http.available())
    {
        sleep_ms(10);
    }

    cout << "HTTP Status: " << http.getStatus() << endl;
    cout << http.getString() << endl;

    while (true)
    {
        sleep_ms(10);
    }
}
