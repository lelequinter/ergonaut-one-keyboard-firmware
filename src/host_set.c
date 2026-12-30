/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT ergonaut_behavior_host_set

#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <zephyr/logging/log.h>
#include <zephyr/settings/settings.h>
#include <zephyr/sys/util.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <host_mode.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

/* bit 0: USB; bit 1+n: perfil Bluetooth n */
static uint32_t mac_hosts;

static uint32_t current_bit(void) {
    struct zmk_endpoint_instance ep = zmk_endpoints_selected();
    return ep.transport == ZMK_TRANSPORT_BLE ? BIT(1 + ep.ble.profile_index) : BIT(0);
}

bool host_mode_is_mac(void) { return (mac_hosts & current_bit()) != 0; }

#if IS_ENABLED(CONFIG_SETTINGS)
static void save_cb(struct k_work *work) {
    settings_save_one("ergohost/mac", &mac_hosts, sizeof(mac_hosts));
}
static K_WORK_DELAYABLE_DEFINE(save_work, save_cb);

static int host_settings_set(const char *name, size_t len, settings_read_cb read_cb, void *arg) {
    const char *next;
    if (settings_name_steq(name, "mac", &next) && !next) {
        if (len != sizeof(mac_hosts)) {
            return -EINVAL;
        }
        int rc = read_cb(arg, &mac_hosts, sizeof(mac_hosts));
        return rc < 0 ? rc : 0;
    }
    return -ENOENT;
}
SETTINGS_STATIC_HANDLER_DEFINE(ergohost, "ergohost", NULL, host_settings_set, NULL, NULL);
#endif

void host_mode_set_mac(bool mac) {
    WRITE_BIT(mac_hosts, find_lsb_set(current_bit()) - 1, mac);
#if IS_ENABLED(CONFIG_SETTINGS)
    k_work_reschedule(&save_work, K_MSEC(500));
#endif
}

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)
static int on_pressed(struct zmk_behavior_binding *binding,
                      struct zmk_behavior_binding_event event) {
    host_mode_set_mac(binding->param1 != 0);
    return ZMK_BEHAVIOR_OPAQUE;
}
static int on_released(struct zmk_behavior_binding *binding,
                       struct zmk_behavior_binding_event event) {
    return ZMK_BEHAVIOR_OPAQUE;
}
static const struct behavior_driver_api api = {
    .binding_pressed = on_pressed,
    .binding_released = on_released,
};
BEHAVIOR_DT_INST_DEFINE(0, NULL, NULL, NULL, NULL, POST_KERNEL,
                        CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &api);
#endif
