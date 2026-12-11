#include <Arduino.h>
#include <Preferences.h>
#include <WebServer.h>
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
static const size_t LINE_MAX_LEN = 160;
static const size_t SEEN_LEN = 8;
static const size_t BOX_COUNT = 7;
static const size_t HISTORY_DAYS = 60;

static HardwareSerial &stm = Serial1;
static String rxLine;
static long seenSeq[SEEN_LEN];
static size_t seenPos = 0;
static bool lastWifiUp = false;
static uint32_t lastWifiReport = 0;
static uint32_t lastWifiRetry = 0;

/* Day history, one record per day: "YYYYMMDD,<b1>;<b2>;...;<b7>", kept in NVS so it survives a
   reset. Slots are reused round-robin; a record for an existing date replaces it. */
static Preferences prefs;
static String history[HISTORY_DAYS];
static uint8_t historyNext = 0;
static WebServer server(80);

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

static String historyKey(size_t slot)
{
  return "h" + String(slot);
}

/* Loads all saved day records from NVS. */
static void loadHistory()
{
  prefs.begin("dosesense", false);
  historyNext = prefs.getUChar("next", 0) % HISTORY_DAYS;
  for (size_t i = 0; i < HISTORY_DAYS; i++)
  {
    history[i] = prefs.getString(historyKey(i).c_str(), "");
  }
}

/* Saves a day record, replacing the record of the same date if there is one. */
static void storeDay(const String &date, const String &cells)
{
  size_t slot = HISTORY_DAYS;
  for (size_t i = 0; i < HISTORY_DAYS; i++)
  {
    if (history[i].startsWith(date + ","))
    {
      slot = i;
      break;
    }
  }
  if (slot == HISTORY_DAYS)
  {
    slot = historyNext;
    historyNext = (historyNext + 1) % HISTORY_DAYS;
    prefs.putUChar("next", historyNext);
  }
  history[slot] = date + "," + cells;
  prefs.putString(historyKey(slot).c_str(), history[slot]);
}

/* One box of a DAY frame: "-", "T<HHMM>" or "M<HHMM>". */
static bool validCell(const String &cell)
{
  if (cell == "-")
  {
    return true;
  }
  if (cell.length() != 5 || (cell[0] != 'T' && cell[0] != 'M'))
  {
    return false;
  }
  for (size_t i = 1; i < 5; i++)
  {
    if (!isDigit(cell[i]))
    {
      return false;
    }
  }
  return true;
}

/* Checks "<b1>;<b2>;...;<b7>". */
static bool validCells(const String &cells)
{
  size_t count = 0;
  int from = 0;
  while (true)
  {
    int sep = cells.indexOf(';', from);
    String cell = (sep < 0) ? cells.substring(from) : cells.substring(from, sep);
    if (!validCell(cell))
    {
      return false;
    }
    count++;
    if (sep < 0)
    {
      break;
    }
    from = sep + 1;
  }
  return count == BOX_COUNT;
}

/* DAY,<YYYYMMDD>,<cells>,<seq>: today's summary from the STM32, sent after the last dose. */
static void handleDay(const String &body)
{
  int p1 = body.indexOf(',', 4);
  int p2 = body.indexOf(',', p1 + 1);
  if (p1 != 12 || p2 < 0)
  {
    return;
  }
  String date = body.substring(4, p1);
  String cells = body.substring(p1 + 1, p2);
  String seq = body.substring(p2 + 1);
  for (size_t i = 0; i < date.length(); i++)
  {
    if (!isDigit(date[i]))
    {
      return;
    }
  }
  if (!validCells(cells) || seq.length() == 0)
  {
    Serial.printf("bad DAY frame: %s\n", body.c_str());
    return;
  }
  sendFrame("ACK," + seq);
  storeDay(date, cells);
  Serial.printf("DAY %s %s\n", date.c_str(), cells.c_str());
}

/* Table cell for one box: green "Taken HH:MM", red "Missed HH:MM" or grey "-". */
static String cellHtml(const String &cell)
{
  if (cell.length() == 5)
  {
    String hhmm = cell.substring(1, 3) + ":" + cell.substring(3, 5);
    if (cell[0] == 'T')
    {
      return "<td class=\"taken\">Taken " + hhmm + "</td>";
    }
    return "<td class=\"missed\">Missed " + hhmm + "</td>";
  }
  return "<td class=\"none\">-</td>";
}

/* One table row: date, 7 boxes and the taken count. */
static String rowHtml(const String &record)
{
  String date = record.substring(0, 8);
  String cells = record.substring(9);
  String row = "<tr><th>" + date.substring(6, 8) + "/" + date.substring(4, 6) + "/" +
               date.substring(0, 4) + "</th>";
  int taken = 0;
  int tracked = 0;
  int from = 0;
  for (size_t i = 0; i < BOX_COUNT; i++)
  {
    int sep = cells.indexOf(';', from);
    String cell = (sep < 0) ? cells.substring(from) : cells.substring(from, sep);
    from = sep + 1;
    if (cell.length() == 5)
    {
      tracked++;
      taken += (cell[0] == 'T') ? 1 : 0;
    }
    row += cellHtml(cell);
  }
  row += "<td class=\"count\">" + String(taken) + " / " + String(tracked) + "</td></tr>";
  return row;
}

/* GET /: history table, newest day first. */
static void handleRoot()
{
  String sorted[HISTORY_DAYS];
  size_t n = 0;
  for (size_t i = 0; i < HISTORY_DAYS; i++)
  {
    if (history[i].length() > 9)
    {
      sorted[n++] = history[i];
    }
  }
  for (size_t i = 1; i < n; i++)
  {
    for (size_t j = i; j > 0 && sorted[j] > sorted[j - 1]; j--)
    {
      String t = sorted[j];
      sorted[j] = sorted[j - 1];
      sorted[j - 1] = t;
    }
  }

  String html =
    "<!DOCTYPE html><html><head><meta charset=\"utf-8\">"
    "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">"
    "<meta http-equiv=\"refresh\" content=\"30\"><title>DoseSense</title><style>"
    "body{font-family:Segoe UI,Arial,sans-serif;margin:24px;background:#f8fafc;color:#111}"
    "h1{margin:0 0 4px}p{color:#555;margin:0 0 16px}"
    "table{border-collapse:collapse;background:#fff}"
    "th,td{border:1px solid #d1d5db;padding:8px 12px;text-align:center}"
    "thead th{background:#1e3a8a;color:#fff}tbody th{background:#eef2ff}"
    ".taken{background:#bbf7d0;color:#14532d}.missed{background:#fecaca;color:#7f1d1d}"
    ".none{background:#f3f4f6;color:#9ca3af}.count{font-weight:600}"
    "</style></head><body><h1>DoseSense</h1><p>Daily pill history (updated after the last pill of each day)</p>"
    "<table><thead><tr><th>Date</th>";
  for (size_t i = 1; i <= BOX_COUNT; i++)
  {
    html += "<th>Box " + String(i) + "</th>";
  }
  html += "<th>Taken</th></tr></thead><tbody>";
  if (n == 0)
  {
    html += "<tr><td colspan=\"9\" class=\"none\">No data yet</td></tr>";
  }
  for (size_t i = 0; i < n; i++)
  {
    html += rowHtml(sorted[i]);
  }
  html += "</tbody></table></body></html>";
  server.send(200, "text/html", html);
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
  if (body.startsWith("DAY,"))
  {
    handleDay(body);
    return;
  }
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
    if (up)
    {
      Serial.printf("history page: http://%s/\n", WiFi.localIP().toString().c_str());
    }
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
  Serial.println("DoseSense ESP32-C3");
  loadHistory();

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

  server.on("/", handleRoot);
  server.begin();
}

void loop()
{
  pollUart();
  serviceWifi();
  server.handleClient();
}