#pragma once
#include <cerrno>
#include <cstring>
#include <strings.h>
#include <cstdio>
#include <dirent.h>
#include <sys/stat.h>

// Flat SD root, flat /media and StoneLink's <device>/captures/<id>/<asset> layout.
inline bool component(const char *s, size_t n) {
    return n && n <= 159 && *s!='.' &&
        strspn(s,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.")==n;
}
inline bool mediaPath(const char *path) {
    if (!strncmp(path,"/stonelink/ESP-",15)) {
        path+=15;
        if (strspn(path,"0123456789abcdefABCDEF")!=12 ||
            strncmp(path+12,"/captures/",10)) return false;
        path+=22;
        if (strspn(path,"0123456789abcdef")!=64 || path[64]!='/') return false;
        path+=65;
    } else if (!strncmp(path,"/media/",7)) path+=7;
    else if (*path=='/') path++;
    else return false;
    const char *ext=strrchr(path,'.');
    return component(path,strlen(path)) && ext &&
        (!strcasecmp(ext,".jpg") || !strcasecmp(ext,".jpeg") || !strcasecmp(ext,".mp4"));
}

template<class Emit>
bool listMedia(const char *root, const char *path, unsigned depth, Emit &emit) {
    char full[384];
    if (snprintf(full,sizeof(full),"%s%s",root,path)>=(int)sizeof(full)) return false;
    DIR *dir=opendir(full);
    if (!dir) return errno==ENOENT;
    bool ok=true;
    while (ok) {
        errno=0;
        dirent *entry=readdir(dir);
        if (!entry) { ok=errno==0; break; }
        const char *name=entry->d_name;
        size_t n=strlen(name);
        if (!component(name,n)) continue;
        char child[320];
        if (snprintf(child,sizeof(child),"%s/%s",path,name)>=(int)sizeof(child)) continue;
        if (depth==2 && n==16 && !strncmp(name,"ESP-",4) &&
            strspn(name+4,"0123456789abcdefABCDEF")==12) {
            strcat(child,"/captures");
            ok=listMedia(root,child,1,emit);
        } else if (depth==1 && n==64 && strspn(name,"0123456789abcdef")==64) {
            ok=listMedia(root,child,0,emit);
        } else if (!depth && mediaPath(child)) {
            struct stat info;
            if (snprintf(full,sizeof(full),"%s%s",root,child)>=(int)sizeof(full) || stat(full,&info)) ok=false;
            else if (S_ISREG(info.st_mode) && info.st_size>0) ok=emit(child);
        }
    }
    return closedir(dir)==0 && ok;
}
