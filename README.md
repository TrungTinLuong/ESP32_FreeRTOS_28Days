# 30-Day FreeRTOS on ESP32-S3 using ESP-IDF (Day 01 – Day 28)

Kho lưu trữ mã nguồn thực hành và báo cáo tổng kết chuỗi thử thách lập trình hệ điều hành thời gian thực **FreeRTOS** trên vi điều khiển **ESP32-S3** bằng **ESP-IDF (`v5.4.5`)**, bám sát tài liệu từ kho gốc [`nhanksd85/ACLAB_Challanges_RTOS_30Days`](https://github.com/nhanksd85/ACLAB_Challanges_RTOS_30Days).

* **Sinh viên thực hiện:** Lương Trung Tín – MSSV: `1852203`
* **Giảng viên hướng dẫn:** TS. Lê Trọng Nhân
* **Báo cáo tổng hợp (đã gắn đầy đủ link Velxio Public & Video minh chứng mạch thật):** [`BaoCao_FreeRTOS_ESP32.pdf`](./BaoCao_FreeRTOS_ESP32.pdf)

---

## 1. Môi trường phát triển & Phần cứng sử dụng

### Phần mềm & Trình mô phỏng
* **IDE & SDK:** Visual Studio Code + Extension **ESP-IDF** (Espressif Systems), phiên bản **ESP-IDF `v5.4.5`** (`pdf` khuyến nghị dùng nhánh `v5.4.x` / `v5.5.x`, không dùng `v6.x` để tránh lỗi tương thích API và `-Werror`).
* **Mô phỏng trực tuyến:** [Velxio](https://velxio.dev/) — chọn bo mạch **`ESP32-S3 DevKit`** và ngôn ngữ **`ESP-IDF`**.

### Phần cứng kiểm chứng thực tế & Quy đổi chân GPIO
* **Bo mạch chính:** **OhStem Yolo UNO** (chip `ESP32-S3-WROOM-1 MCN16R8`, 2 nhân Xtensa LX7, nạp và monitor trực tiếp qua USB-C nội cổng `COMx`).
* **Module mở rộng:** Module 3 LED giao thông (`ACLAB_HCMUT`) + Module 2 nút nhấn cơ học.

| Thiết bị / Ngoại vi | Chân trên Yolo UNO | GPIO trong Code & Velxio | Ghi chú |
| :--- | :--- | :--- | :--- |
| LED tích hợp (`LED 1`) | LED `D13` | `GPIO 48` | Thay cho `GPIO 2` của ESP32 DevKit thường |
| Nút nhấn `BOOT` | Nút `BOOT` | `GPIO 0` | Tích cực mức THẤP (`0`), dùng đánh thức `EXT0` |
| Module 3 LED (`LED 2`) | Cổng `D4-D3` | `GPIO 6` (`D3`), `GPIO 7` (`D4`) | Mạch giải mã (`00` = Tắt, `11` = Đỏ). Trên Velxio nối LED 2 vào chân `6` |
| Module 2 nút nhấn | Cổng `D6-D5` | `GPIO 8` (`SW1`), `GPIO 9` (`SW2`) | Kéo lên nội (`GPIO_PULLUP_ENABLE`), nhấn mức `0`, lọc dội phím 15 ms |
| Console / Monitor | USB Type-C (`COM4`) | USB-Serial/JTAG | Dùng `printf()` để hiển thị đồng nhất trên cả VS Code & Velxio |

> **Lưu ý chung về Stack trong ESP-IDF:** Tham số kích thước Stack truyền vào `xTaskCreate()` trong ESP-IDF tính bằng **byte** (khác với `word` ở FreeRTOS chuẩn). Mọi Task có gọi `printf()` trên ESP32-S3 cần tối thiểu **3072–4096 bytes** (trong repo dùng thống nhất `4096`).

---

## 2. Cấu trúc thư mục & Hướng dẫn Setup / `menuconfig` từng bài

> **Ghi chú về cấu trúc thư mục:** Các bài liền kề dùng chung phần cứng được gộp chung một project VS Code để tối ưu thời gian biên dịch (mã nguồn tại thời điểm lưu giữ bài cuối của mỗi cụm; toàn bộ mã nguồn và kết quả chạy riêng lẻ từng bài từ Day 01–28 đều được lưu tại từng link **Velxio Public** trong file `BaoCao_FreeRTOS_ESP32.pdf`).

### Tuần 1: Nền tảng FreeRTOS & Quản lý Task (Day 01 – Day 07)
| Ngày | Thư mục | Phần cứng / Nối dây | Yêu cầu `menuconfig` & Lưu ý |
| :--- | :--- | :--- | :--- |
| **Day 01–02** | `day01_02_hello_blink` | LED `D13` (`GPIO 48`) | Không cần chỉnh `menuconfig`. Nâng Stack lên `4096 B` cho `printf()`. |
| **Day 03** | `day03_04_05_tasks` | Chỉ dùng USB Serial | Không cần. Thử nghiệm `xTaskCreate` vs `xTaskCreatePinnedToCore(0/1)`. |
| **Day 04** | `day03_04_05_tasks` | LED `D13` (`GPIO 48`) | Không cần. Đổi `MANAGER_WAIT_MS` (`5000`/`12000`) để thử xóa hộ và tự xóa. |
| **Day 05** | `day03_04_05_tasks` | Chỉ dùng USB Serial | Không cần. Kiểm tra đổi độ ưu tiên động bằng `vTaskPrioritySet()`. |
| **Day 06** | `day06_07_timing_2leds` | LED `D13` (`GPIO 48`) | Không cần. So sánh trễ `vTaskDelay()` vs `vTaskDelayUntil()`. |
| **Day 07** | `day06_07_timing_2leds` | LED `D13` (`GPIO 48`) + Module 3 LED (`D4-D3` / `GPIO 6, 7`) | Không cần. Trên Velxio gắn thêm LED 2 + điện trở 220 $\Omega$ vào chân `6`. |

### Tuần 2: Giao tiếp & Đồng bộ hóa (Day 08 – Day 14)
| Ngày | Thư mục | Phần cứng / Nối dây | Yêu cầu `menuconfig` & Lưu ý |
| :--- | :--- | :--- | :--- |
| **Day 08** | `day08_queues` | Chỉ dùng USB Serial | Không cần. Kiểm chứng `vTaskSuspend`/`vTaskResume` khi Queue đầy/trống. |
| **Day 09** | `day09_isr_queue` | Module 2 nút (`D6-D5` / `GPIO 8, 9`) + LED `D13` (`GPIO 48`) | Không cần. Có bộ lọc nhiễu xuyên âm 15 ms đọc lại `gpio_get_level()`. |
| **Day 10** | `day10_11_semaphores` | Nút `SW1` (`GPIO 8`) + LED `D13` (`GPIO 48`) | Không cần. Đổi `#define USE_EVENT_GROUP` (`0`/`1`) để so sánh Binary Sem vs Event Group. |
| **Day 11** | `day10_11_semaphores` | Chỉ dùng USB Serial | Không cần. Đổi `#define DAY11_MODE` (`1` Resource Pool / `2` Producer-Consumer). |
| **Day 12** | `day12_13_14_mutex` | Chỉ dùng USB Serial | Không cần (`configUSE_RECURSIVE_MUTEXES` bật sẵn). Đổi `USE_MUTEX` (`1`/`0`). |
| **Day 13** | `day12_13_14_mutex` | Chỉ dùng USB Serial | Không cần. Code tự luân phiên Pha 1 (Binary Sem) & Pha 2 (Mutex PI). |
| **Day 14** | `day12_13_14_mutex` | Chỉ dùng USB Serial | Không cần. Đổi `#define LOG_MODE` (`0` Direct / `1` Mutex / `2` Queue Logger). |

### Tuần 3: Khái niệm nâng cao & Ngoại vi (Day 15 – Day 21)
| Ngày | Thư mục | Phần cứng / Nối dây | Yêu cầu `menuconfig` & Lưu ý |
| :--- | :--- | :--- | :--- |
| **Day 15** | `day15_16_events_notify` | Chỉ dùng USB Serial | Không cần. Đổi `WAIT_MODE` (`1`: 2/3 Task; `2`: tất cả; `3`: bất kỳ). |
| **Day 16** | `day15_16_events_notify` | Nút `SW1` (`GPIO 8`) + LED `D13` (`GPIO 48`) | Không cần. Kết hợp ngắt nút nhấn thật + `SimulatorTask` burst 3 lần. |
| **Day 17** | `day17_18_19_buffers_timers_mem` | Chỉ dùng USB Serial | Không cần. Stream Buffer (16 B) + `xStreamBufferSendFromISR` + Message Buffer (32 B). |
| **Day 18** | `day17_18_19_buffers_timers_mem` | LED `D13` (`GPIO 48`) | Không cần (`configUSE_TIMERS` bật sẵn). Callback chỉ đảo GPIO và notify `LogTask` (tránh tràn stack 2048 B của `Tmr Svc`). |
| **Day 19** | `day17_18_19_buffers_timers_mem` | Chỉ dùng USB Serial | Không cần (`SUPPORT_STATIC_ALLOCATION` bật sẵn). So sánh Heap Dynamic vs Static. |
| **Day 20** | `day20_interrupts` | Module 2 nút (`GPIO 8, 9`) + LED `D13` (`GPIO 48`) | Không cần. So sánh độ trễ $\mu$s giữa `vTaskNotifyGiveFromISR` và `xQueueSendFromISR`. |
| **Day 21** | `day21_22_hooks` | LED `D13` (`GPIO 48`) | **Bắt buộc `menuconfig`:** `Component config -> FreeRTOS -> Kernel -> configUSE_IDLE_HOOK` (`y`). *(Velxio tự fallback qua `esp_register_freertos_idle_hook_for_cpu`)*. |

### Tuần 4: Tối ưu, Debug & Hệ thống đa nhân (Day 22 – Day 28)
| Ngày | Thư mục | Phần cứng / Nối dây | Yêu cầu `menuconfig` & Lưu ý |
| :--- | :--- | :--- | :--- |
| **Day 22** | `day21_22_hooks` | LED `D13` (`GPIO 48`) | **Bắt buộc `menuconfig`:** Bỏ tick `configUSE_IDLE_HOOK`, **bật `configUSE_TICK_HOOK`** (`y`). *(Velxio tự fallback qua `esp_register_freertos_tick_hook_for_cpu`)*. |
| **Day 23** | `day23_24_debug_power` | Chỉ dùng USB Serial | **Bắt buộc `menuconfig`:** Bật `configUSE_TRACE_FACILITY`, `configUSE_STATS_FORMATTING_FUNCTIONS`, `configGENERATE_RUN_TIME_STATS`. Đổi `TEST_STACK_OVERFLOW` (`0`/`1`) để test crash. |
| **Day 24** | `day23_24_debug_power` | Nút `BOOT` (`GPIO 0`) + LED `D13` (`GPIO 48`) | Không cần `menuconfig`. **Lưu ý USB-C:** Dùng `idf.py -p COM4 monitor --no-reset` để xem nguyên nhân dậy sau Deep Sleep. Khi kẹt ngủ sâu không nạp được, **giữ `BOOT` + nhấn thả `RST` + thả `BOOT`** để vào Download Mode. |
| **Day 25** | `day25_26_itc_trace` | Nút `SW1` (`GPIO 8`) + LED `D13` (`GPIO 48`) | **Bắt buộc `menuconfig`:** Bật **`configUSE_TICK_HOOK`** (`y`). Tổng hợp đủ 6 cơ chế FreeRTOS. |
| **Day 26** | `day25_26_itc_trace` | Chỉ dùng USB Serial | **Bắt buộc `menuconfig`:** Bỏ tick `configUSE_TICK_HOOK`, **bật lại 3 cờ `TRACE_FACILITY`, `STATS_FORMATTING`, `GENERATE_RUN_TIME_STATS`**. |
| **Day 27** | `day27_28_wdt_optimize` | Chỉ dùng USB Serial | Không cần chỉnh thêm (`Stack overflow check Method 2` bật sẵn). Đổi `TEST_STACK_OVERFLOW` (`0`/`1`) để test canary `0xa5a5a5a5`. |
| **Day 28** | `day27_28_wdt_optimize` | Chỉ dùng USB Serial | **Bắt buộc `menuconfig`:** Bật 3 cờ `TRACE_FACILITY`, `STATS_FORMATTING`, `GENERATE_RUN_TIME_STATS`. Đổi `OPT_MODE` (`1` Queue / `2` Notification + Mutex Logger). |

---

## 3. Hướng dẫn Build, Nạp mạch & Theo dõi nhanh

1. Mở một thư mục dự án bất kỳ (ví dụ `day27_28_wdt_optimize`) trong **VS Code** đã cài **ESP-IDF v5.4.5**.
2. Kiểm tra cấu hình dưới thanh trạng thái VS Code:
   * Flash Method: **`UART`**
   * Port: **`COMx`** (ví dụ `COM4`)
   * Target: **`esp32s3`**
3. Nếu bài yêu cầu bật cờ FreeRTOS: nhấn `F1` → **`ESP-IDF: SDK Configuration editor (menuconfig)`** → tick các mục theo bảng ở Mục 2 → bấm **Save**.
4. Bấm nút **Build, Flash and Monitor** (hoặc chạy trong ESP-IDF Terminal):
   ```bash
   idf.py set-target esp32s3
   idf.py -p COM4 build flash monitor
   ```