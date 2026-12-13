/*
 * Status LED feedback (onboard LED on GPIO 2, active high).
 *
 * Patterns:
 *   - Solid ON     : no WiFi, no MQTT
 *   - Quick blink  : WiFi connected, MQTT not connected (0.5 s on / 0.5 s off)
 *   - Slow blink   : WiFi + MQTT connected             (1 s on / 1 s off)
 */
#pragma once

#include <stdbool.h>
#include "config.h" // STATUS_LED_ENABLED

#if STATUS_LED_ENABLED

/*
 * Configures GPIO 2 and starts the LED control task.
 * LED turns solid ON immediately (initial state: nothing connected).
 * Call once at the start of app_main().
 */
void status_led_init(void);

/* Called by the WiFi event handler on GOT_IP / DISCONNECTED. */
void status_led_set_wifi(bool connected);

/* Called by the MQTT event handler on CONNECTED / DISCONNECTED. */
void status_led_set_mqtt(bool connected);

#else

// Feature disabled: calls compile away to nothing (no task, no GPIO usage)
static inline void status_led_init(void) {}
static inline void status_led_set_wifi(bool connected) { (void)connected; }
static inline void status_led_set_mqtt(bool connected) { (void)connected; }

#endif // STATUS_LED_ENABLED
