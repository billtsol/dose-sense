#include <Arduino.h>
#include <WiFi.h>
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.h.example"
#endif

#ifndef STM_RX_PIN
#define STM_RX_PIN 4
#endif
#ifndef STM_TX_PIN
#define STM_TX_PIN 5
#endif
#ifndef STM_BAUD
#define STM_BAUD 115200
#endif

static const uint32_t WIFI_STATUS_PERIOD_MS = 30000;
static const uint32_t WIFI_RETRY_PERIOD_MS = 10000;
static const size_t LINE_MAX_LEN = 80;
static const size_t SEEN_LEN = 8;

static HardwareSerial &stm = Serial1;
static String rxLine;
static long seenSeq[SEEN_LEN];
static size_t seenPos = 0;
static bool lastWifiUp = false;
static uint32_t lastWifiReport = 0;
static uint32_t lastWifiRetry = 0;

static uint8_t checksum(const String &s, size_t from, size_t to)
{
  uint8_t cs = 0;
  for (size_t i = from; i < to; i++)
  {
    cs ^= (uint8_t)s[i];
  }
  return cs;
}

static void sendFrame(const String &body)
{
  char tail[6];
  uint8_t cs = checksum(body, 0, body.length());
  snprintf(tail, sizeof(tail), "*%02X\n", cs);
  stm.print("$");
  stm.print(body);
  stm.print(tail);
}

static void sendWifiStatus(bool up)
{
  sendFrame(up ? "WIFI,UP" : "WIFI,DOWN");
  lastWifiReport = millis();
}

static bool alreadySeen(long seq)
{
  for (size_t i = 0; i < SEEN_LEN; i++)
  {
    if (seenSeq[i] == seq)
    {
      return true;
    }
  }
  seenSeq[seenPos] = seq;
  seenPos = (seenPos + 1) % SEEN_LEN;
  return false;
}

static void logMbox(const String &type, int slot, const String &hhmm)
{
  Serial.printf("MBOX %s slot=%d time=%s\n", type.c_str(), slot, hhmm.c_str());
}

static void handleLine(const String &line)
{
  int star = line.lastIndexOf('*');
  if (!line.startsWith("$") || star < 2 || (size_t)(star + 3) > line.length())
  {
    return;
  }
  uint8_t rxCs = (uint8_t)strtoul(line.substring(star + 1, star + 3).c_str(), nullptr, 16);
  if (rxCs != checksum(line, 1, star))
  {
    Serial.printf("bad checksum: %s\n", line.c_str());
    return;
  }
  String body = line.substring(1, star);
  if (!body.startsWith("MBOX,"))
  {
    return;
  }
  int p1 = body.indexOf(',', 5);
  int p2 = body.indexOf(',', p1 + 1);
  int p3 = body.indexOf(',', p2 + 1);
  if (p1 < 0 || p2 < 0 || p3 < 0)
  {
    return;
  }
  String type = body.substring(5, p1);
  int slot = body.substring(p1 + 1, p2).toInt();
  String hhmm = body.substring(p2 + 1, p3);
  long seq = body.substring(p3 + 1).toInt();

  sendFrame("ACK," + String(seq));
  if (!alreadySeen(seq))
  {
    logMbox(type, slot, hhmm);
  }
}

static void pollUart()
{
  while (stm.available() > 0)
  {
    char c = (char)stm.read();
    if (c == '$')
    {
      rxLine = "";
    }
    if (c == '\n' || c == '\r')
    {
      if (rxLine.length() > 0)
      {
        handleLine(rxLine);
      }
      rxLine = "";
    }
    else if (rxLine.length() < LINE_MAX_LEN)
    {
      rxLine += c;
    }
    else
    {
      rxLine = "";
    }
  }
}

static void serviceWifi()
{
  bool up = WiFi.status() == WL_CONNECTED;
  uint32_t now = millis();
  if (up != lastWifiUp)
  {
    lastWifiUp = up;
    Serial.printf("wifi %s\n", up ? "UP" : "DOWN");
    sendWifiStatus(up);
  }
  else if (now - lastWifiReport >= WIFI_STATUS_PERIOD_MS)
  {
    sendWifiStatus(up);
  }
  if (!up && now - lastWifiRetry >= WIFI_RETRY_PERIOD_MS)
  {
    lastWifiRetry = now;
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  }
}

void setup()
{
  Serial.begin(115200);
  delay(500);
  Serial.println("DoseSense ESP32-C3 (basic)");

  stm.begin(STM_BAUD, SERIAL_8N1, STM_RX_PIN, STM_TX_PIN);
  for (size_t i = 0; i < SEEN_LEN; i++)
  {
    seenSeq[i] = -1;
  }

  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  lastWifiRetry = millis();
  sendWifiStatus(false);
}

void loop()
{
  pollUart();
  serviceWifi();
}