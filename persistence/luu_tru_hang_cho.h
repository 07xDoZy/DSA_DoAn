// persistence/luu_tru_hang_cho.h -- TV3
// Tầng persistence: CHỈ nạp CSV khi khởi động và ghi CSV khi lưu.
// Không trả lời truy vấn; mọi thao tác đặt trước chạy trên HangCho trong bộ nhớ.
// File: hang_cho.csv, dòng đầu là tiêu đề "ma_tai_lieu,ma_thanh_vien",
// các dòng sau theo đúng thứ tự hàng chờ. Mã không được chứa dấu phẩy.
#pragma once
#include <string>
#include "../core/hang_cho.h"

// File chưa tồn tại -> coi là chưa có ai chờ, trả true. Dòng sai định dạng bị bỏ qua.
bool nap_hang_cho(const std::string& duong_dan, HangCho& hang_cho);
// Trả false nếu không mở được file để ghi.
bool luu_hang_cho(const std::string& duong_dan, const HangCho& hang_cho);
