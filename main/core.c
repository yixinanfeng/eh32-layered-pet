#include "core.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

enum {
    QUEUE_LEN=32, STACK_BYTES=4096, NOTIFY_QUEUE=1,
    POLL_MS=20, SERIAL_BYTES=64, MAX_BATCH=4, BATCH_US=1000
};

// One ordinary request type for now: capture a diagnostic sample without
// touching the expression, heartbeat or wire protocol.
typedef struct {
    int64_t posted_us;
    uint32_t token, version, command, seen_ms;
} Probe;
_Static_assert(sizeof(Probe)==24,"Core queue slot size");
static uint8_t queue_data[QUEUE_LEN*sizeof(Probe)];
static StaticQueue_t queue_control;
static QueueHandle_t queue;
static StaticTask_t task_control;
static StackType_t stack[STACK_BYTES/sizeof(StackType_t)] __attribute__((aligned(16)));
static int64_t origin;

// Protect only shared values, never drivers, FreeRTOS calls or rendering.
static portMUX_TYPE lock=portMUX_INITIALIZER_UNLOCKED;
static TaskHandle_t task;
static EHRemoteTarget target={.command=EH_NEUTRAL};
static bool unread;
static EHCoreStats stats;

EHRemoteTarget eh_core_snapshot(void){
    portENTER_CRITICAL(&lock);
    EHRemoteTarget result=target;
    unread=false;
    portEXIT_CRITICAL(&lock);
    return result;
}

EHCoreStats eh_core_stats(void){
    portENTER_CRITICAL(&lock);
    EHCoreStats result=stats;
    portEXIT_CRITICAL(&lock);
    return result;
}

esp_err_t eh_core_post_probe(uint32_t token){
    portENTER_CRITICAL(&lock);
    TaskHandle_t receiver=task;
    Probe p={.token=token,.version=target.version,.command=target.command,.seen_ms=stats.seen_ms};
    portEXIT_CRITICAL(&lock);
    if(!receiver)return ESP_ERR_INVALID_STATE;
    p.posted_us=esp_timer_get_time();
    if(xQueueSend(queue,&p,0)!=pdTRUE){
        portENTER_CRITICAL(&lock);
        stats.busy++;
        portEXIT_CRITICAL(&lock);
        return ESP_ERR_TIMEOUT;
    }
    // Queue first. Notification bits can coalesce; the queue is authoritative.
    xTaskNotify(receiver,NOTIFY_QUEUE,eSetBits);
    return ESP_OK;
}

static void dispatch(void){
    Probe p;
    int64_t start=esp_timer_get_time();
    for(int i=0;i<MAX_BATCH && xQueueReceive(queue,&p,0)==pdTRUE;i++){
        int64_t now=esp_timer_get_time();
        portENTER_CRITICAL(&lock);
        stats.processed++;
        stats.last_token=p.token;
        stats.post_version=p.version;
        stats.post_command=p.command;
        stats.post_seen_ms=p.seen_ms;
        stats.last_latency_us=now-p.posted_us;
        portEXIT_CRITICAL(&lock);
        if(esp_timer_get_time()-start>=BATCH_US)break;
    }
}

// One bounded batch; complete valid frames at the timeout boundary win.
// Return the time to the next poll or inactivity deadline, whichever is first.
static uint32_t poll_serial(EHRemoteLogic *logic,uint32_t now){
    unsigned char bytes[SERIAL_BYTES];
    ssize_t n=read(STDIN_FILENO,bytes,sizeof bytes);
    bool failed=n<0 && errno!=EAGAIN && errno!=EWOULDBLOCK && errno!=EINTR;
    for(ssize_t i=0;i<n;i++)eh_remote_logic_byte(logic,bytes[i],now);
    EHRemoteTarget next=eh_remote_logic_step(logic,now);

    portENTER_CRITICAL(&lock);
    if(failed)stats.read_errors++;
    stats.seen_ms=logic->seen;
    uint32_t delta=next.version-target.version;
    if(delta){
        stats.overwritten+=delta-(unread?0u:1u);
        target=next;
        unread=true;
    }
    portEXIT_CRITICAL(&lock);
    if(next.online || next.command!=EH_REMOTE_IDLE){
        uint32_t left=EH_REMOTE_TIMEOUT_MS-(now-logic->seen);
        if(left<POLL_MS)return left;
    }
    return POLL_MS;
}

static void core_task(void *arg){
    (void)arg;
    EHRemoteLogic logic=eh_remote_logic_init();
    int64_t next_ms=0;
    for(;;){
        int64_t now_ms=(esp_timer_get_time()-origin)/1000;
        if(now_ms>=next_ms)next_ms=now_ms+poll_serial(&logic,(uint32_t)now_ms);
        dispatch();
        if(uxQueueMessagesWaiting(queue)){
            // Bounded fairness under flood: don't starve lower priorities,
            // and don't wait for a second doorbell to drain the backlog.
            portENTER_CRITICAL(&lock);
            stats.yields++;
            portEXIT_CRITICAL(&lock);
            vTaskDelay(1);
            continue;
        }
        int64_t left=origin+next_ms*1000-esp_timer_get_time();
        if(left<=0)continue;
        TickType_t ticks=(left*configTICK_RATE_HZ+999999)/1000000;
        uint32_t bits;
        // No clearing on entry: a producer racing the empty check stays pending.
        xTaskNotifyWait(0,UINT32_MAX,&bits,ticks);
    }
}

esp_err_t eh_core_start_ex(int64_t origin_us,EHCoreStartDetail *detail){
    // Single startup caller. Publish the handle only after all storage is ready.
    if(!detail)return ESP_ERR_INVALID_ARG;
    *detail=(EHCoreStartDetail){.stage="already_started"};
    if(task)return ESP_ERR_INVALID_STATE;
    const int flags=fcntl(STDIN_FILENO,F_GETFL,0);
    if(flags<0){
        detail->stage="F_GETFL";
        detail->sys_errno=errno;
        return ESP_FAIL;
    }
    const bool change_flags=!(flags&O_NONBLOCK);
    if(change_flags && fcntl(STDIN_FILENO,F_SETFL,flags|O_NONBLOCK)<0){
        detail->stage="F_SETFL";
        detail->sys_errno=errno;
        return ESP_FAIL;
    }
    queue=xQueueCreateStatic(QUEUE_LEN,sizeof(Probe),queue_data,&queue_control);
    if(!queue){
        detail->stage="queue";
        goto restore;
    }
    // The new task can run immediately, before the create call returns.
    origin=origin_us;
    // ESP-IDF specifies the stack depth in bytes, not words.
    TaskHandle_t created=xTaskCreateStaticPinnedToCore(core_task,"eh_core",
        sizeof stack,NULL,9,stack,&task_control,0);
    if(!created){
        detail->stage="task";
        // No worker and no published producer. Storage stays statically owned.
        vQueueDelete(queue);
        queue=NULL;
        origin=0;
        goto restore;
    }
    portENTER_CRITICAL(&lock);
    task=created;
    portEXIT_CRITICAL(&lock);
    detail->stage=NULL;
    return ESP_OK;

restore:
    if(change_flags && fcntl(STDIN_FILENO,F_SETFL,flags)<0)detail->restore_errno=errno;
    return ESP_ERR_NO_MEM;
}
