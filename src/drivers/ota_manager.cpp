#include "ota_manager.h"
#include <WiFi.h>
#include <ArduinoOTA.h>
#include <cstdio>
#include "../wifi_credentials.h"

void OtaManager::begin() {
    ArduinoOTA.setHostname("motortester");
    ArduinoOTA.onStart([this]() {
        state_ = OtaState::Updating;
        Serial.println("OTA: start");
    });
    ArduinoOTA.onEnd([this]() {
        state_ = OtaState::Waiting;
        Serial.println("OTA: end");
    });
    ArduinoOTA.onProgress([](unsigned int progress, unsigned int total) {
        static unsigned int lastPct = 0xFFFFFFFF;
        unsigned int pct = total ? (progress * 100) / total : 0;
        if (pct != lastPct) {
            lastPct = pct;
            Serial.printf("OTA: progress %u%% (%u/%u)\n", pct, progress, total);
        }
    });
    ArduinoOTA.onError([this](ota_error_t error) {
        const char* reason = "UNKNOWN";
        switch (error) {
            case OTA_AUTH_ERROR: reason = "AUTH_ERROR"; break;
            case OTA_BEGIN_ERROR: reason = "BEGIN_ERROR"; break;
            case OTA_CONNECT_ERROR: reason = "CONNECT_ERROR"; break;
            case OTA_RECEIVE_ERROR: reason = "RECEIVE_ERROR"; break;
            case OTA_END_ERROR: reason = "END_ERROR"; break;
        }
        Serial.printf("OTA: error [%u] %s (heap free=%u, WiFi RSSI=%d)\n",
                       static_cast<unsigned>(error), reason, ESP.getFreeHeap(), WiFi.RSSI());
        state_ = OtaState::Waiting;
    });
}

void OtaManager::setEnabled(bool enabled) {
    if (enabled == enabled_) return;
    enabled_ = enabled;

    if (enabled_) {
        WiFi.mode(WIFI_STA);
        // Modem sleep saves power by dozing the WiFi radio between beacon
        // intervals, but that adds slow, unreliable wake-up latency to the
        // first incoming packet after any idle period — confirmed on
        // hardware via ICMP ping to the idle device (1156ms/272ms/120ms,
        // improving as the radio stayed busy). The OTA invitation is a
        // single UDP packet with a tight timeout, so it's especially
        // vulnerable to this. Keep the radio fully awake for as long as
        // OTA is enabled.
        WiFi.setSleep(false);
        WiFi.begin(kWifiSsid, kWifiPassword);
        state_ = OtaState::Connecting;
        otaBegun_ = false;
        ipStr_[0] = '\0';
    } else {
        if (otaBegun_) {
            ArduinoOTA.end();
            otaBegun_ = false;
        }
        WiFi.disconnect(true);
        WiFi.mode(WIFI_OFF);
        state_ = OtaState::Disabled;
        ipStr_[0] = '\0';
    }
}

void OtaManager::tick() {
    if (!enabled_) return;

    if (state_ == OtaState::Connecting) {
        if (WiFi.status() == WL_CONNECTED) {
            if (!otaBegun_) {
                ArduinoOTA.begin();
                otaBegun_ = true;
                IPAddress ip = WiFi.localIP();
                snprintf(ipStr_, sizeof(ipStr_), "%d.%d.%d.%d", ip[0], ip[1], ip[2], ip[3]);
                Serial.printf("OTA ready at %s\n", ipStr_);
            }
            state_ = OtaState::Waiting;
        }
        return;
    }

    ArduinoOTA.handle();
}
