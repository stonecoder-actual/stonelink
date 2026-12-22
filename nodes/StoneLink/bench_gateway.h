#pragma once
// Two-board AP/STA bring-up only. Not the production mesh/home role.
#include <WiFi.h>
#include <esp_netif.h>
#include <lwip/netif.h>
#include <atomic>
#include "config.h"

#ifndef HT_HC33
#error Select the Heltec HC33 variant
#endif
static_assert(sizeof(SL_HOME_PASSWORD)>=9 && sizeof(SL_HOME_PASSWORD)<=64,
              "Configure a private 8..63 character bench Wi-Fi password");

static std::atomic<uint32_t> benchCameraAddress{0};
static bool benchReady=false;

static void benchLease(IPAddress ip,const uint8_t *) {
    // Vendor callback runs in the lwIP thread; do not block it with serial I/O.
    benchCameraAddress.store((uint32_t)ip);
}

static void benchStatus() {
    struct mmwlan_ap_sta_status stations[4];
    unsigned count=HaLow.getStationList(stations,4);
    IPAddress camera(benchCameraAddress.load());
    Serial.printf("Bench gateway ready=%u stations=%u Wi-Fi=%s camera=%s\n",
                  benchReady,count,WiFi.softAPIP().toString().c_str(),
                  camera.toString().c_str());
}

static void benchManifest() {
    IPAddress benchCamera(benchCameraAddress.load());
    if (!benchReady || benchCamera==IPAddress()) {
        Serial.println("No camera DHCP lease yet"); return;
    }
    HalowClient client;
    if (!client.connect(benchCamera,80,5000)) {
        Serial.println("Camera HTTP connection failed"); return;
    }
    const char request[]="GET /manifest HTTP/1.0\r\nHost: camera\r\nAuthorization: Basic " SL_BASIC "\r\n\r\n";
    if (client.write((const uint8_t*)request,sizeof(request)-1)!=sizeof(request)-1) {
        Serial.println("Camera HTTP request failed"); client.stop(); return;
    }
    uint32_t last=millis(); unsigned bytes=0;
    while ((client.connected() || client.available()) && millis()-last<10000 && bytes<8192) {
        if (client.available()) {
            int c=client.read();
            if (c<0) break;
            Serial.write((uint8_t)c); ++bytes; last=millis();
        } else delay(2);
    }
    client.stop();
    Serial.printf("\nManifest diagnostic finished: %u bytes (8192-byte limit)\n",bytes);
}

void setup() {
    Serial.begin(115200); delay(500);
    Serial.println("StoneLink HC33 V2 BENCH gateway (AP, not mesh)");
    Serial.printf("Flash: %lu; PSRAM: %lu bytes\n",
                  (unsigned long)ESP.getFlashChipSize(),(unsigned long)ESP.getPsramSize());
    if (!HaLow.config(IPAddress(192,168,50,1),IPAddress(192,168,50,1),IPAddress(255,255,255,0))) {
        Serial.println("HaLow IP configuration failed"); return;
    }
    HaLow.init(SL_REGION);
    if (!HaLow.AP(SL_SSID,SL_PASSWORD,28,8,4)) {
        Serial.println("HaLow AP start failed"); return;
    }
    uint32_t started=millis();
    while (HaLow.status()!=WL_CONNECTED && millis()-started<30000) delay(100);
    if (HaLow.status()!=WL_CONNECTED) {
        Serial.println("HaLow AP readiness timed out"); return;
    }
    HaLow.setDhcpLeaseCallback(benchLease);
    if (!HaLow.enableDhcpServer(IPAddress(192,168,50,100),IPAddress(192,168,50,120))) {
        Serial.println("HaLow DHCP start failed"); return;
    }
    if (!WiFi.mode(WIFI_AP) || !WiFi.softAP(SL_HOME_SSID,SL_HOME_PASSWORD)) {
        Serial.println("Home Wi-Fi hotspot failed"); return;
    }
    esp_netif_t *ap=esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
    if (!ap || esp_netif_napt_enable(ap)!=ESP_OK) {
        WiFi.softAPdisconnect(true);
        Serial.println("Wi-Fi to HaLow forwarding failed; hotspot disabled"); return;
    }
    netif_set_default(HaLow.netif());
    benchReady=true;
    Serial.printf("Bench Wi-Fi SSID: %s; gateway: %s\n",SL_HOME_SSID,WiFi.softAPIP().toString().c_str());
    Serial.println("Serial commands: STATUS | MANIFEST. Media stays on camera SD.");
    benchStatus();
}

void loop() {
    static char command[32]; static unsigned used=0;
    while (Serial.available()) {
        int c=Serial.read();
        if (c=='\r' || c=='\n') {
            command[used]=0;
            if (!strcmp(command,"STATUS")) benchStatus();
            else if (!strcmp(command,"MANIFEST")) benchManifest();
            used=0;
        } else if (c>=32 && c<127 && used<sizeof(command)-1) command[used++]=(char)c;
    }
    delay(10);
}
