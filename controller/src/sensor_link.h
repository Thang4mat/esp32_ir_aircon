#pragma once
#include <stdint.h>
#include <string.h>

#include "sensor_packet.h"

// Nhận số đo phòng từ node cảm biến (ESP32-C3 + SHT40) qua ESP-NOW.
//
// File này chỉ có logic thuần (kiểm gói, giữ giá trị mới nhất, tính trạng thái none/ok/stale),
// không gọi esp_now và không đọc millis(): thời gian truyền vào qua tham số, nên test được
// trên PC. Phần nối với ESP-NOW (callback, khóa giữa hai task) nằm trong main.cpp.
//
// Dữ liệu chỉ nằm trong RAM: khởi động lại thì về "none" cho tới khi nhận gói đầu tiên
// (node gửi mỗi ~32 giây).

enum class SensorStatus : uint8_t {
  None = 0,   // chưa nhận gói hợp lệ nào từ lúc khởi động
  Ok = 1,     // gói hợp lệ gần nhất chưa quá stale_ms
  Stale = 2   // quá stale_ms không có gói hợp lệ: không được dùng số đo cũ
};

enum class SensorRx : uint8_t { Accepted, WrongSender, BadLength, BadVersion, BadFlags, BadRange };

struct SensorSnapshot {
  SensorStatus status = SensorStatus::None;
  int16_t temp_x100 = 0;
  uint16_t hum_x100 = 0;
  uint16_t battery_mv = 0;
  bool usb = false;
  bool critical = false;
  uint32_t age_ms = 0;  // tuổi gói hợp lệ gần nhất; 0 khi None
};

// Bộ đếm để loop() ghi log (callback ESP-NOW không được in log).
struct SensorEvents {
  uint32_t rx_count = 0;      // số gói được chấp nhận
  uint32_t reject_count = 0;  // số gói bị từ chối
  SensorRx last_reject = SensorRx::Accepted;
  uint8_t last_reject_mac[6] = {0, 0, 0, 0, 0, 0};
};

class SensorLink {
 public:
  SensorLink(const uint8_t node_mac[6], uint32_t stale_ms) : stale_ms_(stale_ms) {
    memcpy(node_mac_, node_mac, 6);
  }

  // Gọi từ callback nhận ESP-NOW. now_ms = millis() lúc nhận.
  SensorRx onPacket(const uint8_t* src_mac, const uint8_t* data, int len, uint32_t now_ms) {
    if (memcmp(src_mac, node_mac_, 6) != 0) return reject(SensorRx::WrongSender, src_mac);

    sensor_packet::Packet p;
    switch (sensor_packet::decode(data, len, p)) {
      case sensor_packet::Status::Ok: break;
      case sensor_packet::Status::BadLength: return reject(SensorRx::BadLength, src_mac);
      case sensor_packet::Status::BadVersion: return reject(SensorRx::BadVersion, src_mac);
      case sensor_packet::Status::BadFlags: return reject(SensorRx::BadFlags, src_mac);
      case sensor_packet::Status::BadRange: return reject(SensorRx::BadRange, src_mac);
    }

    pkt_ = p;
    last_rx_ms_ = now_ms;
    have_ = true;
    events_.rx_count++;
    return SensorRx::Accepted;
  }

  // now_ms phải được lấy trong cùng vùng khóa với onPacket() (xem main.cpp), để now_ms luôn
  // >= thời điểm nhận gói cuối. Tuổi gói tính bằng phép trừ uint32_t nên đúng cả khi millis() tràn.
  SensorSnapshot snapshot(uint32_t now_ms) const {
    SensorSnapshot s;
    if (!have_) return s;
    s.temp_x100 = pkt_.temp_x100;
    s.hum_x100 = pkt_.hum_x100;
    s.battery_mv = pkt_.battery_mv;
    s.usb = (pkt_.flags & sensor_packet::kFlagUsb) != 0;
    s.critical = (pkt_.flags & sensor_packet::kFlagCritical) != 0;
    s.age_ms = now_ms - last_rx_ms_;
    s.status = (s.age_ms > stale_ms_) ? SensorStatus::Stale : SensorStatus::Ok;
    return s;
  }

  const SensorEvents& events() const { return events_; }

 private:
  SensorRx reject(SensorRx why, const uint8_t* src_mac) {
    events_.reject_count++;
    events_.last_reject = why;
    memcpy(events_.last_reject_mac, src_mac, 6);
    return why;
  }

  uint8_t node_mac_[6];
  uint32_t stale_ms_;
  sensor_packet::Packet pkt_ = {};
  uint32_t last_rx_ms_ = 0;
  bool have_ = false;
  SensorEvents events_;
};
