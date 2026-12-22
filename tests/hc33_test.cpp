// Compile the actual request handler against host I/O and a temporary SD tree.
#include <cassert>
#include <filesystem>
#include <fstream>
#include <unistd.h>
#define SL_ROOT "./sd"
#define SL_REGION "test"
#define SL_SSID "test"
#define SL_PASSWORD "test"
#define SL_BASIC "test-credential-for-host-only"
#include "../nodes/StoneLink/StoneLink.ino"

static std::string get(std::string path,bool auth=true) {
    HalowClient peer;
    peer.request="GET "+path+" HTTP/1.1\r\n";
    if (auth) peer.request+="Authorization: Basic " SL_BASIC "\r\n";
    peer.request+="\r\n";
    serve(peer);
    return peer.response;
}

int main() {
    namespace fs=std::filesystem;
    char root[]="/tmp/stonelink-XXXXXX";
    assert(mkdtemp(root) && !chdir(root));
    std::string dir="/stonelink/ESP-AABBCCDDEEFF/captures/"+std::string(64,'a');
    fs::create_directories(SL_ROOT+dir);
    fs::create_directories("sd/media");
    fs::create_directories("sd/media/folder.jpg");
    std::ofstream("sd/media/photo.jpg")<<"binary";
    std::ofstream("sd/root.jpg")<<"root-image";
    std::ofstream("sd/.private.jpg")<<"hidden";
    std::ofstream("sd/media/.hidden.jpg")<<"secret";
    std::ofstream("sd/media/log.txt")<<"private";
    std::ofstream(SL_ROOT+dir+"/clip.mp4")<<"movie";
    assert(get("/",false).find("401")!=std::string::npos);
    assert(get("/media/../photo.jpg").find("404")!=std::string::npos);
    assert(get("/media/%2e%2e.jpg").find("404")!=std::string::npos);
    assert(get("/media/photo.jpg").find("Content-Length: 6\r\n\r\nbinary")!=std::string::npos);
    assert(get("/root.jpg").find("Content-Length: 10\r\n\r\nroot-image")!=std::string::npos);
    assert(get("/../root.jpg").find("404")!=std::string::npos);
    assert(get("/.private.jpg").find("404")!=std::string::npos);
    assert(get(dir+"/clip.mp4").find("\r\n\r\nmovie")!=std::string::npos);
    assert(get("/manifest").find("\r\n\r\n/root.jpg\n/media/photo.jpg\n"+dir+"/clip.mp4\nEND\n")!=std::string::npos);
    assert(get("/").find("download href=")!=std::string::npos);
    assert(!chdir("/tmp"));
    fs::remove_all(root);
    puts("PASS HC33 authenticated media browsing and downloads");
}
