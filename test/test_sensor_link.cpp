// Test PC cho gói ESP-NOW cảm biến (sensor_packet.h) và logic nhận (sensor_link.h).
// Chạy bởi ./test/run.sh. Nhãn bằng chứng: [thiết kế] = quyết định đã được người dùng xác nhận
// (2026-11-30); [SHT40] = dải đo theo datasheet Sensirion; [suy ra] = hệ quả toán học.
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "sensor_link.h"

static int pass = 0, fail = 0;
#define CHECK(cond, name) do { if (cond) pass++; else { fail++; printf("FAIL: %s (dòng %d)\n", name, __LINE__); } } while (0)

using namespace sensor_packet;

static const uint8_t kNode[6] = {0x24, 0x6F, 0x28, 0xAA, 0xBB, 0xCC};
static const uint32_t kStale = 180000UL;

static Packet mk(float t, float h, float v, bool usb = false, bool crit = false) {
  Packet p;
  bool ok = encode(p, t, h, v, usb, crit);
  CHECK(ok, "mk: encode hợp lệ");
  return p;
}
static SensorRx rx(SensorLink& l, const uint8_t* mac, const Packet& p, uint32_t now) {
  return l.onPacket(mac, reinterpret_cast<const uint8_t*>(&p), static_cast<int>(sizeof(p)), now);
}

int main() {
  // 1. Bố cục gói: 8 byte, little-endian, tính tay độc lập với encode() [thiết kế]
  { CHECK(sizeof(Packet) == 8, "gói dài 8 byte");
    Packet p = mk(25.37f, 61.2f, 4.01f);
    const uint8_t exp[8] = {0x01, 0xE9, 0x09, 0xE8, 0x17, 0xAA, 0x0F, 0x00};  // 2537, 6120, 4010
    CHECK(memcmp(&p, exp, 8) == 0, "bố cục byte: version, temp, hum, battery, flags");
    Packet n = mk(-5.25f, 0.0f, 3.0f);
    const uint8_t expn[8] = {0x01, 0xF3, 0xFD, 0x00, 0x00, 0xB8, 0x0B, 0x00};  // -525 = 0xFDF3, 3000 = 0x0BB8
    CHECK(memcmp(&n, expn, 8) == 0, "nhiệt độ âm: bù hai, little-endian");
    Packet f = mk(20.0f, 50.0f, 4.0f, true, false);
    CHECK(f.flags == 0x01, "cờ USB = bit 0");
    Packet c = mk(20.0f, 50.0f, 3.0f, false, true);
    CHECK(c.flags == 0x02, "cờ critical = bit 1");
    Packet b = mk(20.0f, 50.0f, 3.0f, true, true);
    CHECK(b.flags == 0x03, "hai cờ cùng bật = 0x03"); }

  // 2. Làm tròn: nửa thì làm tròn ra xa số 0 [suy ra: lroundf]
  { CHECK(mk(25.375f, 50.0f, 4.0f).temp_x100 == 2538, "làm tròn 25.375 -> 2538");
    CHECK(mk(-25.375f, 50.0f, 4.0f).temp_x100 == -2538, "làm tròn -25.375 -> -2538");
    CHECK(mk(25.374f, 50.0f, 4.0f).temp_x100 == 2537, "25.374 -> 2537");
    CHECK(mk(20.0f, 61.195f, 4.0f).hum_x100 == 6120 || mk(20.0f, 61.195f, 4.0f).hum_x100 == 6119, "độ ẩm làm tròn gần nhất");
    CHECK(mk(20.0f, 50.0f, 4.0004f).battery_mv == 4000 && mk(20.0f, 50.0f, 4.0006f).battery_mv == 4001, "pin làm tròn mV"); }

  // 3. Encode từ chối số đo ngoài dải vật lý của SHT40 [SHT40]
  { Packet p;
    CHECK(encode(p, 125.0f, 50.0f, 4.0f, false, false), "biên: 125.0 C được nhận");
    CHECK(encode(p, -40.0f, 50.0f, 4.0f, false, false), "biên: -40.0 C được nhận");
    CHECK(!encode(p, 125.01f, 50.0f, 4.0f, false, false), "125.01 C bị từ chối");
    CHECK(!encode(p, -40.01f, 50.0f, 4.0f, false, false), "-40.01 C bị từ chối");
    CHECK(encode(p, 20.0f, 0.0f, 4.0f, false, false), "biên: 0 % được nhận");
    CHECK(encode(p, 20.0f, 100.0f, 4.0f, false, false), "biên: 100 % được nhận");
    CHECK(!encode(p, 20.0f, 100.01f, 4.0f, false, false), "100.01 % bị từ chối");
    CHECK(!encode(p, 20.0f, -0.01f, 4.0f, false, false), "-0.01 % bị từ chối");
    CHECK(!encode(p, NAN, 50.0f, 4.0f, false, false), "NaN nhiệt độ bị từ chối");
    CHECK(!encode(p, 20.0f, NAN, 4.0f, false, false), "NaN độ ẩm bị từ chối");
    CHECK(!encode(p, 20.0f, 50.0f, NAN, false, false), "NaN pin bị từ chối");
    CHECK(!encode(p, 20.0f, 50.0f, -0.1f, false, false), "pin âm bị từ chối");
    CHECK(encode(p, 20.0f, 50.0f, 4.9f, true, false) && p.battery_mv == 4900, "pin 4.9 V (đọc nhiễu khi cắm USB) vẫn vừa gói"); }

  // 4. Decode: từng lý do từ chối [thiết kế]
  { Packet good = mk(25.0f, 60.0f, 4.0f), out;
    const uint8_t* g = reinterpret_cast<const uint8_t*>(&good);
    CHECK(decode(g, 8, out) == Status::Ok && out.temp_x100 == 2500 && out.hum_x100 == 6000 && out.battery_mv == 4000, "decode gói tốt");
    CHECK(decode(g, 7, out) == Status::BadLength, "thiếu 1 byte -> BadLength");
    CHECK(decode(g, 9, out) == Status::BadLength, "thừa 1 byte -> BadLength");
    CHECK(decode(g, 0, out) == Status::BadLength, "rỗng -> BadLength");
    Packet v0 = good; v0.version = 0; CHECK(decode(reinterpret_cast<const uint8_t*>(&v0), 8, out) == Status::BadVersion, "version 0 -> BadVersion");
    Packet v2 = good; v2.version = 2; CHECK(decode(reinterpret_cast<const uint8_t*>(&v2), 8, out) == Status::BadVersion, "version 2 -> BadVersion");
    Packet fl = good; fl.flags = 0x04; CHECK(decode(reinterpret_cast<const uint8_t*>(&fl), 8, out) == Status::BadFlags, "bit cờ lạ -> BadFlags");
    Packet fh = good; fh.flags = 0x80; CHECK(decode(reinterpret_cast<const uint8_t*>(&fh), 8, out) == Status::BadFlags, "bit cờ cao -> BadFlags");
    Packet fk = good; fk.flags = 0x03; CHECK(decode(reinterpret_cast<const uint8_t*>(&fk), 8, out) == Status::Ok, "hai cờ đã biết -> Ok");
    Packet t1 = good; t1.temp_x100 = 12501; CHECK(decode(reinterpret_cast<const uint8_t*>(&t1), 8, out) == Status::BadRange, "12501 -> BadRange");
    Packet t2 = good; t2.temp_x100 = -4001; CHECK(decode(reinterpret_cast<const uint8_t*>(&t2), 8, out) == Status::BadRange, "-4001 -> BadRange");
    Packet t3 = good; t3.temp_x100 = 12500; CHECK(decode(reinterpret_cast<const uint8_t*>(&t3), 8, out) == Status::Ok, "12500 -> Ok");
    Packet t4 = good; t4.temp_x100 = -4000; CHECK(decode(reinterpret_cast<const uint8_t*>(&t4), 8, out) == Status::Ok, "-4000 -> Ok");
    Packet h1 = good; h1.hum_x100 = 10001; CHECK(decode(reinterpret_cast<const uint8_t*>(&h1), 8, out) == Status::BadRange, "độ ẩm 10001 -> BadRange");
    Packet h2 = good; h2.hum_x100 = 10000; CHECK(decode(reinterpret_cast<const uint8_t*>(&h2), 8, out) == Status::Ok, "độ ẩm 10000 -> Ok"); }

  // 5. Trạng thái ban đầu: None, không có số đo
  { SensorLink l(kNode, kStale);
    SensorSnapshot s = l.snapshot(123456);
    CHECK(s.status == SensorStatus::None && s.age_ms == 0 && s.temp_x100 == 0 && s.hum_x100 == 0, "mới khởi động: None");
    CHECK(l.events().rx_count == 0 && l.events().reject_count == 0, "mới khởi động: bộ đếm 0"); }

  // 6. Nhận gói đúng người gửi -> Ok
  { SensorLink l(kNode, kStale);
    CHECK(rx(l, kNode, mk(24.31f, 61.2f, 4.01f, false, false), 1000) == SensorRx::Accepted, "gói đúng MAC được nhận");
    SensorSnapshot s = l.snapshot(1000);
    CHECK(s.status == SensorStatus::Ok && s.temp_x100 == 2431 && s.hum_x100 == 6120 && s.battery_mv == 4010 && !s.usb && !s.critical && s.age_ms == 0, "snapshot ngay sau khi nhận");
    s = l.snapshot(1000 + 32000);
    CHECK(s.status == SensorStatus::Ok && s.age_ms == 32000, "32 giây sau vẫn Ok, tuổi đúng");
    CHECK(rx(l, kNode, mk(30.0f, 70.0f, 3.0f, true, true), 5000) == SensorRx::Accepted, "gói thứ hai được nhận");
    s = l.snapshot(5000);
    CHECK(s.temp_x100 == 3000 && s.hum_x100 == 7000 && s.battery_mv == 3000 && s.usb && s.critical && s.age_ms == 0, "gói mới thay giá trị, cờ USB/critical đúng");
    CHECK(l.events().rx_count == 2, "rx_count = 2");
    rx(l, kNode, mk(24.0f, 60.0f, 4.0f, true, false), 6000);
    s = l.snapshot(6000);
    CHECK(s.usb && !s.critical, "chỉ cờ USB: usb=true, critical=false");
    rx(l, kNode, mk(24.0f, 60.0f, 3.0f, false, true), 7000);
    s = l.snapshot(7000);
    CHECK(!s.usb && s.critical, "chỉ cờ critical: usb=false, critical=true"); }

  // 7. Chỉ nhận đúng MAC: sai bất kỳ byte nào đều bị từ chối, trạng thái không đổi [thiết kế]
  { for (int i = 0; i < 6; i++) {
      SensorLink l(kNode, kStale);
      uint8_t other[6]; memcpy(other, kNode, 6); other[i] ^= 0x01;
      SensorRx r = rx(l, other, mk(24.0f, 60.0f, 4.0f), 1000);
      char name[64]; snprintf(name, sizeof(name), "MAC sai byte %d bị từ chối", i);
      CHECK(r == SensorRx::WrongSender && l.snapshot(1000).status == SensorStatus::None && l.events().rx_count == 0, name);
      CHECK(l.events().reject_count == 1 && l.events().last_reject == SensorRx::WrongSender && memcmp(l.events().last_reject_mac, other, 6) == 0, "log từ chối giữ đúng MAC người gửi"); }
    SensorLink z(kNode, kStale); const uint8_t zero[6] = {0, 0, 0, 0, 0, 0};
    CHECK(rx(z, zero, mk(24.0f, 60.0f, 4.0f), 0) == SensorRx::WrongSender, "MAC toàn 0 bị từ chối"); }

  // 8. Gói xấu từ node đúng MAC: từ chối và KHÔNG ghi đè số đo tốt đang có
  { SensorLink l(kNode, kStale);
    rx(l, kNode, mk(24.0f, 60.0f, 4.0f), 1000);
    Packet bad = mk(25.0f, 61.0f, 4.0f); bad.version = 9;
    CHECK(rx(l, kNode, bad, 2000) == SensorRx::BadVersion, "version lạ bị từ chối");
    Packet rng = mk(25.0f, 61.0f, 4.0f); rng.temp_x100 = 20000;
    CHECK(rx(l, kNode, rng, 2000) == SensorRx::BadRange, "ngoài dải bị từ chối");
    Packet flg = mk(25.0f, 61.0f, 4.0f); flg.flags = 0x10;
    CHECK(rx(l, kNode, flg, 2000) == SensorRx::BadFlags, "cờ lạ bị từ chối");
    Packet ok = mk(25.0f, 61.0f, 4.0f);
    CHECK(l.onPacket(kNode, reinterpret_cast<const uint8_t*>(&ok), 5, 2000) == SensorRx::BadLength, "độ dài sai bị từ chối");
    SensorSnapshot s = l.snapshot(2000);
    CHECK(s.temp_x100 == 2400 && s.hum_x100 == 6000 && s.age_ms == 1000, "số đo tốt và thời điểm nhận không bị gói xấu thay đổi");
    CHECK(l.events().rx_count == 1 && l.events().reject_count == 4 && l.events().last_reject == SensorRx::BadLength, "bộ đếm: 1 nhận, 4 từ chối, lý do cuối đúng"); }

  // 9. Stale đúng biên: age > stale_ms mới là Stale [thiết kế: "quá 3 phút"]
  { SensorLink l(kNode, kStale);
    rx(l, kNode, mk(24.0f, 60.0f, 4.0f), 10000);
    CHECK(l.snapshot(10000 + kStale - 1).status == SensorStatus::Ok, "ngay trước ngưỡng: Ok");
    CHECK(l.snapshot(10000 + kStale).status == SensorStatus::Ok, "đúng bằng ngưỡng: vẫn Ok (quá ngưỡng mới stale)");
    CHECK(l.snapshot(10000 + kStale + 1).status == SensorStatus::Stale, "quá ngưỡng 1 ms: Stale");
    CHECK(l.snapshot(10000 + kStale + 1).age_ms == kStale + 1, "Stale vẫn báo tuổi gói");
    // Hồi phục khi có gói hợp lệ mới
    rx(l, kNode, mk(26.0f, 55.0f, 4.0f), 10000 + kStale + 5000);
    SensorSnapshot s = l.snapshot(10000 + kStale + 5000);
    CHECK(s.status == SensorStatus::Ok && s.temp_x100 == 2600 && s.age_ms == 0, "gói mới sau stale: về Ok với số đo mới");
    // Gói bị từ chối KHÔNG làm mới đồng hồ stale
    SensorLink m(kNode, kStale);
    rx(m, kNode, mk(24.0f, 60.0f, 4.0f), 0);
    uint8_t other[6]; memcpy(other, kNode, 6); other[5] ^= 0xFF;
    rx(m, other, mk(24.0f, 60.0f, 4.0f), kStale);
    CHECK(m.snapshot(kStale + 1).status == SensorStatus::Stale, "gói từ MAC lạ không kéo dài trạng thái Ok"); }

  // 10. millis() tràn sau 49,7 ngày: tuổi gói tính bằng phép trừ uint32_t [suy ra]
  { SensorLink l(kNode, kStale);
    const uint32_t t0 = 0xFFFFFF00u;
    rx(l, kNode, mk(24.0f, 60.0f, 4.0f), t0);
    SensorSnapshot s = l.snapshot(0x00000100u);  // đã tràn: tuổi thật = 0x200 = 512 ms
    CHECK(s.status == SensorStatus::Ok && s.age_ms == 0x200, "qua mốc tràn: tuổi 512 ms, vẫn Ok");
    s = l.snapshot(t0 + kStale);                 // tràn sau khi cộng
    CHECK(s.status == SensorStatus::Ok && s.age_ms == kStale, "tràn: đúng ngưỡng vẫn Ok");
    s = l.snapshot(t0 + kStale + 1);
    CHECK(s.status == SensorStatus::Stale, "tràn: quá ngưỡng 1 ms là Stale"); }

  // 11. Ngưỡng stale lấy từ tham số của từng đối tượng
  { SensorLink l(kNode, 1000);
    rx(l, kNode, mk(24.0f, 60.0f, 4.0f), 0);
    CHECK(l.snapshot(1000).status == SensorStatus::Ok && l.snapshot(1001).status == SensorStatus::Stale, "stale_ms = 1000 áp dụng đúng"); }

  printf("%d/%d dat (sensor_link)\n", pass, pass + fail);
  return fail ? 1 : 0;
}
