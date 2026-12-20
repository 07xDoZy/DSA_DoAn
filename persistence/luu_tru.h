// persistence/luu_tru.h -- TV3: tầng lưu trữ CSV.
//
// CHỈ nạp dữ liệu khi khởi động và ghi ra khi lưu. Không trả lời truy vấn nào:
// MC1, MC2 và các yêu cầu khác đều chạy trên cấu trúc trong bộ nhớ của ThuVien.
//
// Thư mục dữ liệu gồm 3 file (dòng đầu là tiêu đề, ngày dạng yyyymmdd, ngay_tra = 0 là chưa trả):
//   tai_lieu.csv    ma,ten,tac_gia,so_ban
//   phieu_muon.csv  ma_phieu,ma_tai_lieu,ma_thanh_vien,ngay_muon,han_tra,ngay_tra
//   hang_cho.csv    ma_tai_lieu,ma_thanh_vien      (đúng thứ tự hàng chờ)
// Ô có dấu phẩy hoặc dấu ngoặc kép được bọc trong "..." và nhân đôi dấu ".
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/thu_vien.h"

struct BaoCaoNap {
    bool co_du_lieu = false;       // ít nhất một trong 3 file đã mở được
    std::size_t tai_lieu = 0;      // số bản ghi đã nạp
    std::size_t phieu = 0;
    std::size_t hang_cho = 0;      // số lượt chờ
    std::vector<std::string> loi;  // mỗi dòng hỏng bị bỏ qua: "<file> dòng <số>: <lý do>"
};

// Đọc tai_lieu.csv, phieu_muon.csv, hang_cho.csv theo thứ tự đó, rồi gọi tv.hoan_tat_nap().
// Dòng hỏng thì bỏ qua và ghi vào loi. Thư mục chưa có dữ liệu thì tv giữ nguyên, không lỗi.
BaoCaoNap nap_du_lieu(const std::string& thu_muc, ThuVien& tv);

// Ghi đủ 3 file vào thu_muc (tạo thư mục nếu chưa có). Ghi hết ra file tạm trước,
// xong mới thay file cũ: lỗi giữa chừng thì dữ liệu cũ vẫn còn. Trả false nếu thất bại.
bool luu_du_lieu(const std::string& thu_muc, const ThuVien& tv);

// Tách một dòng CSV thành các ô. Dòng "a,\"b, c\"," cho ra {"a", "b, c", ""}.
std::vector<std::string> tach_csv(const std::string& dong);
// Chuẩn bị một ô để ghi: bọc ngoặc kép khi cần. Xuống dòng trong ô được đổi thành dấu cách.
std::string o_csv(const std::string& o);
