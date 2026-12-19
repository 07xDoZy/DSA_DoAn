// Bản ghi dùng chung cho cả nhóm và các hàm xử lý ngày.
#pragma once

#include <string>

struct TaiLieu {
    std::string ma;
    std::string ten;
    std::string tac_gia;
    int so_ban = 1;      // số bản thư viện có
    int so_ban_con = 1;  // số bản đang trên kệ (tính lại khi nạp phiếu)
    int luot_muon = 0;   // tổng số lượt đã mượn (tính lại khi nạp phiếu)
};

struct PhieuMuon {
    std::string ma_phieu;
    std::string ma_tai_lieu;
    std::string ma_thanh_vien;
    int ngay_muon = 0;
    int han_tra = 0;
    int ngay_tra = 0;  // 0 = chưa trả
    bool da_tra() const { return ngay_tra != 0; }
};

// Ngày được lưu dạng số nguyên yyyymmdd, ví dụ 20261218,
// nên so sánh hai ngày chỉ là so sánh hai số.
namespace ngay {
bool hop_le(int yyyymmdd);
int doc(const std::string& dd_mm_yyyy);  // trả về -1 nếu sai định dạng hoặc ngày không tồn tại
std::string viet(int yyyymmdd);          // ra "dd/mm/yyyy"
int cong(int yyyymmdd, int so_ngay);     // cộng ngày, tự qua tháng/năm
}  // namespace ngay
