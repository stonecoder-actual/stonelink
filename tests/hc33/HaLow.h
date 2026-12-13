#pragma once
#include <cstdint>
#include <cstring>
#include <string>
#define HT_HC33 true
#define WL_CONNECTED 1
#define HSPI 1
inline uint32_t millis() { static uint32_t time; return time++; }
inline void delay(int) {}
struct {
    void begin(int) {}
    void print(const char*) {}
    void println(const char*) {}
} Serial;
struct {
    void init(const char*) {}
    void begin(const char*,const char*) {}
    int status() { return WL_CONNECTED; }
    const char *localIP() { return "localhost"; }
} HaLow;
struct HalowClient {
    std::string request, response;
    size_t pos=0;
    operator bool() { return true; }
    int available() { return request.size()-pos; }
    int read() { return request[pos++]; }
    size_t write(const uint8_t *s,size_t n) { response.append((const char*)s,n); return n; }
    void stop() {}
};
