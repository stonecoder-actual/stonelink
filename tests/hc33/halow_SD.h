struct SPIClass { SPIClass(int) {} void begin(int,int,int,int) {} };
struct { bool begin(int,SPIClass&,int,const char*,int,bool) { return true; } } SD;
