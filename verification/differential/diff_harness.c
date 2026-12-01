/*
 * AutoCore V1 - host/target differential test harness (added during revision).
 * Drives the unmodified ECU application with a seeded pseudo-random sequence of
 * sensor samples (incl. boundary values, invalid values and sensor dropouts),
 * recovery requests, fault clears and shutdown/re-initialisation, and folds the
 * complete observable state after every step into an FNV-1a hash.
 * The same source is built for the host (GCC) and for Cortex-M3 (QEMU).
 */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include "ecu_application.h"
#include "ecu_mode.h"
#include "ecu_state.h"
#include "fault_manager.h"
#include "fault_history.h"
#include "fault_event_logger.h"
#include "sensor_types.h"

#ifndef DIFF_STEPS
#define DIFF_STEPS 20000U
#endif
#ifndef DIFF_SEED
#define DIFF_SEED 0xC0FFEEU
#endif

volatile uint32_t diff_complete = 0U;
volatile uint32_t diff_steps = 0U;
volatile uint32_t diff_hash = 0U;
volatile uint32_t diff_mode_visits[5];
volatile uint32_t diff_code_counts[8];
volatile uint32_t diff_recovery_accepted = 0U;
volatile uint32_t diff_recovery_rejected = 0U;
volatile uint32_t diff_clears = 0U;
volatile uint32_t diff_shutdowns = 0U;
volatile uint32_t diff_mode_changes = 0U;

static uint32_t rng;
static uint32_t h;

static uint32_t next(void) { rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5; return rng; }
static void mix(uint32_t v) { for (int i = 0; i < 4; i++) { h ^= (v >> (8 * i)) & 0xFFU; h *= 16777619U; } }

static int32_t pick_temp(void)
{
    static const int32_t edge[] = { -41, -40, -39, 99, 100, 101, 149, 150, 151 };
    uint32_t r = next() % 100U;
    if (r < 55U) return (int32_t)(next() % 100U) - 20;            /* normal */
    if (r < 75U) return 100 + (int32_t)(next() % 51U);             /* warning */
    if (r < 96U) return edge[next() % 9U];                         /* boundaries */
    return (next() & 1U) ? 151 + (int32_t)(next() % 200U) : -41 - (int32_t)(next() % 200U); /* invalid */
}
static int32_t pick_speed(void)
{
    static const int32_t edge[] = { -1, 0, 1, 119, 120, 121, 299, 300, 301 };
    uint32_t r = next() % 100U;
    if (r < 55U) return (int32_t)(next() % 121U);
    if (r < 75U) return 121 + (int32_t)(next() % 180U);
    if (r < 96U) return edge[next() % 9U];
    return (next() & 1U) ? 301 + (int32_t)(next() % 500U) : -1 - (int32_t)(next() % 100U);
}

static void observe(uint32_t code)
{
    fault_record_t rec;
    mix(code);
    mix((uint32_t)ecu_mode_get());
    mix((uint32_t)ecu_state_get());
    for (uint32_t c = 1U; c <= 7U; c++) {
        if (fault_manager_get((diagnostic_code_t)c, &rec)) {
            mix(rec.active ? 1U : 0U); mix((uint32_t)rec.severity); mix(rec.occurrence_count);
        } else {
            mix(0xFFFFFFFFU);
        }
    }
    mix(fault_history_count());
    mix(fault_event_logger_count());
}

uint32_t diff_run(void)
{
    rng = DIFF_SEED; h = 2166136261U;
    ecu_application_init();
    fault_event_logger_init();
    uint32_t prev_mode = (uint32_t)ecu_mode_get();
    for (uint32_t s = 0U; s < DIFF_STEPS; s++) {
        uint32_t r = next() % 1000U;
        uint32_t code = 0xEEU;
        if (r < 700U) {
            vehicle_sensor_data_t d;
            d.temperature.value = pick_temp();
            d.speed.value = pick_speed();
            d.temperature.available = (next() % 1000U) >= 15U;
            d.speed.available = (next() % 1000U) >= 15U;
            code = (uint32_t)ecu_application_process_sensor_data(&d);
        } else if (r < 800U) {
            int32_t t = pick_temp();   /* explicit order: argument evaluation order is unspecified in C */
            int32_t v = pick_speed();
            code = (uint32_t)ecu_application_process(t, v);
        } else if (r < 900U) {
            if (ecu_application_request_recovery()) diff_recovery_accepted++; else diff_recovery_rejected++;
        } else if (r < 960U) {
            if (ecu_application_clear_fault((diagnostic_code_t)(1U + next() % 7U))) diff_clears++;
        } else if (r < 998U) {
            for (uint32_t c = 1U; c <= 7U; c++) { if (ecu_application_clear_fault((diagnostic_code_t)c)) diff_clears++; }
            if (ecu_application_request_recovery()) diff_recovery_accepted++; else diff_recovery_rejected++;
        } else {
            ecu_application_request_shutdown(); diff_shutdowns++;
            observe(0xDDU);
            ecu_application_init(); fault_event_logger_init();
        }
        if (code <= 7U) diff_code_counts[code]++;
        uint32_t m = (uint32_t)ecu_mode_get();
        if (m < 5U) diff_mode_visits[m]++;
        if (m != prev_mode) diff_mode_changes++;
        prev_mode = m;
        observe(code);
    }
    diff_steps = DIFF_STEPS;
    diff_hash = h;
    diff_complete = 1U;
    return h;
}

#ifdef DIFF_HOST
#include <stdio.h>
int main(void)
{
    uint32_t v = diff_run();
    printf("steps=%u hash=0x%08X\n", (unsigned)diff_steps, (unsigned)v);
    printf("mode_visits N=%u D=%u S=%u R=%u SD=%u changes=%u\n", (unsigned)diff_mode_visits[0], (unsigned)diff_mode_visits[1], (unsigned)diff_mode_visits[2], (unsigned)diff_mode_visits[3], (unsigned)diff_mode_visits[4], (unsigned)diff_mode_changes);
    printf("codes"); for (int i = 0; i < 8; i++) printf(" %u", (unsigned)diff_code_counts[i]); printf("\n");
    printf("recovery acc=%u rej=%u clears=%u shutdowns=%u\n", (unsigned)diff_recovery_accepted, (unsigned)diff_recovery_rejected, (unsigned)diff_clears, (unsigned)diff_shutdowns);
    return 0;
}
#else
int main(void)
{
    (void)diff_run();
    for (;;) { __asm volatile ("nop"); }
}
#endif
