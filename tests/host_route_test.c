/* Exercise the production routing code, not a reimplementation of its rule. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define LISM_HOST_UNIT_TEST 1
#define CONFIG_LISM_AURA_PROFILE 2
#define CONFIG_LISM_HOST_MAX_ACTIVE 64
#include "../src/behavior_host.c"

static struct zmk_endpoint_instance selected_endpoint;
static const struct host_config route_config = {
    .bindings = {{.behavior_dev="mac", .param1=11}, {.behavior_dev="aura", .param1=22}}};
static const struct device route_device = {.config=&route_config};
static unsigned invoked, last_code;
static bool last_pressed;
static int delegate_result;

struct zmk_endpoint_instance zmk_endpoints_selected(void) { return selected_endpoint; }
const struct device *zmk_behavior_get_binding(const char *name) {
    (void)name; return &route_device;
}
int zmk_behavior_invoke_binding(const struct zmk_behavior_binding *binding,
                                struct zmk_behavior_binding_event event, bool pressed) {
    (void)event;
    invoked++; last_code=binding->param1; last_pressed=pressed;
    return delegate_result;
}

static const struct zmk_behavior_binding binding={.behavior_dev="host"};
static struct zmk_behavior_binding_event event_at(uint32_t position) {
    struct zmk_behavior_binding_event result={.position=position};
    return result;
}
static void select_endpoint(enum zmk_transport transport, unsigned profile) {
    selected_endpoint=(struct zmk_endpoint_instance){.transport=transport,.ble={.profile_index=profile}};
}
static void tap(unsigned expected, uint32_t position) {
    struct zmk_behavior_binding_event event=event_at(position);
    assert(host_pressed((void *)&binding,event)==0);
    assert(last_code==expected && last_pressed);
    assert(host_released((void *)&binding,event)==0);
    assert(last_code==expected && !last_pressed);
}
int main(void) {
    /* First input on boot, after restore: no prior mode or event is needed. */
    select_endpoint(ZMK_TRANSPORT_BLE,2); tap(22,33);
    for(unsigned n=0;n<5;n++) { select_endpoint(ZMK_TRANSPORT_BLE,n); tap(n==2?22:11,39); }
    /* USB with BLE profile 2 selected must still retain Mac bindings. */
    select_endpoint(ZMK_TRANSPORT_USB,2); tap(11,37);
    /* Disconnect/reconnect, USB fallback, and repeated wake cycles. */
    for(unsigned n=0;n<100;n++) {
        select_endpoint(ZMK_TRANSPORT_BLE,2); tap(22,33);
        select_endpoint(ZMK_TRANSPORT_USB,2); tap(11,33);
        select_endpoint(ZMK_TRANSPORT_BLE,2); tap(22,33);
    }
    /* Release the same binding that handled press, even after host switching. */
    struct zmk_behavior_binding_event held=event_at(33);
    select_endpoint(ZMK_TRANSPORT_BLE,0);
    assert(host_pressed((void *)&binding,held)==0 && last_code==11);
    select_endpoint(ZMK_TRANSPORT_BLE,2);
    assert(host_released((void *)&binding,held)==0 && last_code==11 && !last_pressed);
    tap(22,33);
    /* Encoder virtual positions and concurrently held keys stay independent. */
    assert(host_pressed((void *)&binding,event_at(0xffff0001))==0);
    tap(22,39);
    assert(host_released((void *)&binding,event_at(0xffff0001))==0);
    for(unsigned n=0;n<64;n++) assert(host_pressed((void *)&binding,event_at(n))==0);
    unsigned before=invoked;
    assert(host_pressed((void *)&binding,event_at(65))==-ENOMEM && invoked==before);
    assert(host_pressed((void *)&binding,event_at(0))==-EALREADY && invoked==before);
    for(unsigned n=0;n<64;n++) assert(host_released((void *)&binding,event_at(n))==0);
    /* Transparent Mac bindings fall through and must not leak held slots. */
    select_endpoint(ZMK_TRANSPORT_BLE,0); delegate_result=ZMK_BEHAVIOR_TRANSPARENT;
    for(unsigned n=0;n<1000;n++) assert(host_pressed((void *)&binding,event_at(0))==1);
    delegate_result=-EIO;
    assert(host_pressed((void *)&binding,event_at(0))==-EIO);
    delegate_result=0; tap(11,0);
#if CONFIG_ZMK_SPLIT
    struct zmk_behavior_binding_event a=event_at(7), b=event_at(7);
    a.source=1; b.source=2;
    assert(host_pressed((void *)&binding,a)==0);
    assert(host_pressed((void *)&binding,b)==0);
    assert(host_released((void *)&binding,a)==0);
    assert(host_released((void *)&binding,b)==0);
#endif
    before=invoked;
    assert(host_released((void *)&binding,event_at(123))==0 && invoked==before);
    puts("host routing passed: all profiles, USB, boot, reconnect, release, transparency, capacity");
    return 0;
}
