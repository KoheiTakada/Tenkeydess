/*
 * Copyright (c) 2026 Pointer-Curve-Tuner Contributors
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define CURVE_LUT_CORE_BUCKET_CAP 32
#define CURVE_LUT_CORE_NOMINAL_DT_MS 8
#define CURVE_LUT_CORE_MIN_SPAN_MS 12
#define CURVE_LUT_CORE_COALESCE_MS 4
#define CURVE_LUT_CORE_MAX_SPEED_CPS 50000U

struct curve_lut_velocity_bucket {
    int64_t t_start_ms;
    int32_t dx;
    int32_t dy;
    uint32_t dist_x64;
    uint8_t duration_ms;
};

struct curve_lut_core_config {
    const uint32_t *lut;
    size_t lut_len;
    uint32_t speed_step_cps;
    uint32_t velocity_window_ms;
    uint32_t idle_timeout_ms;
    bool track_remainders;
};

struct curve_lut_core_state {
    struct curve_lut_velocity_bucket buckets[CURVE_LUT_CORE_BUCKET_CAP];
    uint8_t head;
    uint8_t count;
    uint64_t window_dist_x64;
    int64_t anchor_ms;

    int32_t rem_x;
    int32_t rem_y;

    int32_t frame_dx;
    int32_t frame_dy;
    bool has_pending_frame;

    int64_t last_sync_ms;
    bool has_last_sync;

    uint32_t last_smooth_speed_cps;
    uint32_t active_factor_milli;
};

uint64_t curve_lut_isqrt64(uint64_t n);

uint32_t curve_lut_lookup_milli(const struct curve_lut_core_config *cfg, uint32_t speed_cps);

void curve_lut_core_init(struct curve_lut_core_state *st,
                         const struct curve_lut_core_config *cfg);

void curve_lut_core_reset(struct curve_lut_core_state *st,
                          const struct curve_lut_core_config *cfg);

/*
 * Processes a single relative axis event (X or Y) with Zephyr's `sync` flag.
 *
 * All axes belonging to the same HID frame (sync == false followed by sync == true)
 * are scaled with the identical `active_factor_milli`, guaranteeing isotropic 2D scaling
 * with zero diagonal skew. On `sync == true`, the completed 2D vector (frame_dx, frame_dy)
 * is accumulated into a sliding time-window (default 40 ms with 4 ms burst coalescing)
 * to compute robust 2D speed immune to BLE/split burst arrival jitter.
 */
int32_t curve_lut_core_process_axis(const struct curve_lut_core_config *cfg,
                                    struct curve_lut_core_state *st,
                                    bool is_x,
                                    int32_t value,
                                    bool sync,
                                    int64_t now_ms);
