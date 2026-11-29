#ifndef WIFI_CONFIG_H
#define WIFI_CONFIG_H



#if WOKWI

    #define WIFI_SSID       "Wokwi-GUEST"
    #define WIFI_PASSWORD   ""
    #define WIFI_AUTH       CYW43_AUTH_OPEN

#else

    // "Your Wi-Fi SSID"
    #define WIFI_SSID "" 
    // "Your Wi-Fi Password"
    #define WIFI_PASSWORD ""
    #define WIFI_AUTH  CYW43_AUTH_WPA2_AES_PSK

#endif

#endif
