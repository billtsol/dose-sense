#ifndef DOSE_STORAGE_H
#define DOSE_STORAGE_H

#include "main.h"
#include "dose_config.h"
#include "dose_today.h"

/* Keeps the box setup and today's record in the AT24C32 EEPROM (DS3231 module), so they survive
   power loss. Each record has a magic number, a version and a CRC16; a blank or corrupted record
   reads as "not valid". Every record fits inside one 32-byte EEPROM page.
     0x0000  setup record   (magic, version, 7 x {enabled, hour, minute}, crc)
     0x0020  today record   (magic, version, date, 7 x status, summary_sent, crc) */

/* Loads the setup. Returns 1 if a valid record was found, otherwise cfg is cleared and 0 returned. */
uint8_t dose_storage_load_config(dose_config_t *cfg);

/* Writes the setup record. */
HAL_StatusTypeDef dose_storage_save_config(const dose_config_t *cfg);

/* Loads today's record. Returns 1 if valid (the caller still has to check the date). */
uint8_t dose_storage_load_today(dose_today_t *today);

/* Writes today's record. */
HAL_StatusTypeDef dose_storage_save_today(const dose_today_t *today);

#endif
