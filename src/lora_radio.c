#include "lora_radio.h"
#include "radio_bench.h"
#include "sx126x.h"
#include "sx126x_hal.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "esp_timer.h"
#include "esp_random.h"
#include "esp_log.h"
#include <stdatomic.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <errno.h>
#include <inttypes.h>

// SPI2, separate from onboard SDMMC and native USB. Core1262 RF switch is
// external to SX1262: DIO2 is left disconnected; MCU drives both controls.
// 0.9.1: put SPI/BUSY/RESET on the opposite header. GPIO48 also feeds
// the onboard RGB LED on some boards; it is used only for slow reset pulses.
// IRQs are polled over SPI, so DIO1 does not need an ESP connection.
enum { PIN_CS=41,PIN_MOSI=1,PIN_CLK=42,PIN_MISO=2,PIN_BUSY=47,
       PIN_RESET=48,PIN_TXEN=17,PIN_RXEN=18 };
static const char *TAG="lora_radio";
static spi_device_handle_t spi;
static bool initialized;
static atomic_bool busy,cancel;
static QueueHandle_t jobs;
typedef struct { bool rx; uint32_t bytes; } bench_job_t;
static sx126x_mod_params_lora_t mod={.sf=SX126X_LORA_SF7,.bw=SX126X_LORA_BW_500,.cr=SX126X_LORA_CR_4_5,.ldro=0};
static sx126x_pkt_params_lora_t packet={.preamble_len_in_symb=8,.header_type=SX126X_LORA_PKT_EXPLICIT,.pld_len_in_bytes=255,.crc_is_on=true,.invert_iq_is_on=false};
static bool ready(void) {
    int64_t until=esp_timer_get_time()+1000000;
    while(gpio_get_level(PIN_BUSY)) {
        if(esp_timer_get_time()>until) return false;
        vTaskDelay(1);
    }
    return true;
}
static sx126x_hal_status_t exchange(const uint8_t *command,uint16_t command_length,uint8_t *data,uint16_t length,bool read) {
    if(!spi || command_length+length>272 || !ready()) return SX126X_HAL_STATUS_ERROR;
    uint8_t tx[272]={0},rx[272]={0}; memcpy(tx,command,command_length);
    if(!read && length) memcpy(tx+command_length,data,length);
    spi_transaction_t t={.length=(command_length+length)*8,.tx_buffer=tx,.rx_buffer=read?rx:NULL};
    if(spi_device_polling_transmit(spi,&t)!=ESP_OK) return SX126X_HAL_STATUS_ERROR;
    if(read && length) memcpy(data,rx+command_length,length);
    return SX126X_HAL_STATUS_OK;
}
sx126x_hal_status_t sx126x_hal_write(const void *context,const uint8_t *command,uint16_t command_length,const uint8_t *data,uint16_t length) {
    (void)context; return exchange(command,command_length,(uint8_t *)data,length,false);
}
sx126x_hal_status_t sx126x_hal_read(const void *context,const uint8_t *command,uint16_t command_length,uint8_t *data,uint16_t length) {
    (void)context; return exchange(command,command_length,data,length,true);
}
sx126x_hal_status_t sx126x_hal_reset(const void *context) {
    (void)context; gpio_set_level(PIN_RESET,0); vTaskDelay(pdMS_TO_TICKS(10));
    gpio_set_level(PIN_RESET,1); vTaskDelay(pdMS_TO_TICKS(20));
    return ready()?SX126X_HAL_STATUS_OK:SX126X_HAL_STATUS_ERROR;
}
sx126x_hal_status_t sx126x_hal_wakeup(const void *context) {
    (void)context;
    uint8_t command[2]={0xc0,0}; return exchange(command,sizeof(command),NULL,0,false);
}
static void rf_switch(bool tx,bool rx) {
    gpio_set_level(PIN_TXEN,0); gpio_set_level(PIN_RXEN,0);
    gpio_set_level(PIN_TXEN,tx); gpio_set_level(PIN_RXEN,rx);
}
static bool receive_start(void) {
    if(sx126x_set_standby(NULL,SX126X_STANDBY_CFG_RC)!=SX126X_STATUS_OK) return false;
    rf_switch(false,true); packet.pld_len_in_bytes=255;
    return sx126x_set_lora_pkt_params(NULL,&packet)==SX126X_STATUS_OK &&
        sx126x_clear_irq_status(NULL,SX126X_IRQ_ALL)==SX126X_STATUS_OK &&
        sx126x_set_rx_with_timeout_in_rtc_step(NULL,0xffffff)==SX126X_STATUS_OK;
}
// Returns 1 for a valid radio frame, 0 for no packet/CRC error, -1 for bus error.
static int receive_poll(uint8_t *frame,size_t *length,int *rssi,int *snr) {
    sx126x_irq_mask_t irq;
    if(sx126x_get_irq_status(NULL,&irq)!=SX126X_STATUS_OK) return -1;
    if(!irq) return 0;
    if(sx126x_clear_irq_status(NULL,irq)!=SX126X_STATUS_OK) return -1;
    if(irq&(SX126X_IRQ_CRC_ERROR|SX126X_IRQ_HEADER_ERROR)) return 0;
    if(!(irq&SX126X_IRQ_RX_DONE)) return 0;
    sx126x_rx_buffer_status_t buffer; sx126x_pkt_status_lora_t status;
    if(sx126x_get_rx_buffer_status(NULL,&buffer)!=SX126X_STATUS_OK || buffer.pld_len_in_bytes>RADIO_BENCH_FRAME_MAX) return 0;
    if(sx126x_read_buffer(NULL,buffer.buffer_start_pointer,frame,buffer.pld_len_in_bytes)!=SX126X_STATUS_OK ||
       sx126x_get_lora_pkt_status(NULL,&status)!=SX126X_STATUS_OK) return -1;
    *length=buffer.pld_len_in_bytes; *rssi=status.rssi_pkt_in_dbm; *snr=status.snr_pkt_in_db;
    return 1;
}
static bool transmit(const radio_bench_packet_t *p) {
    uint8_t frame[RADIO_BENCH_FRAME_MAX]; size_t length=radio_bench_encode(p,frame,sizeof(frame));
    if(!length || sx126x_set_standby(NULL,SX126X_STANDBY_CFG_RC)!=SX126X_STATUS_OK) return false;
    rf_switch(true,false); packet.pld_len_in_bytes=length;
    if(sx126x_set_lora_pkt_params(NULL,&packet)!=SX126X_STATUS_OK || sx126x_clear_irq_status(NULL,SX126X_IRQ_ALL)!=SX126X_STATUS_OK ||
       sx126x_write_buffer(NULL,0,frame,length)!=SX126X_STATUS_OK || sx126x_set_tx(NULL,20000)!=SX126X_STATUS_OK) return false;
    int64_t until=esp_timer_get_time()+21000000;
    while(!cancel && esp_timer_get_time()<until) {
        sx126x_irq_mask_t irq;
        if(sx126x_get_irq_status(NULL,&irq)!=SX126X_STATUS_OK || (irq&SX126X_IRQ_TIMEOUT)) return false;
        if(irq&SX126X_IRQ_TX_DONE) return true;
        vTaskDelay(1);
    }
    return false;
}
static bool acknowledged(const radio_bench_packet_t *p,uint32_t *retries) {
    for(unsigned attempt=0;attempt<5 && !cancel;attempt++) {
        if(attempt) (*retries)++;
        if(!transmit(p) || !receive_start()) return false;
        packet.pld_len_in_bytes=23;
        uint32_t ack_ms=sx126x_get_lora_time_on_air_in_ms(&packet,&mod)+1500;
        int64_t until=esp_timer_get_time()+(int64_t)ack_ms*1000;
        while(!cancel && esp_timer_get_time()<until) {
            uint8_t frame[RADIO_BENCH_FRAME_MAX]; size_t length; int rssi,snr; radio_bench_packet_t ack;
            int received=receive_poll(frame,&length,&rssi,&snr);
            if(received<0) return false;
            if(received && radio_bench_decode(frame,length,&ack) && radio_bench_ack_matches(p,&ack)) return true;
            vTaskDelay(1);
        }
    }
    return false;
}
static void send_benchmark(uint32_t bytes) {
    radio_bench_packet_t p={.type=RADIO_START,.session=esp_random()|1,.total=bytes};
    uint32_t retries=0,raw=UINT32_MAX,delivered=0; int64_t start=esp_timer_get_time(),reported=start;
    ESP_LOGI(TAG,"LORA BENCH START session=%08" PRIx32 " bytes=%" PRIu32 " payload=200 SF=%u BW_kHz=%lu; synthetic data, not media",
        p.session,bytes,mod.sf,(unsigned long)sx126x_get_lora_bw_in_hz(mod.bw)/1000);
    bool ok=acknowledged(&p,&retries);
    for(uint32_t offset=0;ok && offset<bytes && !cancel;) {
        p.type=RADIO_DATA; p.offset=offset; p.length=bytes-offset<200?bytes-offset:200;
        for(unsigned i=0;i<p.length;i++) p.payload[i]=(offset+i)*31;
        raw=radio_bench_crc(raw,p.payload,p.length);
        ok=acknowledged(&p,&retries);
        if(ok) { offset+=p.length; delivered=offset; }
        if(esp_timer_get_time()-reported>=5000000) {
            ESP_LOGI(TAG,"LORA BENCH progress bytes=%" PRIu32 "/%" PRIu32 " retries=%" PRIu32,delivered,bytes,retries);
            reported=esp_timer_get_time();
        }
    }
    if(ok && !cancel) { p.type=RADIO_END; p.offset=bytes; radio_bench_crc_payload(&p,raw^UINT32_MAX); ok=acknowledged(&p,&retries); }
    int64_t elapsed=esp_timer_get_time()-start;
    ESP_LOGI(TAG,"LORA BENCH TX result=%s bytes=%" PRIu32 "/%" PRIu32 " retries=%" PRIu32 " elapsed_ms=%lld useful_kbps=%.3f; SUCCESS requires final CRC ACK",
        ok&&!cancel?"SUCCESS":"FAILED",delivered,bytes,retries,(long long)(elapsed/1000),elapsed>0?(double)delivered*8000/elapsed:0.0);
}
static void receive_benchmark(void) {
    radio_bench_receiver_t receiver={0}; int64_t start=0,last=0; bool announced=false;
    if(!receive_start()) { ESP_LOGE(TAG,"LORA RX setup failed"); return; }
    ESP_LOGI(TAG,"LORA RX listening; synthetic checksum benchmark only; no files stored; LORA OFF stops");
    while(!cancel) {
        uint8_t frame[RADIO_BENCH_FRAME_MAX]; size_t length; int rssi,snr; radio_bench_packet_t p,ack;
        int result=receive_poll(frame,&length,&rssi,&snr);
        if(result<0) { ESP_LOGE(TAG,"LORA RX SPI error"); break; }
        if(result && radio_bench_decode(frame,length,&p) && p.type!=RADIO_ACK) {
            if(p.type==RADIO_START && receiver.complete && p.session!=receiver.session) { memset(&receiver,0,sizeof(receiver)); announced=false; }
            bool was_active=receiver.active;
            if(radio_bench_receive(&receiver,&p,&ack)) {
                if(!was_active) start=esp_timer_get_time();
                last=esp_timer_get_time();
                // Let the sender finish its TX_DONE polling and arm its receiver.
                vTaskDelay(pdMS_TO_TICKS(30));
                if(!transmit(&ack) || !receive_start()) { ESP_LOGE(TAG,"LORA RX ACK failed"); break; }
                if(receiver.complete && !announced) {
                    int64_t elapsed=esp_timer_get_time()-start; announced=true;
                    ESP_LOGI(TAG,"LORA BENCH RX result=SUCCESS bytes=%" PRIu32 " CRC32=%08" PRIx32 " duplicates=%" PRIu32
                        " elapsed_ms=%lld useful_kbps=%.3f RSSI=%d SNR=%d; verified in RAM, NOT saved to SD",
                        receiver.received,receiver.raw_crc^UINT32_MAX,receiver.duplicates,(long long)(elapsed/1000),
                        elapsed>0?(double)receiver.received*8000/elapsed:0.0,rssi,snr);
                }
            }
        }
        if(receiver.active && !receiver.complete && esp_timer_get_time()-last>60000000) {
            ESP_LOGW(TAG,"LORA RX abandoned incomplete session bytes=%" PRIu32 "/%" PRIu32,receiver.received,receiver.total);
            memset(&receiver,0,sizeof(receiver)); announced=false;
        }
        vTaskDelay(1);
    }
}
static void worker(void *arg) {
    (void)arg; bench_job_t job;
    for(;;) if(xQueueReceive(jobs,&job,portMAX_DELAY)==pdTRUE) {
        if(job.rx) receive_benchmark(); else send_benchmark(job.bytes);
        sx126x_set_standby(NULL,SX126X_STANDBY_CFG_RC); rf_switch(false,false); busy=false;
    }
}
static bool init_radio(unsigned tcxo) {
    if(busy) return false;
    if(!spi) {
        gpio_config_t input={.pin_bit_mask=(1ULL<<PIN_BUSY),.mode=GPIO_MODE_INPUT};
        gpio_config_t output={.pin_bit_mask=(1ULL<<PIN_RESET)|(1ULL<<PIN_TXEN)|(1ULL<<PIN_RXEN),.mode=GPIO_MODE_OUTPUT};
        if(gpio_config(&input)!=ESP_OK || gpio_config(&output)!=ESP_OK) return false;
        rf_switch(false,false); gpio_set_level(PIN_RESET,1);
        spi_bus_config_t bus={.mosi_io_num=PIN_MOSI,.miso_io_num=PIN_MISO,.sclk_io_num=PIN_CLK,.quadwp_io_num=-1,.quadhd_io_num=-1,.max_transfer_sz=272};
        spi_device_interface_config_t device={.clock_speed_hz=1000000,.mode=0,.spics_io_num=PIN_CS,.queue_size=1};
        if(spi_bus_initialize(SPI2_HOST,&bus,SPI_DMA_CH_AUTO)!=ESP_OK) return false;
        if(spi_bus_add_device(SPI2_HOST,&device,&spi)!=ESP_OK) { spi_bus_free(SPI2_HOST); return false; }
    }
    initialized=false;
    sx126x_pa_cfg_params_t pa={.pa_duty_cycle=0x02,.hp_max=0x02,.device_sel=0,.pa_lut=1};
    sx126x_chip_status_t status;
    if(sx126x_reset(NULL)!=SX126X_STATUS_OK || sx126x_set_standby(NULL,SX126X_STANDBY_CFG_RC)!=SX126X_STATUS_OK ||
       sx126x_get_status(NULL,&status)!=SX126X_STATUS_OK || status.chip_mode!=SX126X_CHIP_MODE_STBY_RC) return false;
    sx126x_tcxo_ctrl_voltages_t voltage=tcxo==17?SX126X_TCXO_CTRL_1_7V:tcxo==18?SX126X_TCXO_CTRL_1_8V:SX126X_TCXO_CTRL_3_3V;
    if(sx126x_set_dio3_as_tcxo_ctrl(NULL,voltage,640)!=SX126X_STATUS_OK ||
       sx126x_cal(NULL,SX126X_CAL_ALL)!=SX126X_STATUS_OK || sx126x_cal_img(NULL,0xe1,0xe9)!=SX126X_STATUS_OK ||
       sx126x_set_reg_mode(NULL,SX126X_REG_MODE_LDO)!=SX126X_STATUS_OK || sx126x_set_dio2_as_rf_sw_ctrl(NULL,false)!=SX126X_STATUS_OK ||
       sx126x_set_pkt_type(NULL,SX126X_PKT_TYPE_LORA)!=SX126X_STATUS_OK || sx126x_set_rf_freq(NULL,915000000)!=SX126X_STATUS_OK ||
       sx126x_set_pa_cfg(NULL,&pa)!=SX126X_STATUS_OK || sx126x_set_tx_params(NULL,14,SX126X_RAMP_200_US)!=SX126X_STATUS_OK ||
       sx126x_set_buffer_base_address(NULL,0,0)!=SX126X_STATUS_OK || sx126x_set_lora_mod_params(NULL,&mod)!=SX126X_STATUS_OK ||
       sx126x_set_lora_sync_word(NULL,0x12)!=SX126X_STATUS_OK ||
       sx126x_set_dio_irq_params(NULL,SX126X_IRQ_ALL,SX126X_IRQ_ALL,0,0)!=SX126X_STATUS_OK) return false;
    sx126x_errors_mask_t errors;
    if(sx126x_get_device_errors(NULL,&errors)!=SX126X_STATUS_OK || errors) { ESP_LOGE(TAG,"Radio calibration/oscillator failed"); return false; }
    if(!jobs) {
        jobs=xQueueCreate(1,sizeof(bench_job_t)); if(!jobs) return false;
        if(xTaskCreate(worker,"lora_bench",6144,NULL,3,NULL)!=pdPASS) { vQueueDelete(jobs); jobs=NULL; return false; }
    }
    initialized=true;
    ESP_LOGI(TAG,"LORA INIT Core1262-HF 915MHz SF=%u BW=500kHz CR=4/5 power=14dBm TCXO=%u.%uV TXEN=17 RXEN=18; bench only",
        mod.sf,tcxo/10,tcxo%10);
    return true;
}
void lora_radio_command(const char *args) {
    if(!args || !*args || !strcasecmp(args,"STATUS")) { ESP_LOGI(TAG,"LORA initialized=%d busy=%d; INIT / RX / BENCH bytes / OFF",initialized,busy); return; }
    if(!strcasecmp(args,"OFF")) { cancel=true; ESP_LOGI(TAG,"LORA stop requested; worker will return to standby"); return; }
    if(busy) { ESP_LOGW(TAG,"LORA busy; use LORA OFF and wait before another operation"); return; }
    if(!strcasecmp(args,"INIT") || !strcasecmp(args,"INIT TCXO17") || !strcasecmp(args,"INIT TCXO18") || !strcasecmp(args,"INIT TCXO33")) {
        unsigned tcxo=!strcasecmp(args,"INIT TCXO18")?18:!strcasecmp(args,"INIT TCXO33")?33:17;
        if(!init_radio(tcxo)) ESP_LOGE(TAG,"LORA INIT failed; check 3.3V, BUSY, SPI and oscillator configuration");
        return;
    }
    if(!initialized) { ESP_LOGW(TAG,"Use LORA INIT with the documented Core1262-HF wiring"); return; }
    bench_job_t job={0};
    if(!strcasecmp(args,"RX")) job.rx=true;
    else if(!strncasecmp(args,"BENCH ",6)) {
        char *end; errno=0; unsigned long n=strtoul(args+6,&end,10);
        if(errno || end==args+6 || *end || n<1 || n>1000000) { ESP_LOGW(TAG,"LORA BENCH accepts 1..1000000 payload bytes"); return; }
        job.bytes=n;
    } else { ESP_LOGI(TAG,"LORA INIT | RX | BENCH bytes | OFF | STATUS"); return; }
    cancel=false; busy=true;
    if(xQueueSend(jobs,&job,0)!=pdTRUE) { busy=false; ESP_LOGE(TAG,"Radio queue unavailable"); }
}
