/* SPDX-License-Identifier: MIT */
#define DT_DRV_COMPAT lism_behavior_host

#include <errno.h>
#include <zephyr/device.h>
#include <zephyr/kernel.h>
#include <drivers/behavior.h>
#include <zmk/behavior.h>
#include <zmk/endpoints.h>
#include <zmk/keymap.h>

/* No cached mode, saved layer, timer, or event-listener ordering is involved.
 * The endpoint already includes the restored BT profile and USB fallback.
 * A disconnected/reconnected BLE:2 and the first key after boot use the same rule.
 */
static bool aura_endpoint(void) {
    const struct zmk_endpoint_instance endpoint = zmk_endpoints_selected();
    return endpoint.transport == ZMK_TRANSPORT_BLE &&
           endpoint.ble.profile_index == CONFIG_LISM_AURA_PROFILE;
}

struct host_config {
    struct zmk_behavior_binding bindings[2];
};

/* Latch the branch until release, including virtual encoder positions. Never
 * release the other host's binding after a transport/profile change mid-press.
 * Different physical positions may use the same behavior concurrently.
 */
struct host_press {
    const struct device *owner;
    uint32_t position;
    uint8_t source;
    uint8_t branch;
};

static struct host_press presses[CONFIG_LISM_HOST_MAX_ACTIVE];
static struct k_spinlock presses_lock;

static uint8_t source_of(struct zmk_behavior_binding_event event) {
#if IS_ENABLED(CONFIG_ZMK_SPLIT)
    return event.source;
#else
    (void)event;
    return 0;
#endif
}

static bool matches(const struct host_press *press, const struct device *owner,
                    struct zmk_behavior_binding_event event) {
    return press->owner == owner && press->position == event.position &&
           press->source == source_of(event);
}

static int host_pressed(struct zmk_behavior_binding *binding,
                        struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct host_config *config = dev->config;
    const uint8_t branch = aura_endpoint() ? 1 : 0;
    int free_slot = -1;
    k_spinlock_key_t key = k_spin_lock(&presses_lock);
    for (size_t i = 0; i < ARRAY_SIZE(presses); i++) {
        if (matches(&presses[i], dev, event)) {
            k_spin_unlock(&presses_lock, key);
            return -EALREADY;
        }
        if (!presses[i].owner && free_slot < 0) {
            free_slot = i;
        }
    }
    if (free_slot < 0) {
        k_spin_unlock(&presses_lock, key);
        return -ENOMEM;
    }
    presses[free_slot] = (struct host_press){
        .owner = dev, .position = event.position, .source = source_of(event), .branch = branch};
    k_spin_unlock(&presses_lock, key);

    int result = zmk_behavior_invoke_binding(&config->bindings[branch], event, true);
    /* Transparent presses fall through to the next layer; keymap will not
     * necessarily release this wrapper, so they must not occupy a slot.
     */
    if (result != ZMK_BEHAVIOR_OPAQUE) {
        key = k_spin_lock(&presses_lock);
        presses[free_slot].owner = NULL;
        k_spin_unlock(&presses_lock, key);
    }
    return result;
}

static int host_released(struct zmk_behavior_binding *binding,
                         struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct host_config *config = dev->config;
    int branch = -1;
    k_spinlock_key_t key = k_spin_lock(&presses_lock);
    for (size_t i = 0; i < ARRAY_SIZE(presses); i++) {
        if (matches(&presses[i], dev, event)) {
            branch = presses[i].branch;
            presses[i].owner = NULL;
            break;
        }
    }
    k_spin_unlock(&presses_lock, key);
    if (branch < 0) {
        return ZMK_BEHAVIOR_OPAQUE;
    }
    return zmk_behavior_invoke_binding(&config->bindings[branch], event, false);
}

#ifndef LISM_HOST_UNIT_TEST
static const struct behavior_driver_api host_api = {
    .locality = BEHAVIOR_LOCALITY_CENTRAL,
    .binding_pressed = host_pressed,
    .binding_released = host_released,
};

#define HOST_INST(n)                                                                                \
    BUILD_ASSERT(DT_INST_PROP_LEN(n, bindings) == 2, "host needs Mac and AURA bindings");            \
    static const struct host_config host_config_##n = {                                             \
        .bindings = {ZMK_KEYMAP_EXTRACT_BINDING(0, DT_DRV_INST(n)),                                 \
                     ZMK_KEYMAP_EXTRACT_BINDING(1, DT_DRV_INST(n))}};                              \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, NULL, &host_config_##n, POST_KERNEL,                       \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &host_api);

DT_INST_FOREACH_STATUS_OKAY(HOST_INST)
#endif
