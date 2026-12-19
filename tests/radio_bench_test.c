#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../src/radio_bench.c"
int main(void) {
    assert((radio_bench_crc(UINT32_MAX,"123456789",9)^UINT32_MAX)==0xcbf43926);
    radio_bench_receiver_t r={0}; radio_bench_packet_t p={.type=RADIO_START,.session=123,.total=10003},wire,ack;
    uint8_t frame[RADIO_BENCH_FRAME_MAX];
    size_t n=radio_bench_encode(&p,frame,sizeof(frame));
    assert(n==22 && radio_bench_decode(frame,n,&wire));
    assert(radio_bench_receive(&r,&wire,&ack) && ack.offset==0);
    assert(radio_bench_ack_matches(&wire,&ack));
    p.session++; assert(!radio_bench_receive(&r,&p,&ack)); p.session--;
    uint32_t raw=UINT32_MAX;
    for(uint32_t offset=0;offset<p.total;) {
        p.type=RADIO_DATA; p.offset=offset; p.length=p.total-offset<200?p.total-offset:200;
        for(unsigned i=0;i<p.length;i++) p.payload[i]=(offset+i)*31;
        raw=radio_bench_crc(raw,p.payload,p.length);
        n=radio_bench_encode(&p,frame,sizeof(frame)); assert(n==p.length+22);
        frame[18]^=1; assert(!radio_bench_decode(frame,n,&wire)); // corrupted radio payload
        frame[18]^=1; assert(!radio_bench_decode(frame,n-1,&wire)); // truncated
        assert(radio_bench_decode(frame,n,&wire));
        wire.offset++; assert(!radio_bench_receive(&r,&wire,&ack)); wire.offset--; // out of order
        assert(radio_bench_receive(&r,&wire,&ack) && ack.offset==offset+p.length);
        assert(radio_bench_receive(&r,&wire,&ack) && ack.offset==offset+p.length); // lost ACK, retry
        offset+=p.length;
    }
    assert(r.received==10003 && !r.complete && r.duplicates==51);
    p.type=RADIO_END; p.offset=p.total; radio_bench_crc_payload(&p,raw^UINT32_MAX^1);
    assert(!radio_bench_receive(&r,&p,&ack)); // wrong final CRC never reports success
    radio_bench_crc_payload(&p,raw^UINT32_MAX);
    assert(radio_bench_receive(&r,&p,&ack) && r.complete && ack.offset==p.total);
    assert(radio_bench_ack_matches(&p,&ack));
    ack.payload[0]=RADIO_DATA; assert(!radio_bench_ack_matches(&p,&ack)); // delayed last-DATA ACK cannot confirm END
    ack.payload[0]=RADIO_END; ack.session++; assert(!radio_bench_ack_matches(&p,&ack)); ack.session--;
    assert(radio_bench_receive(&r,&p,&ack)); // final ACK lost
    p.session++; assert(!radio_bench_receive(&r,&p,&ack));
    memset(&r,0,sizeof(r)); p=(radio_bench_packet_t){.type=RADIO_START,.session=1};
    assert(radio_bench_receive(&r,&p,&ack));
    p.type=RADIO_END; radio_bench_crc_payload(&p,0); assert(radio_bench_receive(&r,&p,&ack) && r.complete);
    p=(radio_bench_packet_t){.type=RADIO_DATA,.session=1,.offset=UINT32_MAX-1,.total=UINT32_MAX,.length=200};
    assert(!radio_bench_encode(&p,frame,sizeof(frame))); // never wrap offset+length
    for(size_t cut=0;cut<22;cut++) assert(!radio_bench_decode(frame,cut,&wire));
    puts("PASS radio bench framing, CRC, lost ACK/duplicates, out-of-order rejection and final integrity");
    return 0;
}
