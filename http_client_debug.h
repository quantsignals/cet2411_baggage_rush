#ifndef HTTP_CLIENT_H
#define HTTP_CLIENT_H
#pragma message("HTTP_CLIENT: Diagnostic Version 5.0")

#include <iostream>
#include <string>
#include <cstdio>
#include <iomanip>
#include <cstring>
#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"
#include "pico/unique_id.h"
#include "lwip/apps/http_client.h"
#include "lwip/netif.h"
#include "lwip/dns.h"

#ifndef HTTPC_CONTENT_LEN_INVALID
#define HTTPC_CONTENT_LEN_INVALID ((u32_t)0xFFFFFFFFUL)
#endif

// 0 = unlimited attempts (original behavior).
#ifndef HTTP_DIAG_WIFI_ATTEMPTS
#define HTTP_DIAG_WIFI_ATTEMPTS 3
#endif
#ifndef HTTP_DIAG_WIFI_TIMEOUT_MS
#define HTTP_DIAG_WIFI_TIMEOUT_MS 30000
#endif
#ifndef HTTP_DIAG_LOG_PATH
#define HTTP_DIAG_LOG_PATH 0
#endif

inline unsigned int millis() { return to_ms_since_boot(get_absolute_time()); }
inline std::string getBoardId() {
    char id[17];
    pico_get_unique_board_id_string(id, sizeof(id));
    return std::string(id);
}

namespace http_diag {
inline const char* linkName(int s) {
    switch (s) {
        case CYW43_LINK_DOWN: return "DOWN / disconnected";
        case CYW43_LINK_JOIN: return "JOIN / associating";
        case CYW43_LINK_NOIP: return "NOIP / associated, awaiting IP (DHCP)";
        case CYW43_LINK_UP: return "UP / IP assigned";
        case CYW43_LINK_FAIL: return "FAIL / connection failed";
        case CYW43_LINK_NONET: return "NONET / SSID not found";
        case CYW43_LINK_BADAUTH: return "BADAUTH / authentication failed";
        default: return "unknown link status";
    }
}
inline const char* lwipName(err_t e) {
    switch(e) {
        case ERR_OK: return "OK"; case ERR_MEM: return "out of memory";
        case ERR_BUF: return "buffer error"; case ERR_TIMEOUT: return "timeout";
        case ERR_RTE: return "routing error"; case ERR_INPROGRESS: return "in progress";
        case ERR_VAL: return "invalid value"; case ERR_WOULDBLOCK: return "would block";
        case ERR_USE: return "address in use"; case ERR_ALREADY: return "already connecting";
        case ERR_ISCONN: return "already connected"; case ERR_CONN: return "not connected";
        case ERR_IF: return "interface error"; case ERR_ABRT: return "aborted";
        case ERR_RST: return "reset"; case ERR_CLSD: return "closed";
        case ERR_ARG: return "invalid argument"; default: return "unknown";
    }
}
inline const char* resultName(httpc_result_t r) {
    switch(r) {
        case HTTPC_RESULT_OK: return "transfer OK";
        case HTTPC_RESULT_ERR_UNKNOWN: return "unknown transfer failure";
        case HTTPC_RESULT_ERR_CONNECT: return "TCP connection failed";
        case HTTPC_RESULT_ERR_HOSTNAME: return "DNS hostname resolution failed";
        case HTTPC_RESULT_ERR_CLOSED: return "server closed connection early";
        case HTTPC_RESULT_ERR_TIMEOUT: return "server/transfer timeout";
        case HTTPC_RESULT_ERR_SVR_RESP: return "server response error";
        case HTTPC_RESULT_ERR_MEM: return "local memory allocation failed";
        case HTTPC_RESULT_LOCAL_ABORT: return "local abort";
        case HTTPC_RESULT_ERR_CONTENT_LEN: return "content length mismatch";
        default: return "unknown HTTP result";
    }
}
inline void networkInfo() {
    cyw43_arch_lwip_begin();
    for (netif* n = netif_list; n; n = n->next) {
        printf("[NET] Interface %c%c%u: up=%d link=%d\n", n->name[0], n->name[1],
               (unsigned)n->num, !!netif_is_up(n), !!netif_is_link_up(n));
        printf("[NET] IP: %s\n", ip4addr_ntoa(netif_ip4_addr(n)));
        printf("[NET] Mask: %s\n", ip4addr_ntoa(netif_ip4_netmask(n)));
        printf("[NET] Gateway: %s\n", ip4addr_ntoa(netif_ip4_gw(n)));
        if (n->hwaddr_len == 6) printf("[NET] MAC: %02x:%02x:%02x:%02x:%02x:%02x\n",
            n->hwaddr[0],n->hwaddr[1],n->hwaddr[2],n->hwaddr[3],n->hwaddr[4],n->hwaddr[5]);
    }
    for (unsigned i=0; i<DNS_MAX_SERVERS; ++i)
        printf("[NET] DNS %u: %s\n", i, ipaddr_ntoa(dns_getserver(i)));
    cyw43_arch_lwip_end();
}
inline void hint(int s) {
    switch(s) {
        case CYW43_LINK_NONET: printf("[HINT] Check SSID, 2.4 GHz band, range and hidden SSID.\n"); break;
        case CYW43_LINK_BADAUTH: printf("[HINT] Check password, WPA2-Personal and router security.\n"); break;
        case CYW43_LINK_NOIP: printf("[HINT] Association worked; check DHCP, address pool and router.\n"); break;
        default: printf("[HINT] Try a known-good 2.4 GHz WPA2 hotspot; check power and router.\n"); break;
    }
}
}

// Collect scan results without printing from the wireless callback.
namespace http_diag {
struct ScanEntry {
    unsigned char ssid[32];
    unsigned len;
    int rssi, channel, auth;
};
struct ScanData {
    ScanEntry entries[64];
    unsigned count = 0, total = 0;
    bool matched = false;
    std::string target;
};
inline int scanCallback(void* env, const cyw43_ev_scan_result_t* result) {
    if (!result) return 0;
    auto& data = *static_cast<ScanData*>(env);
    unsigned len = result->ssid_len;
    if (len > 32) return 0;
    ++data.total;
    if (data.target.size() == len &&
        std::memcmp(data.target.data(), result->ssid, len) == 0)
        data.matched = true;
    if (data.count < 64) {
        auto& e = data.entries[data.count++];
        std::memcpy(e.ssid, result->ssid, len);
        e.len = len;
        e.rssi = result->rssi;
        e.channel = result->channel;
        e.auth = result->auth_mode;
    }
    return 0;
}
inline void scanWiFi(const std::string& target) {
    // Static storage keeps callback context valid even if the scan times out.
    static ScanData data;
    cyw43_arch_lwip_begin();
    if (cyw43_wifi_scan_active(&cyw43_state)) {
        cyw43_arch_lwip_end();
        std::cout << "[SCAN] Previous scan still active; skipping." << std::endl;
        return;
    }
    data.count = data.total = 0;
    data.matched = false;
    data.target = target;
    cyw43_arch_lwip_end();
    std::cout << "[SCAN] Searching for [" << target << "]..." << std::endl;
    cyw43_wifi_scan_options_t options = {};
    int rc = cyw43_wifi_scan(&cyw43_state, &options, &data, scanCallback);
    std::cout << "[SCAN] Start result: " << rc << std::endl;
    if (rc != 0) return;
    unsigned start = millis();
    while (cyw43_wifi_scan_active(&cyw43_state)) {
        if (millis() - start >= 15000) {
            std::cout << "[SCAN] Timed out; results inconclusive." << std::endl;
            return;
        }
        cyw43_arch_poll();
        sleep_ms(100);
    }
    cyw43_arch_lwip_begin();
    static ScanData snapshot;
    snapshot = data;
    cyw43_arch_lwip_end();
    for (unsigned i = 0; i < snapshot.count; ++i) {
        const auto& e = snapshot.entries[i];
        std::string name(reinterpret_cast<const char*>(e.ssid), e.len);
        std::cout << "[SCAN] SSID: [" << name << "]"
                  << " RSSI: " << e.rssi << " dBm"
                  << " Channel: " << e.channel
                  << " Auth: " << e.auth
                  << (name == target ? " <-- EXACT MATCH" : "") << std::endl;
        std::cout << "[SCAN] SSID HEX: ";
        for (unsigned char c : name)
            std::cout << std::hex << std::uppercase << std::setw(2)
                      << std::setfill('0') << static_cast<unsigned>(c) << " ";
        std::cout << std::dec << std::nouppercase << std::setfill(' ') << std::endl;
    }
    std::cout << "[SCAN] Completed in " << millis() - start << " ms; "
              << snapshot.total << " results (duplicates possible)." << std::endl;
    if (snapshot.total > snapshot.count)
        std::cout << "[SCAN] Only first 64 results printed." << std::endl;
    std::cout << "[SCAN] Target [" << target << "]: "
              << (snapshot.matched ? "FOUND" : "NOT FOUND") << std::endl;
}
} // namespace http_diag

// Retain the configured SSID for diagnostics after the USB terminal opens.
namespace http_diag {
inline std::string& configuredSSID() {
    static std::string value;
    return value;
}
}

#ifndef HTTP_DIAG_STARTUP_DELAY_MS
#define HTTP_DIAG_STARTUP_DELAY_MS 15000
#endif

inline bool connectWiFi(const std::string& ssid, const std::string& password, unsigned int auth) {
    http_diag::configuredSSID() = ssid;
    sleep_ms(HTTP_DIAG_STARTUP_DELAY_MS);
    std::cout << "[WiFi] Diagnostic header: startup delay + scan + repeated SSID" << std::endl;
    std::cout << "[WiFi] SSID: [" << ssid << "]" << std::endl;
    std::cout << "[WiFi] SSID length: " << ssid.length()
              << " bytes" << std::endl;

    std::cout << "[WiFi] SSID HEX: ";

    for (unsigned char c : ssid)
    {
        std::cout << std::hex << std::uppercase
                  << static_cast<unsigned int>(c) << " ";
    }

    std::cout << std::dec << std::nouppercase << std::endl;
    
    printf("\n[WiFi] Starting diagnostics at %u ms\n", millis());
    printf("[WiFi] SSID='%s', auth=0x%08x, password=%s\n", ssid.c_str(), auth,
           password.empty() ? "empty" : "provided (hidden)");
    if (ssid.empty() || ssid.size()>32) { printf("[WiFi] Invalid SSID length.\n"); return false; }
    if (auth == CYW43_AUTH_WPA2_AES_PSK && (password.size()<8 || password.size()>64))
        printf("[WARN] WPA2 password length is unusual; check credentials.\n");
    int init = cyw43_arch_init();
    printf("[WiFi] cyw43_arch_init = %d\n", init);
    if (init != 0) return false;
    cyw43_arch_enable_sta_mode();
    http_diag::scanWiFi(ssid);
    printf("[WiFi] Station mode enabled; timeout=%u ms, attempts=%u (0=unlimited)\n",
           (unsigned)HTTP_DIAG_WIFI_TIMEOUT_MS,(unsigned)HTTP_DIAG_WIFI_ATTEMPTS);
    for (unsigned attempt=1; HTTP_DIAG_WIFI_ATTEMPTS==0 || attempt<=HTTP_DIAG_WIFI_ATTEMPTS; ++attempt) {
        unsigned start=millis();
        printf("[WiFi] Attempt %u\n", attempt);
        int rc=cyw43_arch_wifi_connect_async(ssid.c_str(), password.c_str(), auth);
        printf("[WiFi] Join start result=%d\n", rc);
        int s=CYW43_LINK_DOWN, previous=999;
        unsigned last=start;
        if (rc==0) {
            do {
                s=cyw43_tcpip_link_status(&cyw43_state,CYW43_ITF_STA);
                unsigned now=millis();
                if(s!=previous || now-last>=5000) {
                    printf("[WiFi] +%u ms: %d (%s)\n", now-start,s,http_diag::linkName(s));
                    previous=s; last=now;
                }
                if(s==CYW43_LINK_UP) {
                    printf("[WiFi] Connected in %u ms\n", now-start);
                    printf("[WiFi] Disable power saving result=%d\n",cyw43_wifi_pm(&cyw43_state,CYW43_NO_POWERSAVE_MODE));
                    http_diag::networkInfo();
                    return true;
                }
                if(s<0) break;
                cyw43_arch_poll();
                sleep_ms(250);
            } while(millis()-start < HTTP_DIAG_WIFI_TIMEOUT_MS);
        }
        printf("[WiFi] Attempt failed: start_rc=%d, link=%d (%s), elapsed=%u ms\n",rc,s,http_diag::linkName(s),millis()-start);
        http_diag::hint(s);
        http_diag::networkInfo();
        if (s == CYW43_LINK_NONET) http_diag::scanWiFi(ssid);
        if(HTTP_DIAG_WIFI_ATTEMPTS!=0 && attempt>=HTTP_DIAG_WIFI_ATTEMPTS) break;
        cyw43_arch_disable_sta_mode();
        sleep_ms(3000);
        cyw43_arch_enable_sta_mode();
    }
    printf("[WiFi] Giving up after configured attempts.\n");
    cyw43_arch_deinit();
    return false;
}

class HTTPClient {
    std::string host, path, response;
    httpc_connection_t settings = {};
    bool busy=false, pendingLog=false, headersSeen=false;
    int status=-1;
    unsigned start=0, lastReport=0, request=0, chunks=0, firstHeader=0, elapsed=0;
    u32_t expected=HTTPC_CONTENT_LEN_INVALID, received=0, serverCode=0;
    httpc_result_t finalResult=HTTPC_RESULT_OK;
    err_t finalError=ERR_OK;

    // Callbacks only collect diagnostics; serial output occurs in foreground.
    static err_t onHeaders(httpc_state_t*, void* arg, pbuf*, u16_t, u32_t len) {
        auto* self=static_cast<HTTPClient*>(arg);
        self->headersSeen=true; self->expected=len; self->firstHeader=millis()-self->start;
        return ERR_OK;
    }
    static err_t onReceive(void* arg, altcp_pcb* pcb, pbuf* p, err_t err) {
        auto* self=static_cast<HTTPClient*>(arg);
        if(p) {
            for(pbuf* q=p;q;q=q->next) self->response.append(static_cast<const char*>(q->payload),q->len);
            ++self->chunks;
            altcp_recved(pcb,p->tot_len); pbuf_free(p);
        }
        (void)err;
        return ERR_OK;
    }
    static void onResult(void* arg,httpc_result_t result,u32_t length,u32_t code,err_t err) {
        auto* self=static_cast<HTTPClient*>(arg);
        self->elapsed=millis()-self->start; self->received=length; self->serverCode=code;
        self->finalResult=result; self->finalError=err;
        self->status=result==HTTPC_RESULT_OK ? static_cast<int>(code) : -1;
        if(result!=HTTPC_RESULT_OK) self->response.clear();
        self->pendingLog=true; self->busy=false;
    }
public:
    HTTPClient() = default;
    HTTPClient(const HTTPClient&) = delete;
    HTTPClient& operator=(const HTTPClient&) = delete;
    // Keep this object alive until available() returns true.
    bool available() {
        cyw43_arch_lwip_begin();
        bool ready=!busy, log=pendingLog, headers=headersSeen;
        unsigned now=millis(), age=now-start, count=chunks, ht=firstHeader, duration=elapsed, seq=request;
        size_t bytes=response.size();
        auto exp=expected; auto rx=received; auto code=serverCode;
        auto res=finalResult; auto err=finalError;
        bool waiting=busy && now-lastReport>=5000;
        if(waiting) lastReport=now;
        pendingLog=false;
        cyw43_arch_lwip_end();
        if(waiting) printf("[HTTP #%u] Waiting %u ms; headers=%s body=%lu bytes\n",seq,age,headers?"yes":"no",(unsigned long)bytes);
        if(log) {
            printf("[HTTP #%u] Completed in %u ms; HTTP status=%lu\n",seq,duration,(unsigned long)code);
            printf("[HTTP] Result=%d (%s); lwIP=%d (%s)\n",(int)res,http_diag::resultName(res),(int)err,http_diag::lwipName(err));
            if(headers) {
                printf("[HTTP] Headers after %u ms; ",ht);
                if(exp==HTTPC_CONTENT_LEN_INVALID) printf("content length unknown\n");
                else printf("expected body=%lu bytes\n",(unsigned long)exp);
            } else printf("[HTTP] No headers received.\n");
            printf("[HTTP] Received=%lu bytes in %u callbacks\n",(unsigned long)rx,count);
            if(res!=HTTPC_RESULT_OK) {
                int s=cyw43_tcpip_link_status(&cyw43_state,CYW43_ITF_STA);
                printf("[HTTP] Current WiFi link=%d (%s)\n",s,http_diag::linkName(s));
                http_diag::networkInfo();
            }
            if(code>=300 && code<400) printf("[HINT] Redirect: this client does not follow redirects or support HTTPS.\n");
            if(code>=400) printf("[HINT] Server returned an HTTP error; check URL and API parameters.\n");
        }
        return ready;
    }
    bool begin(const std::string& url) {
        if(!available()) { printf("[HTTP] begin rejected: request busy\n"); return false; }
        host.clear(); path.clear();
        if(url.compare(0,7,"http://")!=0) { printf("[HTTP] Invalid URL: only http:// supported\n"); return false; }
        size_t pos=url.find_first_of("/?#",7);
        host=url.substr(7,pos-7);
        if(host.empty() || host.find_first_of(":@ \t\r\n")!=std::string::npos) {
            printf("[HTTP] Invalid host or unsupported explicit port/credentials\n"); host.clear(); return false;
        }
        path=pos==std::string::npos ? "/" : url.substr(pos);
        if(path[0]!='/') path="/"+path;
        auto frag=path.find('#'); if(frag!=std::string::npos) path.resize(frag);
        if(path.find_first_of(" \r\n\t")!=std::string::npos) { printf("[HTTP] Invalid URL path; encode whitespace\n"); host.clear(); return false; }
        return true;
    }
    bool GET() {
        std::cout << "[WiFi] Configured SSID: ["
                  << http_diag::configuredSSID() << "]" << std::endl;
        if(!available() || host.empty()) { printf("[HTTP] GET rejected: busy or no valid URL\n"); return false; }
        int link=cyw43_tcpip_link_status(&cyw43_state,CYW43_ITF_STA);
        printf("[HTTP] WiFi link=%d (%s)\n",link,http_diag::linkName(link));
        if(link!=CYW43_LINK_UP) { printf("[HTTP] GET rejected: WiFi not ready\n"); return false; }
        printf("[HTTP #%u] GET host=%s port=80\n",request+1,host.c_str());
#if HTTP_DIAG_LOG_PATH
        printf("[HTTP] Path=%s\n",path.c_str());
#endif
        cyw43_arch_lwip_begin();
        ++request; response.clear(); status=-1; busy=true; pendingLog=false;
        headersSeen=false; chunks=0; expected=HTTPC_CONTENT_LEN_INVALID;
        start=lastReport=millis();
        settings.result_fn=onResult; settings.headers_done_fn=onHeaders;
        err_t rc=httpc_get_file_dns(host.c_str(),80,path.c_str(),&settings,onReceive,this,nullptr);
        if(rc!=ERR_OK) busy=false;
        cyw43_arch_lwip_end();
        printf("[HTTP] Start result=%d (%s)\n",(int)rc,http_diag::lwipName(rc));
        return rc==ERR_OK;
    }
    std::string getString() {
        cyw43_arch_lwip_begin(); std::string text=response; cyw43_arch_lwip_end(); return text;
    }
    int getStatus() {
        cyw43_arch_lwip_begin(); int code=status; cyw43_arch_lwip_end(); return code;
    }
};
#endif
