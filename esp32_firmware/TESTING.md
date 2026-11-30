# Kiểm thử bước chân và té ngã

## Kiểm thử logic phát hiện té ngã trên máy tính

Từ thư mục `esp32_firmware`, chạy bằng MinGW g++:

```powershell
g++ -std=c++11 -I tests\stubs -I include src\fall_detection.cpp tests\fall_detection_test.cpp -o "$env:TEMP\gaitwatch_fall_detection_tests.exe"
& "$env:TEMP\gaitwatch_fall_detection_tests.exe"
g++ -std=c++11 -I tests\stubs -I include src\step_counter.cpp tests\step_counter_test.cpp -o "$env:TEMP\gaitwatch_step_counter_tests.exe"
& "$env:TEMP\gaitwatch_step_counter_tests.exe"
```

Các ca này kiểm tra thời gian đứng yên liên tục để xác nhận té ngã và chế độ
tạm dừng/tiếp tục bộ đếm bước.

Firmware có web test nội bộ để ghi dữ liệu IMU vào LittleFS, không phụ thuộc
Render. ESP32 và điện thoại phải kết nối cùng một Wi-Fi.

## Chuẩn bị

1. Tạo `include\secrets.h` từ `include\secrets.example.h` và điền Wi-Fi 2.4 GHz
   cùng pairing code thật.
2. Nạp firmware và partition table cho ESP32.
3. Mở Serial Monitor ở `115200` để xem địa chỉ IP, có dạng:

   ```text
   [TEST] Web test server: http://192.168.x.x/
   ```

4. Điện thoại kết nối cùng Wi-Fi rồi mở địa chỉ đó.

Sau khi khởi động, hãy đeo thiết bị đúng vị trí và đứng thẳng, giữ yên khoảng
2 giây để hiệu chuẩn hướng chân. Serial Monitor sẽ in hướng dẫn và thông báo
khi hiệu chuẩn hoàn tất; cột `fall_state` trong CSV ghi `CALIBRATING` trong
thời gian hiệu chuẩn.

Nếu ESP32 chưa kết nối được Wi-Fi đã lưu, trang `192.168.4.1` chỉ là trang
cấu hình mạng. Sau khi lưu Wi-Fi và ESP32 kết nối thành công, hãy dùng địa chỉ
`192.168.x.x` được in trong Serial Monitor cho web test.

## Xóa Wi-Fi đã lưu

Tắt nguồn ESP32, giữ nút trên thiết bị rồi bật nguồn. Giữ nút ít nhất 5 giây
trong lúc khởi động để xóa SSID/mật khẩu đã lưu và mở lại trang cấu hình.
Kết nối điện thoại với mạng `GaitWatch-Setup` (mật khẩu `GaitWatch2026!`),
rồi mở `http://192.168.4.1`. Thao tác này chỉ xóa thông tin Wi-Fi; trạng thái
reset bước trên dashboard vẫn được giữ nguyên. Nhấn nút bình thường khi thiết
bị đang chạy vẫn dùng để hủy cảnh báo té ngã.

## Chạy một bài test

1. Chọn bài `WALK_10`, `WALK_20`, `WALK_50` hoặc hoạt động cần kiểm tra.
2. Bấm **Bắt đầu**. Firmware xóa log cũ và reset bộ đếm cho phiên test.
3. Để đánh giá false positive, giữ **Đang đi bộ** bật cả khi làm các hoạt động
   không đi bộ; chỉ dùng **Rung/ngồi — tạm dừng** khi muốn chủ động kiểm tra
   chức năng tạm dừng bộ đếm.
4. Thực hiện đúng bài test mà không cần nối USB.
5. Bấm **Dừng**.
6. Bấm **Tải CSV** để tải `imu_test.csv`.

File CSV có các cột `timestamp_ms`, gia tốc, gyro, góc chân so với tư thế đứng
đã hiệu chuẩn, `step_event`, `step_count` và trạng thái phát hiện té. Gửi file
này để phân tích bước bị bỏ sót/đếm dư và điều kiện tư thế.

## Giới hạn

Log bị giới hạn khoảng 280 KB để bảo vệ flash. Nếu đạt giới hạn, firmware tự
dừng ghi và in thông báo trong Serial Monitor. Chỉ bật log trong lúc kiểm thử;
chế độ vận hành bình thường không ghi từng mẫu IMU vào flash.
