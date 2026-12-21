#include "presentation/menu.h"

#include <ctime>
#include <istream>
#include <ostream>
#include <string>
#include <vector>

#include "core/thu_vien.h"
#include "persistence/luu_tru.h"

namespace {

std::string cat_khoang_trang(const std::string& s) {
    const char* trang = " \t\r\n";
    const std::size_t dau = s.find_first_not_of(trang);
    if (dau == std::string::npos) {
        return "";
    }
    return s.substr(dau, s.find_last_not_of(trang) - dau + 1);
}

// Hết input thì ném ra để thoát menu.
struct HetInput {};

std::string hoi(std::istream& vao, std::ostream& ra, const std::string& cau_hoi) {
    ra << cau_hoi << std::flush;
    std::string dong;
    if (!std::getline(vao, dong)) {
        throw HetInput{};
    }
    return cat_khoang_trang(dong);
}

int hoi_so(std::istream& vao, std::ostream& ra, const std::string& cau_hoi, int mac_dinh) {
    const std::string s = hoi(vao, ra, cau_hoi);
    try {
        return s.empty() ? mac_dinh : std::stoi(s);
    } catch (...) {
        return -1;
    }
}

LucNay bay_gio() {
    const std::time_t t = std::time(nullptr);
    std::tm lich{};
#ifdef _WIN32
    localtime_s(&lich, &t);
#else
    localtime_r(&t, &lich);
#endif
    return {(lich.tm_year + 1900) * 10000 + (lich.tm_mon + 1) * 100 + lich.tm_mday,
            static_cast<long long>(t)};
}

std::string gio(long long giay) {
    const std::time_t t = static_cast<std::time_t>(giay);
    std::tm lich{};
#ifdef _WIN32
    localtime_s(&lich, &t);
#else
    localtime_r(&t, &lich);
#endif
    char chu[32];
    std::strftime(chu, sizeof(chu), "%d/%m/%Y %H:%M:%S", &lich);
    return chu;
}

const char* thong_bao(KetQua k) {
    switch (k) {
        case KetQua::ThanhCong: return "Thành công.";
        case KetQua::KhongCoTaiLieu: return "Không có tài liệu mang mã này.";
        case KetQua::KhongCoPhieu: return "Không có phiếu mượn mang mã này.";
        case KetQua::TrungMa: return "Mã đã tồn tại.";
        case KetQua::DuLieuSai: return "Dữ liệu nhập không hợp lệ.";
        case KetQua::HetBan: return "Tài liệu đã hết bản trên kệ. Có thể đặt trước (mục 6).";
        case KetQua::ConBan: return "Tài liệu vẫn còn bản trên kệ, hãy mượn luôn.";
        case KetQua::PhieuDaTra: return "Phiếu này đã trả rồi.";
        case KetQua::DaTrongHangCho: return "Thành viên này đã có trong hàng chờ.";
        case KetQua::KhongTrongHangCho: return "Thành viên này không có trong hàng chờ.";
        case KetQua::CoNguoiCho: return "Không gia hạn được: đang có người chờ tài liệu này.";
        case KetQua::QuaHan: return "Không gia hạn được: phiếu đã quá hạn.";
        case KetQua::DangMuon: return "Thành viên này đang mượn tài liệu này, không cần đặt trước.";
    }
    return "";
}

void in_phieu(std::ostream& ra, const PhieuMuon& p) {
    ra << "  " << p.ma_phieu << " | " << p.ma_tai_lieu << " | " << p.ma_thanh_vien
       << " | mượn " << ngay::viet(p.ngay_muon) << " | hạn " << ngay::viet(p.han_tra) << "\n";
}

void tra_cuu(std::istream& vao, std::ostream& ra, const ThuVien& tv) {
    const std::string ma = hoi(vao, ra, "Mã tài liệu: ");
    const TaiLieu* t = tv.tra_cuu(ma);
    if (t == nullptr) {
        ra << thong_bao(KetQua::KhongCoTaiLieu) << "\n";
        return;
    }
    ra << "  " << t->ma << " | " << t->ten << " | " << t->tac_gia << "\n"
       << "  Còn " << t->so_ban_con << "/" << t->so_ban << " bản | đã mượn " << t->luot_muon
       << " lượt | " << tv.hang_cho(ma).size() << " người đang chờ\n";
}

void in_danh_sach_phieu(std::ostream& ra, const std::vector<const PhieuMuon*>& ds) {
    const std::size_t toi_da = 30;
    for (std::size_t i = 0; i < ds.size() && i < toi_da; ++i) {
        in_phieu(ra, *ds[i]);
    }
    if (ds.size() > toi_da) {
        ra << "  ... và " << ds.size() - toi_da << " phiếu nữa.\n";
    }
}

void theo_han_tra(std::istream& vao, std::ostream& ra, const ThuVien& tv) {
    const std::string dau = hoi(vao, ra, "Từ ngày (dd/mm/yyyy, Enter = xem phiếu quá hạn): ");
    if (dau.empty()) {
        // Quá hạn nghĩa là hạn trả trước hôm nay: vẫn là một khoảng của MC2.
        const auto qua_han = tv.phieu_trong_khoang(0, ngay::cong(bay_gio().ngay, -1));
        ra << qua_han.size() << " phiếu đã quá hạn, quá hạn lâu nhất trước:\n";
        in_danh_sach_phieu(ra, qua_han);
        return;
    }
    const int tu = ngay::doc(dau);
    const int den = ngay::doc(hoi(vao, ra, "Đến ngày (dd/mm/yyyy): "));
    if (tu < 0 || den < 0) {
        ra << "Ngày không hợp lệ.\n";
        return;
    }
    if (tu > den) {
        ra << "Ngày bắt đầu phải trước hoặc bằng ngày kết thúc.\n";
        return;
    }
    const auto ds = tv.phieu_trong_khoang(tu, den);
    ra << ds.size() << " phiếu chưa trả có hạn từ " << ngay::viet(tu) << " đến "
       << ngay::viet(den) << ":\n";
    in_danh_sach_phieu(ra, ds);
}

void muon(std::istream& vao, std::ostream& ra, ThuVien& tv) {
    const std::string ma = hoi(vao, ra, "Mã tài liệu: ");
    const std::string thanh_vien = hoi(vao, ra, "Mã thành viên: ");
    PhieuMuon p;
    const KetQua k = tv.muon(ma, thanh_vien, bay_gio(), &p);
    ra << thong_bao(k) << "\n";
    if (k == KetQua::ThanhCong) {
        in_phieu(ra, p);
    }
}

void tra(std::istream& vao, std::ostream& ra, ThuVien& tv) {
    const std::string ma = hoi(vao, ra, "Mã phiếu: ");
    PhieuMuon tiep;
    const KetQua k = tv.tra(ma, bay_gio(), &tiep);
    ra << thong_bao(k) << "\n";
    if (k == KetQua::ThanhCong && !tiep.ma_phieu.empty()) {
        ra << "Người đầu hàng chờ đã được mượn ngay:\n";
        in_phieu(ra, tiep);
    }
}

void gia_han(std::istream& vao, std::ostream& ra, ThuVien& tv) {
    const std::string ma = hoi(vao, ra, "Mã phiếu: ");
    const int so_ngay = hoi_so(vao, ra, "Số ngày gia hạn (Enter = 7): ", 7);
    const KetQua k = tv.gia_han(ma, so_ngay, bay_gio().ngay);
    ra << thong_bao(k) << "\n";
    if (k == KetQua::ThanhCong) {
        in_phieu(ra, *tv.tra_cuu_phieu(ma));
    }
}

void dat_truoc(std::istream& vao, std::ostream& ra, ThuVien& tv, bool huy) {
    const std::string ma = hoi(vao, ra, "Mã tài liệu: ");
    const std::string thanh_vien = hoi(vao, ra, "Mã thành viên: ");
    const KetQua k = huy ? tv.huy_dat_truoc(ma, thanh_vien) : tv.dat_truoc(ma, thanh_vien);
    ra << thong_bao(k) << "\n";
    if (k == KetQua::ThanhCong && !huy) {
        ra << "Vị trí trong hàng: " << tv.hang_cho(ma).size() << "\n";
    }
}

void xem_hang_cho(std::istream& vao, std::ostream& ra, const ThuVien& tv) {
    const std::string ma = hoi(vao, ra, "Mã tài liệu: ");
    if (tv.tra_cuu(ma) == nullptr) {
        ra << thong_bao(KetQua::KhongCoTaiLieu) << "\n";
        return;
    }
    const auto ds = tv.hang_cho(ma);
    if (ds.empty()) {
        ra << "Không có ai đang chờ.\n";
    }
    for (std::size_t i = 0; i < ds.size(); ++i) {
        ra << "  " << i + 1 << ". " << ds[i] << "\n";
    }
}

void gan_day(std::ostream& ra, const ThuVien& tv) {
    const auto ds = tv.gan_day(tv.suc_chua_gan_day());
    if (ds.empty()) {
        ra << "Chưa có lượt mượn/trả nào trong phiên này.\n";
        return;
    }
    ra << "Tài liệu vừa mượn/trả, mới nhất trước (tối đa " << tv.suc_chua_gan_day() << "):\n";
    for (std::size_t i = 0; i < ds.size(); ++i) {
        ra << "  " << i + 1 << ". " << ds[i].ma_tai_lieu << " | "
           << (ds[i].thao_tac == ThaoTac::Muon ? "Mượn" : "Trả") << " | "
           << gio(ds[i].thoi_diem) << "\n";
    }
}

void quan_tam(std::istream& vao, std::ostream& ra, const ThuVien& tv) {
    const int k = hoi_so(vao, ra, "Số tài liệu K (Enter = 10): ", 10);
    if (k < 1) {
        ra << "K phải là số nguyên dương.\n";
        return;
    }
    const auto ds = tv.quan_tam_nhat(static_cast<std::size_t>(k));
    if (ds.empty()) {
        ra << "Chưa có tài liệu nào được mượn.\n";
    }
    for (std::size_t i = 0; i < ds.size(); ++i) {
        const TaiLieu* t = tv.tra_cuu(ds[i].ma_tai_lieu);
        ra << "  " << i + 1 << ". " << ds[i].ma_tai_lieu << " | " << ds[i].luot_muon
           << " lượt | " << t->ten << "\n";
    }
}

void them_tai_lieu(std::istream& vao, std::ostream& ra, ThuVien& tv) {
    TaiLieu t;
    t.ma = hoi(vao, ra, "Mã tài liệu: ");
    t.ten = hoi(vao, ra, "Tên: ");
    t.tac_gia = hoi(vao, ra, "Tác giả: ");
    t.so_ban = hoi_so(vao, ra, "Số bản (Enter = 1): ", 1);
    ra << thong_bao(tv.them_tai_lieu(t)) << "\n";
}

}  // namespace

void chay_menu(std::istream& vao, std::ostream& ra, ThuVien& tv, const std::string& thu_muc) {
    try {
        while (true) {
            ra << "\n===== THƯ VIỆN (" << tv.so_tai_lieu() << " tài liệu, "
               << tv.so_phieu_chua_tra() << " phiếu chưa trả) =====\n"
                  " 1. Tra cứu tài liệu theo mã          (MC1)\n"
                  " 2. Phiếu chưa trả theo khoảng hạn trả (MC2)\n"
                  " 3. Mượn      4. Trả      5. Gia hạn\n"
                  " 6. Đặt trước 7. Hủy đặt trước 8. Xem hàng chờ (YC3)\n"
                  " 9. Tài liệu vừa mượn/trả             (YC4)\n"
                  "10. Tài liệu được mượn nhiều nhất     (YC5)\n"
                  "11. Thêm tài liệu  12. Lưu  0. Lưu và thoát\n";
            const std::string chon = hoi(vao, ra, "Chọn: ");
            if (chon == "0") {
                break;
            } else if (chon == "1") {
                tra_cuu(vao, ra, tv);
            } else if (chon == "2") {
                theo_han_tra(vao, ra, tv);
            } else if (chon == "3") {
                muon(vao, ra, tv);
            } else if (chon == "4") {
                tra(vao, ra, tv);
            } else if (chon == "5") {
                gia_han(vao, ra, tv);
            } else if (chon == "6" || chon == "7") {
                dat_truoc(vao, ra, tv, chon == "7");
            } else if (chon == "8") {
                xem_hang_cho(vao, ra, tv);
            } else if (chon == "9") {
                gan_day(ra, tv);
            } else if (chon == "10") {
                quan_tam(vao, ra, tv);
            } else if (chon == "11") {
                them_tai_lieu(vao, ra, tv);
            } else if (chon == "12") {
                ra << (luu_du_lieu(thu_muc, tv) ? "Đã lưu.\n" : "Lưu thất bại.\n");
            } else {
                ra << "Lựa chọn không hợp lệ.\n";
            }
        }
        ra << (luu_du_lieu(thu_muc, tv) ? "Đã lưu dữ liệu.\n" : "Lưu thất bại!\n");
    } catch (const HetInput&) {
        // Hết input (ví dụ chạy bằng script): thoát mà không lưu.
    }
    ra << "Tạm biệt!\n";
}
