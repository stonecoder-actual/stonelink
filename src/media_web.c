#include "media_web.h"
#include "media_access.h"
#include "storage_access.h"
#include "media_io.h"
#include "esp_http_server.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "cJSON.h"
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <errno.h>
#include <inttypes.h>
#include <limits.h>

static const char *TAG="media_web";
static httpd_handle_t server;
static esp_netif_t *ap;
static bool initialized,running;
static char ssid[33],password[17];
static const char page[]=
"<!doctype html><html lang=en><meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
"<title>StoneLink media</title><style>body{font:16px system-ui;background:#12201b;color:#edf3ef;max-width:960px;margin:24px auto;padding:16px}"
"button,a{font:inherit;color:#a9efc5}button{background:#294639;border:1px solid #557766;padding:10px;cursor:pointer}"
"article{padding:16px;background:#20372c;border-radius:10px;margin:12px 0;overflow-wrap:anywhere}img,video{max-width:100%;max-height:65vh}"
"small{color:#bbd1c4}nav{display:flex;gap:12px}#status{min-height:1.5em}</style>"
"<h1>StoneLink</h1><p>Media on this device. Select a file to view its original. No internet needed.</p>"
"<p id=status role=status></p><nav><button id=back>Previous</button><button id=next>Next</button><button id=refresh>Refresh</button></nav>"
"<main id=files></main><script>let offset=0,more=false;const count=20,files=document.querySelector('#files'),status=document.querySelector('#status');"
"async function load(){status.textContent='Loading media…';try{const r=await fetch('/api/media?offset='+offset,{cache:'no-store'});"
"if(!r.ok)throw Error(r.status===503?'Storage is busy. Retry after collection finishes.':'Unable to list media ('+r.status+').');"
"const j=await r.json();files.replaceChildren();more=j.more;for(const x of j.files){const c=document.createElement('article'),t=document.createElement('p'),"
"s=document.createElement('small'),b=document.createElement('button'),a=document.createElement('a'),test=document.createElement('button');t.textContent=x.filename;"
"s.textContent=x.camera_datetime+' · '+x.bytes.toLocaleString()+' bytes';b.textContent='View original';"
"const url='/media/'+x.selector;b.onclick=()=>{const m=document.createElement(x.kind==='PHOTO'?'img':'video');m.src=url;"
"if(x.kind==='PHOTO'){m.alt=x.filename}else{m.controls=true;m.preload='none'}b.replaceWith(m)};"
"test.textContent='Test Wi-Fi transfer';test.onclick=async()=>{test.disabled=true;try{const start=performance.now(),r=await fetch(url,{cache:'no-store'});"
"if(!r.ok)throw Error('Transfer failed ('+r.status+')');const reader=r.body.getReader();let bytes=0;for(;;){const v=await reader.read();if(v.done)break;bytes+=v.value.length}"
"if(bytes!==x.bytes)throw Error('Incomplete transfer');const seconds=(performance.now()-start)/1000;test.textContent=bytes.toLocaleString()+' bytes / '+seconds.toFixed(2)+' s / '+(bytes*8/seconds/1000).toFixed(1)+' kbps';"
"}catch(e){test.textContent=e.message}finally{test.disabled=false}};"
"a.href=url+'?download=1';a.textContent=' Download';a.download=x.filename;c.append(t,s,document.createElement('br'),b,test,a);files.append(c)}"
"status.textContent=j.files.length?'Showing '+(offset+1)+'–'+(offset+j.files.length):'No archived media on this page.';"
"document.querySelector('#back').disabled=!offset;document.querySelector('#next').disabled=!more;"
"}catch(e){status.textContent=e.message}}document.querySelector('#back').onclick=()=>{offset=Math.max(0,offset-count);load()};"
"document.querySelector('#next').onclick=()=>{if(more){offset+=count;load()}};document.querySelector('#refresh').onclick=load;load();</script></html>";

static esp_err_t error(httpd_req_t *r,const char *status,const char *text) {
    httpd_resp_set_status(r,status); httpd_resp_set_type(r,"text/plain");
    httpd_resp_set_hdr(r,"Cache-Control","no-store");
    return httpd_resp_sendstr(r,text);
}
static esp_err_t home(httpd_req_t *r) {
    httpd_resp_set_type(r,"text/html"); httpd_resp_set_hdr(r,"Cache-Control","no-store");
    return httpd_resp_send(r,page,sizeof(page)-1);
}
static bool background_lock(void) {
    if(!storage_access_take(0)) return false;
    if(storage_access_background_allowed()) return true;
    storage_access_give(); return false;
}
static bool prefix_valid(const char *s) {
    if(strlen(s)!=16 || strncmp(s,"ESP-",4)) return false;
    for(unsigned i=4;i<16;i++) if(!strchr("0123456789ABCDEF",s[i])) return false;
    return true;
}
static struct dirent *next_entry(DIR *dir,bool *ok) {
    errno=0; struct dirent *entry=readdir(dir);
    if(!entry && errno) *ok=false;
    return entry;
}
// Directory cookies are not persisted: pages are an unsorted snapshot. The gate
// prevents a collector rename while any page or download is being served.
static bool catalog(cJSON *items,unsigned offset,bool *more) {
    DIR *devices=opendir("/sd/stonelink");
    if(!devices) return errno==ENOENT;
    bool ok=true; unsigned seen=0,visited=0; struct dirent *dev;
    while(ok && !*more && (dev=next_entry(devices,&ok))) {
        if(++visited>100000) { ok=false; break; }
        if(!prefix_valid(dev->d_name)) continue;
        char prefix[17],folder[128]; strcpy(prefix,dev->d_name);
        snprintf(folder,sizeof(folder),"/sd/stonelink/%s/captures",prefix);
        DIR *groups=opendir(folder); if(!groups) { if(errno!=ENOENT) ok=false; continue; }
        struct dirent *group;
        while(ok && !*more && (group=next_entry(groups,&ok))) {
            if(++visited>100000) { ok=false; break; }
            if(!archive_hex_id(group->d_name)) continue;
            char id[65],group_path[200]; strcpy(id,group->d_name);
            snprintf(group_path,sizeof(group_path),"%s/%s",folder,id);
            DIR *assets=opendir(group_path); if(!assets) { ok=false; break; }
            struct dirent *entry;
            while(ok && (entry=next_entry(assets,&ok))) {
                if(++visited>100000) { ok=false; break; }
                archive_asset_t asset;
                if(!archive_parse_filename(entry->d_name,prefix,&asset)) continue;
                char selector[300],path[320]; struct stat st;
                int written=snprintf(selector,sizeof(selector),"%s/captures/%s/%s",prefix,id,entry->d_name);
                if(written<0 || written>=sizeof(selector)) { ok=false; break; }
                if(!media_access_path(selector,path,sizeof(path),&asset) || stat(path,&st) || !S_ISREG(st.st_mode)) { ok=false; break; }
                if(seen++<offset) continue;
                if(cJSON_GetArraySize(items)>=20) { *more=true; break; }
                cJSON *item=cJSON_CreateObject();
                if(!item) { ok=false; break; }
                bool fields=cJSON_AddStringToObject(item,"filename",entry->d_name) &&
                    cJSON_AddStringToObject(item,"selector",selector) && cJSON_AddStringToObject(item,"kind",asset.kind) &&
                    cJSON_AddStringToObject(item,"camera_datetime",asset.capture.datetime[0]?asset.capture.datetime:"Unknown camera time") &&
                    cJSON_AddNumberToObject(item,"bytes",(double)st.st_size);
                if(!fields || !cJSON_AddItemToArray(items,item)) { cJSON_Delete(item); ok=false; break; }
            }
            if(closedir(assets)) ok=false;
        }
        if(closedir(groups)) ok=false;
    }
    if(closedir(devices)) ok=false;
    return ok;
}
static esp_err_t listing(httpd_req_t *r) {
    char query[64],value[24]; unsigned offset=0;
    if(httpd_req_get_url_query_len(r)) {
        if(httpd_req_get_url_query_str(r,query,sizeof(query))!=ESP_OK ||
           httpd_query_key_value(query,"offset",value,sizeof(value))!=ESP_OK) return error(r,"400 Bad Request","Use offset=0..100000");
        char *end; errno=0; unsigned long n=strtoul(value,&end,10);
        if(errno || !*value || *end || n>100000) return error(r,"400 Bad Request","Invalid offset");
        offset=n;
    }
    if(!background_lock()) return error(r,"503 Service Unavailable","Storage busy; retry after collection");
    struct stat sd; bool mounted=!stat("/sd",&sd);
    cJSON *root=cJSON_CreateObject(),*items=cJSON_CreateArray(); bool more=false;
    bool ok=mounted && root && items && catalog(items,offset,&more);
    if(root && items) { if(!cJSON_AddItemToObject(root,"files",items)) { cJSON_Delete(items); ok=false; } items=NULL; }
    if(ok) ok=cJSON_AddBoolToObject(root,"more",more)!=NULL;
    char *json=ok?cJSON_PrintUnformatted(root):NULL;
    cJSON_Delete(root); cJSON_Delete(items); storage_access_give();
    if(!json) return error(r,mounted?"500 Internal Server Error":"503 Service Unavailable",mounted?"Archive scan failed":"Mount local SD with SDMOUNT first");
    httpd_resp_set_type(r,"application/json"); httpd_resp_set_hdr(r,"Cache-Control","no-store");
    esp_err_t result=httpd_resp_sendstr(r,json); free(json); return result;
}
static esp_err_t download(httpd_req_t *r) {
    char selector[300],path[320]; archive_asset_t asset;
    size_t n=strcspn(r->uri+7,"?");
    if(n>=sizeof(selector)) return error(r,"400 Bad Request","Invalid media selector");
    memcpy(selector,r->uri+7,n); selector[n]=0;
    // Archive names contain only URL-safe ASCII; percent decoding is unnecessary
    // and intentionally rejected, as are traversal and private staging files.
    if(!media_access_path(selector,path,sizeof(path),&asset)) return error(r,"400 Bad Request","Invalid media selector");
    if(!background_lock()) return error(r,"503 Service Unavailable","Storage busy; retry after collection");
    struct stat st; FILE *f=NULL; uint8_t *buffer=NULL; esp_err_t result=ESP_FAIL;
    if(stat(path,&st) || !S_ISREG(st.st_mode) || st.st_size<0 || !(f=fopen(path,"rb"))) {
        result=error(r,"404 Not Found","Media unavailable; refresh the list"); goto done;
    }
    uint64_t first,length; char range[96]="";
    size_t range_size=httpd_req_get_hdr_value_len(r,"Range");
    if(range_size && (range_size>=sizeof(range) || httpd_req_get_hdr_value_str(r,"Range",range,sizeof(range))!=ESP_OK)) {
        result=error(r,"416 Range Not Satisfiable","Invalid byte range"); goto done;
    }
    if(!media_access_range(range,st.st_size,&first,&length)) {
        char unsatisfied[64]; snprintf(unsatisfied,sizeof(unsatisfied),"bytes */%llu",(unsigned long long)st.st_size);
        httpd_resp_set_hdr(r,"Content-Range",unsatisfied);
        result=error(r,"416 Range Not Satisfiable","Invalid byte range"); goto done;
    }
    if(first>LONG_MAX || fseek(f,(long)first,SEEK_SET)) { result=error(r,"500 Internal Server Error","Seek failed"); goto done; }
    buffer=malloc(4096); if(!buffer) { result=error(r,"503 Service Unavailable","Low memory"); goto done; }
    char content_range[96],disposition[200];
    httpd_resp_set_type(r,!strcmp(asset.kind,"PHOTO")?"image/jpeg":"video/mp4");
    httpd_resp_set_hdr(r,"Accept-Ranges","bytes"); httpd_resp_set_hdr(r,"Cache-Control","no-store");
    httpd_resp_set_hdr(r,"X-Content-Type-Options","nosniff");
    if(range_size) {
        httpd_resp_set_status(r,"206 Partial Content");
        snprintf(content_range,sizeof(content_range),"bytes %llu-%llu/%llu",(unsigned long long)first,
                 (unsigned long long)(first+length-1),(unsigned long long)st.st_size);
        httpd_resp_set_hdr(r,"Content-Range",content_range);
    }
    if(strchr(r->uri,'?') && !strcmp(strchr(r->uri,'?'),"?download=1")) {
        snprintf(disposition,sizeof(disposition),"attachment; filename=\"%s\"",strrchr(path,'/')+1);
        httpd_resp_set_hdr(r,"Content-Disposition",disposition);
    }
    int64_t started=esp_timer_get_time(); uint64_t sent=0;
    media_io_guard_t guard; media_io_begin(&guard);
    while(sent<length) {
        size_t want=length-sent<4096?(size_t)(length-sent):4096;
        if(esp_timer_get_time()-started>120000000 || fread(buffer,1,want,f)!=want ||
           httpd_resp_send_chunk(r,(const char *)buffer,want)!=ESP_OK) break;
        sent+=want;
        media_io_checkpoint(&guard);
    }
    result=sent==length?httpd_resp_send_chunk(r,NULL,0):ESP_FAIL;
    int64_t elapsed=esp_timer_get_time()-started;
    ESP_LOGI(TAG,"WEB TRANSFER result=%s bytes=%llu requested=%llu elapsed_ms=%lld useful_kbps=%.2f storage=LOCAL transport=WIFI_HTTP filename=%s",
             result==ESP_OK?"SUCCESS":"FAILED",(unsigned long long)sent,(unsigned long long)length,
             (long long)(elapsed/1000),elapsed>0?(double)sent*8000.0/elapsed:0.0,strrchr(path,'/')+1);
done:
    if(f) fclose(f);
    free(buffer); storage_access_give(); return result;
}
static bool start(void) {
    if(running) return true;
    if(!initialized) {
        esp_err_t e=esp_netif_init(); if(e!=ESP_OK) return false;
        e=esp_event_loop_create_default(); if(e!=ESP_OK && e!=ESP_ERR_INVALID_STATE) return false;
        uint8_t mac[6]; if(esp_efuse_mac_get_default(mac)!=ESP_OK) return false;
        snprintf(ssid,sizeof(ssid),"StoneLink-%02X%02X%02X",mac[3],mac[4],mac[5]);
        snprintf(password,sizeof(password),"%08" PRIx32 "%08" PRIx32,esp_random(),esp_random());
        ap=esp_netif_create_default_wifi_ap(); if(!ap) return false;
        wifi_init_config_t init=WIFI_INIT_CONFIG_DEFAULT();
        if(esp_wifi_init(&init)!=ESP_OK) { esp_netif_destroy_default_wifi(ap); ap=NULL; return false; }
        if(esp_wifi_set_storage(WIFI_STORAGE_RAM)!=ESP_OK) { esp_wifi_deinit(); esp_netif_destroy_default_wifi(ap); ap=NULL; return false; }
        initialized=true;
    }
    wifi_config_t cfg={0}; strcpy((char *)cfg.ap.ssid,ssid); cfg.ap.ssid_len=strlen(ssid);
    strcpy((char *)cfg.ap.password,password); cfg.ap.channel=1; cfg.ap.authmode=WIFI_AUTH_WPA2_PSK; cfg.ap.max_connection=2;
    if(esp_wifi_set_mode(WIFI_MODE_AP)!=ESP_OK || esp_wifi_set_config(WIFI_IF_AP,&cfg)!=ESP_OK || esp_wifi_start()!=ESP_OK) return false;
    httpd_config_t config=HTTPD_DEFAULT_CONFIG(); config.stack_size=12288; config.max_open_sockets=3;
    config.lru_purge_enable=true; config.send_wait_timeout=5; config.recv_wait_timeout=5; config.uri_match_fn=httpd_uri_match_wildcard;
    if(httpd_start(&server,&config)!=ESP_OK) { esp_wifi_stop(); return false; }
    const httpd_uri_t routes[]={
        {.uri="/",.method=HTTP_GET,.handler=home},
        {.uri="/api/media",.method=HTTP_GET,.handler=listing},
        {.uri="/media/*",.method=HTTP_GET,.handler=download}
    };
    for(unsigned i=0;i<3;i++) if(httpd_register_uri_handler(server,&routes[i])!=ESP_OK) {
        httpd_stop(server); server=NULL; esp_wifi_stop(); return false;
    }
    running=true; return true;
}
void media_web_command(const char *args) {
    if(args && !strcasecmp(args,"ON")) { if(!start()) { ESP_LOGE(TAG,"Wi-Fi/web start failed; check available heap"); return; } }
    else if(args && !strcasecmp(args,"OFF")) {
        if(server) { httpd_stop(server); server=NULL; }
        if(running) esp_wifi_stop();
        running=false;
    } else if(args && *args && strcasecmp(args,"STATUS")) { ESP_LOGI(TAG,"WIFI ON | OFF | STATUS"); return; }
    if(running) ESP_LOGI(TAG,"WIFI ON SSID=%s password=%s browse=http://192.168.4.1; local archive only; disabled after reboot",ssid,password);
    else ESP_LOGI(TAG,"WIFI OFF; use WIFI ON for local media access");
}
