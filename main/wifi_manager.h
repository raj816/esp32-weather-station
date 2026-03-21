#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdbool.h>

// ⚠️ Change these to your WiFi credentials
#define WIFI_SSID       "TELUS2082"
#define WIFI_PASSWORD   "enterPassword"
#define WIFI_MAX_RETRY  5

typedef enum {
    WIFI_STATUS_DISCONNECTED,
    WIFI_STATUS_CONNECTING,
    WIFI_STATUS_CONNECTED,
    WIFI_STATUS_FAILED
} wifi_status_t;

void wifi_manager_init(void);
bool wifi_manager_is_connected(void);
wifi_status_t wifi_manager_get_status(void);

#endif // WIFI_MANAGER_H