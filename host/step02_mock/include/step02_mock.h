#pragma once
/* Minimal host model. This is not ESP-IDF, hardware or a scheduler benchmark. */
#include <assert.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
typedef int esp_err_t;
#define ESP_OK 0
#define ESP_FAIL (-1)
#define ESP_ERR_NO_MEM 0x101
#define ESP_ERR_INVALID_ARG 0x102
#define ESP_ERR_INVALID_STATE 0x103
#define ESP_ERR_TIMEOUT 0x107
#define configTICK_RATE_HZ 1000
#define configSUPPORT_STATIC_ALLOCATION 1
#define CONFIG_FREERTOS_HZ 1000
#define pdTRUE 1
#define pdFALSE 0
#define pdPASS 1
#define pdFAIL 0
#define portMAX_DELAY UINT32_MAX
#define pdMS_TO_TICKS(ms) ((TickType_t)(ms))
#define ESP_LOGI(tag,...) do{(void)(tag);printf(__VA_ARGS__);puts("");}while(0)
#define ESP_LOGW ESP_LOGI
#define ESP_LOGE ESP_LOGI
#define ESP_ERROR_CHECK(expr) assert((expr)==ESP_OK)
#define MALLOC_CAP_INTERNAL 1
#define MALLOC_CAP_DMA 2
#define MALLOC_CAP_SPIRAM 4
#define MALLOC_CAP_8BIT 8
typedef int BaseType_t;
typedef unsigned UBaseType_t;
typedef uint32_t TickType_t;
typedef uint8_t StackType_t;
typedef struct {int unused;} StaticTask_t;
typedef void *TaskHandle_t;
typedef struct {
    uint8_t *storage;
    unsigned cap,width,head,count;
} StaticQueue_t,*QueueHandle_t;
typedef struct { int locked; } portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED {0}
static inline void portENTER_CRITICAL(portMUX_TYPE *p){assert(!p->locked);p->locked=1;}
static inline void portEXIT_CRITICAL(portMUX_TYPE *p){assert(p->locked);p->locked=0;}
typedef void *SemaphoreHandle_t;
typedef void *esp_lcd_panel_io_handle_t;
typedef void *esp_lcd_panel_handle_t;
typedef struct { int unused; } esp_lcd_panel_io_event_data_t;
typedef bool (*MockLCDDone)(esp_lcd_panel_io_handle_t,esp_lcd_panel_io_event_data_t *,void *);
typedef struct { MockLCDDone on_color_trans_done; } esp_lcd_panel_io_callbacks_t;
typedef enum { eNoAction, eSetBits } eNotifyAction;
typedef void (*TaskFunction_t)(void *);
TaskHandle_t xTaskCreateStaticPinnedToCore(TaskFunction_t function,const char *name,
    uint32_t stack_bytes,void *arg,UBaseType_t priority,StackType_t *stack,
    StaticTask_t *task,BaseType_t core);
QueueHandle_t xQueueCreateStatic(UBaseType_t,UBaseType_t,uint8_t *,StaticQueue_t *);
void vQueueDelete(QueueHandle_t);
BaseType_t xQueueSend(QueueHandle_t,const void *,TickType_t);
BaseType_t xQueueReceive(QueueHandle_t,void *,TickType_t);
UBaseType_t uxQueueMessagesWaiting(QueueHandle_t);
BaseType_t xTaskNotify(TaskHandle_t,uint32_t,eNotifyAction);
BaseType_t xTaskNotifyWait(uint32_t,uint32_t,uint32_t *,TickType_t);
void vTaskDelay(TickType_t);
int64_t esp_timer_get_time(void);
int step02_fcntl(int,int,...);
ssize_t step02_read(int,void *,size_t);
static inline const char *esp_err_to_name(esp_err_t code){(void)code;return "mock";}
static inline void *heap_caps_malloc(size_t n,int caps){(void)caps;return malloc(n);}
static inline void xSemaphoreGiveFromISR(SemaphoreHandle_t s,BaseType_t *w){(void)s;*w=1;}
static inline SemaphoreHandle_t xSemaphoreCreateBinary(void){return (void*)1;}
static inline BaseType_t xSemaphoreTake(SemaphoreHandle_t s,TickType_t t){(void)s;(void)t;return 1;}
static inline int esp_lcd_panel_io_register_event_callbacks(esp_lcd_panel_io_handle_t s,
         const esp_lcd_panel_io_callbacks_t *cb,void *arg){(void)s;(void)cb;(void)arg;return ESP_OK;}
static inline int esp_lcd_panel_draw_bitmap(esp_lcd_panel_handle_t p,int x,int y,int x2,int y2,void *data){
    assert(p && data && x2>x && y2>y);return ESP_OK;
}
