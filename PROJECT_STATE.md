# Trạng thái dự án TermX

File này ghi lại TermX đang ở đâu: đã làm gì ở từng phiên bản, cái gì đã kiểm tra và kết luận ra sao,
cái gì còn tồn đọng. **Đọc hết file này trước khi bắt đầu một bản vá hay phiên bản mới, và cập nhật
nó ngay khi làm xong** (xem mục "Nguyên tắc" ở cuối). Quy tắc này cũng nằm trong `CLAUDE.md`.

Cập nhật lần cuối: 2026-12-07, khi chuẩn bị bản 1.1.1.

## Tóm tắt nhanh

| | |
| --- | --- |
| Phiên bản đang phát triển | **1.1.1** (bản vá bảo mật, nhánh `claude/hardening-1.1.x`) |
| Bản phát hành mới nhất | v1.1.0 (2026-11-28) |
| Bản tiếp theo dự kiến | 1.2.0 (tính năng, xem "Kế hoạch 1.2.0") |
| Nền tảng | Windows 10/11 x64; lõi build và test được trên Linux |
| Thư viện chính | Qt 6.8 LTS, libssh2 1.11.1 + OpenSSL (vcpkg), SQLite FTS5, libvterm 0.3.3 (vendored, đã vá) |

## Cách build, test và phát hành

- **Linux (dev/test):** `cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug -DTERMX_WERROR=ON -DTERMX_ASAN=ON`,
  `cmake --build build`, `QT_QPA_PLATFORM=offscreen ctest --test-dir build --output-on-failure`.
  Cần `qt6-base-dev qt6-serialport-dev libssh2-1-dev libsqlite3-dev openssh-server`
  (và `sudo mkdir -p /run/sshd`) để `tst_sshintegration` chạy với sshd thật thay vì bị bỏ qua.
- **Windows:** xem README (preset `windows-msvc`). Mã chỉ dành cho Windows (ConPTY, DPAPI, nhận cáp
  USB, crash dump) **không biên dịch được trên Linux**: phải để CI Windows kiểm tra qua pull request.
- **CI** (`.github/workflows/ci.yml`) chạy khi có pull request, push lên `main` và tag `v*`:
  Windows 2022 + 2025 (build, test, đóng gói, MSI, thử cài/gỡ), Linux ASan+UBSan, fuzz 2 phút mỗi parser.
- **Đổi số phiên bản** ở đủ 6 chỗ: `CMakeLists.txt` (`project(... VERSION)`), `vcpkg.json`,
  `src/app/termx.manifest` (dạng `x.y.z.0`), `installer/TermX.wxs` (comment hướng dẫn build),
  `README.md` ("Current release" và tên file MSI ở mục Installing/Building).
- **Phát hành:** merge vào `main`, rồi push tag `vX.Y.Z`. CI tạo release trên GitHub và đính kèm
  MSI + zip portable (ký số qua SignPath nếu đã cấu hình biến `SIGNPATH_ORGANIZATION_ID`).
  Chỉ tạo tag khi chủ dự án đồng ý.
  Phiên cloud của Claude Code không push tag bằng git được (proxy chặn): tạo tag có chú thích qua
  REST API, `gh api repos/lekienn89/TermX/git/tags -X POST ...` rồi `gh api repos/lekienn89/TermX/git/refs
  -X POST -f ref=refs/tags/vX.Y.Z -f sha=<sha của tag>`. Hai lệnh này được cho phép sẵn trong
  `.claude/settings.json`; quy tắc phải có chủ dự án đồng ý vẫn giữ nguyên.

## Lịch sử phiên bản

### 1.0.0 (2026-11-18)
Bản đầu: SSH (libssh2), Telnet/raw TCP, serial có tự nhận cáp USB console, shell cục bộ ConPTY, tab và
chia khung, lịch sử lệnh kiểu WindTerm (SQLite FTS5), Quick Connect, command palette, snippets,
broadcast, nhập session từ PuTTY và `~/.ssh/config`, Preferences, MSI. libvterm được vá các lỗi tìm ra
bằng fuzzing (xem `third_party/libvterm/README.termx.md`).

### 1.0.1 (2026-11-19)
Sửa lỗi crash im lặng khi gõ phím; giữ cửa sổ trong màn hình; đặt version trong manifest.

### 1.0.2 (đã merge vào `main`, không có release riêng trên GitHub)
Tốc độ serial mặc định 115200; mặc định chuột kiểu PuTTY (bôi đen là copy, chuột phải là dán).
Bước release của CI đính kèm file vào release đã tạo tay trên GitHub thay vì báo lỗi.

### 1.1.0 (2026-11-28)
Trình duyệt SFTP dùng chung kết nối SSH và port forwarding local/remote/SOCKS. Sửa lỗi mất dữ liệu khi
nhiều kênh dùng chung một phiên libssh2 (cơ chế "owner" trong `SshContext.h`), rò rỉ phiên SSH khi
đóng, thêm test tích hợp với sshd thật và fuzz bộ phân tích SOCKS. Chi tiết: `docs/COMPARISON.md`.

### 1.1.1 (đang làm, 2026-12-07)
Bản vá bảo mật và độ tin cậy sau một lượt rà soát toàn bộ mã nguồn.
Pull request: `claude/hardening-1.1.x` → `main`.

| Thay đổi | File chính | Test |
| --- | --- | --- |
| SFTP tải về giữ đúng thời gian sửa file: trước đây phần cuối nằm trong buffer của QFile được ghi sau `setFileTime()`, nên file nhỏ luôn nhận thời gian "bây giờ" | `src/core/transport/SftpEngine.cpp` | `tst_sshintegration::sftpBasics` (file nhỏ và lớn) |
| Lịch sử lệnh không lưu bí mật của thiết bị mạng: `enable secret`, `username ... password`, `snmp-server community`, `key-string`, `key 7`, pre-shared key, Huawei/Juniper/FortiGate, biến môi trường kiểu AWS, `mysql -pX`, URL có mật khẩu, `curl -u`, header Authorization/Bearer. Bộ lọc cũ để lọt 23/25 mẫu thử | `src/core/history/CommandCapture.cpp` | `tst_commandcapture::secretPatterns` (cả hai chiều: phải chặn và không được chặn nhầm) |
| `PRAGMA secure_delete=ON`: lệnh bị xoá được ghi đè trong file SQLite (trước đây "xoá khỏi lịch sử" vẫn để lại chữ trong file) | `src/core/history/HistoryStore.cpp` | `tst_historystore::removeMatchingWipesSecrets` |
| Lần chạy đầu sau khi cập nhật: tự xoá các lệnh chứa bí mật mà bản cũ đã lưu (`HistoryStore::removeMatching`, khoá `history/secretFilterVersion=2` trong `settings.ini`; nếu xoá thất bại thì lần sau thử lại) | `src/app/MainWindow.cpp` | test trên, và chạy thử app với DB do TermX tạo |
| Windows: shell cục bộ không còn chạy nhầm `powershell.exe`/`cmd.exe` giả đặt cạnh TermX.exe hoặc trong thư mục hiện hành. Tên trần được tìm trong System32, thư mục Windows và các mục PATH tuyệt đối | `src/core/transport/LocalShellTransport.cpp` | chỉ kiểm tra bằng bản giả lập API Windows trên Linux; **chờ CI Windows** |
| Windows: `SetDllDirectoryW(L"")` bỏ thư mục hiện hành khỏi đường tìm DLL | `src/app/main.cpp` | **chờ CI Windows** |
| Dán văn bản: loại `ESC[200~`/`ESC[201~` để văn bản copy từ web không thoát được chế độ bracketed paste và chạy lệnh ngầm | `src/core/terminal/TerminalSession.cpp` | `tst_vtscreen::pasteCannotEndBracketedPaste` |
| Chữ từ server (hướng dẫn và nhãn keyboard-interactive, trạng thái SFTP, hộp thoại xoá/ghi đè SFTP, toast) luôn hiển thị dạng chữ thường, Qt không diễn giải thành HTML | `PromptDialog.cpp`, `SftpPanel.cpp`, `Panels.cpp` | xem lại mã |
| Quick Connect không lưu mật khẩu của `ssh://user:pass@host` vào danh sách recent trong `settings.ini`; danh sách cũ được làm sạch khi khởi động | `src/app/QuickConnectBar.cpp`, `MainWindow.cpp` | chạy thử app với `settings.ini` cũ |
| Tên file tải về: `COM¹`, `LPT³`, `NUL .txt` được coi là tên thiết bị Windows | `src/core/transport/SftpTypes.cpp` | `tst_portforward::safeLocalNames` |

Kết quả trên Linux (ASan + UBSan, `-Werror`): 17/17 bộ test pass.
Kết quả CI của PR #10 (commit `3dc9578`): Windows 2022 và 2025 build sạch với MSVC `/W4`, 17/17 bộ
test pass (riêng `tst_sshintegration` tự bỏ qua vì máy CI Windows không có sshd), app đóng gói khởi
động được, MSI cài và gỡ được; Linux ASan + UBSan và fuzz đều pass.
**Chưa kiểm tra trên máy thật:** mở tab shell cục bộ (PowerShell, cmd, WSL, pwsh) sau khi đổi cách tìm
chương trình; nên thử tay sau khi cài 1.1.1.

## Đã kiểm tra, không phải lỗi

Ghi lại để lần sau khỏi điều tra lại:

- **SSH mất output khi server đóng kết nối:** không xảy ra. `libssh2_channel_eof()` tự trả 0 khi còn gói
  dữ liệu chưa đọc của kênh.
- **Telnet mất dữ liệu khi server đóng lúc UI đang bị back-pressure:** không xảy ra. Qt ngừng đọc socket
  khi ứng dụng chưa đọc, nên EOF chỉ được phát hiện sau khi UI đã đọc hết.
- **Tooltip của tab hiển thị tiêu đề do server đặt (OSC 0/2):** Qt chỉ đoán rich text từ dòng đầu, mà dòng
  đầu là tên session do người dùng đặt, nên an toàn.
- **Truy vấn tìm kiếm lịch sử:** FTS5 và LIKE đều dùng tham số và có escape; không có SQL injection.
- **Bộ phân tích SOCKS và Telnet:** giới hạn bộ đệm hợp lý, đã có fuzzer trong CI.

## Việc tồn đọng

### Bản vá nên làm (1.1.x hoặc 1.2.0)
1. **known_hosts không phân biệt loại khoá:** host chỉ có khoá RSA trong known_hosts mà server trả về
   Ed25519 thì bị báo "HOST KEY CHANGED" nhầm. Nên làm như OpenSSH (báo "đã biết khoá loại khác" và hỏi),
   nhưng cẩn thận: với chính sách accept-new, kẻ tấn công có thể đưa ra khoá loại khác để được chấp nhận
   im lặng. (`SshTransport.cpp`, `verifyHostKey`)
2. **SFTP tải cả thư mục:** hai tên trên server trùng nhau sau khi làm sạch (`a:b` và `a_b`, hoặc `File` và
   `file` trên Windows); khi bật ghi đè, file sau đè file trước mà không báo. (`SftpEngine.cpp`, `collectRemoteTree`)
3. **Shell cục bộ:** `WriteFile` vào ConPTY chặn luồng I/O; dán nội dung lớn khi shell không đọc có thể
   treo luồng đó. Nên ghi bằng một luồng riêng hoặc overlapped I/O. (`LocalShellTransport.cpp`)
4. **Crash dump** dùng `MiniDumpWithIndirectlyReferencedMemory`, có thể chứa mật khẩu đã giải mã trong
   heap. Giảm loại dump hoặc ghi rõ cho người dùng trước khi họ gửi dump. (`CrashHandler.cpp`)
5. Tên file log từ tên session không lọc ký tự điều khiển (file log mở thất bại). (`SessionLogger.cpp`)

### Kế hoạch 1.2.0 (tính năng)
Theo thứ tự ưu tiên trong `docs/COMPARISON.md`:
1. Jump host / ProxyJump, dựng trên phần direct-tcpip mà port forwarding đã có.
2. Agent forwarding.
3. Macro tối thiểu (`send`, `wait`, `expect`) để kéo người dùng TeraTerm/SecureCRT.
4. Xmodem/Ymodem qua serial để nạp firmware.
5. Xuất/nhập session có mã hoá (đồng bộ giữa các máy).

## Nguyên tắc

1. **Trước khi làm** một bản vá hay phiên bản mới: đọc hết file này, đặc biệt là "Việc tồn đọng" và
   "Đã kiểm tra, không phải lỗi".
2. **Mỗi lỗi sửa đi kèm test** chứng minh được lỗi (fail trước khi sửa, pass sau khi sửa) khi có thể;
   chạy toàn bộ test với ASan/UBSan và `-Werror` trước khi commit.
3. **Mã chỉ dành cho Windows** phải qua CI Windows (mở pull request) trước khi merge.
4. **Khi xong một phiên bản:**
   - thêm một mục vào "Lịch sử phiên bản" (thay đổi, file chính, test, kết quả CI);
   - chuyển những việc đã xong ra khỏi "Việc tồn đọng", thêm việc mới phát hiện;
   - ghi các nghi vấn đã kiểm tra mà không phải lỗi vào "Đã kiểm tra, không phải lỗi";
   - cập nhật "Tóm tắt nhanh" và ngày "Cập nhật lần cuối".
5. Đổi số phiên bản ở đủ 6 chỗ liệt kê trong "Cách build, test và phát hành".
