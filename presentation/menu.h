// Menu dòng lệnh (TV4): chỉ đọc input, gọi ThuVien và in kết quả.
#pragma once

#include <iosfwd>
#include <string>

class ThuVien;

// Chạy đến khi người dùng chọn 0 hoặc hết input. Chọn 0 thì lưu vào thu_muc.
void chay_menu(std::istream& vao, std::ostream& ra, ThuVien& tv, const std::string& thu_muc);
