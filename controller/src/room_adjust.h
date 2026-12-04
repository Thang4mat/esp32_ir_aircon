#pragma once
// =============================================================================
//  room_adjust.h — "Tự điều chỉnh theo nhiệt độ phòng".
//
//  Chỉ chỉnh nhiệt độ CÀI ĐẶT của máy để nhiệt độ phòng (SHT40) tiến tới mục tiêu. KHÔNG tự
//  bật/tắt máy (cảm biến trong máy nằm sát gió lạnh nên lệch so với phòng thật).
//
//  Luật (số nguyên, nhiệt x100): phòng > mục tiêu + vùng -> hạ cài đặt 1°C; phòng < mục tiêu - vùng
//  -> nâng 1°C; trong vùng -> giữ. Cài đặt chỉ trong ROOM_ADJUST_TEMP_MIN..MAX (chạm biên: dừng).
//  Giữa hai lần chỉnh chờ ROOM_ADJUST_WAIT_MS; MỌI thay đổi trạng thái máy (lệnh tay, hẹn giờ, lần
//  tự chỉnh trước) và việc bật công tắc đều đặt lại đồng hồ chờ. Lệnh tay không tắt tự động.
//
//  Chỉ chạy khi: máy bật, mode Cool, Sleep/Eco/Turbo/Clean đều tắt, cảm biến ok, cài đặt trong
//  khoảng cho phép. Ngoài ra đứng yên và update() trả về lý do (Sleep/Turbo tự đổi nhiệt trong máy
//  nên sẽ "đánh nhau" với tự động).
//
//  Công tắc LUÔN TẮT sau khi khởi động lại; chỉ mục tiêu lưu NVS. Lớp này thuần quyết định: thời
//  gian truyền qua tham số, không gửi IR. Người gọi (main.cpp) thực hiện qua AcController::autoSetTemp().
// =============================================================================

#include <stdint.h>

#include <Preferences.h>

#include "ac_controller.h"
#include "config.h"
#include "sensor_link.h"

// Mã trạng thái gửi cho Web UI (state JSON `auto_st`).
enum class RoomAutoStatus : uint8_t {
  Off = 0,         // công tắc tắt
  MachineOff = 1,  // máy đang tắt
  NotCool = 2,     // không ở chế độ Cool
  SpecialMode = 3, // Sleep/Eco/Turbo/Clean đang bật
  NoSensor = 4,    // cảm biến chưa có số đo hoặc mất tín hiệu
  OutOfRange = 5,  // nhiệt độ cài đặt ngoài khoảng cho phép
  Waiting = 6,     // sẽ chỉnh nhưng còn đang chờ
  InZone = 7,      // phòng trong vùng mục tiêu: giữ
  AtLimit = 8      // cần chỉnh nhưng đã chạm biên
};

struct RoomAdjustDecision {
  RoomAutoStatus status = RoomAutoStatus::Off;
  bool set_temp = false;   // true: người gọi phải đặt nhiệt độ new_temp
  uint8_t new_temp = 0;
  uint32_t wait_s = 0;     // giây còn chờ (chỉ có nghĩa khi status = Waiting)
};

class RoomAdjust {
 public:
  void begin() {
    prefs_.begin("room", false);
    const uint16_t t = prefs_.getUShort("room_tgt", ROOM_TARGET_DEFAULT_X10);
    target_x10_ = targetError(t) ? ROOM_TARGET_DEFAULT_X10 : t;
    enabled_ = false;  // luôn tắt sau khởi động lại
  }

  bool enabled() const { return enabled_; }
  uint16_t targetX10() const { return target_x10_; }
  const RoomAdjustDecision& last() const { return last_; }

  // Đặt công tắc và mục tiêu cùng lúc; sai thì không đổi gì. Chỉ lúc tắt -> bật mới đặt lại đồng
  // hồ chờ và kiểm nhiệt độ cài đặt; đổi mục tiêu khi đã bật thì không đụng đồng hồ.
  const char* configure(bool on, int target_x10, const AcState& st, uint32_t now_ms) {
    if (const char* e = targetError(target_x10)) return e;
    const bool turning_on = on && !enabled_;
    if (turning_on && !tempInRange(st.temp)) return "Chỉnh nhiệt độ về 22-28°C rồi bật lại.";
    target_x10_ = static_cast<uint16_t>(target_x10);
    prefs_.putUShort("room_tgt", target_x10_);
    enabled_ = on;
    if (turning_on) {
      sig_ = signature(st);  // đồng hồ chờ bắt đầu đúng lúc bật công tắc
      have_sig_ = true;
      wait_start_ = now_ms;
    }
    return nullptr;
  }

  RoomAdjustDecision update(const SensorSnapshot& sn, const AcState& st, uint32_t now_ms) {
    RoomAdjustDecision d;
    const uint32_t sig = signature(st);
    if (!have_sig_ || sig != sig_) {
      sig_ = sig;
      have_sig_ = true;
      wait_start_ = now_ms;
    }
    d.status = evaluate(sn, st, now_ms, d);
    if (d.set_temp) wait_start_ = now_ms;  // tính từ lúc chỉnh, kể cả khi lệnh gửi thất bại
    last_ = d;
    return d;
  }

  static bool tempInRange(int t) { return t >= ROOM_ADJUST_TEMP_MIN && t <= ROOM_ADJUST_TEMP_MAX; }

  static const char* targetError(int x10) {
    if (x10 < ROOM_TARGET_MIN_X10 || x10 > ROOM_TARGET_MAX_X10) return "Mục tiêu ngoài khoảng 20-30°C.";
    if (x10 % ROOM_TARGET_STEP_X10 != 0) return "Mục tiêu phải là bội số của 0,5°C.";
    return nullptr;
  }

 private:
  RoomAutoStatus evaluate(const SensorSnapshot& sn, const AcState& st, uint32_t now_ms,
                          RoomAdjustDecision& d) const {
    if (!enabled_) return RoomAutoStatus::Off;
    if (!st.power) return RoomAutoStatus::MachineOff;
    if (st.mode != coolix::kModeCool) return RoomAutoStatus::NotCool;
    if (st.sleep || st.eco || st.turbo || st.clean) return RoomAutoStatus::SpecialMode;
    if (sn.status != SensorStatus::Ok) return RoomAutoStatus::NoSensor;
    if (!tempInRange(st.temp)) return RoomAutoStatus::OutOfRange;

    const int target = target_x10_ * 10;
    int desired;
    if (sn.temp_x100 > target + ROOM_ADJUST_BAND_X100) {
      desired = st.temp - 1;
    } else if (sn.temp_x100 < target - ROOM_ADJUST_BAND_X100) {
      desired = st.temp + 1;
    } else {
      return RoomAutoStatus::InZone;
    }
    if (!tempInRange(desired)) return RoomAutoStatus::AtLimit;

    const uint32_t waited = now_ms - wait_start_;
    if (waited < ROOM_ADJUST_WAIT_MS) {
      d.wait_s = (ROOM_ADJUST_WAIT_MS - waited + 999) / 1000;
      return RoomAutoStatus::Waiting;
    }
    d.set_temp = true;
    d.wait_s = ROOM_ADJUST_WAIT_MS / 1000;
    d.new_temp = static_cast<uint8_t>(desired);
    return RoomAutoStatus::Waiting;  // vừa chỉnh: đồng hồ chờ bắt đầu lại
  }

  // Chữ ký trạng thái máy: đổi thì đặt lại đồng hồ chờ.
  static uint32_t signature(const AcState& s) {
    return (s.power ? 1u : 0u) | (s.sleep ? 2u : 0u) | (s.eco ? 4u : 0u) | (s.turbo ? 8u : 0u) |
           (s.clean ? 16u : 0u) | (static_cast<uint32_t>(s.mode) << 5) |
           (static_cast<uint32_t>(s.fan) << 8) | (static_cast<uint32_t>(s.temp) << 11);
  }

  Preferences prefs_;
  bool enabled_ = false;
  uint16_t target_x10_ = ROOM_TARGET_DEFAULT_X10;
  bool have_sig_ = false;
  uint32_t sig_ = 0;
  uint32_t wait_start_ = 0;
  RoomAdjustDecision last_;
};
