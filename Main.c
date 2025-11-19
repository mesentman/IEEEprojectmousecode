#include <stdlib.h>
#include <stdio.h>
#include <stdbool.h>
#include <stdint.h>

#include "pico/stdlib.h"
#include "hardware/gpio.h"
#include "tusb.h"
#include "tusb_config.h"
#include "usb_descriptors.h"
#include "pico/time.h"

#define PICO_DEFAULT_LED_PIN 25

#define MOUSE_BUTTON_LEFT   0x01
#define MOUSE_BUTTON_RIGHT  0x02
#define REPORT_ID_MOUSE     0

#define Greenbuttonpin 19
#define Redbuttonpin   14
#define LED_PIN        18

enum {
    BLINK_NOT_MOUNTED = 250,
    BLINK_MOUNTED     = 1000,
    BLINK_SUSPENDED   = 2500,
};

static uint32_t blink_interval_ms = BLINK_NOT_MOUNTED;

void led_blinking_task(void);
void hid_task(void);

int main(void)
{
    stdio_init_all();
    printf("Program started\n");

    // Onboard status LED
    gpio_init(PICO_DEFAULT_LED_PIN);
    gpio_set_dir(PICO_DEFAULT_LED_PIN, true);

    // LED pin 18
    gpio_init(LED_PIN);
    gpio_set_dir(LED_PIN, true);
    gpio_put(LED_PIN, false);

    // Buttons
    gpio_init(Greenbuttonpin);
    gpio_set_dir(Greenbuttonpin, false);
    gpio_pull_up(Greenbuttonpin);

    gpio_init(Redbuttonpin);
    gpio_set_dir(Redbuttonpin, false);
    gpio_pull_up(Redbuttonpin);

    // TinyUSB
    tud_init(BOARD_TUD_RHPORT);

    while (1)
    {
        tud_task();
        led_blinking_task();
        hid_task();
    }
}

void hid_task(void)
{
    const uint32_t interval_ms = 10;
    static uint32_t start_ms = 0;

    if (to_ms_since_boot(get_absolute_time()) - start_ms < interval_ms) return;
    start_ms += interval_ms;

    if (!tud_hid_ready()) {
        // USB HID not ready yet
        return;
    }

    bool green_pressed = !gpio_get(Greenbuttonpin);
    bool red_pressed   = !gpio_get(Redbuttonpin);

    // Print button state
    printf("Buttons - Green: %d, Red: %d\n", green_pressed, red_pressed);

    static bool prev_green = false;
    static bool prev_red   = false;

    uint8_t buttons = 0;
    if (green_pressed) buttons |= MOUSE_BUTTON_LEFT;
    if (red_pressed)   buttons |= MOUSE_BUTTON_RIGHT;

    if (buttons != ((prev_green ? MOUSE_BUTTON_LEFT : 0) | (prev_red ? MOUSE_BUTTON_RIGHT : 0))) {
        printf("Sending HID report: buttons = 0x%02X\n", buttons);
        tud_hid_mouse_report(REPORT_ID_MOUSE, buttons, 0, 0, 0, 0);
    }

    prev_green = green_pressed;
    prev_red   = red_pressed;

    gpio_put(LED_PIN, green_pressed || red_pressed);
}

// Minimal HID callbacks
uint16_t tud_hid_get_report_cb(uint8_t instance, uint8_t report_id,
                               hid_report_type_t report_type,
                               uint8_t* buffer, uint16_t reqlen)
{
    (void) instance; (void) report_id; (void) report_type;
    (void) buffer; (void) reqlen;
    return 0;
}

void tud_hid_set_report_cb(uint8_t instance, uint8_t report_id,
                           hid_report_type_t report_type,
                           const uint8_t* buffer, uint16_t bufsize)
{
    (void) instance; (void) report_id; (void) report_type;
    (void) buffer; (void) bufsize;
}

void led_blinking_task(void)
{
    static uint32_t start_ms = 0;
    static bool led_state = false;

    if (!blink_interval_ms) return;

    if (to_ms_since_boot(get_absolute_time()) - start_ms < blink_interval_ms) return;
    start_ms += blink_interval_ms;

    led_state = !led_state;
    gpio_put(PICO_DEFAULT_LED_PIN, led_state);
    printf("Blink LED toggled: %d\n", led_state);
}
