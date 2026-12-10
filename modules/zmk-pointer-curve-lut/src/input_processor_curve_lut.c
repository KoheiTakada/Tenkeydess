/*
 * Copyright (c) 2026 Pointer-Curve-Tuner Contributors
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_input_processor_curve_lut

#include <zephyr/device.h>
#include <zephyr/input/input.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <drivers/input_processor.h>

#include "curve_lut_core.h"

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

struct zip_curve_lut_config {
    uint8_t input_type;
    uint16_t x_code;
    uint16_t y_code;
    struct curve_lut_core_config core;
};

struct zip_curve_lut_data {
    struct curve_lut_core_state core;
};

static int zip_curve_lut_handle_event(const struct device *dev,
                                      struct input_event *event,
                                      uint32_t param1,
                                      uint32_t param2,
                                      struct zmk_input_processor_state *state) {
    ARG_UNUSED(param1);
    ARG_UNUSED(param2);
    ARG_UNUSED(state);

    const struct zip_curve_lut_config *cfg = dev->config;
    struct zip_curve_lut_data *data = dev->data;

    if (event->type != cfg->input_type) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    bool is_x = (event->code == cfg->x_code);
    bool is_y = (event->code == cfg->y_code);
    if (!is_x && !is_y) {
        return ZMK_INPUT_PROC_CONTINUE;
    }

    int64_t now_ms = k_uptime_get();
    event->value = curve_lut_core_process_axis(
        &cfg->core,
        &data->core,
        is_x,
        event->value,
        event->sync,
        now_ms);

    return ZMK_INPUT_PROC_CONTINUE;
}

static int zip_curve_lut_init(const struct device *dev) {
    const struct zip_curve_lut_config *cfg = dev->config;
    struct zip_curve_lut_data *data = dev->data;

    curve_lut_core_init(&data->core, &cfg->core);
    LOG_DBG("curve-lut initialized: %u points, step=%u cps, window=%u ms",
            (unsigned int)cfg->core.lut_len,
            (unsigned int)cfg->core.speed_step_cps,
            (unsigned int)cfg->core.velocity_window_ms);
    return 0;
}

static const struct zmk_input_processor_driver_api zip_curve_lut_driver_api = {
    .handle_event = zip_curve_lut_handle_event,
};

#define ZIP_CURVE_LUT_INST(n)                                                                      \
    static const uint32_t zip_curve_lut_table_##n[] = DT_INST_PROP(n, curve_lut);                 \
    BUILD_ASSERT(ARRAY_SIZE(zip_curve_lut_table_##n) >= 2 &&                                       \
                     ARRAY_SIZE(zip_curve_lut_table_##n) <= 64,                                    \
                 "curve-lut length must be between 2 and 64");                                     \
    static const struct zip_curve_lut_config zip_curve_lut_cfg_##n = {                             \
        .input_type = DT_INST_PROP(n, input_type),                                                 \
        .x_code = DT_INST_PROP(n, x_code),                                                         \
        .y_code = DT_INST_PROP(n, y_code),                                                         \
        .core = {                                                                                  \
            .lut = zip_curve_lut_table_##n,                                                        \
            .lut_len = ARRAY_SIZE(zip_curve_lut_table_##n),                                        \
            .speed_step_cps = DT_INST_PROP(n, speed_step),                                         \
            .velocity_window_ms = DT_INST_PROP(n, velocity_window_ms),                             \
            .idle_timeout_ms = DT_INST_PROP(n, idle_timeout_ms),                                   \
            .track_remainders = DT_INST_PROP(n, track_remainders),                                 \
        },                                                                                         \
    };                                                                                             \
    static struct zip_curve_lut_data zip_curve_lut_data_##n;                                       \
    DEVICE_DT_INST_DEFINE(n,                                                                       \
                          zip_curve_lut_init,                                                      \
                          NULL,                                                                    \
                          &zip_curve_lut_data_##n,                                                 \
                          &zip_curve_lut_cfg_##n,                                                  \
                          POST_KERNEL,                                                             \
                          CONFIG_KERNEL_INIT_PRIORITY_DEFAULT,                                     \
                          &zip_curve_lut_driver_api);

DT_INST_FOREACH_STATUS_OKAY(ZIP_CURVE_LUT_INST)
