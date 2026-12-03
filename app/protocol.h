#ifndef PROTOCOL_H
#define PROTOCOL_H

typedef enum
{
  PROTO_WRONG_SLOT = 0,
  PROTO_MISSED_DOSE,
  PROTO_DOSE_TAKEN,
  PROTO_HEARTBEAT,
  PROTO_BOOT
} proto_type_t;

typedef enum
{
  PROTO_WIFI_UNKNOWN = 0,
  PROTO_WIFI_UP,
  PROTO_WIFI_DOWN
} proto_wifi_t;

#endif