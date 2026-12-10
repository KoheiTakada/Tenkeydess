/*
 * Copyright (c) 2026 Pointer-Curve-Tuner Contributors
 * SPDX-License-Identifier: MIT
 */

#include "curve_lut_core.h"

#include <string.h>

uint64_t curve_lut_isqrt64(uint64_t n) {
    if (n == 0U) {
        return 0U;
    }
    uint64_t x = n;
    uint64_t y = (x + 1U) >> 1;
    while (y < x) {
        x = y;
        y = (x + n / x) >> 1;
    }
    return x;
}

uint32_t curve_lut_lookup_milli(const struct curve_lut_core_config *cfg, uint32_t speed_cps) {
    if (cfg == NULL || cfg->lut == NULL || cfg->lut_len == 0U) {
        return 1000U;
    }
    if (cfg->lut_len == 1U || cfg->speed_step_cps == 0U || speed_cps == 0U) {
        return cfg->lut[0];
    }

    size_t last_idx = cfg->lut_len - 1U;
    uint32_t idx = speed_cps / cfg->speed_step_cps;
    if ((size_t)idx >= last_idx) {
        return cfg->lut[last_idx];
    }

    uint32_t rem = speed_cps % cfg->speed_step_cps;
    int64_t y0 = (int64_t)cfg->lut[idx];
    int64_t y1 = (int64_t)cfg->lut[idx + 1U];
    int64_t interp = y0 + ((y1 - y0) * (int64_t)rem) / (int64_t)cfg->speed_step_cps;
    return interp < 1 ? 1U : (uint32_t)interp;
}

static uint32_t clamp_window_ms(uint32_t window_ms) {
    if (window_ms < 10U) {
        return 10U;
    }
    if (window_ms > 120U) {
        return 120U;
    }
    return window_ms;
}

static void reset_velocity_window(struct curve_lut_core_state *st,
                                  const struct curve_lut_core_config *cfg) {
    st->head = 0U;
    st->count = 0U;
    st->window_dist_x64 = 0U;
    st->anchor_ms = 0;
    st->frame_dx = 0;
    st->frame_dy = 0;
    st->has_pending_frame = false;
    st->last_smooth_speed_cps = 0U;
    st->active_factor_milli = (cfg != NULL && cfg->lut != NULL && cfg->lut_len > 0U)
                                  ? cfg->lut[0]
                                  : 1000U;
}

void curve_lut_core_reset(struct curve_lut_core_state *st,
                          const struct curve_lut_core_config *cfg) {
    if (st == NULL) {
        return;
    }
    reset_velocity_window(st, cfg);
    st->rem_x = 0;
    st->rem_y = 0;
}

void curve_lut_core_init(struct curve_lut_core_state *st,
                         const struct curve_lut_core_config *cfg) {
    if (st == NULL) {
        return;
    }
    memset(st, 0, sizeof(*st));
    curve_lut_core_reset(st, cfg);
    st->last_sync_ms = 0;
    st->has_last_sync = false;
}

static void update_velocity_and_factor(const struct curve_lut_core_config *cfg,
                                       struct curve_lut_core_state *st,
                                       int64_t now_ms) {
    const uint8_t cap = CURVE_LUT_CORE_BUCKET_CAP;
    const uint32_t window_ms = clamp_window_ms(cfg->velocity_window_ms);
    int64_t dx = (int64_t)st->frame_dx;
    int64_t dy = (int64_t)st->frame_dy;

    if (st->count > 0U) {
        uint8_t tail = (uint8_t)((st->head + st->count - 1U) % cap);
        int64_t delta_start = now_ms - st->buckets[tail].t_start_ms;
        if (delta_start >= 0 && delta_start <= CURVE_LUT_CORE_COALESCE_MS) {
            /* Coalesce burst reports arriving within 4 ms into the same 2D vector bucket. */
            uint64_t old_dist = (uint64_t)st->buckets[tail].dist_x64;
            int64_t ndx = (int64_t)st->buckets[tail].dx + dx;
            int64_t ndy = (int64_t)st->buckets[tail].dy + dy;
            uint64_t sq = (uint64_t)(ndx * ndx + ndy * ndy);
            uint64_t new_dist = curve_lut_isqrt64(sq << 12);

            st->buckets[tail].dx = (int32_t)ndx;
            st->buckets[tail].dy = (int32_t)ndy;
            st->buckets[tail].dist_x64 = (uint32_t)new_dist;
            st->buckets[tail].duration_ms = (uint8_t)delta_start;
            st->window_dist_x64 = (st->window_dist_x64 - old_dist) + new_dist;
        } else {
            if (st->count == cap) {
                struct curve_lut_velocity_bucket *oldest = &st->buckets[st->head];
                st->anchor_ms = oldest->t_start_ms + (int64_t)oldest->duration_ms;
                st->window_dist_x64 -= (uint64_t)oldest->dist_x64;
                st->head = (uint8_t)((st->head + 1U) % cap);
                st->count--;
            }
            uint64_t sq = (uint64_t)(dx * dx + dy * dy);
            uint64_t dist = curve_lut_isqrt64(sq << 12);
            uint8_t idx = (uint8_t)((st->head + st->count) % cap);
            st->buckets[idx].t_start_ms = now_ms;
            st->buckets[idx].dx = (int32_t)dx;
            st->buckets[idx].dy = (int32_t)dy;
            st->buckets[idx].dist_x64 = (uint32_t)dist;
            st->buckets[idx].duration_ms = 0U;
            st->count++;
            st->window_dist_x64 += dist;
        }
    } else {
        uint64_t sq = (uint64_t)(dx * dx + dy * dy);
        uint64_t dist = curve_lut_isqrt64(sq << 12);
        st->head = 0U;
        st->count = 1U;
        st->buckets[0].t_start_ms = now_ms;
        st->buckets[0].dx = (int32_t)dx;
        st->buckets[0].dy = (int32_t)dy;
        st->buckets[0].dist_x64 = (uint32_t)dist;
        st->buckets[0].duration_ms = 0U;
        st->window_dist_x64 = dist;
        st->anchor_ms = now_ms - CURVE_LUT_CORE_NOMINAL_DT_MS;
    }

    /* Evict buckets older than velocity_window_ms so total count / exact span stays current. */
    while (st->count > 1U) {
        int64_t oldest_end =
            st->buckets[st->head].t_start_ms + (int64_t)st->buckets[st->head].duration_ms;
        if (now_ms > oldest_end && (now_ms - oldest_end) >= (int64_t)window_ms) {
            st->anchor_ms = oldest_end;
            st->window_dist_x64 -= (uint64_t)st->buckets[st->head].dist_x64;
            st->head = (uint8_t)((st->head + 1U) % cap);
            st->count--;
        } else {
            break;
        }
    }

    int64_t raw_span = now_ms - st->anchor_ms;
    int64_t span_ms = (raw_span < CURVE_LUT_CORE_MIN_SPAN_MS) ? CURVE_LUT_CORE_MIN_SPAN_MS : raw_span;
    uint64_t speed_u64 = (st->window_dist_x64 * 1000ULL) / ((uint64_t)span_ms * 64ULL);
    if (speed_u64 > CURVE_LUT_CORE_MAX_SPEED_CPS) {
        speed_u64 = CURVE_LUT_CORE_MAX_SPEED_CPS;
    }

    st->last_smooth_speed_cps = (uint32_t)speed_u64;
    st->active_factor_milli = curve_lut_lookup_milli(cfg, st->last_smooth_speed_cps);
}

int32_t curve_lut_core_process_axis(const struct curve_lut_core_config *cfg,
                                    struct curve_lut_core_state *st,
                                    bool is_x,
                                    int32_t value,
                                    bool sync,
                                    int64_t now_ms) {
    if (cfg == NULL || st == NULL) {
        return value;
    }

    /* Check idle timeout at the beginning of a new frame.
     * Reset ONLY the velocity window (keep rem_x/rem_y) so slow single-count creeping
     * spaced > idle_timeout_ms apart at sub-1.0x factors (e.g. 0.25x) never stalls at 0. */
    if (!st->has_pending_frame) {
        if (st->has_last_sync && now_ms >= st->last_sync_ms) {
            uint64_t elapsed = (uint64_t)(now_ms - st->last_sync_ms);
            if (elapsed > (uint64_t)cfg->idle_timeout_ms) {
                reset_velocity_window(st, cfg);
                st->has_last_sync = false;
            }
        }
        st->has_pending_frame = true;
        st->frame_dx = 0;
        st->frame_dy = 0;
    }

    if (is_x) {
        st->frame_dx += value;
    } else {
        st->frame_dy += value;
    }

    int64_t factor = (int64_t)st->active_factor_milli;
    int32_t *rem_ptr = is_x ? &st->rem_x : &st->rem_y;
    /* Drop a sub-count remainder left over from the opposite direction, so the first counts of a
     * reversal (e.g. after a long pause at 0.25x) are not absorbed by an old fraction. */
    if (cfg->track_remainders && value != 0 && *rem_ptr != 0 && ((value > 0) != (*rem_ptr > 0))) {
        *rem_ptr = 0;
    }
    int64_t rem = cfg->track_remainders ? (int64_t)(*rem_ptr) : 0;
    int64_t scaled_milli = (int64_t)value * factor + rem;
    int32_t out_val = (int32_t)(scaled_milli / 1000);
    if (cfg->track_remainders) {
        *rem_ptr = (int32_t)(scaled_milli % 1000);
    }

    if (sync) {
        update_velocity_and_factor(cfg, st, now_ms);
        st->last_sync_ms = now_ms;
        st->has_last_sync = true;
        st->has_pending_frame = false;
        st->frame_dx = 0;
        st->frame_dy = 0;
    }

    return out_val;
}
