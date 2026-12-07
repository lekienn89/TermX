# TermX: hướng dẫn cho Claude Code

## Bắt buộc
- **Trước khi làm bất kỳ bản vá hay phiên bản mới nào, đọc hết `PROJECT_STATE.md`.** File đó ghi lịch
  sử từng phiên bản, việc tồn đọng, và các nghi vấn đã kiểm tra mà không phải lỗi (khỏi điều tra lại).
- **Làm xong một phiên bản (hoặc một bản vá), cập nhật `PROJECT_STATE.md`** theo mục "Nguyên tắc" ở cuối
  file đó, trong cùng pull request.
- Trao đổi với chủ dự án bằng tiếng Việt. Mã, comment và commit message bằng tiếng Anh như hiện có.

## Build và test (Linux)
```sh
sudo apt install cmake ninja-build g++ qt6-base-dev qt6-serialport-dev libssh2-1-dev libsqlite3-dev openssh-server
sudo mkdir -p /run/sshd
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DTERMX_WERROR=ON -DTERMX_ASAN=ON
cmake --build build
QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure
```
Mã chỉ dành cho Windows (ConPTY, DPAPI, nhận cáp USB, crash dump) không biên dịch trên Linux: kiểm tra
qua CI Windows bằng pull request.

## Quy ước
- Mỗi lỗi sửa có test (fail trước, pass sau) khi có thể; commit theo từng chủ đề.
- Đổi số phiên bản ở đủ 6 chỗ liệt kê trong `PROJECT_STATE.md`.
- Không tạo tag `v*` (tag sẽ phát hành bản chính thức) khi chưa được chủ dự án đồng ý.
