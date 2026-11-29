
#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <iostream>
#include <string>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/unique_id.h"
#include "lwip/apps/http_client.h"

// ==================================================
// WIFI CONNECTION
// ==================================================

inline bool connectWiFi(
    const std::string& ssid,
    const std::string& password,
    unsigned int auth)
{
    if (cyw43_arch_init() != 0)
    {
        std::cout << "Wi-Fi initialization failed."
                  << std::endl;
        return false;
    }

    cyw43_arch_enable_sta_mode();

    while (true)
    {
        std::cout << "Connecting to "
                  << ssid << std::endl;

        if (cyw43_arch_wifi_connect_timeout_ms(
                ssid.c_str(),
                password.c_str(),
                auth,
                30000) == 0)
        {
            break;
        }

        std::cout << "Connection failed. Retrying..."
                  << std::endl;

        sleep_ms(3000);
    }

    cyw43_wifi_pm(&cyw43_state, CYW43_NO_POWERSAVE_MODE);

    std::cout << "Wi-Fi connected." << std::endl;

    return true;
}

// ==================================================
// UTILITY FUNCTIONS
// ==================================================

inline unsigned int millis()
{
    return to_ms_since_boot(get_absolute_time());
}

inline std::string getBoardId()
{
    char board_id[17];

    pico_get_unique_board_id_string(
        board_id, sizeof(board_id));

    return std::string(board_id);
}

// ==================================================
// HTTP CLIENT
// ==================================================

class HTTPClient
{
private:
    std::string host;
    std::string path;
    std::string response;

    httpc_connection_t settings = {};

    bool busy = false;
    int status = -1;

    // Receive response data

    static err_t onReceive(
        void* arg,
        altcp_pcb* pcb,
        pbuf* p,
        err_t err)
    {
        HTTPClient* self =
            static_cast<HTTPClient*>(arg);

        if (p)
        {
            for (pbuf* q = p; q; q = q->next)
            {
                self->response.append(
                    static_cast<const char*>(q->payload),
                    q->len);
            }

            altcp_recved(pcb, p->tot_len);
            pbuf_free(p);
        }

        return ERR_OK;
    }

    // Complete HTTP request

    static void onResult(
        void* arg,
        httpc_result_t result,
        u32_t length,
        u32_t code,
        err_t err)
    {
        HTTPClient* self =
            static_cast<HTTPClient*>(arg);

        if (result == HTTPC_RESULT_OK)
        {
            self->status = static_cast<int>(code);
        }
        else
        {
            self->status = -1;
            self->response.clear();
        }

        self->busy = false;
    }

public:

    // Check whether the client is ready

    bool available()
    {
        cyw43_arch_lwip_begin();

        bool ready = !busy;

        cyw43_arch_lwip_end();

        return ready;
    }

    // Prepare an HTTP URL

    bool begin(const std::string& url)
    {
        if (!available())
            return false;

        if (url.compare(0, 7, "http://") != 0)
            return false;

        size_t pos = url.find('/', 7);

        host = url.substr(7, pos - 7);

        path = pos == std::string::npos
             ? "/"
             : url.substr(pos);

        return !host.empty();
    }

    // Start a non-blocking GET request

    bool GET()
    {
        cyw43_arch_lwip_begin();

        if (busy || host.empty())
        {
            cyw43_arch_lwip_end();
            return false;
        }

        response.clear();
        status = -1;
        busy = true;

        settings.result_fn = onResult;

        err_t result = httpc_get_file_dns(
            host.c_str(),
            80,
            path.c_str(),
            &settings,
            onReceive,
            this,
            nullptr);

        if (result != ERR_OK)
            busy = false;

        cyw43_arch_lwip_end();

        return result == ERR_OK;
    }

    // Return the response body

    std::string getString()
    {
        cyw43_arch_lwip_begin();

        std::string text = response;

        cyw43_arch_lwip_end();

        return text;
    }

    // Return the HTTP status code

    int getStatus()
    {
        cyw43_arch_lwip_begin();

        int code = status;

        cyw43_arch_lwip_end();

        return code;
    }
};

#endif
