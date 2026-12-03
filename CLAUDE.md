# CLAUDE.md

> File này là bộ nhớ của dự án. Đọc toàn bộ ở đầu mỗi phiên làm việc, trước khi làm bất cứ việc gì khác.

## 0. Ngôn ngữ

- Trả lời bằng tiếng Việt.
- Giữ nguyên tiếng Anh cho: code, tên biến, tên hàm, đường dẫn file, thuật ngữ kỹ thuật (fallback, fail fast, runtime, stack trace, context window...). Không dịch.

## 1. Quy trình đầu phiên (bắt buộc)

1. Kiểm tra `CLAUDE.md` ở thư mục gốc dự án (khi làm việc ở repo `sht40`, đọc thêm `CLAUDE.md` của repo đó).
   - Chưa có: tạo mới, điền mục 6 (Cấu trúc dự án) và mục 7 (Tiến độ) từ những gì khảo sát được, rồi báo người dùng xác nhận.
   - Đã có: đọc và tuân theo. Nếu nội dung mâu thuẫn với code thực tế, báo người dùng, không tự đoán.
2. Xác nhận ngắn gọn (1-2 câu) phiên này sẽ làm gì, dựa trên mục 7.

## 2. Nguyên tắc thiết kế

- **Simple beats complex.** Không overengineer. Chọn giải pháp đơn giản nhất đáp ứng yêu cầu hiện tại.
- **One way, no fallbacks.** Mỗi việc có đúng một cách làm đúng. Không thêm đường thay thế, không thêm backup cho cơ chế chính. Tin cơ chế chính.
- **Fail fast.** Khi precondition không thỏa, `throw` error rõ ràng. Không nuốt lỗi, không trả về giá trị mặc định để che lỗi.
- **Clarity over compatibility.** Code rõ ràng quan trọng hơn backward compatibility. Không giữ code cũ chỉ để tương thích nếu người dùng chưa yêu cầu.
- **Separation of concerns.** Mỗi hàm chỉ có một trách nhiệm.
- **TypeScript trước runtime check.** Để type system bắt lỗi. Không thêm validation runtime thừa cho dữ liệu mà type đã đảm bảo.

## 3. Phương pháp phát triển

- **Surgical changes.** Chỉ sửa đúng chỗ cần sửa. Không refactor, đổi format, hay dọn code ngoài phạm vi yêu cầu. Thấy vấn đề khác thì báo, không tự sửa.
- **Fix root cause.** Sửa nguyên nhân gốc, không vá triệu chứng.
- **Evidence-based debugging.** Thêm logging tối thiểu, có mục tiêu. Gỡ log tạm sau khi xong.
- **Collaborative.** Khi có nhiều hướng hợp lý, nêu ngắn gọn các lựa chọn và đề xuất một hướng. Chờ người dùng chọn nếu thay đổi lớn.
- **Chỉ xuất file khi người dùng yêu cầu.** Không tự đóng gói hay giao file (zip patch, file đơn lẻ, CLAUDE.md đã sửa) sau khi code xong. Code và test trong container, báo kết quả, chờ người dùng nói rõ mới xuất. Chưa được người dùng xác nhận thiết kế thì không code.

## 4. Giao thức điều tra bug

Làm theo đúng thứ tự, không nhảy bước:

1. **Reproduce.** Tái hiện bug ổn định. Không tái hiện được thì chưa coi là bug; báo người dùng và xin thêm thông tin.
2. **Hypothesis.** Viết ra một giả thuyết cụ thể, kiểm chứng được, trước khi sửa code.
3. **Isolate.** Loại trừ từng biến cho đến khi chỉ còn một điểm lỗi hợp lý.
4. **Evidence.** Xác nhận bằng stack trace, log, hoặc test fail. Giả thuyết đẹp nhưng không có bằng chứng thì chưa đủ.
5. **Fix.** Chỉ sửa sau khi đã chứng minh được lỗi. Không sửa thứ chưa chứng minh là hỏng.
6. **Verify.** Chạy lại bước 1 để xác nhận bug đã hết.

## 5. Quản lý context window và "vùng ngu ngốc"

**Vùng ngu ngốc (dumb zone):** khi context window chứa quá nhiều thông tin (khoảng 200k-250k tokens), chất lượng suy luận và độ chính xác của model giảm rõ rệt. Biểu hiện: quên quy tắc trong file này, lặp lại lỗi đã sửa, bịa tên hàm hoặc đường dẫn, sửa sai chỗ.

**Claude phải chủ động cảnh báo người dùng:**

| Mức context (ước lượng) | Hành động |
|---|---|
| ~120k-150k | Nhắc nhẹ: context đang lớn, nên kết thúc tác vụ hiện tại gọn gàng. |
| ~150k-200k | Cảnh báo rõ: sắp vào vùng ngu ngốc. Cập nhật mục 7, đề xuất chạy `/compact` hoặc mở phiên mới. |
| 200k+ | Dừng nhận việc mới. Cập nhật mục 7 ngay, yêu cầu người dùng chạy `/clear` hoặc mở phiên mới. |

Quy tắc áp dụng:

- Dùng số liệu thực khi có (hiển thị usage, lệnh `/context`). Nếu không có, ước lượng dựa trên độ dài hội thoại, số file đã đọc, và output tool; nói rõ đó là ước lượng.
- Cảnh báo bằng 1-2 câu, nêu mức hiện tại và hành động đề xuất. Không giảng giải.
- Cũng cảnh báo sớm khi thấy dấu hiệu của chính mình đang suy giảm (lặp lại, mâu thuẫn với điều đã nói, quên quy tắc), dù chưa tới ngưỡng.
- Trước khi người dùng dọn context, luôn cập nhật mục 7 để phiên sau tiếp tục được mà không mất thông tin.
- Giữ context sạch: không đọc cả file lớn khi chỉ cần một đoạn, không dán lại output dài không cần thiết.

## 6. Cấu trúc dự án

Một hệ thống, hai board, hai repo public. Từ 2026-12-01 mọi phiên làm việc của cả hai repo nằm chung dự án này.
- **Bộ điều khiển, repo `Thang4mat/esp32_ir_aircon`:** ESP32 DevKit V1 điều khiển máy lạnh Midea Inverter 1HP MAFA-09CDN8 (chỉ có IR, giao thức COOLIX) qua Web UI tự host. Làm việc tại `/home/claude/work/esp32_ir_aircon/`; xuất file dạng `esp32_ir_aircon_patch.zip`.
- **Node cảm biến, repo `Thang4mat/sht40`:** ESP32-C3 SuperMini + SHT40 + OLED SSD1306 + pin 1S LiPo (phần lớn thời gian chạy adapter), đặt xa luồng gió máy lạnh. Gửi nhiệt độ/độ ẩm/pin tới DevKit qua ESP-NOW (unicast, khoảng 32 s một lần, không qua router). Làm việc tại `/home/claude/work/sht40/`; xuất file dạng `esp32_sht40_patch.zip`. Repo này có `CLAUDE.md` riêng: đọc thêm khi làm việc ở đó.
- **Gói tin `sensor_packet.h` (8 byte):** bản gốc ở repo esp32_ir_aircon, repo sht40 giữ bản copy GIỐNG HỆT (kiểm bằng `diff`). Đổi bố cục phải tăng `kVersion` và sửa cả hai repo. C++11 thuần vì Arduino-ESP32 2.x build bằng `gnu++11`.

Mã nguồn: nếu không thấy repo trên đĩa thì `git clone --depth 1 https://github.com/Thang4mat/<tên repo>.git` vào `/home/claude/work/`. Không dựng từ trí nhớ, không dùng zip cũ. Clone lỗi thì báo người dùng và xin đính kèm file. Khi xuất file: đúng đường dẫn tương đối trong repo, chỉ file đã đổi; chưa được yêu cầu thì KHÔNG xuất. Container không push GitHub, người dùng tự commit.

Repo esp32_ir_aircon:

```
README.md                  hướng dẫn build/nạp/dùng, mô hình hoá remote, hẹn giờ, giả định chưa thu
so_do_hoan_chinh_mach_phat_ir_tx.png/.svg   sơ đồ mạch phát IR (GPIO4, R1 1kΩ, 2N2222, R2 27Ω, 2 LED IR333-C nối tiếp)
so_do_hoan_chinh_mach_thu_ir_rx.png/.svg    sơ đồ mạch thu IR (VS1838B, GPIO15), lắp tạm khi dùng capture/
capture/                   firmware thu tín hiệu IR (IRrecvDumpV2), chân RX GPIO15
controller/                firmware chính (DevKit V1)
  platformio.ini           platform ghim espressif32@7.0.1 (Arduino core 2.x); lib_deps (IRremoteESP8266) không ghim
  src/coolix_frames.h      mã hoá khung COOLIX (24/48-bit), state(mode,fan,temp), eco(), timer...
  src/ac_controller.h      AcState, TimerInfo, NVS, hẹn giờ (Sau X giờ / Lúc hh:mm), chọn khung gửi, quy luật remote (comment đầu file),
                           syncState(): đồng bộ nhập tay, ghi trí nhớ, KHÔNG phát IR
                           begin(irsend, ClockFn): đồng hồ thực truyền vào (epoch UTC, 0 = chưa có giờ)
  src/main.cpp             Wi-Fi (IP tĩnh), NTP (configTime), mDNS, WebServer, API (+ /api/schedule, /api/cancel, /api/sync), ESP-NOW (callback nhận, khóa sensor_mux, log)
  src/sensor_packet.h      gói ESP-NOW 8 byte (version, temp_x100, hum_x100, battery_mv, flags); encode/decode; C++11 thuần (core 2.x build gnu++11)
  src/sensor_link.h        SensorLink: lọc MAC/version/dải, trạng thái none/ok/stale (stale khi tuổi > SENSOR_STALE_MS), thuần logic, thời gian truyền qua tham số
  src/web_ui.h             HTML/JS Web UI (render() tô sáng nút; thẻ hẹn giờ; poll /api/state mỗi 5 giây; thẻ Đồng bộ trạng thái thu gọn ở cuối, bản nháp riêng)
  src/config.h             chân GPIO, dải nhiệt, IP tĩnh, AC_CLEAN_DURATION_MS, NTP_SERVER, TIMEZONE_OFFSET_SEC
  src/secrets.h.example    placeholder Wi-Fi (secrets.h thật không nằm trong zip)
test/                      test logic trên PC (stub Arduino/IRsend/Preferences; đồng hồ giả g_millis, g_epoch)
  run.sh (chạy cả hai file test), test_controller.cpp, test_sensor_link.cpp (repo GitHub 2026-12-03 CHƯA có `test_sensor_link.cpp` và `run.sh` mới: xem mục 7)
```

Repo sht40 (header-only, chi tiết ở CLAUDE.md của repo đó):
```
platformio.ini         board esp32-c3-devkitm-1, espressif32@7.0.1, USB CDC on boot
src/main.cpp           setup()/loop(), điều phối, light sleep động; gọi espnow.onFreshReading() khi có số đo mới
src/config.h           pin, địa chỉ I2C, interval, calibration, ngưỡng pin, ESPNOW_PEER_MAC / ESPNOW_CHANNEL (=0 làm static_assert chặn build) / ESPNOW_SEND_INTERVAL_MS
src/sensor.h           SHT40Sensor: raw Wire, state machine không chặn, CRC-8, đọc mỗi 8 s
src/battery.h          ADC GPIO0, chia áp 100k/100k, calibration 1.0448, USB detect 4.35 V, critical 3.00 V (chết thật 2.83 V)
src/oled_display.h     SSD1306 128x64; src/espnow_tx.h: WiFi bật -> gửi một gói -> chờ ACK -> WiFi tắt (không retry); src/sensor_packet.h: copy
```
- Phần cứng: SHT40 `0x44` và OLED `0x3C` chung I2C GPIO8 (SDA) / GPIO9 (SCL); GPIO8 là LED, GPIO9 là nút BOOT. Thiếu SHT40: dừng hẳn (fail fast); thiếu OLED: chạy tiếp. Giữ thức 15 s sau boot để upload. Không có test PC.
- Lệnh: `pio run`, `pio run -t upload` (nhấn RESET sau nạp), `pio device monitor`. Log tag `[ESPNOW]`, `[Sensor]`, `[SHT40]`, `[OLED]`, `[Battery]`, `[Setup]`.

Bằng chứng gốc: `aircon.txt` ... `aircon28.txt` (đầu ra IRrecvDumpV2 của remote thật, người dùng upload). `aircon12`-`aircon19`: Eco/Sleep/Turbo/quạt/hẹn giờ ở Auto-Fan. `aircon20`-`aircon28` (2026-10-21/23): đóng các giả định còn lại. Handoff: `handoff-esp32_ir_aircon_1..4.md` (bối cảnh, quy luật Sleep/Eco/hẹn giờ/Light/Turbo/Clean, bộ test). `aircon*.txt` và `handoff-*.md` KHÔNG nằm trong repo; cần thì xin người dùng đính kèm.

Lệnh:
- Test PC: `./test/run.sh` hoặc `sh test/run.sh` nếu mất quyền thực thi (cần g++ C++17). Kết quả gần nhất (container 2026-12-03): repo GitHub (`95b4d6b`) chạy `753/753 dat`; chồng `test/run.sh` + `test/test_sensor_link.cpp` của zip v5 lên bản clone thì `753/753 dat` + `112/112 dat (sensor_link)`. Người dùng CHƯA chạy test PC bản v4/v5 (nhưng đã nạp và thử máy thật). Đột biến đều bị bắt: 60 (hẹn giờ), 22 (syncState), 41 (sensor_packet/sensor_link). Lịch sử: v3 462/462, v2 324/324 (người dùng xác nhận 2026-10-23).
- Build/nạp: `cd controller && pio run -t upload && pio device monitor` (container KHÔNG có PlatformIO: không được khẳng định "build được"; người dùng build/nạp và báo lại). Container chỉ kiểm tra được `main.cpp`/`web_ui.h` bằng `g++ -fsyntax-only` với header Arduino giả và JS bằng `node` + DOM giả: đó KHÔNG phải build thật.
- Đóng gói: xoá `test/.test_bin` và `test/.test_sensor_link_bin`, kiểm tra file ẩn (`.gitignore`), chạy lại test từ chính bản giải nén.
- Container dùng `sh` (dash): KHÔNG dùng brace expansion `{a,b}` trong `mkdir`/`cp`.

Quy ước: mỗi ca test mới phải kèm tín hiệu thu hoặc phép thử của người dùng làm bằng chứng (nhãn `[aircon..]`, `[người dùng <ngày>]`, `[suy ra]`, `[thiết kế]`); so độ phủ bằng đột biến (không chỉ đếm số ca). Giả định chưa có tín hiệu thu phải ghi rõ trong README.

Sơ đồ mạch: nguồn là file `.svg`; sửa SVG rồi xuất lại PNG cùng tên, không sửa PNG trực tiếp. Xuất: `pip install cairosvg --break-system-packages`, rồi `cairosvg.svg2png(url=svg, write_to=png, output_width=2760, background_color="white")` (font DejaVu Sans). Sau khi vẽ, xem lại ảnh và kiểm tra chữ không đè hình/dây.

## 7. Tiến độ

- **Đã xong và đã thử trên máy thật:**
  - v2 (Power, Mode, Fan, Temp, Swing, Sleep, Eco, Hẹn giờ, Light, Turbo, Clean; quy luật quạt mới; hẹn BẬT+TẮT cùng lúc): xác nhận 2026-10-23. IP tĩnh 192.168.6.200 chạy tốt (ca ĐÓNG).
  - v3 (commit `7a9004b`, thử 2026-11-10): hẹn giờ theo giờ thực. NTP `pool.ntp.org` UTC+7; "Sau X giờ" lưu `t_start` (NVS), ESP32 tự theo dõi và không phát IR khi đến hạn; "Lúc hh:mm" do ESP32 đếm và phát lệnh; hai loại loại trừ nhau; hẹn lỡ thì xóa, giữ `power`, cảnh báo chỉ trong RAM; chưa có giờ thì từ chối đặt hẹn; nút Nguồn xóa mọi hẹn; Clean xóa hẹn "Sau X giờ", giữ "Lúc hh:mm" (Bật bị bỏ qua). API `/api/schedule`, `/api/cancel`; state JSON có `kind, clock, on_left, off_left, on_due, off_due, missed_on, missed_off`.
  - Node SHT40: hiệu chuẩn pin và field test xả pin 2026-08-19 (trước khi có ESP-NOW).
  - v4 ("Đồng bộ trạng thái", commit `ed3fc1a`) và v5 (ESP-NOW, DevKit + C3, `espressif32@7.0.1`; `esp32_ir_aircon` commit `95b4d6b`, `sht40` commit `b9ad11b`): người dùng build/nạp/thử trên máy thật ĐẠT (báo 2026-12-03). v5: Web cũ (IR, hẹn giờ) không hỏng; kênh DevKit in ra = kênh router (cố định 6); số đo khớp OLED C3; rút nguồn C3 > 3 phút thì Web báo mất tín hiệu, cắm lại hồi phục trong ~32 s; đặt sai kênh thì C3 log `Send FAIL` và DevKit báo stale; C3 chạy pin vẫn gửi được. v4: khai Dry rồi +1°C máy giữ Dry; khai Tắt khi ESP32 nhớ Bật rồi bấm Bật thì máy bật đúng mode/nhiệt đã khai; bấm "Đồng bộ" máy KHÔNG bíp. ESP-NOW: node gửi ~32 s/lần, DevKit coi mất tín hiệu sau 3 phút (`SENSOR_STALE_MS`); `sensor_link.h` thuần logic, state JSON có `sensor, room_t100, room_h100, sensor_age, bat_mv, bat_usb, bat_crit` (bộ đệm 768, hiện ~420 ký tự).
- **Repo `esp32_ir_aircon` trên GitHub còn SÓT so với zip v5 (phát hiện 2026-12-03, clone `95b4d6b`; người dùng đã đính kèm `esp32_ir_aircon_patch.zip` nhưng zip KHÔNG còn trong container phiên sau):**
  - Thiếu: `test/test_sensor_link.cpp` (112 ca, chỉ còn trong zip), `test/run.sh` bản mới (chạy cả hai test; repo vẫn chỉ chạy `test_controller.cpp`), `README.md` bản có mục "Cảm biến phòng" (README của sht40 đang trỏ vào mục này), và dòng `.test_sensor_link_bin` trong `test/.gitignore` (zip không có file này, người dùng thêm tay). `CLAUDE.md` trong repo/zip là bản v4 cũ: dùng bản gộp này.
  - KHÔNG chép `controller/src/config.h` từ zip: zip để `SENSOR_NODE_MAC` toàn 0, repo có MAC thật `14:63:93:91:74:D0`. Các file khác trong zip (`platformio.ini`, `main.cpp`, `sensor_link.h`, `sensor_packet.h`, `web_ui.h`) GIỐNG HỆT repo. `sensor_packet.h` hai repo giống hệt (diff 2026-12-03).
  - Đầu phiên sau: clone, kiểm `test/test_sensor_link.cpp` đã có trên repo chưa. Chưa có thì nhắc người dùng chép từ zip rồi commit (xin đính kèm lại zip nếu cần); không tự viết lại test. `CLAUDE.md` riêng của repo sht40 còn mục "Đang làm" ESP-NOW cũ, xóa khi có dịp.
- **THIẾT KẾ ĐÃ CHỐT, CHƯA CODE: "Tự điều chỉnh theo nhiệt độ phòng"** (người dùng xác nhận cuối 2026-12-03; code ở phiên sau, chỉ đối chiếu với mục này, không hỏi lại). Dùng tên "Tự điều chỉnh" (không dùng "Auto") để khỏi nhầm với chế độ Auto của máy lạnh.
  - Phạm vi: KHÔNG tự bật/tắt máy. Chỉ tự chỉnh nhiệt độ cài đặt để nhiệt độ phòng (SHT40) tiến tới mục tiêu. Lý do: cảm biến trong máy nằm sát gió lạnh nên lệch so với phòng thật.
  - Luật (so bằng số nguyên, nhiệt ×100): phòng > mục tiêu + 70 thì hạ cài đặt 1°C; phòng < mục tiêu - 70 thì nâng 1°C; trong vùng thì giữ (vùng ±0,7°C, hằng số trong `config.h`, chỉnh nếu phòng vẫn dao động). Chờ 10 phút giữa hai lần chỉnh. Cài đặt khi tự động chỉ trong 22-28°C (chạm thì ghi "đã chạm giới hạn", không chỉnh thêm). Gửi qua `setClimate`: giữ quy luật đã kiểm chứng và hẹn giờ đang có.
  - Mục tiêu mặc định 26,0°C, bước 0,5, dải 20-30, lưu NVS. Công tắc tự động LUÔN TẮT sau khi khởi động lại (mục tiêu vẫn nhớ).
  - Chỉ chạy khi: máy bật, mode Cool (1), Sleep/Eco/Turbo/Clean đều tắt, cảm biến `ok`. Ngoài ra đứng yên và Web ghi rõ lý do (Sleep/Turbo tự đổi nhiệt trong máy nên sẽ "đánh nhau" với tự động).
  - Đồng hồ chờ 10 phút: MỌI thay đổi trạng thái máy đều đặt lại (lệnh tay, hẹn giờ làm máy bật/tắt, lần tự chỉnh trước, và cả lúc bật công tắc tự động; người dùng chốt 2026-12-03). Lệnh tay KHÔNG tắt tự động. Gợi ý cài đặt: `room_adjust` so chữ ký trạng thái (power, mode, fan, temp, sleep, eco, turbo, clean) mỗi vòng, đổi thì đặt lại đồng hồ (lần tự chỉnh đổi `temp` nên tự đặt lại).
  - Nhiệt độ cài đặt ngoài 22-28°C thì KHÔNG dùng tự động (người dùng chốt 2026-12-03): bật công tắc bị từ chối, Web báo "chỉnh nhiệt độ về 22-28°C rồi bật lại"; đang bật mà lệnh tay đưa ra ngoài khoảng thì đứng yên và Web báo cùng lý do.
  - Đồng bộ trước khi bật: dòng nhắc cố định trong thẻ + `confirm()` mỗi lần bật tự động ("đã đồng bộ chưa, kể cả đèn hiển thị?"). Lý do: lệnh tự gửi luôn mang chế độ/quạt/nhiệt theo trí nhớ ESP32; lệch máy thật thì kéo máy về trạng thái ESP32 nhớ.
  - Đèn hiển thị: `AcState` thêm `light` (ƯỚC TÍNH, lưu NVS key `light`, mặc định true). `light = true` CHỈ khi ESP32 thấy `power` chuyển tắt -> bật (nút Nguồn, hẹn "Lúc hh:mm" Bật, hẹn "Sau X giờ" Bật do `update()` theo dõi); ESP32 đã nghĩ máy chạy thì không đặt (xem quy luật 13). `light()` luôn đảo giá trị (máy tắt thì giá trị vô nghĩa vì lần bật sau đặt true). Thẻ Đồng bộ thêm ô "Đèn hiển thị đang sáng" (ghi đè `light`, không phát IR; khi chọn Tắt thì vô hiệu và gửi light=1); `/api/sync` thêm tham số `light`.
  - Khi tự động sắp chỉnh nhiệt THẬT SỰ và `light == true`: gửi MỘT lệnh Light ngay trước lần chỉnh đó (tự bíp 1 lần) rồi `light = false`. Không chỉnh (trong vùng, chạm giới hạn, đứng yên) thì không gửi Light. Tắt tự động KHÔNG tự bật lại đèn. Rủi ro: `light` ước tính sai thì lệnh đảo làm đèn SÁNG LÊN, nên cần nhắc đồng bộ.
  - Cấu trúc: `controller/src/room_adjust.h` (class giữ enabled/mục tiêu/đồng hồ chờ, NVS mục tiêu qua `Preferences` nên test PC dùng stub; hàm quyết định nhận số đo, trạng thái máy, thời gian, trả giữ / đặt nhiệt N / lý do). `main.cpp` chỉ làm keo: `/api/auto?on=&target=`, trường state (auto, mục tiêu, trạng thái/lý do, `light`), kiểm JSON < 768. `web_ui.h`: thẻ mới (công tắc, nút -/+ mục tiêu, dòng trạng thái như "Chờ 7 phút"). `config.h`: vùng 70, chờ 10 phút, giới hạn 22/28, mục tiêu mặc định/dải/bước. Repo sht40 không đổi.
  - Tác động: `AcState`/`valid()`/NVS, chữ ký `syncState` (cập nhật ca test, chạy lại 22 đột biến cũ, thêm ca `light`), thẻ đồng bộ Web UI, README (câu "ESP32 không lưu trạng thái Light" lỗi thời; thêm `/api/auto`, `light` ở `/api/sync`, mục giả định), comment đầu `ac_controller.h`. Test mới cho `room_adjust` + đột biến; mỗi ca kèm nhãn bằng chứng (`[người dùng 2026-12-03]` cho đèn, `[thiết kế]`).
  - Rủi ro đã biết: 10 phút có thể ngắn hơn độ trễ nhiệt của phòng với máy inverter nên cài đặt có thể dao động; chỉnh vùng và thời gian chờ trong `config.h` sau khi thử máy thật.
- **Việc tiếp theo:**
  0. Người dùng chép các file sót vào repo `esp32_ir_aircon` rồi commit (xem mục "Repo ... còn SÓT"): `test/test_sensor_link.cpp`, `test/run.sh`, `README.md`, dòng `.test_sensor_link_bin` trong `test/.gitignore`; KHÔNG chép `config.h` của zip.
  1. Phiên sau (mở phiên MỚI, context sạch): clone hai repo, chạy `sh test/run.sh` (kỳ vọng 753 + 112 nếu mục 0 xong), rồi code "Tự điều chỉnh" theo thiết kế đã chốt: code + test + đột biến trong container, báo kết quả, CHỈ xuất file khi người dùng yêu cầu.
  2. Sau khi người dùng nạp, thử trên máy thật: tự chỉnh đúng chiều và chờ 10 phút giữa hai lần; Light gửi một lần rồi hết bíp; chạm giới hạn 22/28; đứng yên khi Sleep/Eco/Turbo/Clean hoặc mất cảm biến; báo lý do khi cài đặt ngoài 22-28.
  3. (Tuỳ chọn, không quan trọng) kiểm tra lỗi mDNS `.local` qua đêm; đã vào được bằng IP tĩnh.
- **Quy luật quạt/Sleep/Eco/Turbo/Clean (ĐÃ XÁC NHẬN), mỗi mục có bằng chứng:**
  1. Bật Eco hoặc bật Sleep thì `fan = Auto` (Eco `aircon12/13/14`; Sleep `aircon15/17/18/25`).
  2. Tắt Eco/Sleep: `fan` giữ mức hiện tại (`aircon18/19`).
  3. Đổi tốc độ quạt: tắt Sleep và Turbo, KHÔNG tắt Eco. Chọn lại đúng mức đang lưu khi Sleep không tắt Sleep.
  4. Đổi nhiệt giữ Sleep, Eco, Turbo, hẹn giờ. Hẹn giờ giữ Eco và giữ Turbo (`aircon14`, `aircon26/27`).
  5. Bật Turbo không đổi quạt. Bật Eco hoặc Sleep tắt Turbo (`aircon27`). Turbo rồi Eco: quạt về Auto, khung tắt Eco `83D0` dù quạt trước đó là Thấp (`aircon28`).
  6. Tắt máy xoá Eco; đổi chế độ xoá Sleep/Eco/Turbo; `fan` giữ mức cuối.
  7. Dry/Auto: remote không cho chọn quạt, khung mã `000`; quạt đã chọn giữ khi quay lại Cool.
  8. Khung TẮT Eco mang mã quạt MỨC CUỐI ở 2 bit thấp byte cuối (0 Auto, 1 Thấp, 2 Vừa, 3 Cao); chọn lại Auto = `00`; đổi nhiệt độc lập; khung BẬT Eco không mang mã quạt (`aircon12-14/18/19/27`).
  9. Clean chạy 20 phút (người dùng đo). Trong Clean: Swing không phản ứng (`aircon26`); Bật nguồn (`B29FC0`) bị bỏ qua, bấm lại (`B27BE0`) máy tắt ngay; Light (`B5F5A5`) máy có phản ứng (`aircon26/27`). ESP32: từ chối mọi lệnh trừ Clean, Tắt nguồn, Light.
  10. (người dùng thử trên máy thật 2026-11-05) Đang hẹn giờ mà đổi nhiệt/quạt/chế độ/Eco/Sleep/Turbo/Swing/Light thì máy GIỮ MỐC CŨ, không đếm lại: `t_start` chỉ đặt lại khi `setTimers()`.
  11. (người dùng thử 2026-11-05) Hẹn Tắt chạy xong: Eco/Sleep/Turbo bị xóa như tắt máy bằng nút Nguồn.
  12. (người dùng thử trên máy thật 2026-11-10, v3) DNS router phân giải được `pool.ntp.org`, giờ UTC+7 đúng. Hẹn Tắt "Sau X giờ": đếm ngược đúng, máy tắt, trang tự đổi sang "Tắt". Hẹn "Lúc hh:mm": gửi lệnh đúng giờ, máy bật/tắt đúng hẹn (không có phản ứng bíp). Rút điện ESP32 qua giờ hẹn "Lúc hh:mm": trang báo hẹn bị lỡ, giữ nguồn. Rút điện qua giờ hẹn "Sau X giờ": máy tự tắt đúng hẹn, trang hiện "Tắt".
  13. (người dùng thử trên máy thật 2026-12-03, mô hình đèn) (a) đèn tắt thì đổi nhiệt trên Web KHÔNG bíp; (b) tắt rồi bật bằng nút Nguồn trên Web: đèn sáng lại; (c) đèn tắt, hẹn Bật ("Sau X giờ" hoặc "Lúc hh:mm", báo chung, chưa ghi rõ đủ cả hai loại) khi máy đang tắt: tới giờ đèn sáng lại; (d) đèn tắt, bấm Light một lần: đèn sáng (lệnh đảo). Hẹn Bật tới giờ khi máy ĐÃ chạy sẵn: máy không phản ứng gì (đèn không sáng lại).
- **Giả định còn lại (ghi trong README, chưa có tín hiệu thu/phép thử riêng):**
  - Đồng bộ nhập tay: Sleep luôn đi với quạt Auto (suy ra từ quy luật 1 và 3); khai Tắt khi ESP32 giữ cờ Clean thì xóa cờ Clean.
  - Đặt lại hẹn giờ "Sau X giờ" (hoặc thêm một hẹn vào hẹn đang có): máy đếm lại CẢ HAI mốc từ khung mới.
  - Hẹn Bật và Tắt "Sau X giờ" trùng mốc phút: xử lý Bật rồi Tắt (máy tắt).
  - Hẹn Bật "Sau X giờ" chạy xong khi máy đang chạy: không xóa cờ Eco/Sleep/Turbo.
  - Hẹn "Lúc hh:mm" gửi khung như nút Nguồn kể cả khi ESP32 nghĩ máy đã ở đúng trạng thái đó. (2026-12-03: hẹn Bật tới giờ khi máy đã chạy sẵn thì máy không phản ứng gì; chưa ghi rõ loại hẹn.)
  - Clean 20 phút do ESP32 tự đếm bằng `millis()`: giới hạn của điều khiển một chiều; người dùng đã đo thực tế. Ca ĐÓNG.
- **Vấn đề còn mở:**
  - Lỗi mDNS `.local` qua đêm: người dùng sẽ kiểm tra sau nếu có thời gian (không quan trọng).
  - Quan sát (không phải lỗi): `lib_deps` trong `platformio.ini` không ghim phiên bản; Swing là lệnh đảo (Web UI không hiển thị trạng thái); Light là lệnh đảo, ESP32 chỉ ước tính `light` sau khi code tự điều chỉnh; lệnh đổi trạng thái qua HTTP GET; cảnh báo "hẹn bị lỡ" chỉ trong RAM; hẹn giờ không tự lặp hằng ngày (chỉ khi người dùng yêu cầu).
  - Quan sát (không sửa, đã báo): `syncError()` lặp lại các thông báo/quy luật của `setClimate/setSleep/setEco/setTurbo` (giữ nguyên để không refactor ngoài phạm vi); `valid()` chưa kiểm Sleep/Eco loại trừ khi nạp NVS.
  - Quy trình chuẩn: kiểm tra bằng chứng -> trình bày thiết kế -> người dùng xác nhận -> code + test trong container -> báo kết quả -> CHỈ xuất file khi người dùng yêu cầu.

## 8. Quy tắc cập nhật file này

- Cập nhật mục 6 và 7 ngay khi có thay đổi đáng kể, không dồn đến cuối phiên.
- Chỉ ghi thông tin sẽ còn đúng và hữu ích cho phiên sau. Xóa mục đã lỗi thời thay vì chồng thêm.
- Mục 2-5 chỉ sửa khi người dùng yêu cầu.
- Giữ file dưới ~200 dòng để tiết kiệm context mỗi lần đọc.
