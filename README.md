# ESP32 điều khiển máy lạnh Midea MAFA-09CDN8 qua IR

Điều khiển máy lạnh (chỉ có IR) bằng ESP32 qua Web UI tự host trên chính ESP32.
Remote gốc của máy phát giao thức **COOLIX** (không phải Midea 48-bit như phiên
bản đầu của dự án đã giả định) — toàn bộ firmware đã được viết lại theo tín hiệu
thu thực tế từ remote.

Hiện chỉ có project cho **ESP32 DevKit V1** (`controller/`). Bản ESP32-C3 SuperMini
**chưa làm** vì chưa có board; các ghi chú về C3 ở cuối file chỉ để tham khảo.

> Bản **v2** (Light/Turbo/Clean, quy luật quạt/Eco/Sleep mới) đã build, nạp và thử trên máy
> lạnh thật, mọi thứ ổn (xác nhận 2026-10-23).
> Bản **v3** (hẹn giờ theo giờ thực: NTP, hẹn "Lúc hh:mm", tự theo dõi hẹn giờ, Web UI tự cập nhật)
> đã build, nạp và thử trên máy lạnh thật bằng ESP32 DevKit V1: NTP đồng bộ đúng giờ và 5 phép thử hẹn giờ
> đều đạt (xác nhận 2026-11-10). Xem mục "Đã kiểm chứng".

## Bước 1 — Xác minh giao thức (nếu đổi remote/máy)

Lắp tạm mạch thu IR theo sơ đồ `so_do_hoan_chinh_mach_thu_ir_rx.png` (module VS1838B: VCC → 3V3, GND → GND,
OUT → GPIO15; gỡ ra sau khi xác minh xong). Thứ tự chân VCC/GND/OUT không cố định giữa các lô module, kiểm tra
chữ in trên board trước khi cấp nguồn.

```
cd capture
pio run -t upload
pio device monitor
```

Hướng remote vào mắt thu, bấm từng nút. Kết quả mong đợi: `COOLIX` (24 bits) cho
Power/Mode/Fan/Temp/Swing/Light/Turbo/Clean, `COOLIX48` (48 bits) cho Eco và Hẹn giờ. Nút Sleep có
thể hiện thành `BOSCH144`/"Quiet" — do 3 khung IR dính nhau trong một lần bắt,
không phải lỗi giao thức. Nếu ra protocol khác hoặc UNKNOWN → dừng lại, không đoán mò.

## Bước 2 — Cấu hình Wi-Fi

```
cd controller
cp src/secrets.h.example src/secrets.h
```

Sửa `src/secrets.h`, điền đúng tên và mật khẩu Wi-Fi nhà. Quá 30 giây không vào
được Wi-Fi, ESP32 báo lỗi trên Serial Monitor (kèm mã lý do) rồi tự khởi động lại.

ESP32 luôn dùng IP tĩnh, cấu hình trong `src/config.h` (`WIFI_STATIC_IP`, `WIFI_GATEWAY`,
`WIFI_SUBNET`). Mặc định `192.168.6.200`, gateway `192.168.6.1`, subnet `255.255.255.0`.
Router của dự án không cho đặt IP ngoài dải DHCP, nên `192.168.6.200` nằm trong dải; IP này hoạt động
tốt. Khi đổi mạng, đổi cho khớp mạng mới và chọn IP không trùng thiết bị khác.
Không đặt được IP tĩnh thì ESP32 báo lỗi trên Serial Monitor rồi tự khởi động lại.

**Giờ thực (NTP)**: sau khi nối Wi-Fi, ESP32 đồng bộ giờ từ `pool.ntp.org` (`NTP_SERVER` trong
`config.h`), múi giờ UTC+7 (`TIMEZONE_OFFSET_SEC`). DNS dùng địa chỉ gateway nên **router phải chuyển
tiếp DNS** (hầu hết đều có). Serial Monitor in `[NTP] Đã đồng bộ giờ: hh:mm (UTC+7)` khi thành công, hoặc
`[NTP] CẢNH BÁO ...` nếu quá 30 giây vẫn chưa có giờ. Chưa có giờ thì **không đặt được hẹn giờ** (HTTP 400,
"Chưa đồng bộ giờ"); các chức năng khác vẫn dùng bình thường.

## Bước 3 — Lắp mạch phát IR & nạp firmware chính

Lắp theo sơ đồ "Mạch phát IR (TX)" (file `so_do_hoan_chinh_mach_phat_ir_tx.png`; R1=1kΩ, Q1=2N2222,
R2=27Ω/2W, 2× LED IR333-C nối tiếp). Mạch giống hệt nhau cho cả 2 board, chỉ khác chân GPIO (xem `config.h`).

```
pio run -t upload
pio device monitor
```

## Bước 4 — Điều khiển

Mở `http://esp32-aircon.local` hoặc trực tiếp bằng IP tĩnh (mặc định `http://192.168.6.200`).
mDNS được khởi động lại mỗi lần Wi-Fi nối lại (log `[mDNS] Sẵn sàng ...` xuất hiện lại trên
Serial Monitor). Nếu `.local` vẫn không vào được sau một thời gian, dùng IP.
Trang tự cập nhật trạng thái mỗi 5 giây khi tab đang hiển thị.

## Cấu trúc thư mục

```
esp32_ir_aircon/
├── README.md
├── so_do_hoan_chinh_mach_phat_ir_tx.png   # sơ đồ mạch phát IR (Bước 3)
├── so_do_hoan_chinh_mach_phat_ir_tx.svg   # file nguồn của sơ đồ trên: sửa SVG rồi xuất lại PNG
├── so_do_hoan_chinh_mach_thu_ir_rx.png    # sơ đồ mạch thu IR, lắp tạm (Bước 1)
├── so_do_hoan_chinh_mach_thu_ir_rx.svg    # file nguồn của sơ đồ trên: sửa SVG rồi xuất lại PNG
├── capture/                         # ESP32 DevKit V1 — thu và in tín hiệu remote (IRrecvDumpV2)
│   ├── platformio.ini
│   └── src/
│       ├── main.cpp                 # thu IR, in giao thức + mã nguồn C++ ra Serial Monitor
│       └── config.h                 # chân GPIO mắt thu (IR_RX_PIN = 15), kích thước bộ đệm
├── test/                            # bộ test chạy trên PC (không cần ESP32)
│   ├── run.sh                       # biên dịch và chạy test
│   ├── test_controller.cpp          # đối chiếu khung IR với tín hiệu thu + kịch bản trạng thái + hẹn giờ + NVS
│   ├── test_sensor_link.cpp         # gói ESP-NOW cảm biến + logic nhận (none/ok/stale, lọc MAC)
│   ├── test_room_adjust.cpp         # Tự điều chỉnh theo nhiệt độ phòng + autoSetTemp (Light một lần)
│   └── stub/                        # giả lập Arduino.h, IRsend.h, Preferences.h (kho NVS dùng chung)
└── controller/                      # ESP32 DevKit V1 — firmware chính
    ├── platformio.ini
    └── src/
        ├── main.cpp                 # Wi-Fi + NTP + HTTP + ESP-NOW, nối các phần với nhau
        ├── ac_controller.h          # trạng thái, lưu NVS, hẹn giờ, chọn khung IR nào để gửi
        ├── coolix_frames.h          # mã hoá khung IR (thuần tính toán)
        ├── sensor_packet.h          # gói ESP-NOW 8 byte từ node cảm biến (bản gốc; repo sht40 giữ bản copy giống hệt)
        ├── sensor_link.h            # nhận số đo phòng: lọc MAC/version/dải giá trị, trạng thái none/ok/stale (thuần logic)
        ├── room_adjust.h            # Tự điều chỉnh theo nhiệt độ phòng: chỉ quyết định, không gửi IR (thuần logic)
        ├── web_ui.h                 # trang Web UI (PROGMEM)
        ├── config.h                 # chân GPIO, hằng số, NTP/múi giờ
        └── secrets.h.example        # mẫu Wi-Fi, copy thành secrets.h rồi điền thật
```

## Tính năng

Power, Mode (Auto/Cool/Dry/Fan), Fan (Auto/Thấp/Vừa/Cao), Nhiệt độ 17–30°C,
Sleep (Bật/Tắt), Eco (Bật/Tắt), Turbo (Bật/Tắt), Clean (Bật/Tắt), Light (nút đảo),
Swing (nút đảo), **Tự điều chỉnh nhiệt độ theo nhiệt độ phòng** (cảm biến SHT40), và **hẹn giờ Bật/Tắt theo hai cách** (đặt được cả hẹn Bật lẫn hẹn Tắt trong cùng một cách):
**Sau X giờ** (30 phút/bước tới 10 giờ, 1 giờ/bước tới 24 giờ) và **Lúc hh:mm** (chính xác tới phút).
Không có Heat (máy lạnh một chiều). Ngoài ra có **Đồng bộ trạng thái** nhập tay (không phát IR) để sửa trí nhớ
của ESP32 khi lệch máy thật.

## Hẹn giờ

Hai cách hẹn khác bản chất, loại này loại trừ loại kia (đặt cách nào thì cách kia bị hủy):

| | **Sau X giờ** | **Lúc hh:mm** |
|---|---|---|
| Ai đếm giờ | **Máy lạnh** (ESP32 gửi khung hẹn giờ 48-bit của remote) | **ESP32**, tới giờ mới gửi lệnh Bật/Tắt |
| ESP32 tắt giữa chừng | Máy vẫn chạy đúng hẹn | **Không có lệnh nào được gửi** |
| Độ chính xác | 30 phút (tới 10 giờ), 1 giờ (tới 24 giờ) | Chính xác tới phút |
| Lặp lại | Một lần | Một lần |

**Sau X giờ.** ESP32 lưu `t_start` (giờ thực lúc gửi khung hẹn giờ) vào NVS và chỉ **theo dõi**: đến hạn,
ESP32 cập nhật nguồn cho khớp máy mà **không phát IR**. Nhờ dùng giờ thực nên ESP32 tắt hoặc khởi động lại
giữa chừng vẫn tính đúng. Hẹn **Tắt** chạy xong thì Sleep/Eco/Turbo bị xóa như tắt máy bằng nút Nguồn.
Đang hẹn giờ mà đổi nhiệt độ/quạt/chế độ/Eco/Sleep/Turbo/Swing/Light thì **máy giữ mốc cũ** (không đếm lại),
nên `t_start` giữ nguyên; chỉ bấm "Đặt hẹn giờ" mới đặt mốc mới. Có cả hẹn Bật và hẹn Tắt thì xử lý theo
thứ tự thời gian, cả hai tính từ cùng `t_start`.

**Lúc hh:mm.** Khung hẹn giờ của remote không biểu diễn được "6:25", nên ESP32 tự đếm: lưu mốc thời gian
thực kế tiếp (hôm nay nếu còn, nếu không thì ngày mai; đúng giờ hiện tại coi là ngày mai) vào NVS, tới giờ gửi
đúng khung như nút Nguồn (Bật: khung trạng thái thường với cài đặt đang lưu; Tắt: `B27BE0`). Gửi lệnh dù
ESP32 đang nghĩ máy ở trạng thái nào (sửa lệch do dùng remote gốc). Xong thì chỉ xóa mốc vừa dùng, giữ mốc
còn lại (đặt được "Bật 6:00, Tắt 22:00"). Giờ Bật và giờ Tắt không được trùng nhau.
**ESP32 phải luôn bật tới giờ hẹn.**

- **Hẹn bị lỡ**: nếu ESP32 khởi động lại (hoặc chưa có giờ) mà giờ hẹn đã qua thì lệnh *chưa từng được gửi*.
  ESP32 xóa hẹn đó, **giữ nguyên trạng thái nguồn** (máy có thể vẫn đang chạy) và Web UI hiện cảnh báo, cho tới
  khi bạn thao tác tiếp hoặc ESP32 khởi động lại (cảnh báo chỉ lưu trong RAM).
- **Clean**: bật Clean xóa hẹn "Sau X giờ" (của máy) nhưng giữ hẹn "Lúc hh:mm" (của ESP32): hẹn Tắt vẫn chạy
  (dừng Clean, máy tắt), hẹn Bật bị bỏ qua vì máy không nhận nút Bật khi đang Clean, kèm cảnh báo.
- **Nút Nguồn** (Bật/Tắt thủ công) xóa mọi hẹn giờ, cả hai cách.
- Chưa có giờ NTP: không đặt được hẹn giờ. Hủy hẹn giờ vẫn được.
- Web UI chỉ gửi lệnh khi bấm **Đặt hẹn giờ** (đổi ô chọn không gửi gì), có nút **Hủy hẹn giờ**, và hiện
  "Tắt sau 1 giờ 25 phút (lúc 07:50)". Số liệu do ESP32 tính, không phụ thuộc đồng hồ trình duyệt.

## Đồng bộ trạng thái (nhập tay, không phát IR)

Khi dùng xen kẽ remote gốc, trí nhớ của ESP32 có thể lệch máy thật. Mỗi lần gửi IR, ESP32 gửi cả bộ
mode/quạt/nhiệt độ theo trí nhớ của nó, nên trí nhớ sai sẽ ép máy về trạng thái sai (ví dụ máy đang Dry nhưng ESP32
nhớ Cool thì bấm "+1°C" sẽ đưa máy về Cool).

Thẻ **"Đồng bộ trạng thái (không gửi IR)"** ở cuối trang (thu gọn mặc định) cho bạn khai trạng thái THẬT của máy.
ESP32 ghi đè trí nhớ (và lưu NVS) nhưng **không phát khung IR nào**.

- **Khai được:** Nguồn, Chế độ, Quạt, Nhiệt độ, Sleep/Eco/Turbo (chọn một trong ba), ô "Đèn đang sáng" (đèn hiển thị;
  máy tắt thì coi như sáng), và ô "Máy không còn hẹn giờ 'Sau X giờ'" để xóa hẹn giờ do máy đếm khỏi trí nhớ ESP32. Các ô điền sẵn theo trạng thái ESP32; mỗi lần bấm
  "Đồng bộ vào ESP32" thay thế cả bộ, không vá từng phần.
- **Không đụng tới:** hẹn giờ "Lúc hh:mm" (của ESP32, không phải trạng thái máy) và Swing (lệnh đảo, ESP32
  không theo dõi). Không có ô Clean: nếu ESP32 đang giữ cờ Clean thì chỉ nhận khai **Tắt** (dừng Clean thì máy tắt
  hẳn, cờ Clean bị xóa); khai Bật bị từ chối.
- **Kiểm tra tổ hợp** (HTTP 400 kèm lý do, không đổi gì nếu sai): máy Tắt thì Sleep/Eco/Turbo phải tắt; ba cờ này
  loại trừ nhau; Sleep chỉ ở Auto/Cool và quạt phải Auto; Eco và Turbo chỉ ở Cool; Auto/Dry không cho chọn quạt nên quạt
  phải bằng mức ESP32 đang lưu (trừ khi bật Sleep, vì Sleep đặt quạt về Auto).
- **Hẹn giờ "Sau X giờ" đang chạy trên máy** (đặt bằng remote gốc) không nhập được "còn bao lâu". Muốn ESP32 theo dõi
  thì đặt lại ở thẻ Hẹn giờ (có phát IR, máy đếm lại từ đầu).
- ESP32 không kiểm chứng được dữ liệu khai: nhập sai thì ESP32 sai theo.

## Cách firmware mô hình hoá remote

Suy ra từ tín hiệu thu thực tế:

- Khung trạng thái thường = "bật máy với mode/fan/temp này"; không có bit nguồn.
  Tắt máy là một khung riêng. Khung trạng thái thường cũng là lệnh **hủy hẹn giờ**.
- Khi máy đang tắt, đổi mode/fan/temp chỉ được lưu, không phát IR (mọi khung
  trạng thái đều ngầm bật máy). Áp dụng khi bấm Bật.
- Hẹn giờ "Sau X giờ" = một khung 48-bit mang theo cả cài đặt hiện tại. Đổi mode/fan/temp
  khi đang hẹn giờ gửi lại khung hẹn giờ với cài đặt mới (giữ hẹn giờ), kể cả khi máy đang
  tắt mà đang hẹn BẬT. Một khung hẹn TẮT mang theo cả hẹn BẬT.
- Sleep: nếu bật, khung `B2E003` đi trước mọi khung remote gửi (khung thường
  hoặc khung hẹn giờ). Bật/Tắt Sleep không ảnh hưởng hẹn giờ. Chỉ có ở Auto và Cool.
- Eco chỉ có ở Cool. Khung BẬT Eco không mang mã quạt; khung TẮT Eco mang mã quạt hiện tại ở
  2 bit thấp của byte cuối (0 Auto, 1 Thấp, 2 Vừa, 3 Cao), ví dụ `B54AF50A83C2` = tắt Eco khi quạt Vừa, 25°C.
- Sleep và Eco loại trừ nhau: bật cái này thì máy tự tắt cái kia.
- **Quạt**: bật Eco hoặc Sleep đặt quạt về Auto; tắt Eco/Sleep giữ mức quạt hiện tại.
  Đổi tốc độ quạt tắt Sleep và Turbo, **không** tắt Eco, giữ hẹn giờ. Chọn lại đúng mức quạt đang lưu
  không tính là đổi (Web UI luôn gửi kèm quạt hiện tại). Đổi nhiệt độ giữ Sleep, Eco, Turbo, hẹn giờ.
- Auto và Dry: remote không cho chọn quạt, khung luôn mang mã quạt `000`. Mức quạt đã chọn được giữ
  để dùng lại khi về Cool/Fan (kể cả qua tắt/bật máy). ESP32 từ chối đổi quạt ở hai chế độ này (HTTP 400)
  và Web UI khóa nút quạt. Bảng mã nhiệt độ của Auto và Dry giống Cool.
- Đổi **chế độ** tự tắt Sleep, Eco, Turbo (phải bật lại thủ công), giữ hẹn giờ.
- Tắt máy xóa Sleep, Eco, Turbo và mọi hẹn giờ; mức quạt giữ nguyên. Bấm Bật (khung thường) cũng hủy hẹn giờ.
- Swing chỉ gửi lệnh đảo, không lưu trạng thái (ESP32 không đọc được máy).
- Light (`B5F5A5`): lệnh đảo đèn hiển thị. Phát được cả khi máy tắt (máy chỉ bíp) và cả trong lúc
  Clean (máy đổi đèn). ESP32 chỉ **ước tính** đèn bằng cờ `light` (lưu NVS, mặc định sáng): bấm Light đảo cờ;
  cờ = sáng **chỉ khi ESP32 thấy máy chuyển tắt → bật** (nút Nguồn, hẹn Bật "Lúc hh:mm" hoặc "Sau X giờ"). Máy đã
  chạy sẵn mà bấm Bật hoặc hẹn Bật tới giờ thì đèn không sáng lại (người dùng thử 2026-12-03). Cờ này chỉ dùng cho Tự điều chỉnh.
- Turbo (`B5F5A2`): lệnh đảo, ESP32 giữ cờ và chỉ phát khi cờ đổi. Chỉ ở Cool và khi máy
  đang bật. Bật Turbo tắt Sleep và Eco, không đổi quạt; bật Sleep, Eco hoặc Clean tắt Turbo. Đổi nhiệt độ
  và đặt hẹn giờ giữ Turbo; đổi chế độ hoặc tốc độ quạt, và tắt máy, xóa Turbo.
- Clean (`B5F5AA`): lệnh đảo, ESP32 giữ cờ (không lưu NVS) và chỉ phát khi cờ đổi. Chỉ khi
  máy đang bật. Chạy 20 phút (`AC_CLEAN_DURATION_MS`, ESP32 tự đếm bằng `millis()`) rồi máy
  tự tắt: `update()` trong `loop()` đặt cờ Clean = tắt và nguồn = tắt. Bật Clean xóa hẹn giờ
  "Sau X giờ", Sleep, Eco, Turbo (hẹn "Lúc hh:mm" của ESP32 vẫn giữ). Dừng Clean giữa chừng (Tắt Clean) thì
  máy tắt hẳn. Trong lúc Clean máy chỉ nhận nút Clean, nút Nguồn (tắt) và nút Light; ESP32 từ chối (HTTP 400)
  mọi lệnh khác.

## API (GET, trả về state JSON hoặc HTTP 400 kèm lý do)

| Đường dẫn | Tham số bắt buộc |
|---|---|
| `/api/state` | — |
| `/api/power` | `on` = 0/1 (xóa mọi hẹn giờ) |
| `/api/climate` | `mode` 0-3 (Auto/Cool/Dry/Fan), `fan` 0-3 (Auto/Thấp/Vừa/Cao), `temp` 17-30. Ở Auto/Dry `fan` phải bằng mức đang lưu |
| `/api/timer` | hẹn **Sau X giờ**: `on`, `off` = số phút (0, 30..600 bước 30, 660..1440 bước 60). Cần có giờ NTP nếu đặt hẹn; `0,0` = hủy |
| `/api/schedule` | hẹn **Lúc hh:mm**: `on`, `off` = phút trong ngày 0..1439 (6:25 = 385), `-1` = không hẹn. Cần có giờ NTP; `on` ≠ `off`; `-1,-1` = hủy |
| `/api/cancel` | — (hủy mọi hẹn giờ, cả hai cách) |
| `/api/sleep` | `on` = 0/1 (bật: chỉ khi máy đang chạy ở Auto/Cool) |
| `/api/eco` | `on` = 0/1 (bật: chỉ khi máy đang chạy ở Cool) |
| `/api/turbo` | `on` = 0/1 (bật: chỉ khi máy đang chạy ở Cool) |
| `/api/clean` | `on` = 0/1 (bật: chỉ khi máy đang chạy; tắt: máy tắt hẳn) |
| `/api/light` | — (lệnh đảo; phát được cả khi máy tắt và khi Clean) |
| `/api/swing` | — |
| `/api/auto` | **Tự điều chỉnh**: `on` 0/1 (công tắc), `target` = mục tiêu x10 (200..300, bội số của 5; 265 = 26,5°C). Bật bị từ chối nếu nhiệt độ cài đặt ngoài 22-28°C |
| `/api/sync` | **đồng bộ nhập tay, KHÔNG phát IR**: `power` 0/1, `mode` 0-3, `fan` 0-3, `temp` 17-30, `sleep`, `eco`, `turbo`, `light` 0/1, `clear_timer` 0/1 (1 = máy không còn hẹn giờ Sau X giờ). Tổ hợp không tồn tại trên remote bị từ chối |

Trong lúc Clean, mọi đường dẫn trên trừ `/api/state`, `/api/clean`, `/api/light`, `/api/power?on=0` và
`/api/sync` với `power=0` đều trả HTTP 400 (kể cả đặt/hủy hẹn giờ).

State JSON: `power, mode, fan, temp, sleep, eco, turbo, clean, on_timer, off_timer` (như trước) và các trường
hẹn giờ do ESP32 tính sẵn: `kind` (0 không hẹn, 1 Sau X giờ, 2 Lúc hh:mm), `clock` (phút trong ngày hiện tại, -1 =
chưa có giờ), `on_left`/`off_left` (giây còn lại), `on_due`/`off_due` (phút trong ngày của giờ đến hạn, -1 = không
hẹn), `missed_on`/`missed_off` (phút trong ngày của hẹn không được thực hiện, -1 = không có).

Đèn và Tự điều chỉnh: `light` (đèn hiển thị đang sáng, ƯỚC TÍNH), `auto` (công tắc), `auto_target` (mục tiêu x10),
`auto_st` (0 tắt, 1 máy tắt, 2 không phải Cool, 3 Sleep/Eco/Turbo/Clean, 4 cảm biến không có số đo, 5 cài đặt ngoài 22-28°C,
6 đang chờ, 7 phòng trong vùng, 8 chạm giới hạn), `auto_wait` (giây còn chờ khi `auto_st` = 6).

Cảm biến phòng (từ node ESP-NOW, xem mục "Cảm biến phòng"): `sensor` (0 chưa nhận gói nào, 1 ok, 2 mất tín hiệu),
`room_t100` (nhiệt độ x100, °C), `room_h100` (độ ẩm x100, %), `sensor_age` (giây kể từ gói hợp lệ cuối),
`bat_mv` (điện áp pin của node, mV), `bat_usb` (node đang cắm nguồn: điện áp pin không đáng tin), `bat_crit`
(pin node dưới ngưỡng an toàn). Khi `sensor` ≠ 1, `room_*` và `bat_*` là giá trị cũ hoặc 0 và không được dùng.

Tham số thiếu, không phải số hoặc ngoài khoảng đều bị từ chối, không tự sửa.

## Tự điều chỉnh theo nhiệt độ phòng

Dùng số đo của cảm biến SHT40 để tự chỉnh **nhiệt độ cài đặt** của máy tiến tới một mục tiêu. **Không tự bật/tắt máy**
(cảm biến trong máy nằm sát gió lạnh nên lệch so với phòng thật). Thẻ riêng trên Web UI; tên "Tự điều chỉnh" (không dùng
"Auto" để khỏi nhầm với chế độ Auto của máy).

- **Luật** (`room_adjust.h`, số nguyên, nhiệt x100): phòng > mục tiêu + 0,7°C thì hạ cài đặt 1°C; phòng < mục tiêu - 0,7°C
  thì nâng 1°C; trong vùng ±0,7°C thì giữ. Cài đặt chỉ trong 22-28°C: chạm biên thì dừng ("đã chạm giới hạn").
  Chỉnh qua `setClimate` nên giữ quy luật đã kiểm chứng và hẹn giờ đang có. Các hằng số (`ROOM_*` trong `config.h`) chỉnh được.
- **Mục tiêu**: mặc định 26,0°C, bước 0,5°C, dải 20-30°C, lưu NVS. **Công tắc luôn TẮT sau khi ESP32 khởi động lại.**
- **Chỉ chạy khi**: máy bật, chế độ Cool, Sleep/Eco/Turbo/Clean đều tắt, cảm biến đang có số đo. Ngoài ra đứng yên và Web UI
  ghi lý do (Sleep/Turbo tự đổi nhiệt trong máy nên sẽ "đánh nhau" với tự động).
- **Chờ 10 phút** giữa hai lần chỉnh. Mọi thay đổi trạng thái máy (lệnh tay, hẹn giờ làm máy bật/tắt, lần tự chỉnh trước) và
  việc bật công tắc đều đặt lại đồng hồ chờ. Lệnh tay **không** tắt tự động.
- **Nhiệt độ cài đặt ngoài 22-28°C**: bật công tắc bị từ chối ("chỉnh nhiệt độ về 22-28°C rồi bật lại"); đang bật mà lệnh tay
  đưa ra ngoài khoảng thì đứng yên và Web UI báo cùng lý do.
- **Đồng bộ trước khi bật**: lệnh tự gửi luôn mang chế độ/quạt/nhiệt theo trí nhớ của ESP32; lệch máy thật thì máy bị kéo về
  trạng thái ESP32 nhớ. Thẻ có dòng nhắc cố định và hộp xác nhận mỗi lần bật.
- **Đèn hiển thị**: khi sắp chỉnh nhiệt thật sự mà `light` = sáng, ESP32 gửi **một** lệnh Light ngay trước (máy bíp một lần,
  đèn tắt) rồi mới chỉnh, để các lần chỉnh sau không bíp. Không chỉnh thì không gửi Light. Tắt tự động không tự bật lại đèn.
  `light` là ước tính: nếu sai thì lệnh đảo làm đèn **sáng lên**, nên cần đồng bộ (thẻ Đồng bộ có ô "Đèn đang sáng").
- **Rủi ro đã biết**: 10 phút có thể ngắn hơn độ trễ nhiệt của phòng với máy inverter nên cài đặt có thể dao động; chỉnh vùng
  và thời gian chờ trong `config.h` sau khi thử máy thật. Chưa thử trên máy thật (xem "Giả định chưa có tín hiệu thu").

## Cảm biến phòng (ESP-NOW từ node ESP32-C3 + SHT40)

Cảm biến SHT40 đặt xa luồng gió máy lạnh, chạy riêng trên ESP32-C3 SuperMini (repo `sht40`). Node gửi nhiệt độ,
độ ẩm và điện áp pin tới DevKit qua **ESP-NOW** (không qua router), khoảng 32 giây một lần. DevKit chỉ **hiển thị**
số đo trên Web UI (thẻ "Cảm biến phòng" ở đầu trang), đưa vào `/api/state` và dùng cho "Tự điều chỉnh theo nhiệt độ phòng".

- **Gói tin** (`sensor_packet.h`): 8 byte gồm `version`, nhiệt độ x100 (int16), độ ẩm x100 (uint16), pin mV (uint16),
  cờ (USB, pin yếu). Bản gốc ở repo này; repo `sht40` giữ bản copy giống hệt (kiểm bằng `diff`, lệnh ghi trong file).
- **Chỉ nhận gói hợp lệ từ đúng node:** DevKit bỏ gói sai MAC người gửi (`SENSOR_NODE_MAC`), sai độ dài, sai
  `version`, cờ lạ hoặc số đo ngoài dải SHT40 (-40..125 °C, 0..100 %). Gói bị bỏ được ghi log (tối đa một dòng mỗi 10 giây)
  và không làm mới đồng hồ "mất tín hiệu". Không mã hóa gói.
- **Ba trạng thái:** `none` (chưa nhận gói nào từ lúc khởi động; dữ liệu chỉ nằm trong RAM), `ok`, `stale` (quá
  `SENSOR_STALE_MS` = 3 phút không có gói hợp lệ). Web UI chỉ hiện số đo khi `ok`; `none`/`stale` hiện `--`.
- **Kênh Wi-Fi:** ESP-NOW chạy trên kênh của router. **Đặt router ở kênh 2.4 GHz cố định** (không để Auto; nên 1, 6
  hoặc 11). Router đổi kênh thì node gửi trượt, DevKit báo mất tín hiệu sau 3 phút. DevKit in kênh hiện tại khi khởi động
  (`[ESPNOW] Kênh Wi-Fi hiện tại: N`), `ESPNOW_CHANNEL` bên node phải bằng số đó.
- **Chân và radio:** không dùng thêm chân GPIO nào. `WiFi.setSleep(false)` đã có sẵn (cần để nhận ESP-NOW ổn định
  khi đang nối router).
- **Core Arduino:** `platformio.ini` ghim `espressif32@7.0.1` (Arduino-ESP32 2.x), cùng bản với repo `sht40`, vì chữ
  ký callback ESP-NOW của core 3.x khác. `main.cpp` báo lỗi biên dịch nếu gặp core khác.

### Ghép đôi hai board (làm một lần)

Hai bên cần MAC của nhau, nên có một vòng nạp thêm:

1. Nạp DevKit (`controller/`). Mở Serial Monitor, ghi lại `[ESPNOW] MAC của DevKit ...` và `Kênh Wi-Fi hiện tại`.
2. Trong repo `sht40`, điền `ESPNOW_PEER_MAC` (MAC của DevKit) và `ESPNOW_CHANNEL` vào `src/config.h`, nạp C3. Ghi lại
   `[ESPNOW] MAC of this node ...` trên Serial của C3.
3. Điền MAC của C3 vào `SENSOR_NODE_MAC` trong `controller/src/config.h`, nạp lại DevKit.

Chưa điền `SENSOR_NODE_MAC` thì DevKit ghi log `[ESPNOW] Từ chối gói (sai MAC người gửi) từ MAC ...` kèm MAC của
node: có thể lấy MAC từ dòng này. Khi chạy đúng, Serial DevKit in `[ESPNOW] Nhận: T=... RH=...` mỗi ~32 giây.

## Chạy test trên PC

Cần `g++` (C++17). Từ thư mục gốc của dự án:

```
./test/run.sh
```

Bộ test không cần ESP32 hay PlatformIO. Nó gồm:

- đối chiếu từng byte mã khung trong `coolix_frames.h` với tín hiệu thu thật của remote;
- kiểm tra logic chọn khung IR trong `ac_controller.h` (Sleep, Eco, Turbo, Clean, Light,
  quạt, hẹn giờ, đổi chế độ, tắt máy, Swing, ca lỗi); Clean hết giờ được kiểm bằng đồng hồ giả
  `g_millis` trong `test/stub/Arduino.h`, kể cả khi `millis()` tràn số;
- kiểm tra hẹn giờ theo giờ thực bằng đồng hồ giả `g_epoch` (truyền vào `AcController::begin()`): mốc kế tiếp
  của "Lúc hh:mm" (hôm nay/ngày mai/qua nửa đêm/qua ranh giới ngày UTC), đến hạn, ESP32 khởi động lại trước/sau hạn,
  hẹn bị lỡ, loại trừ hai loại hẹn giờ, giữ mốc cũ khi đổi cài đặt, chưa có giờ;
- kiểm tra lưu/nạp NVS (stub `Preferences` giữ dữ liệu giữa các lần khởi tạo), kể cả mốc thời gian bất thường;
- kiểm tra đồng bộ nhập tay `syncState()`: không phát IR, lưu NVS, mọi tổ hợp nguồn x chế độ x quạt x cờ khớp bảng quy
  luật viết độc lập, từ chối thì state không đổi, `clear_timer`, hẹn "Lúc hh:mm" giữ nguyên, đang Clean, lệnh kế
  tiếp dùng đúng trạng thái đã đồng bộ.

- (`test/test_room_adjust.cpp`) Tự điều chỉnh: ranh giới vùng ±0,70°C, thời gian chờ 10 phút (đúng biên 1 ms), đặt lại đồng hồ khi
  đổi trạng thái, biên 22/28, từng điều kiện đứng yên, bật bị từ chối khi cài đặt ngoài khoảng, mục tiêu (dải, bước, NVS, công tắc
  tắt sau khởi động lại), `autoSetTemp()` gửi Light đúng một lần, giữ hẹn giờ; cùng cờ `light` ở `test_controller.cpp`.
- (`test/test_sensor_link.cpp`) gói ESP-NOW cảm biến: bố cục byte tính tay độc lập, làm tròn, từ chối số đo ngoài dải
  SHT40, từng lý do từ chối khi giải mã, lọc MAC (sai bất kỳ byte nào), gói xấu không ghi đè số đo tốt, biên `stale`
  (đúng 180000 ms vẫn ok, quá 1 ms là stale), hồi phục khi có gói mới, `millis()` tràn.

Kết quả mong đợi: `776/776 dat`, `112/112 dat (sensor_link)` rồi `128/128 dat (room_adjust)` (chạy trong container khi phát triển; người dùng chạy xác nhận ở máy mình). Nếu file
`run.sh` mất quyền thực thi (sau khi giải nén zip), chạy `sh test/run.sh`. Chạy lại sau mỗi lần sửa `coolix_frames.h`
hoặc `ac_controller.h`. Bộ test chỉ kiểm tra logic mã hoá, chọn khung, hẹn giờ và xử lý gói cảm biến, KHÔNG kiểm tra thời
gian xung, mạch phát, Wi-Fi, NTP, ESP-NOW thật hay Web UI.

## Đã kiểm chứng

- **Remote thật**: hành vi của máy lạnh (Sleep, Eco, hẹn giờ, đổi chế độ/nhiệt/quạt, tắt
  máy, Light/Turbo/Clean) đã được thu và đối chiếu bằng remote thật, qua `capture/`
  (`aircon.txt` ... `aircon28.txt`).
- **Trên máy thật bằng ESP32 DevKit V1**: bản **v2** (Light, Turbo, Clean, quy luật quạt/Eco/Sleep mới, Clean 20 phút,
  hẹn BẬT + TẮT cùng lúc) đã build, nạp và thử: ESP32 phát đúng như remote, mọi thứ ổn (xác nhận 2026-10-23).
- **Bản v3 trên máy thật bằng ESP32 DevKit V1** (người dùng thử 2026-11-10): router phân giải được `pool.ntp.org`,
  giờ UTC+7 đúng. Hẹn Tắt "Sau X giờ" 30 phút: đếm ngược đúng, máy tắt, trang tự đổi sang "Tắt" không cần tải lại.
  Hẹn "Lúc hh:mm": ESP32 gửi lệnh đúng giờ, máy bật/tắt đúng hẹn (không có phản ứng bíp). Rút điện ESP32 qua giờ hẹn
  "Lúc hh:mm": trang báo hẹn bị lỡ, nguồn giữ như trước khi rút. Rút điện qua giờ hẹn "Sau X giờ": máy tự tắt đúng
  hẹn (máy tự đếm), trang hiện "Tắt".
- **IP tĩnh `192.168.6.200`** (nằm trong dải DHCP của router, router không cho đặt ngoài dải): hoạt
  động tốt trên mạng thật (người dùng xác nhận).
- **Quy luật do người dùng thử trực tiếp trên remote và máy lạnh** (không có khung IR riêng):
  Turbo và Clean chỉ ở Cool/khi máy bật; tắt/hủy lẫn nhau; Clean chạy 20 phút; dừng Clean máy tắt
  hẳn; trong Clean Swing không phản ứng, Bật nguồn bị bỏ qua (bấm lại thì máy tắt ngay), Light vẫn
  đổi đèn; máy tắt thì Turbo/Clean không phản ứng còn Light chỉ bíp; Eco rồi Turbo/Sleep và hẹn giờ khi
  Turbo (quan sát bằng LED máy).
- **Người dùng thử trên máy thật 2026-11-05** (dùng cho v3): khi đang hẹn giờ mà đổi nhiệt độ, tốc độ quạt, chế độ,
  Eco, Sleep, Turbo, Swing, Light thì máy **giữ mốc hẹn giờ cũ**, không đếm lại; khi hẹn giờ Tắt chạy xong thì
  Eco/Sleep/Turbo bị xóa như tắt máy bằng nút Nguồn.
- **Turbo rồi Eco** (`aircon28`): quạt Thấp, bật Turbo, bật Eco rồi tắt Eco cho khung tắt Eco `B54AF50A83D0` (mã quạt `00` = Auto),
  nên bật Eco đặt quạt về Auto kể cả khi đang Turbo (xác nhận bằng tín hiệu thu, 2026-10-23).
- **Trên PC**: đối chiếu từng byte khung IR với tín hiệu thu: bảng nhiệt Cool/Auto/Dry 17–30,
  Mode/Fan (kể cả quạt ở Fan, quạt giữ qua Dry/Auto), hẹn BẬT và hẹn TẮT ở các mốc 0.5–24 giờ
  (Cool, Dry, Auto, Fan), hẹn BẬT + TẮT cùng lúc (TẮT 0.5 giờ + BẬT 1 giờ = `B24DA15ED083`),
  máy tắt + hẹn BẬT + đổi nhiệt (`aircon22`), Sleep (kể cả quạt Thấp, đổi quạt, chọn lại Auto, Sleep ở
  Auto), Eco (khung tắt mang mã quạt `83C0`–`83C3`, `83D0`, `83D2`; đổi quạt/nhiệt trong Eco), chuyển
  Eco → Sleep → Eco, Turbo rồi Eco/Sleep, hẹn TẮT khi Turbo, đổi chế độ khi đang Sleep/Eco/hẹn giờ,
  tắt máy, Swing, Light trong Clean, NVS và các ca báo lỗi. Logic hẹn giờ theo giờ thực của v3 cũng kiểm
  trên PC (đồng hồ giả), đã chạy 60 đột biến vào logic mới, đều bị bắt.

## Giả định chưa có tín hiệu thu

Firmware đang làm như dưới đây dựa trên suy luận, chưa có tín hiệu thu hoặc phép thử trên máy thật xác nhận.
Mỗi mục đều có ca test hoặc ghi chú trong code; nếu thấy máy phản ứng khác thì sửa code và test.

- **Thời lượng Clean 20 phút** là con số người dùng đo trên remote; ESP32 tự đếm bằng
  `millis()`, không nhận tín hiệu nào từ máy. Nếu máy chạy lệch vài giây hoặc vài phút thì
  cờ Clean trên ESP32 lệch theo.
- **Đặt lại hẹn giờ "Sau X giờ"** (bấm "Đặt hẹn giờ" khi đã có hẹn, hoặc thêm hẹn Bật vào hẹn Tắt đang có): ESP32
  coi cả hai mốc được máy đếm lại từ lúc gửi khung mới (`t_start` = bây giờ). Chưa có phép thử riêng.
- **Hẹn BẬT và hẹn TẮT cùng một mốc phút** (chỉ có ở "Sau X giờ"): ESP32 xử lý Bật rồi Tắt (máy tắt). Chưa biết
  máy thật làm gì. ("Lúc hh:mm" thì không cho trùng giờ.)
- **Hẹn BẬT "Sau X giờ" chạy xong khi máy đang chạy** (ESP32 nghĩ máy chạy): giữ nguyên Eco/Sleep/Turbo (chỉ
  hẹn Tắt mới xóa chúng).
- **Hẹn "Lúc hh:mm" gửi đúng khung của nút Nguồn** (Bật = khung trạng thái thường, Tắt = `B27BE0`), kể cả khi
  ESP32 nghĩ máy đang ở đúng trạng thái đó. Với Bật khi ESP32 nghĩ máy đang chạy và đang bật Eco/Turbo, chưa biết máy
  có giữ các cờ đó không.

- **Tự điều chỉnh** (thiết kế do người dùng chốt 2026-12-03, chưa thử trên máy thật): cờ `light` là ước tính từ các phép thử đèn của
  người dùng; chưa biết máy phản ứng thế nào khi lệnh Light và khung nhiệt độ được gửi liền nhau (không có khoảng nghỉ riêng);
  hẹn "Sau X giờ" Bật và hẹn "Lúc hh:mm" Bật được coi như nhau về đèn (người dùng báo chung, chưa ghi rõ đủ cả hai loại).

- **Đồng bộ nhập tay** (chỉ suy ra từ các quy luật đã có, chưa có phép thử riêng): Sleep luôn đi với quạt Auto (vì
  bật Sleep đặt quạt Auto và đổi quạt thì Sleep tự tắt); khai Tắt khi ESP32 đang giữ cờ Clean thì cờ Clean bị xóa.

Chưa kiểm chứng: bản ESP32-C3 SuperMini (chưa có board, chưa viết code).

Nếu máy phản ứng khác remote, thu tín hiệu mới bằng `capture/` rồi sửa đúng chỗ trong
`coolix_frames.h` / `ac_controller.h`.

## Giới hạn của điều khiển IR một chiều

- ESP32 không đọc được trạng thái thật của máy. Nếu dùng xen kẽ remote gốc, trạng
  thái trên Web UI (nhất là nguồn, Sleep, Eco, hẹn giờ) có thể lệch máy thật. Khi đó dùng thẻ
  "Đồng bộ trạng thái" để khai lại trạng thái thật (xem mục Đồng bộ trạng thái); Swing
  không đồng bộ được vì ESP32 không theo dõi trạng thái này (đèn hiển thị có ô riêng nhưng chỉ là ước tính).
- Nếu ESP32 nghĩ máy đang tắt nhưng máy đang bật (hoặc ngược lại), lệnh tiếp theo
  có thể cho kết quả ngược ý muốn.
- Cờ Clean không lưu NVS. Nếu ESP32 mất điện hoặc khởi động lại giữa lúc Clean, cờ Clean
  mất và trạng thái nguồn trên ESP32 có thể lệch máy (máy vẫn đang Clean rồi tự tắt). Khi
  đó hãy dùng remote hoặc đồng bộ lại bằng nút Nguồn.
- Cài đặt được lưu vào flash (NVS) mỗi khi đổi. Mất nguồn/khởi động lại không mất
  cài đặt, nhưng ESP32 **không tự phát lại lệnh IR khi khởi động**.
- Hẹn giờ "Sau X giờ" do máy đếm, ESP32 chỉ theo dõi bằng giờ thực nên cần có giờ NTP để biết hẹn giờ đã chạy
  xong. Nếu ESP32 khởi động mà không có Internet, trạng thái hẹn giờ trên trang được giữ nguyên cho tới khi có giờ.
- Hẹn giờ "Lúc hh:mm" cần ESP32 **luôn bật** tới giờ hẹn; nếu bị tắt qua giờ hẹn thì lệnh không được gửi (xem mục Hẹn giờ).
- NVS của bản firmware cũ (v2) mà đang có hẹn giờ "Sau X giờ" sẽ bị coi là không hợp lệ (thiếu `t_start`) và
  cài đặt quay về mặc định ở lần khởi động đầu tiên sau khi nạp v3.

## Lưu ý riêng cho ESP32-C3 SuperMini

- **Board PlatformIO dùng `esp32-c3-devkitm-1`** — chưa có board definition riêng
  tên "SuperMini", đây là lựa chọn tương thích chuẩn cho các board clone.
- **Bắt buộc có `-DARDUINO_USB_MODE=1` và `-DARDUINO_USB_CDC_ON_BOOT=1`** trong
  `build_flags` — board không có chip USB-Serial riêng, thiếu cờ thì Serial Monitor
  không hoạt động bình thường.
- **Chân GPIO khác hẳn DevKit V1**: tránh GPIO2/8/9 (strapping, GPIO8 còn nối LED
  xanh trên nhiều bản). Đã chọn GPIO4 (phát IR) và GPIO5 (thu IR, chỉ dùng ở `capture/`).
- Nếu không vào được chế độ nạp lần đầu: giữ nút **BOOT**, nhấn rồi thả **RESET**,
  thả **BOOT**.
- Nếu Serial báo `reason=2` (hoặc 202) lặp lại ở **mọi** lần kết nối dù mật khẩu
  đúng: nhiều bản clone C3 SuperMini bị lỗi anten, cách khắc phục đã biết là giảm
  công suất phát bằng `WiFi.setTxPower(WIFI_POWER_8_5dBm);` ngay sau `WiFi.begin()`
  (đổi lại phạm vi sóng còn khoảng 10 m). Chỉ thêm khi gặp đúng triệu chứng này.
- Bản C3 chưa được viết (chưa có board).

## Nguồn cấp

USB-C liên tục, không qua công tắc.
