# micro-ROS Jazzy trên AT-START-F421

Project PlatformIO dùng AT32F421C8T7 (64 KiB flash, 16 KiB RAM). AT-Link-EZ nạp firmware và đọc kết quả qua SWD. Đường dữ liệu dùng USART2, 115200 baud, 8N1.

| AT-START-F421 | USB–UART TTL 3,3 V |
| --- | --- |
| J2 chân 12 / PA2 (USART2_TX) | RX |
| J2 chân 13 / PA3 (USART2_RX) | TX |
| J4 chân 6 (GND) | GND |

Board có thể lấy nguồn từ USB của AT-Link. Khi dùng nguồn này, chỉ nối ba dây trong bảng. [Sơ đồ đầu nối AT-START-F421, hình 7](https://ptelectronics.ru/wp-content/uploads/AT_START_F421_User_Manual.pdf#page=18)

## Kiểm tra UART

Để xem dữ liệu Banana Pi gửi vào J2 chân 13 (PA3), mở **PlatformIO → Project Tasks → f421 → Monitor** hoặc chạy `pio device monitor -e f421`. Firmware chuyển từng byte USART2 nhận được sang USART1 TX (PA9), nối sẵn với COM5 của AT-Link-EZ. Monitor chạy ở **115200, 8N1** và hiển thị hex. Ví dụ nếu Banana Pi gửi `BPI`, màn hình hiện `42 50 49`. Mỗi dòng hiển thị tối đa 16 byte liên tiếp. Ranh giới dòng do monitor tạo và có thể nằm giữa một gói. Biến SWD `monitor_dropped_bytes` đếm số byte bị bỏ qua khi bộ đệm gửi ra monitor đầy.

Trong VS Code, mở thư mục project rồi chọn **PlatformIO → Project Tasks → f421**. Env mặc định `f421` build firmware kiểm tra UART trên AT-START-F421 (`pio run -e f421`). Để build firmware micro-ROS Jazzy, chọn `jazzy_ping`.

Chạy từ thư mục chứa file `platformio.ini` này. Máy cần PlatformIO Core và platform `arterytekat32`. Trên máy mới, có thể cài platform bằng `pio pkg install --global --platform https://github.com/ArteryTek/platform-arterytekat32.git`.

```sh
pio run -e uart_smoke -t upload
pio run -e uart_smoke -t check_board
pio device list
```

`check_board` đối chiếu flash với ELF, kiểm tra cờ phát xong của USART2, số lỗi và sự thay đổi của bộ đếm timeout. Firmware echo mọi byte nhận được. Để kiểm tra cả hai dây, dùng Python có pyserial và thay `COM7` bằng cổng của adapter nối PA2/PA3 ở J2.

```sh
python test_echo.py COM7
```

Phép thử thành công khi nhận lại đủ 1024 byte theo đúng thứ tự.

## Ping micro-ROS Agent Jazzy

Môi trường `jazzy_ping` dùng custom transport có serial framing và clock SysTick. Lần build đầu cần GitHub để tải nguồn. Thực hiện build thư viện trên Linux có Git, CMake, pip và PlatformIO. Bộ build upstream gọi shell POSIX và môi trường Python ở `penv/bin/activate`. [Bộ build của micro-ROS PlatformIO](https://github.com/micro-ROS/micro_ros_platformio/blob/main/microros_utils/library_builder.py)

```sh
pio run -e jazzy_ping
pio run -e jazzy_ping -t upload
```

Trên máy ROS 2 Jazzy đã cài `micro_ros_agent`, chọn cổng USB–UART nối PA2/PA3 ở J2 rồi chạy Agent. Ví dụ trên Linux dùng `/dev/ttyUSB0`.

```sh
ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyUSB0 -b 115200 -v6
```

Giữ Agent chạy. Từ máy nối AT-Link, chạy `pio run -e jazzy_ping -t check_board` với đúng ELF đã nạp. Phép thử chỉ đạt khi bộ đếm `agent_replies` tăng trong cửa sổ ba giây. Firmware ping kiểm tra kết nối hai chiều tới Agent. Việc tạo node hoặc publish topic là phép thử riêng.

## Nhận topic /test từ Banana Pi

Env `f421_test_sub` đăng ký `/test` kiểu `std_msgs/msg/Int32` với QoS best effort, volatile, depth 1. F421 gửi giá trị đã nhận ra AT-Link bằng văn bản, ví dụ `/test: 1`. Env dùng ROS domain 0. Trên Banana Pi, kiểm tra bằng `echo "${ROS_DOMAIN_ID:-0}"` trong terminal chạy publisher. Nếu dùng domain khác, đặt `F421_ROS_DOMAIN_ID` trong `board.ini` cho khớp trước khi build.

1. Từ project PlatformIO trên Windows hoặc Linux, chạy `pio run -e f421_test_sub -t upload`. Env này dùng bản Jazzy đã biên dịch cho Cortex-M3, tương thích tập lệnh và ABI soft-float của F421. Lần đầu cần mạng để tải đúng phiên bản ghi trong `board.ini`. [Thư viện Jazzy dùng cho subscriber](https://github.com/micro-ROS/micro_ros_arduino/tree/5917738c089d353c47885a0f0926fa0de1ee6cf2/src/cortex-m3)
2. Trên Banana Pi CM4IO trong demo, Agent dùng UART GPIO `/dev/ttyAML7`. Nếu Agent đã chạy thì dùng phiên hiện có. Để khởi động lại từ terminal đã source workspace chứa Agent, dùng `ros2 run micro_ros_agent micro_ros_agent serial --dev /dev/ttyAML7 -b 115200 -v6`. Cho publisher tiếp tục phát sau khi F421 đã kết nối.
3. Trên máy Windows nối AT-Link, mở `pio device monitor -e f421_test_sub` để xem các dòng `/test` trên COM5 ở 115200 baud. Khi publisher đang phát định kỳ, target `check_board` của env này kiểm tra số bản tin F421 nhận được có tăng trong 5 giây hay không.
