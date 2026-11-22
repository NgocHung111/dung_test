# Kiểm thử bước chân và té ngã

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

Nếu ESP32 chưa kết nối được Wi-Fi đã lưu, trang `192.168.4.1` chỉ là trang
cấu hình mạng. Sau khi lưu Wi-Fi và ESP32 kết nối thành công, hãy dùng địa chỉ
`192.168.x.x` được in trong Serial Monitor cho web test.

## Chạy một bài test

1. Chọn bài `WALK_10`, `WALK_20`, `WALK_50` hoặc hoạt động cần kiểm tra.
2. Bấm **Bắt đầu**. Firmware xóa log cũ và reset bộ đếm cho phiên test.
3. Thực hiện đúng bài test mà không cần nối USB.
4. Bấm **Dừng**.
5. Bấm **Tải CSV** để tải `imu_test.csv`.

File CSV có các cột `timestamp_ms`, gia tốc, gyro, `step_event`, `step_count`
và trạng thái máy phát hiện té. Gửi file này để phân tích bước bị bỏ sót hoặc
đếm dư.

## Giới hạn

Log bị giới hạn khoảng 280 KB để bảo vệ flash. Nếu đạt giới hạn, firmware tự
dừng ghi và in thông báo trong Serial Monitor. Chỉ bật log trong lúc kiểm thử;
chế độ vận hành bình thường không ghi từng mẫu IMU vào flash.
