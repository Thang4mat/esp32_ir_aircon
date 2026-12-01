#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

// ESP-NOW packet: sensor node (ESP32-C3 + SHT40) -> aircon controller (ESP32 DevKit).
//
// MASTER COPY: repo esp32_ir_aircon, controller/src/sensor_packet.h (has PC tests).
// Repo sht40 keeps a byte-identical copy in src/sensor_packet.h. Check with:
//   diff esp32_ir_aircon/controller/src/sensor_packet.h sht40/src/sensor_packet.h
// Any layout change MUST bump kVersion. The receiver drops packets of another version.
//
// Plain C++11 on purpose (Arduino-ESP32 2.x builds with -std=gnu++11).

namespace sensor_packet {

constexpr uint8_t kVersion = 1;

// flags bits
constexpr uint8_t kFlagUsb = 1 << 0;       // node on USB power: battery voltage is unreliable
constexpr uint8_t kFlagCritical = 1 << 1;  // battery below the safe floor, recharge now
constexpr uint8_t kKnownFlags = kFlagUsb | kFlagCritical;

// SHT40 operating range (datasheet): -40..125 C, 0..100 %RH. Values x100.
constexpr int16_t kTempMinX100 = -4000;
constexpr int16_t kTempMaxX100 = 12500;
constexpr uint16_t kHumMaxX100 = 10000;

struct __attribute__((packed)) Packet {
  uint8_t version;
  int16_t temp_x100;    // little-endian (both ESP32 families)
  uint16_t hum_x100;
  uint16_t battery_mv;
  uint8_t flags;
};
static_assert(sizeof(Packet) == 8, "Packet layout changed: bump kVersion and update both repos");

enum class Status : uint8_t { Ok, BadLength, BadVersion, BadFlags, BadRange };

inline bool tempInRange(int16_t t) { return t >= kTempMinX100 && t <= kTempMaxX100; }
inline bool humInRange(uint16_t h) { return h <= kHumMaxX100; }

// Sender side. Returns false (and writes nothing useful) when temperature or humidity is
// outside the sensor's physical range or NaN: the node must not send bad data.
inline bool encode(Packet& out, float temp_c, float hum_pct, float battery_v, bool usb,
                   bool critical) {
  if (!(temp_c >= -40.0f && temp_c <= 125.0f)) return false;
  if (!(hum_pct >= 0.0f && hum_pct <= 100.0f)) return false;
  if (!(battery_v >= 0.0f && battery_v <= 65.0f)) return false;
  out.version = kVersion;
  out.temp_x100 = static_cast<int16_t>(lroundf(temp_c * 100.0f));
  out.hum_x100 = static_cast<uint16_t>(lroundf(hum_pct * 100.0f));
  out.battery_mv = static_cast<uint16_t>(lroundf(battery_v * 1000.0f));
  out.flags = static_cast<uint8_t>((usb ? kFlagUsb : 0) | (critical ? kFlagCritical : 0));
  return true;
}

// Receiver side. Checks length, version, unknown flag bits and value ranges.
inline Status decode(const uint8_t* data, int len, Packet& out) {
  if (len != static_cast<int>(sizeof(Packet))) return Status::BadLength;
  memcpy(&out, data, sizeof(Packet));
  if (out.version != kVersion) return Status::BadVersion;
  if ((out.flags & ~kKnownFlags) != 0) return Status::BadFlags;
  if (!tempInRange(out.temp_x100) || !humInRange(out.hum_x100)) return Status::BadRange;
  return Status::Ok;
}

}  // namespace sensor_packet
