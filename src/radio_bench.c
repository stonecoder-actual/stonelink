#include "radio_bench.h"
#include <string.h>
static void put32(uint8_t *p,uint32_t v) { for(unsigned i=0;i<4;i++) p[i]=v>>(24-8*i); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0]<<24 | (uint32_t)p[1]<<16 | (uint32_t)p[2]<<8 | p[3]; }
uint32_t radio_bench_crc(uint32_t raw,const void *data,size_t length) {
    const uint8_t *bytes=data;
    for(size_t i=0;i<length;i++) {
        raw^=bytes[i];
        for(unsigned bit=0;bit<8;bit++) raw=(raw>>1)^((raw&1)?0xedb88320u:0);
    }
    return raw;
}
static bool valid(const radio_bench_packet_t *p) {
    if(!p->session || p->offset>p->total || p->length>RADIO_BENCH_PAYLOAD) return false;
    if(p->type==RADIO_START) return !p->offset && !p->length;
    if(p->type==RADIO_DATA) return p->length && p->length<=p->total-p->offset;
    if(p->type==RADIO_END) return p->offset==p->total && p->length==4;
    if(p->type==RADIO_ACK) return p->length==1 && p->payload[0]>=RADIO_START && p->payload[0]<=RADIO_END;
    return false;
}
size_t radio_bench_encode(const radio_bench_packet_t *p,uint8_t *out,size_t capacity) {
    if(!valid(p) || capacity<(size_t)p->length+22) return 0;
    out[0]='S'; out[1]='L'; out[2]=1; out[3]=p->type;
    put32(out+4,p->session); put32(out+8,p->offset); put32(out+12,p->total);
    out[16]=p->length>>8; out[17]=p->length;
    memcpy(out+18,p->payload,p->length);
    put32(out+18+p->length,radio_bench_crc(UINT32_MAX,out,18+p->length)^UINT32_MAX);
    return p->length+22;
}
bool radio_bench_decode(const uint8_t *frame,size_t length,radio_bench_packet_t *p) {
    if(length<22 || length>RADIO_BENCH_FRAME_MAX || frame[0]!='S' || frame[1]!='L' || frame[2]!=1) return false;
    unsigned payload=(unsigned)frame[16]<<8 | frame[17];
    if(length!=payload+22 || (radio_bench_crc(UINT32_MAX,frame,length-4)^UINT32_MAX)!=get32(frame+length-4)) return false;
    memset(p,0,sizeof(*p)); p->type=frame[3]; p->session=get32(frame+4); p->offset=get32(frame+8); p->total=get32(frame+12);
    p->length=payload; memcpy(p->payload,frame+18,payload);
    return valid(p);
}
void radio_bench_crc_payload(radio_bench_packet_t *p,uint32_t crc) { p->length=4; put32(p->payload,crc); }
bool radio_bench_ack_matches(const radio_bench_packet_t *sent,const radio_bench_packet_t *ack) {
    return valid(sent) && valid(ack) && sent->type!=RADIO_ACK && ack->type==RADIO_ACK &&
        ack->session==sent->session && ack->total==sent->total && ack->payload[0]==sent->type &&
        ack->offset==sent->offset+(sent->type==RADIO_DATA?sent->length:0);
}
bool radio_bench_receive(radio_bench_receiver_t *r,const radio_bench_packet_t *p,radio_bench_packet_t *ack) {
    if(!valid(p) || p->type==RADIO_ACK) return false;
    if(p->type==RADIO_START) {
        if(r->active && (r->session!=p->session || r->total!=p->total)) return false;
        if(!r->active) { memset(r,0,sizeof(*r)); r->active=true; r->session=p->session; r->total=p->total; r->raw_crc=UINT32_MAX; }
    } else {
        if(!r->active || p->session!=r->session || p->total!=r->total) return false;
        if(p->type==RADIO_DATA) {
            if(p->offset>r->received) return false;
            if(p->offset<r->received) {
                if(p->length>r->received-p->offset) return false;
                r->duplicates++;
            } else {
                if(r->complete) return false;
                r->raw_crc=radio_bench_crc(r->raw_crc,p->payload,p->length); r->received+=p->length;
            }
        } else if(p->type==RADIO_END) {
            if(r->received!=r->total || get32(p->payload)!=(r->raw_crc^UINT32_MAX)) return false;
            r->complete=true;
        }
    }
    memset(ack,0,sizeof(*ack)); ack->type=RADIO_ACK; ack->session=r->session; ack->offset=r->received; ack->total=r->total;
    ack->length=1; ack->payload[0]=p->type;
    return true;
}
