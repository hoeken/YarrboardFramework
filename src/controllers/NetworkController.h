/*
 * Yarrboard Framework
 *
 * Copyright (c) 2025 Zach Hoeken <hoeken@gmail.com>
 *
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/.
 *
 * SPDX-License-Identifier: MPL-2.0
 */

#ifndef YARR_NETWORK_H
#define YARR_NETWORK_H

#include "YarrboardConfig.h"
#include "controllers/BaseController.h"
#include "controllers/ProtocolController.h"
#include <DNSServer.h>
#include <ESPmDNS.h>
#ifdef IMPROV_WIFI_BLE_ENABLED
  #include <ImprovWiFiBLE.h>
#endif
#include <ImprovWiFiLibrary.h>
#include <WiFi.h>

struct NetworkConfig {
    char wifi_ssid[YB_WIFI_SSID_LENGTH];
    char wifi_pass[YB_WIFI_PASSWORD_LENGTH];
    char wifi_mode[YB_WIFI_MODE_LENGTH];
    char local_hostname[YB_HOSTNAME_LENGTH];
    bool wifi_use_static_ip;
    char wifi_static_ip[YB_IP_ADDRESS_LENGTH];
    char wifi_gateway[YB_IP_ADDRESS_LENGTH];
    char wifi_subnet[YB_IP_ADDRESS_LENGTH];
    char wifi_dns1[YB_IP_ADDRESS_LENGTH];
    char wifi_dns2[YB_IP_ADDRESS_LENGTH];
};

class YarrboardApp;
class ConfigManager;

class NetworkController : public BaseController
{
  public:
    NetworkConfig defaults;

    NetworkController(YarrboardApp& app);

    bool setup() override;
    void loop() override;

    void setupImprov();

    void setupWifi();
    bool connectToWifi(const char* ssid, const char* pass);
    void startServices();

    const char* getUUID() const { return _uuid; }

    const char* getWifiSSID() const { return _config.wifi_ssid; }
    const char* getWifiPass() const { return _config.wifi_pass; }
    const char* getWifiMode() const { return _config.wifi_mode; }
    const char* getLocalHostname() const { return _config.local_hostname; }
    bool getWifiUseStaticIP() const { return _config.wifi_use_static_ip; }
    const char* getWifiStaticIP() const { return _config.wifi_static_ip; }
    const char* getWifiGateway() const { return _config.wifi_gateway; }
    const char* getWifiSubnet() const { return _config.wifi_subnet; }
    const char* getWifiDNS1() const { return _config.wifi_dns1; }
    const char* getWifiDNS2() const { return _config.wifi_dns2; }

    bool isImprovDone() const { return improvDone; }
    void setImprovDone(bool v) { improvDone = v; }
    const IPAddress& getApIP() const { return apIP; }

    bool sanitizeConfigHook(JsonVariant config, char* error, size_t len) override;
    void loadConfigHook(JsonVariantConst config) override;
    void generateConfigHook(JsonVariant output, UserRole role, ConfigPurpose purpose) override;
    void generateStatsHook(JsonVariant output) override;

    bool handleSetConfigSuccessCallback(JsonVariantConst input, JsonVariant output, ProtocolContext context, char* error, size_t len) override;

  private:
    NetworkConfig _config;

    char _uuid[YB_UUID_LENGTH] = {};
    IPAddress apIP;
    bool improvDone = false;

    ImprovWiFi improvSerial;

#ifdef IMPROV_WIFI_BLE_ENABLED
    ImprovWiFiBLE improvBLE;
#endif

    bool _mdnsEventRegistered = false;

    // client mode watchdog: restart the connection while it stays down
    unsigned long _wifiOutageCount = 0;
    unsigned long _wifiReconnectCount = 0;
    unsigned long _wifiLastOutageMs = 0;
    unsigned long _wifiOutageStart = 0;
    unsigned long _wifiLastAttempt = 0;
    bool _wifiOutageActive = false;

    // booted in client mode without WiFi: start the services once it is up
    bool _bootWithoutWifi = false;
    bool _bootPressed = false;
    unsigned long _bootPressStart = 0;
    bool _mdnsStarted = false;

    // for making a captive portal
    //  The default android DNS
    const byte DNS_PORT = 53;
    DNSServer dnsServer;

    // --- THE CALLBACK TRAP ---
    // Libraries expecting C-style function pointers cannot take normal member functions.
    // We use a static instance pointer and static methods to bridge the gap.
    static NetworkController* _instance;

    void startMDNS();
    void applyStaticIP();
    void wifiWatchdog();
    void checkBootPress();

    static void _onImprovErrorStatic(ImprovTypes::Error err);
    static void _onImprovConnectedStatic(const char* ssid, const char* password);
    static bool _onImprovCustomConnectWiFiStatic(const char* ssid, const char* password);

    // The actual member functions that handle the callbacks
    void _handleImprovError(ImprovTypes::Error err);
    void _handleImprovConnected(const char* ssid, const char* password);
};

#endif /* !YARR_NETWORK_H */