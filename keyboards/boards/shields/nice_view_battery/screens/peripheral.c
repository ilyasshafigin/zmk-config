#include <zephyr/kernel.h>

#include <zephyr/logging/log.h>
LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#include <zmk/event_manager.h>
#include <zmk/events/usb_conn_state_changed.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/split/bluetooth/peripheral.h>
#include <zmk/display.h>
#include <zmk/usb.h>
#include <zmk/ble.h>
#include <zmk/battery.h>

#include "peripheral.h"
#include "charge_fill.h"
#include "../widgets/output.h"
#include "../widgets/battery.h"

static sys_slist_t widgets = SYS_SLIST_STATIC_INIT(&widgets);

// Draw

static struct charge_span unfilled(const struct status_state *state) {
    if (state->charging) return (struct charge_span){0, 0};
    return charge_unfilled_span(160, state->battery);
}

static void invert_unfilled(lv_obj_t *canvas, int x, const struct status_state *state) {
    lv_draw_buf_t *buf = lv_canvas_get_draw_buf(canvas);
    charge_invert_l8(buf->data, buf->header.w, buf->header.h, buf->header.stride, x,
                     unfilled(state));
    lv_obj_invalidate(canvas);
}

static void draw_fill(lv_obj_t *widget, const struct status_state *state) {
    lv_obj_t *strip = lv_obj_get_child(widget, 0);
    const struct charge_span span = unfilled(state);
    if (span.start == span.end) {
        lv_obj_add_flag(strip, LV_OBJ_FLAG_HIDDEN);
        return;
    }
    lv_obj_set_pos(strip, span.start, 0);
    lv_obj_set_size(strip, span.end - span.start, 68);
    lv_obj_remove_flag(strip, LV_OBJ_FLAG_HIDDEN);
}

static void draw_top(lv_obj_t *widget, uint8_t cbuf[], const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 1);
    draw_background(canvas, TOP_SIZE);

    draw_output_status(canvas, state);

    rotate_canvas(canvas, cbuf, TOP_SIZE);
    invert_unfilled(canvas, 160 - TOP_SIZE, state);
}

static void draw_middle(lv_obj_t *widget, const struct status_state *state) {
    lv_obj_t *canvas = lv_obj_get_child(widget, 2);
    if (state->charging) {
        draw_charging_status(canvas);
    } else {
        draw_battery_status(canvas, state);
    }
    invert_unfilled(canvas, 8, state);
}

// Battery status

static void set_battery_status(struct zmk_widget_screen *widget,
                               struct battery_status_state state) {
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
    widget->state.charging = state.usb_present;
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

    widget->state.battery = state.level;

    draw_fill(widget->obj, &widget->state);
    draw_top(widget->obj, widget->cbuf, &widget->state);
    draw_middle(widget->obj, &widget->state);
}

static void battery_status_update_cb(struct battery_status_state state) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_battery_status(widget, state); }
}

static struct battery_status_state battery_status_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);

    return (struct battery_status_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
        .usb_present = zmk_usb_is_powered(),
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */
    };
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_battery_status, struct battery_status_state,
                            battery_status_update_cb, battery_status_get_state);

ZMK_SUBSCRIPTION(widget_battery_status, zmk_battery_state_changed);
#if IS_ENABLED(CONFIG_USB_DEVICE_STACK)
ZMK_SUBSCRIPTION(widget_battery_status, zmk_usb_conn_state_changed);
#endif /* IS_ENABLED(CONFIG_USB_DEVICE_STACK) */

// Peripheral status

static struct peripheral_status_state get_state(const zmk_event_t *_eh) {
    return (struct peripheral_status_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

static void set_connection_status(struct zmk_widget_screen *widget,
                                  struct peripheral_status_state state) {
    widget->state.connected = state.connected;

    draw_top(widget->obj, widget->cbuf, &widget->state);
}

static void output_status_update_cb(struct peripheral_status_state state) {
    struct zmk_widget_screen *widget;
    SYS_SLIST_FOR_EACH_CONTAINER(&widgets, widget, node) { set_connection_status(widget, state); }
}

ZMK_DISPLAY_WIDGET_LISTENER(widget_peripheral_status, struct peripheral_status_state,
                            output_status_update_cb, get_state)
ZMK_SUBSCRIPTION(widget_peripheral_status, zmk_split_peripheral_status_changed);

// Initialization

int zmk_widget_screen_init(struct zmk_widget_screen *widget, lv_obj_t *parent) {
    widget->obj = lv_obj_create(parent);
    lv_obj_set_size(widget->obj, 160, 68);
    lv_obj_set_style_bg_color(widget->obj, LVGL_BACKGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(widget->obj, LV_OPA_COVER, LV_PART_MAIN);

    /* Start with the existing full-charge palette until the first battery callback. */
    widget->state.battery = 100;
    lv_obj_t *strip = lv_obj_create(widget->obj);
    lv_obj_remove_style_all(strip);
    lv_obj_set_style_bg_color(strip, LVGL_FOREGROUND, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(strip, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_add_flag(strip, LV_OBJ_FLAG_HIDDEN);

    lv_obj_t *top = lv_canvas_create(widget->obj);
    lv_obj_align(top, LV_ALIGN_TOP_RIGHT, 0, 0);
    lv_canvas_set_buffer(top, widget->cbuf, TOP_SIZE, TOP_SIZE, CANVAS_COLOR_FORMAT);
    lv_canvas_fill_bg(top, LVGL_BACKGROUND, LV_OPA_COVER);

    lv_obj_t *middle = lv_canvas_create(widget->obj);
    lv_obj_align(middle, LV_ALIGN_TOP_LEFT, 8, 0);
    lv_canvas_set_buffer(middle, widget->cbuf2, PERCENT_WIDTH, PERCENT_HEIGHT, CANVAS_COLOR_FORMAT);
    lv_canvas_fill_bg(middle, LVGL_BACKGROUND, LV_OPA_COVER);

    battery_renderer_init(widget->obj);

    sys_slist_append(&widgets, &widget->node);
    widget_battery_status_init();
    widget_peripheral_status_init();

    return 0;
}

lv_obj_t *zmk_widget_screen_obj(struct zmk_widget_screen *widget) { return widget->obj; }
