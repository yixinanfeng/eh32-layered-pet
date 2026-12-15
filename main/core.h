#pragma once
#include <stdint.h>
#include "esp_err.h"
#include "hermes.h"

typedef struct {
    const char *stage; // failed operation, NULL on success
    int sys_errno, restore_errno; // fcntl errors, separate from esp_err_t
} EHCoreStartDetail;

// Task context only. app_main starts once, using the Display clock origin.
// Core becomes the sole stdin reader; producers may post after ESP_OK.
// Caller owns the diagnostic; no shared error slot or startup retry loop.
esp_err_t eh_core_start_ex(int64_t origin_us,EHCoreStartDetail *detail);
static inline esp_err_t eh_core_start(int64_t origin_us){
    EHCoreStartDetail detail;
    return eh_core_start_ex(origin_us,&detail);
}

// Display only: consume the latest target by value, then sample the frame time.
EHRemoteTarget eh_core_snapshot(void);

// Ordinary diagnostic request. ESP_OK = queued, ESP_ERR_TIMEOUT = busy
// (zero wait), ESP_ERR_INVALID_STATE = not started. No serial reply.
esp_err_t eh_core_post_probe(uint32_t token);

typedef struct {
    uint32_t processed, busy, yields, read_errors;
    uint32_t overwritten; // target revisions superseded before a Display read
    uint32_t seen_ms;     // last valid serial frame relative to origin
    // Most recently processed probe and its state at post time. Not an ACK queue.
    uint32_t last_token, post_version, post_command, post_seen_ms;
    int64_t last_latency_us; // pre-enqueue timestamp to dispatch, wall clock
} EHCoreStats;

EHCoreStats eh_core_stats(void);
