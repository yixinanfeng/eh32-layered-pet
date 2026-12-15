#include <stdlib.h>
#include <inttypes.h>
#include "sdkconfig.h"
#include "esp_heap_caps.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "board.h"
#include "director.h"
#ifdef CONFIG_EH32_HERMES
#include "hermes.h"
#ifdef CONFIG_EH32_CORE
#include "core.h"
#else
#include <unistd.h>
#include <fcntl.h>
#endif
#endif

enum { ROWS=EH_STRIP, WORDS=EH_W*ROWS };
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
static uint16_t *history;
static unsigned transferred,windows;
static int64_t paint(unsigned from,unsigned clip,uint32_t ms,int speech){
    int64_t t=esp_timer_get_time(),cpu=0;
    if(clip>=EH_LOOK && clip<=EH_ASLEEP && from==clip){
        if(eh_idle((clip-EH_LOOK)*EH_MS+ms,EH_ALL))abort();
    }else if(eh_transition(from,clip,ms,EH_ALL,speech,ms))abort();
    eh_refresh_begin(history);
    int sent=0;
    for(unsigned band=0;band<EH_BANDS;band++){
        // Reuse the other DMA buffer while the last actual transfer is in flight.
        uint16_t *dst=buf[sent&1];
        EHRect rect;
        int rc=eh_patch(dst,band,&rect);
        if(rc<0)abort();
        if(!rc)continue;
        int count=rect.w*rect.h;
        transferred+=count;windows++;
        if(panel&&swap)for(int i=0;i<count;i++)dst[i]=__builtin_bswap16(dst[i]);
        cpu+=esp_timer_get_time()-t;
        if(panel){
            if(sent)wait_dma();
            ESP_ERROR_CHECK(esp_lcd_panel_draw_bitmap(panel,rect.x,rect.y,
                            rect.x+rect.w,rect.y+rect.h,dst));
        }
        sent++;
        t=esp_timer_get_time();
    }
    cpu+=esp_timer_get_time()-t;
    if(panel&&sent)wait_dma();
    return cpu;
}
// Sample the original 25 Hz timeline at 15 Hz without accumulating rounding error.
enum { DISPLAY_FPS=15, DISPLAY_FRAMES=EH_MS*DISPLAY_FPS/1000 };
static int64_t display_slot(int64_t elapsed_us){
    return elapsed_us*DISPLAY_FPS/1000000;
}
static void wait_next_frame(int64_t origin,int64_t slot){
    int64_t deadline=origin+((slot+1)*1000000+DISPLAY_FPS-1)/DISPLAY_FPS;
    // A tick can wake us early. Recheck the clock before painting another frame.
    do {
        int64_t remaining=deadline-esp_timer_get_time();
        TickType_t ticks=remaining>0?remaining*configTICK_RATE_HZ/1000000:0;
        vTaskDelay(ticks?ticks:1);
    } while(esp_timer_get_time()<deadline);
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
    history=heap_caps_malloc(EH_W*EH_H*sizeof(*history),MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT);
    if(!history)ESP_LOGW(TAG,"No history buffer, sending full strips");
#ifdef CONFIG_EH32_HERMES
#ifdef CONFIG_EH32_CORE
    // The original app_main context remains the only Display/animation owner.
    const int64_t origin=esp_timer_get_time();
    EHCoreStartDetail detail;
    const esp_err_t core_rc=eh_core_start_ex(origin,&detail);
    const bool local_idle=core_rc!=ESP_OK;
    EHRemoteTarget idle={.command=EH_REMOTE_IDLE};
    if(local_idle){
        // Enter idle once, using the same clock and visual state as !24.
        idle.changed=(uint32_t)((esp_timer_get_time()-origin)/1000);
        ESP_LOGE(TAG,"LOCAL_IDLE stage=%s err=%d (%s) errno=%d restore_errno=%d",
                 detail.stage,(int)core_rc,esp_err_to_name(core_rc),detail.sys_errno,detail.restore_errno);
    }else if(eh_core_post_probe(1)!=ESP_OK){
        // A diagnostic probe is not a prerequisite for presenting frames.
        ESP_LOGW(TAG,"Core startup probe not queued");
    }
    EHRemoteVisual visual=eh_remote_visual_init();
    for(;;){
        const int64_t start=esp_timer_get_time();
        const EHRemoteTarget target=local_idle?idle:eh_core_snapshot();
        // A newer target may have been published after 'start'; sample the
        // animation clock after taking the snapshot, but schedule from start.
        const uint32_t now=(uint32_t)((esp_timer_get_time()-origin)/1000);
        uint32_t elapsed=eh_remote_visual_step(&visual,&target,now);
        paint(elapsed<EH_BLEND_MS?visual.from:visual.clip,visual.clip,elapsed%EH_MS,EH_SILENT);
        wait_next_frame(origin,display_slot(start-origin));
    }
#else
    int flags=fcntl(STDIN_FILENO,F_GETFL,0);
    if(flags<0 || fcntl(STDIN_FILENO,F_SETFL,flags|O_NONBLOCK)<0){
        ESP_LOGE(TAG,"Hermes needs a nonblocking UART console");return;
    }
    EHRemote remote=eh_remote_init();
    int64_t origin=esp_timer_get_time();
    for(;;){
        int64_t start=esp_timer_get_time();
        uint32_t now=(start-origin)/1000;
        unsigned char bytes[64];
        int n=read(STDIN_FILENO,bytes,sizeof bytes);
        for(int i=0;i<n;i++)eh_remote_byte(&remote,bytes[i],now);
        uint32_t elapsed=eh_remote_step(&remote,now);
        paint(elapsed<EH_BLEND_MS?remote.from:remote.clip,remote.clip,elapsed%EH_MS,EH_SILENT);
        wait_next_frame(origin,display_slot(start-origin));
    }
#endif
#else
    unsigned from=EH_NEUTRAL,clip=EH_NEUTRAL; int speech=EH_SCRIPTED;
    for(;;){
        int64_t start=esp_timer_get_time(),sum=0,cpu=0,peak=0;
        int frames=0,over=0;transferred=windows=0;
        for(;;){
            int64_t now=esp_timer_get_time(),slot=display_slot(now-start);
            if(slot>=DISPLAY_FRAMES)break;
            cpu+=paint(clip>=EH_LOOK&&clip<=EH_ASLEEP?clip:from,clip,slot*1000/DISPLAY_FPS,speech);
            const int64_t elapsed=esp_timer_get_time()-now;
            frames++;sum+=elapsed;
            if(elapsed>peak)peak=elapsed;
            if(elapsed*DISPLAY_FPS>1000000)over++;
            wait_next_frame(start,slot);
        }
        if(frames>0)ESP_LOGI(TAG,"id=%u speak=%d frames=%d/%d render_us=%d total_us=%d peak_us=%d over_budget=%d",
          clip,speech==EH_SCRIPTED,frames,DISPLAY_FRAMES,(int)(cpu/frames),(int)(sum/frames),(int)peak,over);
        ESP_LOGI(TAG,"pixels=%u windows=%u",transferred,windows);
        from=clip;
        if(speech==EH_SCRIPTED)speech=EH_SILENT;
        else{clip=(clip+1)%eh_count();speech=clip>=EH_LISTEN?EH_SILENT:EH_SCRIPTED;}
    }
#endif
}
