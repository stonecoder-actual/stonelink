#include "media_access.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>
bool media_access_path(const char *s,char *path,size_t capacity,archive_asset_t *asset) {
    if(!s || strlen(s)<16+10+64+2 || strncmp(s,"ESP-",4) || s[16]!='/') return false;
    char prefix[17],id[65]; memcpy(prefix,s,16); prefix[16]=0;
    if(strncmp(s+16,"/captures/",10)) return false;
    memcpy(id,s+26,64); id[64]=0;
    if(!archive_hex_id(id) || s[90]!='/' || !archive_parse_filename(s+91,prefix,asset)) return false;
    int n=snprintf(path,capacity,"/sd/stonelink/%s",s);
    return n>=0 && (size_t)n<capacity;
}
static bool number(const char **p,uint64_t *out) {
    if(**p<'0' || **p>'9') return false;
    *out=0;
    while(**p>='0' && **p<='9') {
        unsigned digit=*(*p)++-'0';
        if(*out>(UINT64_MAX-digit)/10) return false;
        *out=*out*10+digit;
    }
    return true;
}
bool media_access_range(const char *header,uint64_t bytes,uint64_t *first,uint64_t *length) {
    *first=0; *length=bytes;
    if(!header || !*header) return true;
    if(!bytes || strncmp(header,"bytes=",6)) return false;
    const char *p=header+6; uint64_t end;
    if(*p=='-') {
        p++;
        if(!number(&p,&end) || *p || !end) return false;
        *length=end<bytes?end:bytes; *first=bytes-*length; return true;
    }
    if(!number(&p,first) || *p++!='-' || *first>=bytes) return false;
    if(!*p) { *length=bytes-*first; return true; }
    if(!number(&p,&end) || *p || end<*first) return false;
    if(end>=bytes) end=bytes-1;
    *length=end-*first+1; return true;
}
