# Đồ án DSA: Thư viện / mượn tài liệu

Hệ thống lưu tài liệu và phiếu mượn của một thư viện, trả lời nhanh các câu hỏi của thủ thư khi dữ liệu thay đổi liên tục. Học phần Cấu trúc Dữ liệu và Giải thuật (DASA230179). Ngôn ngữ: C++17.

## Chức năng

| Mã | Chức năng | Người phụ trách | File |
|---|---|---|---|
| MC1 | Tra cứu một tài liệu theo mã | TV1 | `core/bang_bam.h` |
| MC2 | Phiếu chưa trả có hạn trả trong khoảng [A, B], theo thứ tự hạn trả | TV2 | `core/han_tra.*` |
| YC3 | Đặt trước khi hết bản; trả sách thì người chờ đầu tiên được mượn ngay; có người chờ thì không cho gia hạn | TV3 | `core/hang_cho.*` |
| YC4 | N tài liệu khác nhau vừa được mượn/trả, mới nhất trước | TV4 | `core/gan_day.*` |
| YC5 | K tài liệu được mượn nhiều nhất | TV5 | `core/quan_tam.*` |

Cặp yêu cầu xung đột: **MC1 và YC5** (giải thích trong `core/quan_tam.h` và báo cáo D3).

## Cấu trúc project

| Thư mục | Tầng | Nội dung | Người phụ trách |
|---|---|---|---|
| `presentation/` | Giao diện | Menu dòng lệnh: chỉ nhận input và in kết quả | TV4 |
| `presentation/web/` | Giao diện | Trang web: máy chủ C++ nhỏ chạy trên máy, gọi cùng lớp `ThuVien` với menu | TV4 |
| `core/` | DSA Core | Các cấu trúc dữ liệu; `thu_vien.*` ghép chúng lại và giữ đồng bộ | Cả nhóm; ghép nối: TV4 |
| `persistence/` | Lưu trữ | Chỉ nạp CSV khi khởi động và ghi ra khi lưu | TV3 |
| `tests/` | | Test tự động cho từng phần và cho phần ghép nối | Mỗi người test phần mình; khung test: TV5 |
| `tools/` | | Sinh dữ liệu giả lập, đo hiệu năng | TV1 |

## Thành viên

| | Họ tên | MSSV |
|---|---|---|
| TV1 | Nguyễn Thị Ngọc Nhung | 25162089 |
| TV2 | Đoàn Thanh Kiều | 25162067 |
| TV3 | Trần Hương Giang | 25162025 |
| TV4 | Nguyễn Phước Lộc | 25162077 |
| TV5 | Hồ Ngọc Thảo Nguyên | 25162085 |

## Cách chạy

Cần CMake và trình biên dịch C++17. Trong VS Code: `Ctrl + F5` để chạy chương trình, hoặc chọn cấu hình khác (Chạy test, Sinh dữ liệu mẫu, Đo hiệu năng) trong tab Run and Debug.

Bằng dòng lệnh:

```
cmake -S . -B build
cmake --build build --config Release
build/Release/sinh_du_lieu du_lieu 2000 4000   # tạo dữ liệu mẫu
build/Release/thu_vien                         # mở menu, dữ liệu trong du_lieu/
build/Release/chay_test                        # chạy toàn bộ test
build/Release/do_hieu_nang                     # đo ở mốc 10.000 và 100.000
```

Với g++, các chương trình nằm ngay trong `build/`.

### Giao diện web

Trên Windows, bấm đúp `chay_web.bat`: file này tự build và tạo dữ liệu mẫu nếu chưa có (lần đầu mất 1 đến 2 phút), rồi mở trang web. Khi code C++ thay đổi thì build lại trước. Hoặc chạy `build/Release/thu_vien_web` và mở http://127.0.0.1:8080/. Không cần mạng.

Vùng màu hồng là chức năng, vùng màu mint cho thấy cấu trúc dữ liệu đang chạy bên trong: ô băm, các bước tìm nhị phân, hàng chờ, danh sách liên kết, đống. Kết quả đều do lõi C++ trả về. Không mở menu và trang web cùng lúc trên một thư mục dữ liệu: bên lưu sau sẽ ghi đè bên lưu trước.

## Quy tắc làm việc

1. Mỗi người làm trên nhánh của mình và tạo Pull Request để đưa vào `main`.
2. Phân tích Q1–Q4 xong mới code chức năng đó.
3. Phần nào cũng phải có test trong `tests/`, được gọi trong `tests/test_main.cpp`.
4. Báo cáo (D1–D9) và biên bản họp nằm trên Drive của nhóm, không đưa lên GitHub.
