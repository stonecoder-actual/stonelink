struct HalowServer {
    HalowServer(int,int) {}
    operator bool() { return true; }
    void begin() {}
    void end() {}
    HalowClient accept() { return {}; }
};
