// Test PC cho "Tự điều chỉnh theo nhiệt độ phòng" (room_adjust.h) + AcController::autoSetTemp().
// Chạy bởi ./test/run.sh. Nhãn: [thiết kế] = quyết định đã được người dùng xác nhận (2026-12-03);
// [người dùng 2026-12-03] = người dùng chốt/thử; [suy ra] = hệ quả của luật.
#include <stdio.h>
#include <vector>

#include "Arduino.h"
#include "IRsend.h"
#include "Preferences.h"
#include "ac_controller.h"
#include "room_adjust.h"

static int pass = 0, fail = 0;
#define CHECK(cond, name) do { if (cond) pass++; else { fail++; printf("FAIL: %s (dòng %d)\n", name, __LINE__); } } while (0)

static const uint32_t kWait = ROOM_ADJUST_WAIT_MS;

static SensorSnapshot sensor(int t_x100, SensorStatus st = SensorStatus::Ok) {
  SensorSnapshot s;
  s.status = st;
  s.temp_x100 = static_cast<int16_t>(t_x100);
  return s;
}
// Máy đang chạy Cool, quạt Auto, nhiệt cài đặt temp.
static AcState cool(uint8_t temp = 25) {
  AcState s;
  s.power = true;
  s.mode = coolix::kModeCool;
  s.fan = coolix::kFanAuto;
  s.temp = temp;
  return s;
}
// RoomAdjust mới (NVS trống), đã bật, mục tiêu 26,0, máy trạng thái st, đồng hồ bắt đầu ở t0.
struct Fix {
  RoomAdjust r;
  Fix(const AcState& st = cool(), uint32_t t0 = 0, int target = 260) {
    nvsStore().clear();
    r.begin();
    CHECK(r.configure(true, target, st, t0) == nullptr, "fixture: bật tự động");
  }
};
static uint64_t w24(uint32_t c) {
  uint64_t o = 0;
  for (int s = 16; s >= 0; s -= 8) { uint8_t b = (c >> s) & 0xFF; o = (o << 16) | ((uint64_t)b << 8) | (uint8_t)~b; }
  return o;
}

int main() {
  // 0. Hằng số thiết kế [người dùng 2026-12-03]
  CHECK(ROOM_ADJUST_BAND_X100 == 70 && ROOM_ADJUST_WAIT_MS == 10UL * 60UL * 1000UL, "vùng ±0,7°C, chờ 10 phút");
  CHECK(ROOM_ADJUST_TEMP_MIN == 22 && ROOM_ADJUST_TEMP_MAX == 28, "chỉ tự chỉnh trong 22-28°C");
  CHECK(ROOM_TARGET_DEFAULT_X10 == 260 && ROOM_TARGET_MIN_X10 == 200 && ROOM_TARGET_MAX_X10 == 300 && ROOM_TARGET_STEP_X10 == 5,
        "mục tiêu mặc định 26,0, dải 20-30, bước 0,5");

  // 1. Mặc định tắt: không làm gì dù phòng rất nóng
  { nvsStore().clear(); RoomAdjust r; r.begin();
    CHECK(!r.enabled() && r.targetX10() == 260, "[thiết kế] mới khởi động: tắt, mục tiêu 26,0");
    RoomAdjustDecision d = r.update(sensor(3500), cool(), 10 * kWait);
    CHECK(d.status == RoomAutoStatus::Off && !d.set_temp, "công tắc tắt: không chỉnh"); }

  // 2. Luật vùng ±0,70°C quanh mục tiêu 26,0 (so bằng số nguyên) [thiết kế]
  { Fix f; const uint32_t t = kWait;   // đã hết thời gian chờ
    CHECK(f.r.update(sensor(2670), cool(), t).status == RoomAutoStatus::InZone, "đúng 26,70: trong vùng");
    CHECK(f.r.update(sensor(2530), cool(), t).status == RoomAutoStatus::InZone, "đúng 25,30: trong vùng");
    RoomAdjustDecision hot = f.r.update(sensor(2671), cool(25), t);
    CHECK(hot.set_temp && hot.new_temp == 24, "26,71: nóng -> hạ cài đặt 25 -> 24");
    Fix g; RoomAdjustDecision cold = g.r.update(sensor(2529), cool(25), t);
    CHECK(cold.set_temp && cold.new_temp == 26, "25,29: lạnh -> nâng cài đặt 25 -> 26");
    Fix h; CHECK(h.r.update(sensor(2600), cool(), t).status == RoomAutoStatus::InZone && !h.r.last().set_temp, "đúng mục tiêu: giữ"); }

  // 3. Thời gian chờ: bật công tắc đặt lại đồng hồ; chỉnh được đúng khi đủ 10 phút [thiết kế]
  { Fix f(cool(25), 5000);
    RoomAdjustDecision d = f.r.update(sensor(2800), cool(25), 5000);
    CHECK(d.status == RoomAutoStatus::Waiting && !d.set_temp && d.wait_s == kWait / 1000, "vừa bật: chưa chỉnh, chờ đủ 600 s");
    d = f.r.update(sensor(2800), cool(25), 5000 + kWait - 1);
    CHECK(d.status == RoomAutoStatus::Waiting && !d.set_temp && d.wait_s == 1, "thiếu 1 ms: vẫn chờ (còn 1 s)");
    d = f.r.update(sensor(2800), cool(25), 5000 + kWait);
    CHECK(d.set_temp && d.new_temp == 24 && d.wait_s == kWait / 1000, "đủ 10 phút: chỉnh"); }
  { Fix f(cool(25), 0);   // máy đã ổn định từ lâu rồi mới bật công tắc
    f.r.update(sensor(2600), cool(25), 3 * 3600UL * 1000UL);
    f.r.configure(false, 260, cool(25), 3 * 3600UL * 1000UL);
    CHECK(f.r.configure(true, 260, cool(25), 4 * 3600UL * 1000UL) == nullptr, "bật lại công tắc");
    RoomAdjustDecision d = f.r.update(sensor(2800), cool(25), 4 * 3600UL * 1000UL);
    CHECK(!d.set_temp && d.status == RoomAutoStatus::Waiting, "[người dùng 2026-12-03] bật công tắc đặt lại đồng hồ: không chỉnh ngay"); }

  // 4. Sau mỗi lần chỉnh chờ lại 10 phút (cài đặt đổi nên chữ ký đổi)
  { Fix f(cool(26), 0);
    RoomAdjustDecision d = f.r.update(sensor(2800), cool(26), kWait);
    CHECK(d.set_temp && d.new_temp == 25, "lần 1 sau 10 phút");
    d = f.r.update(sensor(2800), cool(25), kWait);   // vòng loop() kế tiếp thấy cài đặt đã đổi
    CHECK(!d.set_temp && d.status == RoomAutoStatus::Waiting, "ngay sau lần chỉnh: chờ");
    d = f.r.update(sensor(2800), cool(25), 2 * kWait - 1);
    CHECK(!d.set_temp, "chưa đủ 10 phút từ lần chỉnh");
    d = f.r.update(sensor(2800), cool(25), 2 * kWait);
    CHECK(d.set_temp && d.new_temp == 24, "[thiết kế] đủ 10 phút từ lần chỉnh: chỉnh tiếp"); }
  { // Lệnh chỉnh thất bại: không gọi lại ngay mỗi vòng (chữ ký không đổi nhưng đồng hồ đã đặt lại)
    Fix f(cool(26), 0);
    f.r.update(sensor(2800), cool(26), kWait);
    RoomAdjustDecision d = f.r.update(sensor(2800), cool(26), kWait + 1);
    CHECK(!d.set_temp && d.status == RoomAutoStatus::Waiting, "[suy ra] chỉnh không thành công vẫn chờ 10 phút, không lặp mỗi vòng"); }

  // 5. Mọi thay đổi trạng thái máy đặt lại đồng hồ chờ; lệnh tay không tắt tự động [người dùng 2026-12-03]
  { const uint32_t m9 = 9 * 60UL * 1000UL;
    for (int c = 0; c < 6; c++) {
      Fix f(cool(25), 0);
      AcState s = cool(25);
      f.r.update(sensor(2800), s, m9);   // đang chờ, 9 phút
      AcState n = s;
      switch (c) {
        case 0: n.temp = 26; break;
        case 1: n.fan = coolix::kFanHigh; break;
        case 2: n.power = false; break;
        case 3: n.mode = coolix::kModeDry; break;
        case 4: n.sleep = true; break;
        default: n.eco = true; break;
      }
      f.r.update(sensor(2800), n, m9 + 1000);          // đổi trạng thái
      f.r.update(sensor(2800), s, m9 + 2000);          // trở lại trạng thái cũ (cũng là một thay đổi)
      RoomAdjustDecision d = f.r.update(sensor(2800), s, kWait + 5000);   // quá 10 phút từ đầu
      CHECK(!d.set_temp && d.status == RoomAutoStatus::Waiting, "đổi trạng thái máy đặt lại đồng hồ chờ");
      d = f.r.update(sensor(2800), s, m9 + 2000 + kWait);
      CHECK(d.set_temp, "đủ 10 phút từ lần đổi cuối: chỉnh");
      CHECK(f.r.enabled(), "lệnh tay không tắt tự động"); } }
  { Fix f(cool(25), 0); AcState s = cool(25); s.clean = true;
    f.r.update(sensor(2800), s, 1000); s.clean = false;
    CHECK(!f.r.update(sensor(2800), s, kWait).set_temp, "Clean kết thúc cũng đặt lại đồng hồ"); }

  // 6. Biên cài đặt 22-28 [thiết kế]
  { Fix f(cool(22)); RoomAdjustDecision d = f.r.update(sensor(2800), cool(22), kWait);
    CHECK(d.status == RoomAutoStatus::AtLimit && !d.set_temp, "cài đặt 22 mà phòng nóng: đã chạm giới hạn, không chỉnh");
    Fix g(cool(28)); d = g.r.update(sensor(2200), cool(28), kWait);
    CHECK(d.status == RoomAutoStatus::AtLimit && !d.set_temp, "cài đặt 28 mà phòng lạnh: đã chạm giới hạn");
    Fix h(cool(22)); d = h.r.update(sensor(2200), cool(22), kWait);
    CHECK(d.set_temp && d.new_temp == 23, "cài đặt 22 mà phòng lạnh: nâng lên 23");
    Fix i(cool(28)); d = i.r.update(sensor(2800), cool(28), kWait);
    CHECK(d.set_temp && d.new_temp == 27, "cài đặt 28 mà phòng nóng: hạ xuống 27");
    Fix j(cool(23)); d = j.r.update(sensor(2800), cool(23), kWait);
    CHECK(d.set_temp && d.new_temp == 22, "hạ tới đúng 22 được phép");
    Fix k(cool(27)); d = k.r.update(sensor(2200), cool(27), kWait);
    CHECK(d.set_temp && d.new_temp == 28, "nâng tới đúng 28 được phép");
    Fix l(cool(22)); d = l.r.update(sensor(2600), cool(22), kWait);
    CHECK(d.status == RoomAutoStatus::InZone, "chạm biên nhưng phòng trong vùng: InZone, không phải AtLimit"); }

  // 7. Nhiệt độ cài đặt ngoài 22-28: bật bị từ chối; đang bật mà ra ngoài thì đứng yên [người dùng 2026-12-03]
  { nvsStore().clear(); RoomAdjust r; r.begin();
    const int bad[4] = {17, 21, 29, 30};
    for (int i = 0; i < 4; i++) CHECK(r.configure(true, 260, cool(bad[i]), 0) != nullptr && !r.enabled(), "bật tự động khi cài đặt ngoài 22-28 bị từ chối");
    CHECK(r.configure(true, 260, cool(22), 0) == nullptr && r.enabled(), "cài đặt 22: bật được");
    RoomAdjust q; q.begin();
    CHECK(q.configure(true, 260, cool(28), 0) == nullptr, "cài đặt 28: bật được");
    Fix f(cool(25)); RoomAdjustDecision d = f.r.update(sensor(2800), cool(29), kWait * 5);
    CHECK(d.status == RoomAutoStatus::OutOfRange && !d.set_temp && f.r.enabled(), "đang bật, lệnh tay đưa cài đặt ra ngoài: đứng yên, báo lý do, vẫn bật");
    d = f.r.update(sensor(2800), cool(21), kWait * 5);
    CHECK(d.status == RoomAutoStatus::OutOfRange, "cài đặt 21: đứng yên"); }

  // 8. Điều kiện chạy: máy bật, Cool, không Sleep/Eco/Turbo/Clean, cảm biến ok [thiết kế]
  { Fix f; const uint32_t t = kWait * 3; AcState s = cool();
    s.power = false;
    CHECK(f.r.update(sensor(2800), s, t).status == RoomAutoStatus::MachineOff, "máy tắt: đứng yên");
    const uint8_t modes[3] = {coolix::kModeAuto, coolix::kModeDry, coolix::kModeFan};
    for (int i = 0; i < 3; i++) { s = cool(); s.mode = modes[i];
      CHECK(f.r.update(sensor(2800), s, t).status == RoomAutoStatus::NotCool && !f.r.last().set_temp, "chế độ không phải Cool: đứng yên"); }
    s = cool(); s.sleep = true; CHECK(f.r.update(sensor(2800), s, t).status == RoomAutoStatus::SpecialMode, "Sleep: đứng yên");
    s = cool(); s.eco = true; CHECK(f.r.update(sensor(2800), s, t).status == RoomAutoStatus::SpecialMode, "Eco: đứng yên");
    s = cool(); s.turbo = true; CHECK(f.r.update(sensor(2800), s, t).status == RoomAutoStatus::SpecialMode, "Turbo: đứng yên");
    s = cool(); s.clean = true; CHECK(f.r.update(sensor(2800), s, t).status == RoomAutoStatus::SpecialMode, "Clean: đứng yên");
    s = cool();
    CHECK(f.r.update(sensor(2800, SensorStatus::None), s, t).status == RoomAutoStatus::NoSensor, "cảm biến chưa có số đo: đứng yên");
    CHECK(f.r.update(sensor(2800, SensorStatus::Stale), s, t).status == RoomAutoStatus::NoSensor, "cảm biến mất tín hiệu: đứng yên, không dùng số đo cũ");
    CHECK(!f.r.last().set_temp, "đứng yên không chỉnh");
    s.power = false;
    CHECK(f.r.update(sensor(2800, SensorStatus::None), s, t).status == RoomAutoStatus::MachineOff, "máy tắt ưu tiên hơn lỗi cảm biến"); }
  { // Hết đứng yên: đồng hồ vẫn tính từ lần đổi trạng thái cuối (cảm biến mất tín hiệu không đổi chữ ký)
    Fix f(cool(25), 0);
    f.r.update(sensor(2800, SensorStatus::Stale), cool(25), kWait * 2);
    CHECK(f.r.update(sensor(2800), cool(25), kWait * 2 + 1).set_temp, "[suy ra] cảm biến hồi phục sau khi đã chờ đủ: chỉnh được ngay"); }

  // 9. Mục tiêu: dải, bước, NVS; công tắc luôn tắt sau khởi động lại [thiết kế]
  { nvsStore().clear(); RoomAdjust r; r.begin();
    const int bad[8] = {199, 301, 262, 255 + 1, 0, -260, 195, 305};   // 195 và 305 là bội số của 0,5 nhưng ngoài 20-30
    for (int i = 0; i < 8; i++) CHECK(r.configure(false, bad[i], cool(), 0) != nullptr, "mục tiêu sai bị từ chối");
    CHECK(r.targetX10() == 260 && nvsStore().count("room_tgt") == 0, "mục tiêu sai: không đổi, không ghi NVS");
    CHECK(r.configure(false, 200, cool(), 0) == nullptr && r.targetX10() == 200, "mục tiêu 20,0 hợp lệ");
    CHECK(r.configure(false, 300, cool(), 0) == nullptr && r.targetX10() == 300, "mục tiêu 30,0 hợp lệ");
    CHECK(r.configure(true, 265, cool(), 0) == nullptr && r.targetX10() == 265 && r.enabled(), "mục tiêu 26,5 + bật");
    CHECK(r.configure(true, 261, cool(), 0) != nullptr && r.targetX10() == 265 && r.enabled(), "sai tham số: không đổi gì kể cả công tắc");
    RoomAdjust b; b.begin();
    CHECK(b.targetX10() == 265 && !b.enabled(), "khởi động lại: mục tiêu còn, công tắc TẮT");
    nvsStore()["room_tgt"] = 999; RoomAdjust c; c.begin();
    CHECK(c.targetX10() == 260, "NVS mục tiêu hỏng -> mặc định 26,0");
    nvsStore()["room_tgt"] = 262; RoomAdjust d; d.begin();
    CHECK(d.targetX10() == 260, "NVS mục tiêu sai bước -> mặc định"); }
  { // Mục tiêu đổi quyết định; đổi mục tiêu khi đang bật không đặt lại đồng hồ
    Fix f(cool(25), 0, 280);
    CHECK(f.r.update(sensor(2800), cool(25), kWait).status == RoomAutoStatus::InZone, "mục tiêu 28,0, phòng 28,0: giữ");
    CHECK(f.r.update(sensor(2670), cool(25), kWait).set_temp && f.r.last().new_temp == 26, "mục tiêu 28,0, phòng 26,7: lạnh -> nâng");
    Fix g(cool(25), 0, 260);
    g.r.update(sensor(2800), cool(25), kWait - 1000);
    g.r.configure(true, 255, cool(25), kWait - 500);
    CHECK(g.r.update(sensor(2800), cool(25), kWait).set_temp, "đổi mục tiêu khi đã bật không đặt lại đồng hồ chờ");
    Fix h(cool(25), 0, 260);
    h.r.configure(true, 260, cool(25), kWait - 500);
    CHECK(h.r.update(sensor(2800), cool(25), kWait).set_temp, "gửi lại on=1 khi đã bật không đặt lại đồng hồ chờ"); }

  // 10. Tích hợp với AcController: Light một lần rồi chỉnh nhiệt; giữ quy luật đã kiểm chứng
  { nvsStore().clear();
    IRsend ir; AcController ac; ac.begin(ir, [](){ return 1793811600u + 36000u; });
    ac.setClimate(1, 0, 26); ac.setPower(true); ir.log.clear();
    RoomAdjust room; room.begin();
    uint32_t now = 100000;
    CHECK(room.configure(true, 260, ac.state(), now) == nullptr, "tích hợp: bật tự động");
    auto step = [&](int room_t100, uint32_t ms) {
      now += ms;
      RoomAdjustDecision d = room.update(sensor(room_t100), ac.state(), now);
      if (d.set_temp) {
        CHECK(ac.autoSetTemp(d.new_temp) == nullptr, "autoSetTemp thành công");
        room.update(sensor(room_t100), ac.state(), now);   // vòng loop() kế tiếp thấy cài đặt đã đổi
      }
      return d;
    };
    step(2900, kWait - 1);
    CHECK(ir.log.empty(), "chưa đủ 10 phút: không phát IR");
    step(2900, 1);
    CHECK(ac.state().temp == 25 && !ac.state().light && ir.log.size() == 2 &&
          ir.log[0].frame == 0xB54AF50AA55AULL && ir.log[1].frame == w24(0xB2BFC0) && ac.state().mode == 1 && ac.state().power,
          "[thiết kế] lần chỉnh đầu: Light (bíp 1 lần) rồi khung Cool 25, đèn coi như tắt");
    ir.log.clear();
    step(2900, 1000); step(2900, kWait - 1001);
    CHECK(ir.log.empty() && ac.state().temp == 25, "chờ 10 phút từ lần chỉnh");
    step(2900, 1);
    CHECK(ac.state().temp == 24 && ir.log.size() == 1 && ir.log[0].frame == w24(0xB2BF40), "lần chỉnh sau: chỉ khung nhiệt, không Light");
    ir.log.clear();
    step(2600, kWait + 1000);   // phòng về mục tiêu
    CHECK(ir.log.empty() && ac.state().temp == 24 && room.last().status == RoomAutoStatus::InZone, "trong vùng: không phát gì (kể cả Light)");
    // Lệnh tay giữa chừng: tự động vẫn bật, đồng hồ đặt lại
    ac.setClimate(1, 0, 27); ir.log.clear();
    step(2900, 0);   // vòng loop() kế tiếp thấy lệnh tay
    step(2900, kWait - 1000);
    CHECK(ir.log.empty() && room.enabled(), "lệnh tay: tự động vẫn bật, chờ lại từ đầu");
    step(2900, 1000);
    CHECK(ac.state().temp == 26 && ir.log.size() == 1, "sau 10 phút từ lệnh tay: tiếp tục tự chỉnh từ cài đặt mới");
    // Hẹn giờ và các cờ giữ nguyên khi tự chỉnh
    ir.log.clear(); ac.setTimers(0, 600);
    const uint32_t t_start = ac.state().t_start;
    step(2900, kWait);
    CHECK(ac.state().temp == 25 && ac.state().off_timer == 600 && ac.state().t_start == t_start &&
          ir.log.size() == 2 && ir.log.back().frame != w24(0xB2BFC0),   // khung hẹn giờ, không phải khung thường
          "[thiết kế] tự chỉnh qua setClimate: giữ hẹn giờ, gửi khung hẹn giờ mang nhiệt mới");
    // Tắt máy: đứng yên
    ac.setPower(false); ir.log.clear();
    step(2900, kWait * 3);
    CHECK(room.last().status == RoomAutoStatus::MachineOff && ir.log.empty(), "máy tắt: tự động đứng yên, không bật máy"); }

  printf("%d/%d dat (room_adjust)\n", pass, pass + fail);
  return fail ? 1 : 0;
}
