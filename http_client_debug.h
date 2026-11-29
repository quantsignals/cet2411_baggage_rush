#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H

#include <iostream>
#include <string>
#include <cstdio>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/unique_id.h"
#include "lwip/apps/http_client.h"
#include "lwip/netif.h"
#include "lwip/dns.h"

// ==================================================
// WIFI CONNECTION
// ==================================================

inline bool connectWiFi(
    const std::string& ssid,
    const std::string& password,
    unsigned int auth)
{
    std::cout << "[WiFi] Initializing CYW43 driver..." << std::endl;
    int init_result = cyw43_arch_init();
    std::cout << "[WiFi] Initialization result: " << init_result << std::endl;
    if (init_result != 0)
    {
        std::cout << "Wi-Fi initialization failed." << std::endl;
        return false;
    }
    std::cout << "[WiFi] Enabling station mode..." << std::endl;
    cyw43_arch_enable_sta_mode();
    std::cout << "[WiFi] Station mode enabled." << std::endl;
    std::cout << "[WiFi] SSID: " << ssid << std::endl;
    std::printf("[WiFi] Authentication mode: 0x%08x\n", auth);
    std::cout << "[WiFi] Password: "
              << (password.empty() ? "empty" : "provided (hidden)") << std::endl;
    std::cout << "[WiFi] Timeout: 30000 ms; retry delay: 3000 ms" << std::endl;
    unsigned int attempt = 0;

    while (true)
    {
        std::cout << "[WiFi] Attempt " << ++attempt << std::endl;
        std::cout << "Connecting to "
                  << ssid << std::endl;
        auto start = get_absolute_time();
        int result = cyw43_arch_wifi_connect_timeout_ms(
                ssid.c_str(),
                password.c_str(),
                auth,
                30000);
        std::printf("[WiFi] Connection result: %d; elapsed: %lld ms\n",
                    result, (long long)(absolute_time_diff_us(start, get_absolute_time()) / 1000));
        int link = cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA);
        std::printf("[WiFi] Link status: %d\n", link);
        switch (link)
        {
            case CYW43_LINK_DOWN: std::puts("[WiFi] DOWN: disconnected"); break;
            case CYW43_LINK_JOIN: std::puts("[WiFi] JOIN: joining network"); break;
            case CYW43_LINK_NOIP: std::puts("[WiFi] NOIP: check DHCP"); break;
            case CYW43_LINK_UP: std::puts("[WiFi] UP: connected with IP"); break;
            case CYW43_LINK_FAIL: std::puts("[WiFi] FAIL: check signal and router"); break;
            case CYW43_LINK_NONET: std::puts("[WiFi] NONET: check SSID and 2.4 GHz band"); break;
            case CYW43_LINK_BADAUTH: std::puts("[WiFi] BADAUTH: check password and authentication mode"); break;
            default: std::puts("[WiFi] Unknown link status"); break;
        }
        if (result == 0)
        {
            break;
        }

        std::cout << "Connection failed. Retrying..."
                  << std::endl;
        std::puts("[WiFi] Waiting 3000 ms before retry.");
        sleep_ms(3000);
    }
    std::puts("[WiFi] Disabling power saving...");
    int pm_result = cyw43_wifi_pm(&cyw43_state, CYW43_NO_POWERSAVE_MODE);
    std::printf("[WiFi] Power management result: %d\n", pm_result);

    std::cout << "Wi-Fi connected." << std::endl;
    cyw43_arch_lwip_begin();
    struct netif* nif = netif_default;
    if (nif)
    {
        std::printf("[NET] IP address: %s\n", ip4addr_ntoa(netif_ip4_addr(nif)));
        std::printf("[NET] Subnet mask: %s\n", ip4addr_ntoa(netif_ip4_netmask(nif)));
        std::printf("[NET] Gateway: %s\n", ip4addr_ntoa(netif_ip4_gw(nif)));
        std::printf("[NET] Interface up: %d; link up: %d\n", !!netif_is_up(nif), !!netif_is_link_up(nif));
        std::printf("[NET] MAC:");
        for (unsigned int i = 0; i < nif->hwaddr_len; ++i)
            std::printf("%s%02x", i ? ":" : " ", (unsigned int)nif->hwaddr[i]);
        std::puts("");
    }
    else
        std::puts("[NET] No default network interface.");
#if LWIP_DNS
    for (unsigned int i = 0; i < DNS_MAX_SERVERS; ++i)
        std::printf("[NET] DNS %u: %s\n", i, ipaddr_ntoa(dns_getserver(i)));
#endif
    cyw43_arch_lwip_end();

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
    unsigned int request_start = 0;

    // Receive response data
    static err_t onReceive(
        void* arg,
        altcp_pcb* pcb,
        pbuf* p,
        err_t err)
    {
        HTTPClient* self =
            static_cast<HTTPClient*>(arg);
        std::printf("[HTTP] Receive callback: lwIP=%d, bytes=%u\n",
                    (int)err, p ? (unsigned int)p->tot_len : 0u);

        if (p)
        {
            for (pbuf* q = p; q; q = q->next)
            {
                self->response.append(
                    static_cast<const char*>(q->payload),
                    q->len);
            }
            std::printf("[HTTP] Accumulated response: %zu bytes\n", self->response.size());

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
        std::printf("[HTTP] Complete: result=%d, lwIP=%d, HTTP=%lu, bytes=%lu, elapsed=%u ms\n",
                    (int)result, (int)err, (unsigned long)code,
                    (unsigned long)length, millis() - self->request_start);
        switch (result)
        {
            case HTTPC_RESULT_OK: std::puts("[HTTP] Transfer completed"); break;
            case HTTPC_RESULT_ERR_CONNECT: std::puts("[HTTP] TCP connection failed"); break;
            case HTTPC_RESULT_ERR_HOSTNAME: std::puts("[HTTP] DNS hostname resolution failed"); break;
            case HTTPC_RESULT_ERR_TIMEOUT: std::puts("[HTTP] Request timed out"); break;
            case HTTPC_RESULT_ERR_MEM: std::puts("[HTTP] Out of memory"); break;
            default: std::puts("[HTTP] Other transfer error; see numeric result"); break;
        }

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
        std::puts("[HTTP] Preparing URL...");
        if (!available())
        {
            std::puts("[HTTP] begin rejected: request already active");
            return false;
        }

        if (url.compare(0, 7, "http://") != 0)
        {
            std::puts("[HTTP] begin rejected: only http:// is supported");
            return false;
        }

        size_t pos = url.find('/', 7);
        host = url.substr(7, pos - 7);

        path = pos == std::string::npos
             ? "/"
             : url.substr(pos);
        std::printf("[HTTP] Host: %s; port: 80; path length: %zu\n", host.c_str(), path.size());
        if (host.empty()) std::puts("[HTTP] begin rejected: empty host");

        return !host.empty();
    }

    // Start a non-blocking GET request

    bool GET()
    {
        std::printf("[HTTP] GET requested; WiFi link=%d\n",
                    cyw43_tcpip_link_status(&cyw43_state, CYW43_ITF_STA));
        cyw43_arch_lwip_begin();

        if (busy || host.empty())
        {
            std::printf("[HTTP] GET rejected: busy=%d, empty host=%d\n", busy, host.empty());
            cyw43_arch_lwip_end();
            return false;
        }

        response.clear();
        status = -1;
        busy = true;
        request_start = millis();
        std::printf("[HTTP] Starting DNS/TCP/HTTP request to %s\n", host.c_str());

        settings.result_fn = onResult;
        err_t result = httpc_get_file_dns(
            host.c_str(),
            80,
            path.c_str(),
            &settings,
            onReceive,
            this,
            nullptr);
        std::printf("[HTTP] Start result: %d (%s)\n", (int)result,
                    result == ERR_OK ? "accepted" : "failed");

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
        std::printf("[HTTP] getString: %zu bytes\n", text.size());
        return text;
    }

    // Return the HTTP status code

    int getStatus()
    {
        cyw43_arch_lwip_begin();

        int code = status;

        cyw43_arch_lwip_end();
        std::printf("[HTTP] getStatus: %d\n", code);
        return code;
    }
};
#endif
