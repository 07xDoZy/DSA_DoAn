#include "persistence/luu_tru.h"

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <system_error>
#include <utility>

namespace fs = std::filesystem;

namespace {

const char* const TEN_TAI_LIEU = "tai_lieu.csv";
const char* const TEN_PHIEU = "phieu_muon.csv";
const char* const TEN_HANG_CHO = "hang_cho.csv";
const char* const DAU_TAI_LIEU = "ma,ten,tac_gia,so_ban";
const char* const DAU_PHIEU = "ma_phieu,ma_tai_lieu,ma_thanh_vien,ngay_muon,han_tra,ngay_tra";
const char* const DAU_HANG_CHO = "ma_tai_lieu,ma_thanh_vien";

// Chỉ nhận chữ số, tối đa 9 chữ số (yyyymmdd có 8) để không tràn int.
bool doc_so(const std::string& s, int& kq) {
    if (s.empty() || s.size() > 9) return false;
    for (char c : s) {
        if (c < '0' || c > '9') return false;
    }
    kq = std::atoi(s.c_str());
    return true;
}

const char* ly_do(KetQua k) {
    switch (k) {
        case KetQua::KhongCoTaiLieu: return "không có tài liệu mang mã này";
        case KetQua::TrungMa: return "trùng mã";
        case KetQua::DuLieuSai: return "dữ liệu không hợp lệ";
        case KetQua::HetBan: return "số phiếu chưa trả vượt quá số bản";
        case KetQua::DaTrongHangCho: return "đã có trong hàng chờ";
        default: return "không nạp được";
    }
}

// Đọc từng dòng dữ liệu của một file, bỏ tiêu đề, dòng trống và dấu BOM của Excel.
// xu_ly(ô) trả chuỗi rỗng nếu nạp được, ngược lại là lý do. Trả false nếu không mở được file.
template <class F>
bool doc_tep(const fs::path& duong_dan, const char* ten, const char* dau,
             std::vector<std::string>& loi, F xu_ly) {
    std::ifstream vao(duong_dan, std::ios::binary);
    if (!vao) return false;
    std::string dong;
    std::size_t so_dong = 0;
    while (std::getline(vao, dong)) {
        ++so_dong;
        while (!dong.empty() && (dong.back() == '\r' || dong.back() == '\n')) dong.pop_back();
        if (so_dong == 1 && dong.compare(0, 3, "\xEF\xBB\xBF") == 0) dong.erase(0, 3);
        if (dong.empty() || (so_dong == 1 && dong == dau)) continue;
        const std::string sai = xu_ly(tach_csv(dong));
        if (!sai.empty()) {
            loi.push_back(std::string(ten) + " dòng " + std::to_string(so_dong) + ": " + sai);
        }
    }
    return true;
}

// Ghi tiêu đề rồi các dòng dữ liệu vào file tạm.
template <class F>
bool ghi_tep(const fs::path& duong_dan, const char* dau, F ghi_dong) {
    std::ofstream ra(duong_dan, std::ios::binary | std::ios::trunc);
    if (!ra) return false;
    ra << dau << '\n';
    ghi_dong(ra);
    ra.close();
    return !ra.fail();
}

}  // namespace

std::vector<std::string> tach_csv(const std::string& dong) {
    std::vector<std::string> kq;
    std::string o;
    bool trong_ngoac = false;
    bool dau_o = true;  // đang ở đầu một ô
    for (std::size_t i = 0; i < dong.size(); ++i) {
        const char c = dong[i];
        if (trong_ngoac) {
            if (c == '"') {
                if (i + 1 < dong.size() && dong[i + 1] == '"') {
                    o += '"';  // "" trong ô là một dấu "
                    ++i;
                } else {
                    trong_ngoac = false;
                }
            } else {
                o += c;
            }
        } else if (c == '"' && dau_o) {
            trong_ngoac = true;
            dau_o = false;
        } else if (c == ',') {
            kq.push_back(o);
            o.clear();
            dau_o = true;
        } else {
            o += c;
            dau_o = false;
        }
    }
    kq.push_back(o);
    return kq;
}

std::string o_csv(const std::string& o) {
    std::string s = o;
    for (char& c : s) {
        if (c == '\n' || c == '\r') c = ' ';  // mỗi bản ghi nằm trên đúng một dòng
    }
    if (s.find_first_of(",\"") == std::string::npos) return s;
    std::string kq = "\"";
    for (char c : s) {
        if (c == '"') kq += '"';
        kq += c;
    }
    kq += '"';
    return kq;
}

BaoCaoNap nap_du_lieu(const std::string& thu_muc, ThuVien& tv) {
    BaoCaoNap bc;
    const fs::path dir(thu_muc);

    const bool a = doc_tep(dir / TEN_TAI_LIEU, TEN_TAI_LIEU, DAU_TAI_LIEU, bc.loi,
                           [&](const std::vector<std::string>& c) -> std::string {
        if (c.size() < 4) return "thiếu cột (cần 4)";
        if (c.size() > 4) return "thừa cột (cần 4)";
        TaiLieu t;
        t.ma = c[0];
        t.ten = c[1];
        t.tac_gia = c[2];
        if (!doc_so(c[3], t.so_ban)) return "số bản không phải số nguyên";
        const KetQua k = tv.them_tai_lieu(std::move(t));
        if (k != KetQua::ThanhCong) return ly_do(k);
        ++bc.tai_lieu;
        return "";
    });

    const bool b = doc_tep(dir / TEN_PHIEU, TEN_PHIEU, DAU_PHIEU, bc.loi,
                           [&](const std::vector<std::string>& c) -> std::string {
        if (c.size() < 6) return "thiếu cột (cần 6)";
        if (c.size() > 6) return "thừa cột (cần 6)";
        PhieuMuon p;
        p.ma_phieu = c[0];
        p.ma_tai_lieu = c[1];
        p.ma_thanh_vien = c[2];
        if (!doc_so(c[3], p.ngay_muon) || !doc_so(c[4], p.han_tra) || !doc_so(c[5], p.ngay_tra)) {
            return "ngày không phải số";
        }
        const KetQua k = tv.nap_phieu(p);
        if (k != KetQua::ThanhCong) return ly_do(k);
        ++bc.phieu;
        return "";
    });

    const bool c = doc_tep(dir / TEN_HANG_CHO, TEN_HANG_CHO, DAU_HANG_CHO, bc.loi,
                           [&](const std::vector<std::string>& o) -> std::string {
        if (o.size() < 2) return "thiếu cột (cần 2)";
        if (o.size() > 2) return "thừa cột (cần 2)";
        const KetQua k = tv.nap_hang_cho(o[0], o[1]);
        if (k != KetQua::ThanhCong) return ly_do(k);
        ++bc.hang_cho;
        return "";
    });

    bc.co_du_lieu = a || b || c;
    tv.hoan_tat_nap();
    return bc;
}

bool luu_du_lieu(const std::string& thu_muc, const ThuVien& tv) {
    const fs::path dir(thu_muc);
    std::error_code ec;
    fs::create_directories(dir, ec);
    if (ec) return false;

    const fs::path chinh[3] = {dir / TEN_TAI_LIEU, dir / TEN_PHIEU, dir / TEN_HANG_CHO};
    fs::path tam[3];
    for (int i = 0; i < 3; ++i) tam[i] = chinh[i].string() + ".tmp";
    auto don_tam = [&]() {
        for (const fs::path& t : tam) fs::remove(t, ec);
    };

    // Bước 1: ghi cả 3 file tạm. Hỏng ở đâu thì xóa file tạm, file chính chưa bị đụng tới.
    const bool ghi_duoc =
        ghi_tep(tam[0], DAU_TAI_LIEU,
                [&](std::ostream& ra) {
                    tv.duyet_tai_lieu([&](const TaiLieu& t) {
                        ra << o_csv(t.ma) << ',' << o_csv(t.ten) << ',' << o_csv(t.tac_gia) << ','
                           << t.so_ban << '\n';
                    });
                }) &&
        ghi_tep(tam[1], DAU_PHIEU,
                [&](std::ostream& ra) {
                    tv.duyet_phieu([&](const PhieuMuon& p) {
                        ra << o_csv(p.ma_phieu) << ',' << o_csv(p.ma_tai_lieu) << ','
                           << o_csv(p.ma_thanh_vien) << ',' << p.ngay_muon << ',' << p.han_tra << ','
                           << p.ngay_tra << '\n';
                    });
                }) &&
        ghi_tep(tam[2], DAU_HANG_CHO, [&](std::ostream& ra) {
            tv.duyet_hang_cho([&](const std::string& ma, const std::vector<std::string>& ds) {
                for (const std::string& nguoi : ds) {
                    ra << o_csv(ma) << ',' << o_csv(nguoi) << '\n';
                }
            });
        });
    if (!ghi_duoc) {
        don_tam();
        return false;
    }

    // Bước 2: thay file chính bằng file tạm (đổi tên thay thế file cũ nếu đã có).
    for (int i = 0; i < 3; ++i) {
        fs::rename(tam[i], chinh[i], ec);
        if (ec) {
            don_tam();
            return false;
        }
    }
    return true;
}
