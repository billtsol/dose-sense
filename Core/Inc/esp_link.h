#ifndef ESP_LINK_H
#define ESP_LINK_H

#include "main.h"
#include "dose_config.h"
#include "dose_today.h"

/* UART4 link to the ESP32-C3 (D1 / PA0 = TX, D0 / PA1 = RX, 115200 8N1).
   Frames are ASCII lines "$BODY*XX\n", XX = XOR of all BODY bytes in hex.
     STM32 -> ESP32: DAY,<YYYYMMDD>,<b1>;<b2>;...;<b7>,<seq>
                     each box is T<HHMM> (taken), M<HHMM> (missed) or - (not tracked)
     ESP32 -> STM32: ACK,<seq>   WIFI,UP   WIFI,DOWN
   A summary is resent after 500 ms without ACK (3 tries), then every 30 s until acknowledged. */

/* Starts the circular DMA reception. */
void esp_link_init(void);

/* Parses received frames and handles resends. Call from the main loop. */
void esp_link_poll(void);

/* Queues today's summary (replaces any summary still waiting for an ACK). */
void esp_link_send_day_summary(const dose_today_t *today, const dose_config_t *cfg);

/* 1 while a summary is waiting for its ACK. */
uint8_t esp_link_summary_busy(void);

/* 1 once after the ESP32 acknowledged the last queued summary. */
uint8_t esp_link_take_summary_acked(void);

/* 1 if the ESP32 recently reported WIFI,UP. */
uint8_t esp_link_wifi_up(void);

#endif
