#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/media_access.c"
#include "../src/archive_naming.c"
#include "../src/capture_metadata.c"
int main(void) {
    uint64_t first,length;
    assert(media_access_range(NULL,100,&first,&length) && first==0 && length==100);
    assert(media_access_range("",0,&first,&length) && !length);
    assert(media_access_range("bytes=0-0",100,&first,&length) && !first && length==1);
    assert(media_access_range("bytes=90-999",100,&first,&length) && first==90 && length==10);
    assert(media_access_range("bytes=95-",100,&first,&length) && first==95 && length==5);
    assert(media_access_range("bytes=-20",100,&first,&length) && first==80 && length==20);
    assert(media_access_range("bytes=-999",100,&first,&length) && !first && length==100);
    const char *bad[]={"bytes=100-","bytes=4-3","bytes=-0","bytes=0-1,3-4","bytes=18446744073709551616-","bytes=+1-","BYTES=0-","bytes=0-1 ","bytes=","bytes=x-1"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++) assert(!media_access_range(bad[i],100,&first,&length));
    assert(!media_access_range("bytes=0-0",0,&first,&length));
    char sha[65],id[65],selector[300],path[320]; memset(sha,'a',64); sha[64]=0; memset(id,'b',64); id[64]=0;
    capture_metadata_t metadata={.datetime="2026-11-27 08:24:45"};
    assert(archive_media_path(path,sizeof(path),"/sd/stonelink","ESP-907069F7EEEC","a.jpg",&metadata,sha,id,"SD"));
    strcpy(selector,path+14); // strlen("/sd/stonelink/") == 14
    archive_asset_t asset;
    assert(media_access_path(selector,path,sizeof(path),&asset));
    assert(!strcmp(asset.sha256,sha) && !strcmp(asset.kind,"PHOTO"));
    assert(!media_access_path("../inbox/private.json",path,sizeof(path),&asset));
    assert(!media_access_path("/usb/DCIM/a.jpg",path,sizeof(path),&asset));
    assert(!media_access_path("ESP-907069F7EEEC/captures/short",path,sizeof(path),&asset));
    selector[4]='g'; assert(!media_access_path(selector,path,sizeof(path),&asset)); selector[4]='9';
    strcat(selector,"/../secret"); assert(!media_access_path(selector,path,sizeof(path),&asset));
    puts("PASS archive-only selectors and bounded HTTP byte ranges");
    return 0;
}
