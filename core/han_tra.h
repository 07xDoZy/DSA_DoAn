// MC2 (TV2): danh mục phiếu đang mượn, sắp theo (hạn trả, mã phiếu).
// Cài đặt: mảng đã sắp xếp + sắp xếp trộn khi nạp + tìm kiếm nhị phân (Chương 9, 12).
//
// - Nạp n phiếu lúc khởi động: O(n log n), O(n) nếu dữ liệu đã có thứ tự.
// - Truy vấn khoảng [tu, den]: O(log n + m), m là số phiếu trả về.
// - Thêm/xóa một phiếu: O(log n) để tìm chỗ + O(n) để dời phần tử.
//   Chấp nhận được vì mỗi ngày chỉ vài trăm lượt mượn/trả, còn truy vấn thì nhiều hơn.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct MucHanTra {
    int han_tra;           // yyyymmdd
    std::string ma_phieu;  // dùng để phân định khi trùng hạn trả
};

// a đứng trước b nếu hạn trả sớm hơn, hoặc cùng hạn mà mã phiếu nhỏ hơn.
bool dung_truoc(const MucHanTra& a, const MucHanTra& b);

// Sắp xếp trộn tự cài đặt, ổn định. Thời gian O(n log n), bộ nhớ phụ O(n).
void sap_xep_tron(std::vector<MucHanTra>& ds);

class DanhMucHanTra {
public:
    // Nạp hàng loạt (gộp với phần đang có) rồi sắp xếp một lần.
    void nap(std::vector<MucHanTra> ds);

    void them(const MucHanTra& m);
    bool xoa(const MucHanTra& m);  // false nếu không có

    // Mọi phiếu có tu <= hạn trả <= den, theo thứ tự. tu > den: trả về rỗng.
    std::vector<MucHanTra> trong_khoang(int tu, int den) const;

    std::size_t so_luong() const { return ds_.size(); }

private:
    // Vị trí đầu tiên không đứng trước m (cận dưới). O(log n).
    std::size_t can_duoi(const MucHanTra& m) const;

    std::vector<MucHanTra> ds_;
};
