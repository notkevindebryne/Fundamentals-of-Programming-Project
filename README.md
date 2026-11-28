# Caro Game 12x12 (C++ Console)

Đồ án môn Nhập môn lập trình: game Caro (cờ ca-rô) chạy trên cửa sổ console Windows. Bàn cờ 12x12, ai có 5 quân liên tiếp trước thì thắng.

## Tính năng
- **Giao diện neon hoàng hôn**: bảng màu tím đêm / hồng neon / cyan / cam (đổi bảng 16 màu của console), màn hình bìa có mặt trời sọc, cây dừa, lưới chân trời chuyển động và pháo hoa; menu và màn hình ván cùng phong cách; bảng kết quả neon khi hết ván
- **Biển hiệu neon chớp**: chữ CARO và tiêu đề màn hình đổi màu, thỉnh thoảng chớp tắt; thanh sáng neon nhấp nháy ở mục menu đang chọn (tắt được trong Setting)
- **Thanh cuộn** ở Setting, danh sách Lưu / Tải game và Credits: cuộn bằng mũi tên, con lăn chuột hoặc click ▲ ▼
- **10 slot lưu game**: hiện ngày giờ lưu, hỏi trước khi ghi đè, phím `X` để xóa slot
- **Credits**: chữ chạy như cuối phim (sửa thông tin nhóm trong hàm `creditscreen()` ở `View.cpp`)
- **Âm thanh**: nhạc nền phát lặp lại + hiệu ứng khi chọn menu, đánh cờ, thắng/thua, Undo, gợi ý, sắp hết giờ (Music và Sound FX bật/tắt riêng; cài đặt được lưu vào `settings.txt`)
- Chơi 2 người trên cùng một máy (Play With Friend)
- **Điều khiển bằng bàn phím hoặc chuột**: rê chuột lên menu / Setting / slot là chọn, click trái để vào hoặc đánh cờ, click phải để quay lại / tạm dừng; rê chuột trên bàn cờ hiện bóng mờ quân sắp đánh; nút **Đi lại / Gợi ý / Tạm dừng** bấm được bằng chuột; trong Setting click dấu `<` `>` để giảm / tăng
- **Luôn đúng lượt**: X đi trước, O đi sau, thay phiên nhau. Phím/click bấm dồn lúc máy đang nghĩ sẽ bị bỏ; file save sai thứ tự quân bị từ chối
- **Chọn luật khi vào ván**: Chặn 2 đầu (5 quân bị chặn cả 2 đầu thì chưa thắng) hoặc Tự do
- Kiểm tra thắng theo hàng ngang, hàng dọc và 2 đường chéo
- **Undo** (đi lại): 2 người thì gỡ 1 nước; chơi với máy thì gỡ cả nước của máy lẫn của bạn
- **Gợi ý nước đi**: Bot mức Khó tính giùm, ô gợi ý nhấp nháy
- **Đồng hồ** từng lượt; có thể đặt **giới hạn giờ** (15/30/60/120 giây) trong Setting, hết giờ thì thua ván
- **Thống kê** thắng/thua/hòa cho từng chế độ, lưu qua các lần chơi (mục Statistics)
- 5 quân thắng nhấp nháy khi kết thúc ván
- Tạm dừng (ESC), lưu ván cờ vào 3 slot và tải lại để chơi tiếp
- Cài đặt: âm thanh, âm lượng, luật chơi, đổi phím di chuyển
- Chơi với máy (Play With Bot), 3 mức độ:
  - **Easy**: nửa đánh theo chiến thuật, nửa đánh ngẫu nhiên
  - **Medium**: chấm điểm tấn công và phòng thủ cho từng ô, chọn ô tốt nhất
  - **Hard**: nghĩ trước 4 nước bằng Minimax + cắt tỉa Alpha-Beta

## Cách build và chạy

**Cách 1: Visual Studio**
1. Mở file `Caro game.slnx`
2. Bấm `F5` (hoặc `Ctrl + F5`)

**Cách 2: VS Code / terminal (cần cài MinGW g++)**
```bat
build.bat
"Caro game.exe"
```

> Lưu ý: game dùng `windows.h` nên chỉ chạy được trên Windows. Nếu mở game trong **Windows Terminal** (cửa sổ có thanh tab), game sẽ **tự mở lại chính nó trong Console Host** (cửa sổ console truyền thống) để có đủ bảng màu neon, font Consolas và kích thước cửa sổ cố định. Muốn tắt việc này, đổi `FORCE_CONSOLE_HOST` thành `false` trong `Control.cpp`; khi đó màu neon vẫn hiện nhờ mã màu ANSI, nhưng kích thước cửa sổ không cố định được. Nếu click chuột không có tác dụng, hãy chạy game bằng **Windows Console Host** (Settings → System → For developers → Terminal). Nếu khung viền hoặc chữ CARO hiện thành dấu `?`, hãy đổi font console sang **Consolas** hoặc **Cascadia Mono**.

## Nhạc nền
Chép file nhạc vào thư mục `music` và đặt tên **`bgm.mp3`** (hoặc `bgm.wav`). Không có file thì game vẫn chạy bình thường, chỉ không có nhạc.
Bài hát có bản quyền thì chỉ dùng trên máy cá nhân; `.gitignore` đã chặn để không đưa file nhạc lên GitHub.

Các tiếng hiệu ứng nằm trong thư mục `sounds` (tự tạo bằng cách tổng hợp sóng âm).

> Thư mục `music` và `sounds` phải nằm cùng chỗ với nơi chạy game: trong Visual Studio là thư mục project (chạy bằng Ctrl + F5); với `build.bat` là thư mục chứa file `.exe`.

## Cách chơi
| Phím | Chức năng |
|---|---|
| `W` `A` `S` `D` hoặc phím mũi tên | Di chuyển (có thể đổi phím trong Setting) |
| `Enter` hoặc **click trái** | Chọn / đánh cờ (click thẳng vào ô muốn đánh) |
| `ESC` hoặc **click phải** | Tạm dừng ván cờ / quay lại |
| `U` | Đi lại (Undo) |
| `H` | Gợi ý nước đi |
| `1` `2` `3` | Chọn slot khi lưu game |
| `R` | Xóa thống kê (trong màn hình Statistics) |
| `X` | Xóa slot (trong danh sách Lưu / Tải) |
| Con lăn chuột | Cuộn danh sách |

File lưu game được tạo trong thư mục chạy game với tên `save1.txt` ... `save10.txt`. Thống kê lưu ở `stats.txt`, cài đặt ở `settings.txt`.

## Cấu trúc mã nguồn (mô hình MVC)
| File | Vai trò |
|---|---|
| `config.h` | Hằng số, struct, biến toàn cục, khai báo hàm |
| `Model.cpp` | Dữ liệu bàn cờ, luật thắng/hòa, lưu/tải file |
| `Bot.cpp` | Trí tuệ của máy (3 mức độ) |
| `Sound.cpp` | Nhạc nền và hiệu ứng âm thanh (thư viện winmm của Windows) |
| `View.cpp` | Vẽ bàn cờ và các màn hình menu |
| `Control.cpp` | Đọc phím, vòng lặp ván chơi, hàm `main()` |

## Định dạng file lưu
- Dòng 1: lượt kế tiếp (`1` = X, `0` = O)
- 12 dòng tiếp theo: ma trận bàn cờ (`0` = trống, `1` = X, `-1` = O)
- Chế độ chơi (`0` = 2 người, `1`/`2`/`3` = Bot Dễ/Thường/Khó)
- Luật chặn 2 đầu (`1` = bật, `0` = tự do)
- Giới hạn giây mỗi lượt (`0` = tắt)
- Số nước đã đi, rồi mỗi dòng một nước `hàng cột` theo thứ tự (dùng cho Undo)
- Ngày giờ lưu, ví dụ `29/11/2026 00:50`

File save kiểu cũ (thiếu các dòng sau ma trận) vẫn tải được, chỉ là không Undo được.
