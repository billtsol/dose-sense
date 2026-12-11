#include "esp_link.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern UART_HandleTypeDef huart4;

#define RX_DMA_SIZE        128u
#define LINE_MAX           64u
#define FRAME_MAX          128u
#define TX_TIMEOUT_MS      50u
#define ACK_TIMEOUT_MS     500u
#define ACK_TRIES          3u
#define RETRY_PERIOD_MS    30000u
#define WIFI_STALE_MS      90000u   /* the ESP32 reports its WiFi state every 30 s */

typedef enum
{
  SUMMARY_IDLE = 0,
  SUMMARY_WAIT_ACK,
  SUMMARY_BACKOFF,
  SUMMARY_ACKED
} summary_state_t;

static uint8_t          rx_dma[RX_DMA_SIZE];
static uint16_t         rx_tail;
static volatile uint8_t rx_restarted;
static char             line[LINE_MAX];
static uint8_t          line_len;

static char             summary_body[FRAME_MAX];
static uint16_t         summary_seq;
static summary_state_t  summary_state;
static uint8_t          summary_tries;
static uint32_t         summary_sent_ms;

static uint8_t          wifi_up;
static uint32_t         wifi_report_ms;

/* XOR of all bytes, the frame checksum. */
static uint8_t checksum(const char *s, size_t len)
{
  uint8_t cs = 0;

  for (size_t i = 0; i < len; i++)
  {
    cs ^= (uint8_t)s[i];
  }
  return cs;
}

/* Sends "$body*XX\n". */
static void send_frame(const char *body)
{
  char frame[FRAME_MAX + 8u];
  size_t len = strlen(body);
  int n = snprintf(frame, sizeof(frame), "$%s*%02X\n", body, checksum(body, len));

  if (n > 0 && (size_t)n < sizeof(frame))
  {
    HAL_UART_Transmit(&huart4, (uint8_t *)frame, (uint16_t)n, TX_TIMEOUT_MS);
  }
}

/* Sends the queued summary and starts its ACK timer. */
static void transmit_summary(void)
{
  send_frame(summary_body);
  summary_sent_ms = HAL_GetTick();
  summary_state = SUMMARY_WAIT_ACK;
  printf("[ESP] -> %s (try %u)\r\n", summary_body, (unsigned)summary_tries);
}

/* Handles one checked frame body from the ESP32. */
static void handle_body(const char *body)
{
  if (strncmp(body, "ACK,", 4) == 0)
  {
    long seq = strtol(body + 4, NULL, 10);
    if (summary_state != SUMMARY_IDLE && summary_state != SUMMARY_ACKED && seq == summary_seq)
    {
      summary_state = SUMMARY_ACKED;
      printf("[ESP] summary %u acknowledged\r\n", (unsigned)summary_seq);
    }
  }
  else if (strcmp(body, "WIFI,UP") == 0 || strcmp(body, "WIFI,DOWN") == 0)
  {
    wifi_up = (body[5] == 'U');
    wifi_report_ms = HAL_GetTick();
  }
}

/* Checks "$BODY*XX" and passes BODY on. */
static void handle_line(void)
{
  line[line_len] = '\0';
  char *star = strrchr(line, '*');

  if (line[0] != '$' || star == NULL || strlen(star) < 3u)
  {
    return;
  }
  uint8_t rx_cs = (uint8_t)strtoul(star + 1, NULL, 16);
  if (rx_cs != checksum(line + 1, (size_t)(star - line - 1)))
  {
    return;
  }
  *star = '\0';
  handle_body(line + 1);
}

/* Feeds one received byte into the line assembler. */
static void rx_byte(char c)
{
  if (c == '$')
  {
    line_len = 0;
  }
  if (c == '\n' || c == '\r')
  {
    if (line_len > 0u)
    {
      handle_line();
    }
    line_len = 0;
  }
  else if (line_len < LINE_MAX - 1u)
  {
    line[line_len++] = c;
  }
  else
  {
    line_len = 0;
  }
}

void esp_link_init(void)
{
  rx_tail = 0;
  line_len = 0;
  summary_state = SUMMARY_IDLE;
  HAL_UART_Receive_DMA(&huart4, rx_dma, RX_DMA_SIZE);
}

void esp_link_poll(void)
{
  uint32_t now = HAL_GetTick();

  if (rx_restarted)
  {
    rx_restarted = 0;
    rx_tail = 0;
    line_len = 0;
  }
  uint16_t head = (uint16_t)(RX_DMA_SIZE - __HAL_DMA_GET_COUNTER(huart4.hdmarx));
  if (head >= RX_DMA_SIZE)
  {
    head = 0;
  }
  while (rx_tail != head)
  {
    rx_byte((char)rx_dma[rx_tail]);
    rx_tail = (uint16_t)((rx_tail + 1u) % RX_DMA_SIZE);
  }

  if (summary_state == SUMMARY_WAIT_ACK && now - summary_sent_ms >= ACK_TIMEOUT_MS)
  {
    if (summary_tries < ACK_TRIES)
    {
      summary_tries++;
      transmit_summary();
    }
    else
    {
      summary_state = SUMMARY_BACKOFF;
      printf("[ESP] no ACK, retry in %u s\r\n", (unsigned)(RETRY_PERIOD_MS / 1000u));
    }
  }
  else if (summary_state == SUMMARY_BACKOFF && now - summary_sent_ms >= RETRY_PERIOD_MS)
  {
    summary_tries = 1;
    transmit_summary();
  }

  if (wifi_up && now - wifi_report_ms >= WIFI_STALE_MS)
  {
    wifi_up = 0;
  }
}

void esp_link_send_day_summary(const dose_today_t *today, const dose_config_t *cfg)
{
  int n = snprintf(summary_body, sizeof(summary_body), "DAY,20%02u%02u%02u,",
                   (unsigned)today->year, (unsigned)today->month, (unsigned)today->date);

  for (uint8_t i = 0; i < DOSE_BOX_COUNT && n > 0 && (size_t)n < sizeof(summary_body); i++)
  {
    char c = dose_today_status_char(today, i);
    const char *sep = (i + 1u < DOSE_BOX_COUNT) ? ";" : "";
    if (c == 'T' || c == 'M')
    {
      n += snprintf(summary_body + n, sizeof(summary_body) - (size_t)n, "%c%02u%02u%s", c,
                    (unsigned)cfg->box[i].hour, (unsigned)cfg->box[i].minute, sep);
    }
    else
    {
      n += snprintf(summary_body + n, sizeof(summary_body) - (size_t)n, "-%s", sep);
    }
  }
  summary_seq++;
  if (n > 0 && (size_t)n < sizeof(summary_body))
  {
    snprintf(summary_body + n, sizeof(summary_body) - (size_t)n, ",%u", (unsigned)summary_seq);
  }
  summary_tries = 1;
  transmit_summary();
}

uint8_t esp_link_summary_busy(void)
{
  return summary_state == SUMMARY_WAIT_ACK || summary_state == SUMMARY_BACKOFF;
}

uint8_t esp_link_take_summary_acked(void)
{
  if (summary_state != SUMMARY_ACKED)
  {
    return 0;
  }
  summary_state = SUMMARY_IDLE;
  return 1;
}

uint8_t esp_link_wifi_up(void)
{
  return wifi_up;
}

/* Overrun / noise stop the circular DMA; start it again. */
void HAL_UART_ErrorCallback(UART_HandleTypeDef *huart)
{
  if (huart == &huart4)
  {
    HAL_UART_AbortReceive(huart);
    HAL_UART_Receive_DMA(huart, rx_dma, RX_DMA_SIZE);
    rx_restarted = 1;
  }
}
