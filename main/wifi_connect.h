/*
 * WiFi station-mode connection helper.
 */
#pragma once

/*
 * Initializes NVS, netif, the event loop and the WiFi driver, then
 * connects to the network configured in config.h.
 *
 * Blocks until an IP address is obtained. Retries forever on
 * disconnect (handled by the internal event handler).
 */
void wifi_connect(void);
