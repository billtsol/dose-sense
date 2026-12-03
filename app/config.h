#ifndef CONFIG_H
#define CONFIG_H

#define CFG_SLOT_COUNT              9u
#define CFG_LED_COUNT               10u
#define CFG_LED_BRIGHTNESS          64u

#define CFG_GRACE_MS                (15ul * 60ul * 1000ul)
#define CFG_MISSED_REPEAT_MS        (5ul * 60ul * 1000ul)
#define CFG_MISSED_REPEAT_MAX       3u
#define CFG_TAKEN_SHOW_MS           2000u
#define CFG_FAULT_RETRY_MS          2000u
#define CFG_FAULT_INFO_MS           3000u
#define CFG_SETUP_TIMEOUT_MS        60000u

#define CFG_BUZZ_DUE_ON_MS          200u
#define CFG_BUZZ_DUE_OFF_MS         800u
#define CFG_BUZZ_FAST_ON_MS         100u
#define CFG_BUZZ_FAST_OFF_MS        100u
#define CFG_BUZZ_MISSED_ON_MS       300u
#define CFG_BUZZ_MISSED_OFF_MS      300u
#define CFG_BUZZ_MISSED_COUNT       3u
#define CFG_BUZZ_CHIRP_MS           80u

#define CFG_LID_DEBOUNCE_MS         20u
#define CFG_BTN_DEBOUNCE_MS         30u
#define CFG_ENC_DEBOUNCE_MS         1u
#define CFG_SETUP_HOLD_MS           2000u

#define CFG_I2C_TIMEOUT_MS          10u
#define CFG_ADDR_MCP23017           0x20u
#define CFG_ADDR_DS3231             0x68u
#define CFG_ADDR_AT24C32            0x57u
#define CFG_ADDR_SH1106             0x3Cu

#define CFG_PROTO_ACK_TIMEOUT_MS    500u
#define CFG_PROTO_RETRIES           3u
#define CFG_PROTO_QUEUE_LEN         6u
#define CFG_HEARTBEAT_MIN           5u

#define CFG_RTC_POLL_MS             1000u
#define CFG_SCHEDULE_VERSION        1u
#define CFG_EEPROM_SCHEDULE_ADDR    0x0000u
#define CFG_EEPROM_TEST_ADDR        0x0FE0u
#define CFG_LOG_LEN                 32u

#endif
