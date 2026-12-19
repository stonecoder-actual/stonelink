#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
// Hardware-independent bench protocol, not a production file upload service.
// Explicit byte encoding, <=222 bytes/frame, stop-and-wait ACK of next offset.
#define RADIO_BENCH_PAYLOAD 200
#define RADIO_BENCH_FRAME_MAX 222
enum { RADIO_START=1,RADIO_DATA=2,RADIO_END=3,RADIO_ACK=4 };
typedef struct {
    uint8_t type;
    uint32_t session,offset,total;
    uint16_t length;
    uint8_t payload[RADIO_BENCH_PAYLOAD];
} radio_bench_packet_t;
typedef struct {
    bool active,complete;
    uint32_t session,total,received,raw_crc,duplicates;
} radio_bench_receiver_t;
uint32_t radio_bench_crc(uint32_t raw,const void *data,size_t length);
size_t radio_bench_encode(const radio_bench_packet_t *packet,uint8_t *out,size_t capacity);
bool radio_bench_decode(const uint8_t *frame,size_t length,radio_bench_packet_t *packet);
// On accepted START/DATA/END, produces an ACK. END is acknowledged only after
// all bytes and the end-to-end CRC match. Duplicate DATA/END can be ACKed again.
// Explicit reset (zero the receiver) is needed to discard an unfinished session.
bool radio_bench_receive(radio_bench_receiver_t *receiver,const radio_bench_packet_t *packet,radio_bench_packet_t *ack);
void radio_bench_crc_payload(radio_bench_packet_t *packet,uint32_t crc);
bool radio_bench_ack_matches(const radio_bench_packet_t *sent,const radio_bench_packet_t *ack);
