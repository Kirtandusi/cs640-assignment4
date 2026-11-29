#include <Arduino.h>
#include <WiFi.h>
#include <lwip/sockets.h>
#include <errno.h>
#include <stdarg.h>
#include "transport.h"
#ifdef A4_Q4
#include "window_repeat.h"
#endif

#ifndef A4_AP
#error Select the ap or transmitter PlatformIO environment.
#endif

constexpr char kSsid[] = "CS640-A4-10";
constexpr char kPassword[] = "cs640wifi";
#ifndef Q2_FAULT
#define Q2_FAULT 0
#endif
#ifdef A4_Q4
constexpr char kRun[] = "q4-loss";
#elif defined(Q3_DELAY_MS)
constexpr const char *kRun = Q3_DELAY_MS ? "q3-slow" : "q3-fast";
#else
constexpr const char *kRun = Q2_FAULT == 1 ? "q2-loss" :
                             Q2_FAULT == 2 ? "q2-corrupt" : "q2-normal";
#endif
QueueHandle_t messages;
int rawSocket = -1;

// A complete Q1 run fits in this RAM transcript. It survives monitor reconnects,
// but not a board reset or power loss. No flash writes are required.
constexpr size_t kLogCapacity = 49152;
char transcript[kLogCapacity];
size_t transcriptLength = 0;
bool transcriptFull = false;
SemaphoreHandle_t logMutex;

void logMessage(const char *format, ...) {
  char line[768];
  xSemaphoreTake(logMutex, portMAX_DELAY);
  const int prefix = snprintf(line, sizeof(line), "[%lu ms][%s] ",
      static_cast<unsigned long>(millis()), kRun);
  va_list args;
  va_start(args, format);
  vsnprintf(line + prefix, sizeof(line) - prefix, format, args);
  va_end(args);
  const size_t length = strlen(line);
  if (transcriptLength + length < kLogCapacity) {
    memcpy(transcript + transcriptLength, line, length);
    transcriptLength += length;
  } else if (!transcriptFull) {
    transcriptFull = true;
    Serial.println("TRANSCRIPT FULL: subsequent lines are live-only");
  }
  Serial.print(line);
  xSemaphoreGive(logMutex);
}
#define LOG(...) logMessage(__VA_ARGS__)

void replayLog() {
  xSemaphoreTake(logMutex, portMAX_DELAY);
  Serial.printf("\n=== SAVED TRANSCRIPT BEGIN role=%s bytes=%u truncated=%s ===\n",
                A4_AP ? "AP" : "transmitter", static_cast<unsigned>(transcriptLength),
                transcriptFull ? "yes" : "no");
  Serial.write(reinterpret_cast<const uint8_t *>(transcript), transcriptLength);
  Serial.println("=== SAVED TRANSCRIPT END (replay, not a new run) ===");
  xSemaphoreGive(logMutex);
}

void fatal(const char *reason) {
  LOG("FATAL: %s errno=%d\n", reason, errno);
  for (;;) delay(1000);
}

#if A4_AP
#ifdef Q3_DELAY_MS
SemaphoreHandle_t receiverMutex, readable;
uint32_t accepted = 0;
sockaddr_in peer{};
#ifdef A4_Q4
WindowRepeat repeat;
SemaphoreHandle_t readPermit;
bool firstReadReleased = false;
#endif

// Caller holds receiverMutex across the queue change, ACK and trace.
void advertise(const char *event, uint32_t seq, uint16_t length) {
  const unsigned q = uxQueueMessagesWaiting(messages);
#ifdef A4_Q4
  repeat.advertised(accepted, 8 - q, millis());
#endif
  uint8_t ack[a4::kHeader]{};
  a4::write16(ack, 6401);
  a4::write16(ack + 2, 6400);
  a4::write32(ack + 8, accepted);
  a4::write16(ack + 14, 8 - q);
  a4::write32(ack + 16, a4::crc32(ack, sizeof(ack)));
  const int sent = sendto(rawSocket, ack, sizeof(ack), 0,
      reinterpret_cast<sockaddr *>(&peer), sizeof(peer));
  LOG("FLOW event=%s seq=%lu length=%u ack=%lu Q=%u W=%u ack_bytes=%d\n",
      event, seq, length, accepted, q, 8 - q, sent);
}
#endif
void applicationTask(void *) {
  a4::Message message{};
  uint32_t expected = 1;
  uint32_t totalBytes = 0;
  bool allValid = true;
  for (;;) {
    const uint32_t started = millis();
    LOG("APP WAIT: blocking on port 6401 queue wait_start_ms=%lu expected=%lu\n",
        static_cast<unsigned long>(started), static_cast<unsigned long>(expected));
    // Blocks without polling when the eight-slot application queue is empty.
#ifdef Q3_DELAY_MS
#ifdef A4_Q4
    // One permit for the controlled read, another after DATA 9 arrives.
    if (expected <= 2) xSemaphoreTake(readPermit, portMAX_DELAY);
#endif
    if (Q3_DELAY_MS) vTaskDelay(pdMS_TO_TICKS(Q3_DELAY_MS));
    xSemaphoreTake(readable, portMAX_DELAY);
    xSemaphoreTake(receiverMutex, portMAX_DELAY);
    if (xQueueReceive(messages, &message, 0) != pdTRUE) fatal("receive slot accounting");
    advertise("read", a4::read32(message.payload), message.length);
    xSemaphoreGive(receiverMutex);
#else
    if (xQueueReceive(messages, &message, portMAX_DELAY) != pdTRUE) continue;
#endif
    const uint32_t delivered = millis();
    const bool valid = a4::verify(message, expected);
    allValid = allValid && valid;
    totalBytes += message.length;
    LOG("APP delivery number=%lu expected=%lu length=%u wait_ms=%lu Q=%u verify=%s\n",
        static_cast<unsigned long>(a4::read32(message.payload)),
        static_cast<unsigned long>(expected), message.length,
        static_cast<unsigned long>(delivered - started),
        static_cast<unsigned>(uxQueueMessagesWaiting(messages)), valid ? "PASS" : "FAIL");
    if (expected == a4::kMessages) {
      LOG("APP SUMMARY messages=%lu bytes=%lu order/length/every-byte=%s\n",
          a4::kMessages, static_cast<unsigned long>(totalBytes), allValid ? "PASS" : "FAIL");
    }
    LOG("APP timing wait_start_ms=%lu delivery_ms=%lu blocked_interval_ms=%lu\n",
        static_cast<unsigned long>(started), static_cast<unsigned long>(delivered),
        static_cast<unsigned long>(delivered - started));
    if (expected > a4::kMessages) {
      LOG("RUN INVALID: extra delivery after final message; reset BOTH boards for a new run (serial r).\n");
    }
    ++expected;
  }
}

#endif

// recv() includes IPv4, while sendto() takes just the transport packet.
uint8_t *receiveHeader(uint8_t (&packet)[1536], size_t &length, bool wait) {
  const int size = recv(rawSocket, packet, sizeof(packet), wait ? 0 : MSG_DONTWAIT);
  if (size < 20 || packet[0] >> 4 != 4 || packet[9] != 253) return nullptr;
  const size_t ihl = (packet[0] & 15) * 4;
  if (ihl < 20 || ihl + a4::kHeader > static_cast<size_t>(size) ||
      a4::read16(packet + 2) != size || (a4::read16(packet + 6) & 0x3fff)) return nullptr;
  length = size - ihl;
  return packet + ihl;
}

#if A4_AP
void transportTask(void *) {
  uint8_t packet[1536];
  a4::Message message{};
#ifndef Q3_DELAY_MS
  uint32_t accepted = 0;
  sockaddr_in peer{};
#endif
  peer.sin_family = AF_INET;
  bool injected = false;
  for (;;) {
    size_t size;
#ifdef A4_Q4
    xSemaphoreTake(receiverMutex, portMAX_DELAY);
    if (repeat.due(millis())) advertise("periodic", repeat.zeroAck, 0);
    xSemaphoreGive(receiverMutex);
#endif
    auto *header = receiveHeader(packet, size, true);
    if (!header) continue;
    const uint32_t seq = a4::read32(header + 4);
    if (accepted == 0 && seq != 1) continue;
    if (accepted && memcmp(packet + 12, &peer.sin_addr, 4)) continue;
    if (Q2_FAULT == 1 && !injected && seq == 3) {
      injected = true;
      LOG("FAULT drop first DATA 3 before CRC length=%u\n", a4::read16(header + 12));
      continue;
    }
    uint32_t received = 0, computed = 0;
    if (!a4::decode(header, size, message, received, computed)) {
      LOG("discard DATA seq=%lu received_crc=%08lx computed_crc=%08lx\n", seq, received, computed);
      continue;
    }
#ifdef Q3_DELAY_MS
    xSemaphoreTake(receiverMutex, portMAX_DELAY);
#endif
    const char *result;
    if (seq <= accepted) result = "duplicate";
    else if (seq != accepted + 1) result = "out-of-order";
    else if (xQueueSend(messages, &message, 0) != pdTRUE) result = "queue-full";
    else {
      result = "accepted";
      if (!accepted) {
        memcpy(&peer.sin_addr, packet + 12, 4);
        LOG("sender IP=%s\n", inet_ntoa(peer.sin_addr));
      }
      ++accepted;
#ifdef A4_Q4
      if (repeat.accept(seq)) LOG("accepted DATA %lu ends repeats for Z=%lu\n", seq, repeat.zeroAck);
      if (seq == 9) {
        LOG("DATA 9 accepted; resuming normal application reads\n");
        xSemaphoreGive(readPermit);
      }
#endif
#ifdef Q3_DELAY_MS
      xSemaphoreGive(readable);
#endif
    }
#ifdef Q3_DELAY_MS
    advertise(result, seq, message.length);
    xSemaphoreGive(receiverMutex);
#else
    uint8_t ack[a4::kHeader]{};
    a4::write16(ack, 6401);
    a4::write16(ack + 2, 6400);
    a4::write32(ack + 8, accepted);
    a4::write16(ack + 14, 4);
    a4::write32(ack + 16, a4::crc32(ack, sizeof(ack)));
    int sent = sendto(rawSocket, ack, sizeof(ack), 0, reinterpret_cast<sockaddr *>(&peer), sizeof(peer));
    LOG("RX DATA seq=%lu length=%u %s; TX ACK=%lu Window=4 result=%d\n",
        seq, message.length, result, accepted, sent);
#endif
  }
}
#else
a4::Message slots[8];
SemaphoreHandle_t freeSlots, readySlots;
a4::Message &slot(uint32_t seq) { return slots[(seq - 1) % 8]; }

void applicationTask(void *) {
  for (uint32_t seq = 1; seq <= a4::kMessages; ++seq) {
    xSemaphoreTake(freeSlots, portMAX_DELAY);
    a4::generate(slot(seq), seq);
    xSemaphoreGive(readySlots);
  }
  vTaskDelete(nullptr);
}

void transportTask(void *) {
  sockaddr_in peer{};
  peer.sin_family = AF_INET;
  peer.sin_addr.s_addr = inet_addr("192.168.4.1");
  uint8_t packet[1536];
  uint32_t acked = 0, highest = 0, ready = 0, timer = 0, first = 0;
  uint32_t limit = 1;
  bool injected = false, started = false;
  auto transmit = [&](uint32_t seq, bool retry) {
    size_t size = a4::encode(packet, slot(seq));
    int sent = sendto(rawSocket, packet, size, 0, reinterpret_cast<sockaddr *>(&peer), sizeof(peer));
    LOG("TX %s seq=%lu length=%u result=%d As=%lu\n",
        retry ? "retry" : "first", seq, slot(seq).length, sent, acked);
    return sent == static_cast<int>(size);
  };
  while (acked < a4::kMessages) {
    if (started && millis() - first >= 180000) {
      LOG("RUN FAILED deadline As=%lu highest=%lu\n", acked, highest);
      break;
    }
    while (xSemaphoreTake(readySlots, 0) == pdTRUE) ++ready;
    while (highest < ready && highest < limit) {
      const uint32_t now = millis();
      if (!started) { started = true; first = now; }
      if (!transmit(highest + 1, false)) break;
      if (highest == acked) timer = now;
      ++highest;
      LOG("outstanding=%lu..%lu timer_start_ms=%lu\n", acked + 1, highest, timer);
    }
    size_t size;
    auto *h = receiveHeader(packet, size, false);
    if (h && size == a4::kHeader && !memcmp(packet + 12, &peer.sin_addr, 4)) {
      const uint32_t ack = a4::read32(h + 8);
#ifdef A4_Q4
      if (!injected && ack == 8 && a4::read16(h + 14) == 1) {
        injected = true;
        LOG("FAULT dropped first ACK (8,1) As=%lu R=%lu outstanding=%lu\n",
            acked, limit, highest - acked);
        continue;
      }
#endif
      if (Q2_FAULT == 2 && !injected && ack == 20) {
        injected = true;
        h[15] ^= 1;
        LOG("FAULT first ACK 20 byte 15 XOR 01 before CRC\n");
      }
      uint32_t received = a4::read32(h + 16);
      a4::write32(h + 16, 0);
      uint32_t computed = a4::crc32(h, size);
      const uint16_t window = a4::read16(h + 14);
#ifdef Q3_DELAY_MS
      const bool validWindow = window <= 8;
#else
      const bool validWindow = window == 4;
#endif
      if (received != computed || a4::read16(h) != 6401 || a4::read16(h + 2) != 6400 ||
          a4::read32(h + 4) || a4::read16(h + 12) || !validWindow || ack > highest) {
        LOG("reject ACK=%lu Window=%u received_crc=%08lx computed_crc=%08lx As=%lu highest=%lu\n",
            ack, a4::read16(h + 14), received, computed, acked, highest);
      } else {
        const uint32_t previous = limit;
        if ((ack || acked) && ack + window > limit) limit = ack + window;
        LOG("RX valid ACK=%lu Window=%u previous_As=%lu R_before=%lu R=%lu highest=%lu\n",
            ack, window, acked, previous, limit, highest);
        if (ack > acked) {
          timer = millis();
          while (acked < ack) { ++acked; xSemaphoreGive(freeSlots); }
        }
#ifdef A4_Q4
        if (acked == 8 && window == 0 && highest == acked)
          LOG("ACK (8,0) confirmed; outstanding=0. Type 1 on AP to release one read.\n");
#endif
      }
    }
    if (highest > acked && millis() - timer >= 500) {
      LOG("TIMEOUT timer_start_ms=%lu elapsed_ms=%lu retransmit=%lu..%lu\n",
          timer, millis() - timer, acked + 1, highest);
      for (uint32_t seq = acked + 1; seq <= highest; ++seq) transmit(seq, true);
      timer = millis();
    }
    vTaskDelay(1);
  }
  if (acked == a4::kMessages) LOG("TX complete valid ACK %lu\n", acked);
  vTaskDelete(nullptr);
}
#endif

void setup() {
  Serial.begin(115200);
  delay(1000);
  logMutex = xSemaphoreCreateMutex();
  if (!logMutex) {
    Serial.println("FATAL: log mutex allocation");
    for (;;) delay(1000);
  }
  LOG("RUN BEGIN; serial commands: l=replay saved transcript, r=restart board\n");
#ifdef A4_Q4
  LOG("firmware=a4-q4-v1 role=%s N=32 slots=8 app_delay=0 initial_reads=paused data_timer_ms=500 update_timer_ms=500 fault=drop-first-ACK(8,1)\n",
      A4_AP ? "AP" : "transmitter");
#elif defined(Q3_DELAY_MS)
  LOG("firmware=a4-q3-v1 role=%s N=32 slots=8 app_delay=%u initial_pause=none timer_ms=500 faults=none\n",
      A4_AP ? "AP" : "transmitter", Q3_DELAY_MS);
#else
  LOG("firmware=a4-q2-v1 role=%s N=20 slots=8 app_delay=0 Window=4 timer_ms=500 fault=%s\n",
      A4_AP ? "AP" : "transmitter", kRun);
#endif
  const uint8_t crcTest[] = "123456789";
  if (a4::crc32(crcTest, 9) != 0xcbf43926) fatal("CRC self-test failed");
  LOG("CRC self-test 123456789 = CBF43926 PASS\n");
#if A4_AP
#ifdef Q3_DELAY_MS
#ifdef A4_Q4
  readPermit = xSemaphoreCreateBinary();
  if (!readPermit) fatal("read permit allocation");
#endif
  receiverMutex = xSemaphoreCreateMutex();
  readable = xSemaphoreCreateCounting(8, 0);
  if (!receiverMutex || !readable) fatal("receiver synchronization allocation");
#endif
  messages = xQueueCreate(8, sizeof(a4::Message));
  if (!messages) fatal("queue allocation");
#else
  freeSlots = xSemaphoreCreateCounting(8, 8);
  readySlots = xSemaphoreCreateCounting(8, 0);
  if (!freeSlots || !readySlots) fatal("sender semaphore allocation");
#endif
  // Initialize the IP stack without advertising an AP yet.
  WiFi.mode(WIFI_STA);
  rawSocket = socket(AF_INET, SOCK_RAW, 253);
  if (rawSocket < 0) fatal("raw protocol-253 socket");
#if A4_AP
#ifdef A4_Q4
  // Wake even without inbound DATA so a lost update cannot stall the link.
  timeval pollInterval{0, 10000};
  if (setsockopt(rawSocket, SOL_SOCKET, SO_RCVTIMEO, &pollInterval, sizeof(pollInterval)) < 0)
    fatal("window timer socket timeout");
#endif
  const IPAddress ip(192, 168, 4, 1), mask(255, 255, 255, 0);
#ifdef Q3_DELAY_MS
  // Q3 sends a window update from the reader while its payload is on the stack.
  constexpr unsigned applicationStackBytes = 8192;
#else
  constexpr unsigned applicationStackBytes = 4096;
#endif
  if (xTaskCreate(applicationTask, "application", applicationStackBytes, nullptr, 1, nullptr) != pdPASS ||
      xTaskCreate(transportTask, "transport", 6144, nullptr, 2, nullptr) != pdPASS)
    fatal("task creation");
  // softAPConfig also enables the AP: receiver resources must exist first.
  if (!WiFi.softAPConfig(ip, ip, mask)) fatal("AP address configuration");
  if (!WiFi.softAP(kSsid, kPassword, 1, false, 1)) fatal("AP startup");
  WiFi.mode(WIFI_AP);
  LOG("AP READY SSID=%s IP=%s /24 DHCP enabled protocol=253 port=6401\n",
      kSsid, WiFi.softAPIP().toString().c_str());
#else
  WiFi.begin(kSsid, kPassword);
  while (WiFi.status() != WL_CONNECTED || WiFi.localIP() == IPAddress(0, 0, 0, 0)) delay(100);
  LOG("Client IP=%s AP IP=%s\n", WiFi.localIP().toString().c_str(), WiFi.gatewayIP().toString().c_str());
  if (xTaskCreate(applicationTask, "application", 4096, nullptr, 1, nullptr) != pdPASS ||
      xTaskCreate(transportTask, "transport", 6144, nullptr, 2, nullptr) != pdPASS)
    fatal("task creation");
#endif
}
void loop() {
  if (Serial.available()) {
    const int command = Serial.read();
#if A4_AP && defined(A4_Q4)
    if (command == '1') {
      xSemaphoreTake(receiverMutex, portMAX_DELAY);
      if (!firstReadReleased && accepted == 8) {
        firstReadReleased = true;
        xSemaphoreGive(readPermit);
        LOG("released exactly one read; further reads paused until DATA 9\n");
      } else {
        LOG("read command ignored accepted=%lu released=%u\n", accepted, firstReadReleased);
      }
      xSemaphoreGive(receiverMutex);
    }
#endif
    if (command == 'l' || command == 'L') replayLog();
    if (command == 'r' || command == 'R') {
      LOG("Restart requested; RAM transcript will be cleared.\n");
      Serial.flush();
      ESP.restart();
    }
  }
  delay(20);
}
