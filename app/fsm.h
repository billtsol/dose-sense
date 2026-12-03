#ifndef FSM_H
#define FSM_H

#include <stdint.h>

typedef enum
{
  FSM_INIT = 0,
  FSM_IDLE,
  FSM_DOSE_DUE,
  FSM_AWAIT_CONFIRM,
  FSM_DOSE_TAKEN,
  FSM_WRONG_SLOT,
  FSM_MISSED_DOSE,
  FSM_SETUP,
  FSM_FAULT
} fsm_state_t;

typedef enum
{
  FAULT_NONE = 0x00u,
  FAULT_I2C = 0x01u,
  FAULT_EEPROM_CRC = 0x02u,
  FAULT_SENSOR = 0x04u
} fsm_fault_t;

typedef struct
{
  uint8_t type;
  uint8_t slot;
  uint8_t hour;
  uint8_t minute;
  uint8_t day;
  uint8_t month;
} fsm_log_entry_t;

#endif