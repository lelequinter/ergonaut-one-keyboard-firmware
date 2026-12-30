/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT ergonaut_behavior_host_morph

#include <zephyr/device.h>
#include <zephyr/logging/log.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <host_mode.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct host_morph_config {
    struct zmk_behavior_binding win;
    struct zmk_behavior_binding mac;
};
struct host_morph_data {
    const struct zmk_behavior_binding *pressed;
};

static int on_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct host_morph_config *cfg = dev->config;
    struct host_morph_data *data = dev->data;

    if (data->pressed != NULL) {
        return -ENOTSUP;
    }
    data->pressed = host_mode_is_mac() ? &cfg->mac : &cfg->win;
    return zmk_behavior_invoke_binding(data->pressed, event, true);
}

static int on_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    struct host_morph_data *data = dev->data;

    if (data->pressed == NULL) {
        return -ENOTSUP;
    }
    const struct zmk_behavior_binding *b = data->pressed;
    data->pressed = NULL;
    return zmk_behavior_invoke_binding(b, event, false);
}

static const struct behavior_driver_api api = {
    .binding_pressed = on_pressed,
    .binding_released = on_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define ENTRY(idx, n)                                                                              \
    {                                                                                              \
        .behavior_dev = DEVICE_DT_NAME(DT_INST_PHANDLE_BY_IDX(n, bindings, idx)),                  \
        .param1 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(n, bindings, idx, param1), (0),          \
                              (DT_INST_PHA_BY_IDX(n, bindings, idx, param1))),                     \
        .param2 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(n, bindings, idx, param2), (0),          \
                              (DT_INST_PHA_BY_IDX(n, bindings, idx, param2))),                     \
    }

#define INST(n)                                                                                    \
    static const struct host_morph_config cfg_##n = {.win = ENTRY(0, n), .mac = ENTRY(1, n)};      \
    static struct host_morph_data data_##n;                                                        \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, &data_##n, &cfg_##n, POST_KERNEL,                       \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);

DT_INST_FOREACH_STATUS_OKAY(INST)
#endif
