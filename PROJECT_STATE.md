# Trạng thái dự án TermX

File này ghi lại TermX đang ở đâu: đã làm gì ở từng phiên bản, cái gì đã kiểm tra và kết luận ra sao,
cái gì còn tồn đọng. **Đọc hết file này trước khi bắt đầu một bản vá hay phiên bản mới, và cập nhật
nó ngay khi làm xong** (xem mục "Nguyên tắc" ở cuối). Quy tắc này cũng nằm trong `CLAUDE.md`.

Cập nhật lần cuối: 2026-12-21, khi chuẩn bị bản 1.1.2.

## Tóm tắt nhanh

| | |
| --- | --- |
| Phiên bản đang phát triển | **1.1.2** (bản vá bảo mật, nhánh `claude/security-1.1.2`) |
| Bản phát hành mới nhất | v1.1.0 (2026-11-28); 1.1.1 không phát hành riêng, gộp vào 1.1.2 |
| Bản tiếp theo dự kiến | 1.2.0 (tính năng, xem "Kế hoạch 1.2.0") |
| Nền tảng | Windows 10/11 x64; lõi build và test được trên Linux |
| Thư viện chính | Qt 6.8 LTS, libssh2 1.11.1 vcpkg port-version 4 (đã vá CVE) + OpenSSL 3.5 LTS, SQLite FTS5, libvterm 0.3.3 (vendored, đã vá) |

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
  Phiên cloud của Claude Code không tạo được tag (proxy chặn cả `git push` tag lẫn API tạo tag):
  chủ dự án tự chạy `git tag -a vX.Y.Z -m "TermX X.Y.Z" <commit merge>` rồi `git push origin vX.Y.Z`.
- **Thư viện bên ngoài:** vcpkg được ghim bằng `builtin-baseline` (`vcpkg.json`) và `VCPKG_COMMIT`
  (`ci.yml`), luôn để hai giá trị giống nhau. Bản vá bảo mật của libssh2, OpenSSL, SQLite, zlib chỉ vào
  TermX khi nâng baseline. Workflow `Dependency check` (`.github/workflows/deps.yml`, thứ Hai hằng tuần)
  báo đỏ khi vcpkg có port mới hơn; chạy tay bằng `python3 .github/scripts/check_vcpkg_ports.py`.
  **Trước mỗi bản phát hành phải chạy kiểm tra này.** CI Windows còn tự dừng nếu libssh2 cũ hơn
  1.11.1 port-version 4.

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

### 1.1.1 (merge vào `main` ngày 2026-12-07, không phát hành riêng)
Bản vá bảo mật và độ tin cậy sau một lượt rà soát toàn bộ mã nguồn. Pull request #10.
Không gắn tag: trước khi phát hành thì phát hiện libssh2 đi kèm còn lỗ hổng (xem 1.1.2), nên mọi thay
đổi dưới đây được phát hành trong 1.1.2.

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
chương trình; nên thử tay sau khi cài 1.1.2.

### 1.1.2 (merge vào `main` ngày 2026-12-21, chờ gắn tag)
Bản vá bảo mật khẩn: thư viện đi kèm. Pull request: `claude/security-1.1.2` → `main`.

**Lý do:** vcpkg đang ghim ở commit ngày 2026-10-16, cho libssh2 1.11.1 port-version 3 **không có bản vá
nào** cho các CVE công bố sau đó. Quan trọng nhất là CVE-2026-55200 (ghi tràn heap trong
`_libssh2_transport_read`, chạy mã từ xa khi người dùng kết nối tới server độc hại, CVSS 9.2, đã có
PoC). vcpkg vá ở port-version 4 tổng cộng 11 CVE (các file `CVE-*.diff` trong `ports/libssh2` và 3 commit
upstream tải về trong `portfile.cmake`), nằm trong `transport.c`, `sftp.c`, `userauth.c`, `publickey.c`.
**Bản 1.1.0 trên trang Releases và artifact CI của 1.1.1 đều bị ảnh hưởng.**

| Thay đổi | File chính | Kiểm tra |
| --- | --- | --- |
| Nâng vcpkg baseline lên `e4e116f2` (2026-12-20): libssh2 1.11.1#3 → #4 (vá CVE), OpenSSL 3.6.5 → 3.5.10 (vcpkg chuyển sang nhánh LTS 3.5 vì 3.6 hết hỗ trợ; không phải lùi bản), SQLite 3.53.4 → 3.55.0, zlib 1.3.2 → 1.4 | `vcpkg.json`, `ci.yml` | CI Windows |
| CI Windows dừng nếu libssh2 được build cũ hơn 1.11.1#4 (đọc `vcpkg_installed/vcpkg/status`) | `ci.yml` | CI Windows |
| Workflow kiểm tra hằng tuần: so port đang ghim với vcpkg master, báo đỏ khi có bản mới | `deps.yml`, `.github/scripts/check_vcpkg_ports.py` | chạy tay: baseline cũ báo 4 port đổi, baseline mới báo hết |
| SFTP tải cả thư mục: hai tên trên server trùng một tên trên máy (`a:b` và `a_b`; `File` và `file` trên Windows) thì giữ file đầu, bỏ qua file sau và báo trong danh sách bỏ qua (trước đây file sau đè file đầu khi bật ghi đè) | `SftpEngine.cpp` | `tst_sshintegration::sftpNameCollisions` (fail trước, pass sau) |
| Crash dump chỉ còn stack và danh sách module (`MiniDumpNormal`), không chép vùng heap mà stack trỏ tới (có thể chứa mật khẩu đã giải mã). Thông báo crash nói rõ báo cáo có thể chứa chữ trên màn hình | `CrashHandler.cpp`, `main.cpp` | **chờ CI Windows** |
| Tên file log: thay ký tự điều khiển (ESC, BEL, DEL...) bằng `_`; trước đây tên session chứa các ký tự này làm mở file log thất bại trên Windows | `SessionLogger.cpp` | `tst_sessionlogger::defaultPathIsAValidFileName` (fail trước, pass sau) |
| Menu Help › Check for Updates: mở trang Releases trong trình duyệt (TermX không tự kết nối mạng) | `MainWindow.cpp`, `README.md` | build và chạy thử app |

Không có test riêng cho CVE-2026-55200: lỗi chỉ xảy ra sau khi trao đổi khoá xong với AES-GCM hoặc
chacha20-poly1305, nên cần dựng hẳn một SSH server độc hại. Thay vào đó CI kiểm tra đúng port đã vá.
Kết quả trên Linux (ASan + UBSan, `-Werror`): 17/17 bộ test pass, app khởi động được.
Kết quả CI của PR #12 (commit `e14d96a`): bước kiểm tra báo `libssh2 1.11.1#4 OK`; Windows 2022 và 2025
build sạch, 17/17 bộ test pass, app đóng gói (35,6 MB) khởi động được, MSI cài và gỡ được; Linux
ASan + UBSan và fuzz đều pass. Lần chạy CI đầu báo đỏ do chính test `sftpNameCollisions` giả định thứ tự
liệt kê file của server; đã sửa test (bản sửa SFTP không đổi).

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
2. **Shell cục bộ:** `WriteFile` vào ConPTY chặn luồng I/O; dán nội dung lớn khi shell không đọc có thể
   treo luồng đó. Nên ghi bằng một luồng riêng hoặc overlapped I/O. (`LocalShellTransport.cpp`)
3. **Qt 6.8 mã nguồn mở không còn được vá:** CI cài `6.8.*`, nhưng các bản vá Qt 6.8 LTS sau này chủ yếu chỉ
   dành cho khách hàng trả phí. Chuyển lên bản Qt mã nguồn mở mới nhất ở 1.2.0, kiểm tra kỹ giao diện,
   serial và đóng gói (`windeployqt`).
4. **Thử tay trên máy thật:** tab shell cục bộ (PowerShell, cmd, WSL, pwsh) sau thay đổi của 1.1.1.
5. **Đo trước khi tối ưu:** tốc độ hiển thị khi in dữ liệu lớn (vẽ bằng QPainter từng đoạn chữ) và bộ nhớ
   của 100k dòng scrollback khi mở nhiều tab.

### Kế hoạch 1.2.0 (tính năng: SSH nâng cao, dễ chuyển từ phần mềm khác sang)
Sắp xếp lại ngày 2026-12-21 sau khi nghiên cứu (việc rẻ mà giá trị cao lên trước):
1. **Jump host / ProxyJump.** libssh2 1.11 có `LIBSSH2_CALLBACK_SEND`/`RECV`: phiên SSH thứ hai chạy qua
   một kênh direct-tcpip của phiên thứ nhất, không cần socket cục bộ. Nhập từ `ssh -J`, `ProxyJump`
   trong `~/.ssh/config` và PuTTY.
2. **Agent forwarding.** libssh2 1.11 có `libssh2_channel_request_auth_agent()` và
   `LIBSSH2_CALLBACK_AUTHAGENT`; nối kênh agent tới Pageant hoặc OpenSSH agent. Mặc định tắt, bật theo
   session, cảnh báo khi bật.
3. **ZMODEM (`rz`/`sz`) và Xmodem/Ymodem** trên SSH, Telnet và serial (thói quen của người dùng Xshell,
   SecureCRT; nạp firmware qua serial).
4. **Nhập session từ MobaXterm, SecureCRT, Xshell** (hiện chỉ PuTTY và `~/.ssh/config`).
5. **Tiện ích terminal:** Ctrl+click mở link; tô màu theo từ khoá (`error`, `down`, `% Invalid`...);
   OSC 52 (copy từ server) có hỏi trước; serial xem/gửi dạng hex.
6. **Giao diện tiếng Việt:** khoảng 430 chuỗi đã bọc `tr()`, chỉ cần thêm bản dịch.
7. Chuyển lên Qt mã nguồn mở mới nhất (xem tồn đọng 3).

### Sau 1.2.0
- Macro và tự động hoá: nhúng Lua (nhỏ, có sandbox) với `send`/`expect`/`wait` và ghi macro.
- Xuất/nhập session có mã hoá, master password tuỳ chọn (DPAPI không mang sang máy khác được).
- Trao đổi khoá hậu lượng tử `mlkem768x25519-sha256` khi libssh2 phát hành (OpenSSH 10.1 đã cảnh báo
  kết nối không dùng loại này; libssh2 đang làm, ví dụ PR #2633).
- Chứng chỉ OpenSSH, khoá FIDO2; X11 forwarding (người dùng phải tự cài X server).
- Không làm: RDP/VNC, đồng bộ đám mây, trợ lý AI (lệch định vị "nhanh, gọn, dữ liệu ở máy người dùng").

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
   - chạy `python3 .github/scripts/check_vcpkg_ports.py`; nếu có port mới thì nâng baseline trước khi phát hành.
5. Đổi số phiên bản ở đủ 6 chỗ liệt kê trong "Cách build, test và phát hành".
