#include <stdlib.h>
#include <inttypes.h>
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "board.h"
#include "eh.h"

enum { ROWS=20, WORDS=EH_W*ROWS };
static const char *TAG="EH32";
static SemaphoreHandle_t done;
static esp_lcd_panel_handle_t panel;
static uint16_t *buf[2];
static bool swap;
static bool on_done(esp_lcd_panel_io_handle_t io,esp_lcd_panel_io_event_data_t *event,void *arg){
    (void)io;(void)event;
    BaseType_t wake=pdFALSE;
    xSemaphoreGiveFromISR((SemaphoreHandle_t)arg,&wake);
    return wake==pdTRUE;
}
static void wait_dma(void){
    if(xSemaphoreTake(done,pdMS_TO_TICKS(1000))!=pdTRUE){
        ESP_LOGE(TAG,"LCD timeout: verify IO callback and bus transfer limit");
        abort();
    }
}
static int64_t paint(int clip,uint32_t ms,int speech){
    int64_t t=esp_timer_get_time(),cpu=0;
    if(eh_compose(clip,ms,EH_ALL,speech))abort();
    for(int y=0;y<EH_H;y+=ROWS){
        uint16_t *dst=buf[(y/ROWS)&1];
        if(eh_rows(dst,y,ROWS))abort();
        if(panel&&swap)for(int i=0;i<WORDS;i++)dst[i]=__builtin_bswap16(dst[i]);
        cpu+=esp_timer_get_time()-t;
        if(panel){
            // The previous strip can be in flight while the next one is composed.
            if(y)wait_dma();
            ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel,0,y,EH_W,y+ROWS,dst));
        }
        t=esp_timer_get_time();
    }
    if(panel)wait_dma();
    return cpu;
}
void app_main(void){
    void *cache=heap_caps_malloc(eh_cache(),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!cache||eh_init(cache,eh_cache())){
        ESP_LOGE(TAG,"PSRAM unavailable or invalid asset pack");return;
    }
    esp_lcd_panel_io_handle_t io=NULL;
    ESP_ERROR_CHECK(eh_board_init(&panel,&io,&swap));
    if((panel!=NULL)!=(io!=NULL))abort();
    for(int i=0;i<2;i++){
        buf[i]=heap_caps_malloc(WORDS*2,MALLOC_CAP_DMA|MALLOC_CAP_INTERNAL);
        if(!buf[i])abort();
    }
    if(panel){
        done=xSemaphoreCreateBinary();
        if(!done)abort();
        esp_lcd_panel_io_callbacks_t cb={.on_color_trans_done=on_done};
        ESP_ERROR_CHECK(esp_lcd_panel_io_register_event_callbacks(io,&cb,done));
    }
    ESP_LOGI(TAG,"%s: pack=%u cache=%u bytes",panel?"LCD":"CPU ONLY",(unsigned)eh_bytes(),(unsigned)eh_cache());
    unsigned clip=EH_NEUTRAL; int speech=EH_SCRIPTED;
    for(;;){
        int64_t start=esp_timer_get_time(),sum=0,cpu=0,peak=0;
        int frames=0,over=0;
        for(;;){
            int64_t now=esp_timer_get_time(),slot=(now-start)/40000;
            if(slot>=EH_FRAMES)break;
            cpu+=paint(clip,slot*40,speech);
            const int64_t elapsed=esp_timer_get_time()-now;
            frames++;sum+=elapsed;
            if(elapsed>peak)peak=elapsed;
            if(elapsed>40000)over++;
            // Use a monotonic clock. Skip overdue slots instead of delaying the whole loop.
            int64_t remain=start+(slot+1)*40000-esp_timer_get_time();
            TickType_t ticks=remain>0?pdMS_TO_TICKS((remain+999)/1000):0;
            vTaskDelay(ticks?ticks:1);
        }
        if(frames>0)ESP_LOGI(TAG,"id=%u speak=%d frames=%d/120 render_us=%d total_us=%d peak_us=%d over40=%d",
          clip,speech==EH_SCRIPTED,frames,(int)(cpu/frames),(int)(sum/frames),(int)peak,over);
        if(speech==EH_SCRIPTED)speech=EH_SILENT;
        else{speech=EH_SCRIPTED;clip=(clip+1)%eh_count();}
    }
}
