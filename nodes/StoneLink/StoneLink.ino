#include <HaLow.h>
#ifdef SL_BENCH_GATEWAY
#include "bench_gateway.h"
#else
#include <HalowServer.h>
#include <halow_SD.h>
#ifndef SL_ROOT
#define SL_ROOT "/sd"
#define SL_DEVICE_BUILD
#include "config.h"
#endif
#include "media.h"
#include "board_pins.h"

#ifndef HT_HC33
#error Select HT-HC33(V2) from Heltec ESP_HaLow
#endif
static_assert(sizeof(SL_REGION)>1 && sizeof(SL_SSID)>1 && sizeof(SL_PASSWORD)>1 &&
              sizeof(SL_BASIC)>=25, "Configure region, AP and unique access credentials");
#ifdef SET_LOOP_TASK_STACK_SIZE
SET_LOOP_TASK_STACK_SIZE(16384); // Nested SD directory walks and FatFS long filenames.
#endif
SPIClass cardBus(HSPI);
HalowServer server(80,1);
bool mounted=false;

static bool sendText(HalowClient &peer,const char *s) {
    size_t n=strlen(s);
    return peer.write((const uint8_t *)s,n)==n;
}

static void serve(HalowClient &peer) {
    static char headers[2048];
    unsigned used=0;
    uint32_t start=millis();
    while (true) {
        if (used>=sizeof(headers)-1 || millis()-start>5000) return;
        if (!peer.available()) { delay(2); continue; }
        int c=peer.read();
        if (c<=0) return;
        headers[used++]=(char)c;
        if (used>=4 && !memcmp(headers+used-4,"\r\n\r\n",4)) break;
    }
    headers[used]=0;
    if (strncmp(headers,"GET ",4)) {
        sendText(peer,"HTTP/1.0 405 Method Not Allowed\r\n\r\n"); return;
    }
    char *path=headers+4;
    char *end=strchr(path,' ');
    if (!end || end>strstr(headers,"\r\n")) return;
    *end=0;
    if (!strstr(end+1,"\r\nAuthorization: Basic " SL_BASIC "\r\n")) {
        sendText(peer,"HTTP/1.0 401 Unauthorized\r\nWWW-Authenticate: Basic realm=\"StoneLink\"\r\n\r\n");
        return;
    }
    bool html=!strcmp(path,"/");
    if (html || !strcmp(path,"/manifest")) {
        if (!sendText(peer,html ? "HTTP/1.0 200 OK\r\nCache-Control: no-store\r\nContent-Type: text/html\r\n\r\n<h1>StoneLink</h1>":
                                  "HTTP/1.0 200 OK\r\nCache-Control: no-store\r\nContent-Type: text/plain\r\n\r\n")) return;
        auto emit=[&](const char *file) {
            char line[700];
            if (html) snprintf(line,sizeof(line),"<a download href=\"%s\">%s</a><br>\n",file,file);
            else snprintf(line,sizeof(line),"%s\n",file);
            return sendText(peer,line);
        };
        if (listMedia(SL_ROOT,"",0,emit) && listMedia(SL_ROOT,"/media",0,emit) &&
            listMedia(SL_ROOT,"/stonelink",2,emit))
            sendText(peer,html?"<p>End of list</p>":"END\n");
        return;
    }
    char full[384];
    struct stat st;
    snprintf(full,sizeof(full),SL_ROOT "%s",path);
    FILE *file=nullptr;
    if (mediaPath(path) && !stat(full,&st) && S_ISREG(st.st_mode) && st.st_size>0)
        file=fopen(full,"rb");
    if (!file) { sendText(peer,"HTTP/1.0 404 Not Found\r\n\r\n"); return; }
    char response[192];
    snprintf(response,sizeof(response),"HTTP/1.0 200 OK\r\nContent-Type: application/octet-stream\r\nContent-Disposition: attachment\r\nCache-Control: no-store\r\nContent-Length: %lld\r\n\r\n",(long long)st.st_size);
    static uint8_t block[4096];
    if (sendText(peer,response)) {
        while (size_t n=fread(block,1,sizeof(block),file)) {
            if (peer.write(block,n)!=n) break;
            delay(1);
        }
    }
    fclose(file);
}

void setup() {
    Serial.begin(115200);
#ifdef SL_DEVICE_BUILD
    delay(500);
    Serial.println("StoneLink HC33 V2 bench node");
    Serial.printf("Flash detected: %lu bytes; PSRAM: %lu bytes; free PSRAM: %lu bytes\n",
                  (unsigned long)ESP.getFlashChipSize(),
                  (unsigned long)ESP.getPsramSize(),
                  (unsigned long)ESP.getFreePsram());
    Serial.println("Mounting local SD (format disabled)");
#endif
    cardBus.begin(hc33::sdClock,hc33::sdMiso,hc33::sdMosi,hc33::sdSelect);
    mounted=SD.begin(hc33::sdSelect,cardBus,4000000,SL_ROOT,8,false);
    if (!mounted) { Serial.println("SD mount failed; service disabled"); return; }
#ifdef SL_DEVICE_BUILD
    Serial.printf("SD mounted: card=%llu bytes; total=%llu bytes; used=%llu bytes\n",
                  (unsigned long long)SD.cardSize(),
                  (unsigned long long)SD.totalBytes(),
                  (unsigned long long)SD.usedBytes());
    Serial.printf("Starting HaLow station; region=%s; waiting for bench AP\n",SL_REGION);
#endif
    HaLow.init(SL_REGION);
    HaLow.begin(SL_SSID,SL_PASSWORD);
}

void loop() {
    if (!mounted) { delay(1000); return; }
    if (HaLow.status()!=WL_CONNECTED) {
        if (server) server.end();
        delay(500);
        return;
    }
    if (!server) {
        server.begin();
        Serial.print("StoneLink HaLow IP ");
        Serial.println(HaLow.localIP());
    }
    HalowClient peer=server.accept();
    if (peer) { serve(peer); peer.stop(); }
    delay(10);
}
#endif
