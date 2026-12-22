#include "presentation/web/api.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <utility>
#include <vector>

#include "persistence/luu_tru.h"

namespace {

using DongHo = std::chrono::steady_clock;

double micro_giay(DongHo::time_point dau) {
    return std::chrono::duration<double, std::micro>(DongHo::now() - dau).count();
}

// ----- Viết JSON -----

std::string chuoi(const std::string& s) {
    std::string ra = "\"";
    for (const char c : s) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (c == '"' || c == '\\') {
            ra += '\\';
            ra += c;
        } else if (u < 0x20) {
            char ma[8];
            std::snprintf(ma, sizeof(ma), "\\u%04x", static_cast<unsigned>(u));
            ra += ma;
        } else {
            ra += c;
        }
    }
    return ra + "\"";
}

std::string so_thuc(double v) {
    char chu[32];
    std::snprintf(chu, sizeof(chu), "%.4f", v);
    return chu;
}

// Ghép các cặp khóa - giá trị thành một đối tượng JSON.
class DoiTuong {
public:
    DoiTuong& tho(const char* khoa, const std::string& json) {
        ra_ += (ra_.empty() ? "" : ",") + chuoi(khoa) + ":" + json;
        return *this;
    }
    DoiTuong& chu(const char* khoa, const std::string& v) { return tho(khoa, chuoi(v)); }
    DoiTuong& so(const char* khoa, long long v) { return tho(khoa, std::to_string(v)); }
    DoiTuong& so(const char* khoa, std::size_t v) { return tho(khoa, std::to_string(v)); }
    DoiTuong& so(const char* khoa, int v) { return tho(khoa, std::to_string(v)); }
    DoiTuong& thuc(const char* khoa, double v) { return tho(khoa, so_thuc(v)); }
    DoiTuong& dung(const char* khoa, bool v) { return tho(khoa, v ? "true" : "false"); }
    std::string xong() const { return "{" + ra_ + "}"; }

private:
    std::string ra_;
};

template <class DS, class F>
std::string mang(const DS& ds, F doi) {
    std::string ra = "[";
    for (const auto& x : ds) {
        if (ra.size() > 1) {
            ra += ',';
        }
        ra += doi(x);
    }
    return ra + "]";
}

// ----- Đọc tham số -----

std::string lay(const YeuCau& yc, const char* ten) {
    const auto it = yc.tham_so.find(ten);
    if (it == yc.tham_so.end()) {
        return "";
    }
    const char* trang = " \t\r\n";
    const std::size_t dau = it->second.find_first_not_of(trang);
    return dau == std::string::npos ? "" : it->second.substr(dau, it->second.find_last_not_of(trang) - dau + 1);
}

int lay_so(const YeuCau& yc, const char* ten, int mac_dinh) {
    const std::string s = lay(yc, ten);
    if (s.empty()) {
        return mac_dinh;
    }
    char* het = nullptr;
    const long v = std::strtol(s.c_str(), &het, 10);
    return *het != '\0' || v < -1000000000L || v > 1000000000L ? -1 : static_cast<int>(v);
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

const char* thong_bao(KetQua k) {
    switch (k) {
        case KetQua::ThanhCong: return "Thành công.";
        case KetQua::KhongCoTaiLieu: return "Không có tài liệu mang mã này.";
        case KetQua::KhongCoPhieu: return "Không có phiếu mượn mang mã này.";
        case KetQua::TrungMa: return "Mã đã tồn tại.";
        case KetQua::DuLieuSai: return "Dữ liệu nhập không hợp lệ.";
        case KetQua::HetBan: return "Tài liệu đã hết bản trên kệ. Có thể đặt trước ở trang Hàng chờ.";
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

std::string json_phieu(const PhieuMuon& p) {
    return DoiTuong().chu("ma", p.ma_phieu).chu("tai_lieu", p.ma_tai_lieu).chu("thanh_vien", p.ma_thanh_vien)
        .so("muon", p.ngay_muon).so("han", p.han_tra).so("tra", p.ngay_tra).xong();
}

std::string json_tai_lieu(const TaiLieu& t) {
    return DoiTuong().chu("ma", t.ma).chu("ten", t.ten).chu("tac_gia", t.tac_gia).so("so_ban", t.so_ban)
        .so("con", t.so_ban_con).so("luot", t.luot_muon).xong();
}

std::string json_chu(const std::vector<std::string>& ds) {
    return mang(ds, [](const std::string& s) { return chuoi(s); });
}

// Hàm băm FNV-1a giống core/bang_bam.h, chỉ dùng để vẽ minh họa.
std::uint64_t fnv1a(const std::string& s) {
    std::uint64_t h = 14695981039346656037ull;
    for (const unsigned char c : s) {
        h ^= c;
        h *= 1099511628211ull;
    }
    return h;
}

TraLoi loi(int ma, const std::string& chu) {
    return {ma, "application/json; charset=utf-8", DoiTuong().chu("loi", chu).xong()};
}

constexpr std::size_t PHIEU_TOI_DA = 200;     // số dòng gửi cho trang web mỗi lần
constexpr std::size_t VE_DONG_TOI_DA = 20000;  // quá số tài liệu này thì không gửi dữ liệu vẽ đống

}  // namespace

Api::Api(std::string thu_muc, std::size_t so_gan_day)
    : thu_muc_(std::move(thu_muc)), so_gan_day_(so_gan_day), tv_(std::make_unique<ThuVien>(so_gan_day)) {}

std::string Api::nap_lai() {
    auto moi = std::make_unique<ThuVien>(so_gan_day_);
    const BaoCaoNap bc = nap_du_lieu(thu_muc_, *moi);
    tv_ = std::move(moi);
    chua_luu_ = false;
    if (!bc.co_du_lieu) {
        return "Chưa có dữ liệu trong \"" + thu_muc_ + "\", bắt đầu với thư viện rỗng.";
    }
    std::string s = "Đã nạp " + std::to_string(bc.tai_lieu) + " tài liệu, " + std::to_string(bc.phieu) +
                    " phiếu, " + std::to_string(bc.hang_cho) + " lượt chờ.";
    if (!bc.loi.empty()) {
        s += " Bỏ qua " + std::to_string(bc.loi.size()) + " dòng lỗi, dòng đầu: " + bc.loi[0];
    }
    return s;
}

std::string Api::tong_quan() const {
    const int hom_nay = bay_gio().ngay;
    const int tuan_toi = ngay::cong(hom_nay, 7);
    const auto qua_han = tv_->phieu_trong_khoang(0, ngay::cong(hom_nay, -1));
    const auto sap_den = tv_->phieu_trong_khoang(hom_nay, tuan_toi);
    std::size_t luot_cho = 0;
    tv_->duyet_hang_cho([&](const std::string&, const std::vector<std::string>& ds) { luot_cho += ds.size(); });
    return DoiTuong().so("hom_nay", hom_nay).so("tuan_toi", tuan_toi).so("so_ngay_muon", ThuVien::SO_NGAY_MUON)
        .so("tai_lieu", tv_->so_tai_lieu()).so("phieu", tv_->so_phieu()).so("chua_tra", tv_->so_phieu_chua_tra())
        .so("qua_han", qua_han.size()).so("sap_den", sap_den.size()).so("luot_cho", luot_cho)
        .dung("chua_luu", chua_luu_).xong();
}

std::string Api::tai_lieu(const std::string& ma) const {
    // Một lần tìm chỉ cỡ chục ns, nhỏ hơn độ mịn của đồng hồ, nên đo trung bình nhiều lần.
    const int lan = 2000;
    volatile const TaiLieu* giu = nullptr;
    const auto dau = DongHo::now();
    for (int i = 0; i < lan; ++i) {
        giu = tv_->tra_cuu(ma);
    }
    const double tg = micro_giay(dau) / lan;
    (void)giu;
    const TaiLieu* t = tv_->tra_cuu(ma);

    // Minh họa: gom các nút theo ô, quanh ô mà mã này rơi vào.
    const std::size_t so_o = tv_->so_o_tai_lieu();
    const std::uint64_t h = fnv1a(ma);
    const std::size_t o = static_cast<std::size_t>(h & (so_o - 1));
    const std::size_t rong = std::min<std::size_t>(5, so_o);
    const std::size_t o_dau = std::min(o >= 2 ? o - 2 : 0, so_o - rong);
    std::vector<std::vector<std::string>> cac_o(rong);
    tv_->duyet_tai_lieu([&](const TaiLieu& x) {
        const std::size_t i = static_cast<std::size_t>(fnv1a(x.ma) & (so_o - 1));
        if (i >= o_dau && i < o_dau + rong) {
            cac_o[i - o_dau].push_back(x.ma);
        }
    });
    char hex[24];
    std::snprintf(hex, sizeof(hex), "%016llx", static_cast<unsigned long long>(h));

    DoiTuong ra;
    ra.dung("co", t != nullptr).thuc("us", tg);
    if (t != nullptr) {
        std::vector<const PhieuMuon*> dang_muon;
        tv_->duyet_phieu([&](const PhieuMuon& p) {
            if (!p.da_tra() && p.ma_tai_lieu == ma) {
                dang_muon.push_back(&p);
            }
        });
        ra.tho("tai_lieu", json_tai_lieu(*t)).tho("cho", json_chu(tv_->hang_cho(ma)))
            .tho("dang_muon", mang(dang_muon, [](const PhieuMuon* p) { return json_phieu(*p); }));
    }
    ra.tho("minh_hoa", DoiTuong().chu("bam", hex).so("so_o", so_o).so("o", o).so("o_dau", o_dau)
                           .so("n", tv_->so_tai_lieu()).so("chuoi_dai_nhat", tv_->chuoi_dai_nhat_tai_lieu())
                           .tho("cac_o", mang(cac_o, json_chu)).xong());
    return ra.xong();
}

std::string Api::danh_sach(const YeuCau& yc) const {
    // Danh mục để chọn mã khi dùng web: duyệt hết rồi xếp theo mã. Không phải MC1.
    const std::string tim = lay(yc, "tim"), loc = lay(yc, "loc");
    const int trang = std::max(1, lay_so(yc, "trang", 1));
    const std::size_t moi_trang = 20;
    std::vector<const TaiLieu*> ds;
    std::vector<std::string> co_cho;
    if (loc == "co-cho") {
        tv_->duyet_hang_cho([&](const std::string& ma, const std::vector<std::string>&) { co_cho.push_back(ma); });
        std::sort(co_cho.begin(), co_cho.end());
    }
    tv_->duyet_tai_lieu([&](const TaiLieu& t) {
        if ((loc == "het-ban" && t.so_ban_con > 0) || (loc == "con-ban" && t.so_ban_con == 0) ||
            (loc == "co-cho" && !std::binary_search(co_cho.begin(), co_cho.end(), t.ma))) {
            return;
        }
        if (tim.empty() || t.ma.find(tim) != std::string::npos || t.ten.find(tim) != std::string::npos ||
            t.tac_gia.find(tim) != std::string::npos) {
            ds.push_back(&t);
        }
    });
    std::sort(ds.begin(), ds.end(), [](const TaiLieu* a, const TaiLieu* b) { return a->ma < b->ma; });
    const std::size_t tong = ds.size();
    const std::size_t so_trang = std::max<std::size_t>(1, (tong + moi_trang - 1) / moi_trang);
    const std::size_t tr = std::min(static_cast<std::size_t>(trang), so_trang);
    const std::vector<const TaiLieu*> mot_trang(
        ds.begin() + static_cast<std::ptrdiff_t>((tr - 1) * moi_trang),
        ds.begin() + static_cast<std::ptrdiff_t>(std::min(tong, tr * moi_trang)));
    return DoiTuong().so("tong", tong).so("trang", tr).so("so_trang", so_trang)
        .tho("ds", mang(mot_trang, [](const TaiLieu* t) { return json_tai_lieu(*t); })).xong();
}

std::string Api::han_tra(const YeuCau& yc) const {
    const int tu = lay_so(yc, "tu", 0), den = lay_so(yc, "den", 0);
    if ((tu != 0 && !ngay::hop_le(tu)) || !ngay::hop_le(den)) {
        return DoiTuong().chu("loi", "Ngày không hợp lệ.").xong();
    }
    if (tu > den) {
        return DoiTuong().chu("loi", "Ngày bắt đầu phải trước hoặc bằng ngày kết thúc.").xong();
    }
    const auto dau = DongHo::now();
    const auto ds = tv_->phieu_trong_khoang(tu, den);
    const double tg = micro_giay(dau);

    // Minh họa: lặp lại vòng tìm nhị phân của DanhMucHanTra::can_duoi({tu, ""}) trên cùng mảng.
    const auto ca_mang = tv_->phieu_trong_khoang(0, 99999999);
    std::string buoc = "[";
    std::size_t trai = 0, phai = ca_mang.size();
    while (trai < phai) {
        const std::size_t giua = trai + (phai - trai) / 2;
        const bool sang_phai = ca_mang[giua]->han_tra < tu;
        buoc += (buoc.size() > 1 ? "," : "") +
                DoiTuong().so("trai", trai).so("phai", phai).so("giua", giua).so("han", ca_mang[giua]->han_tra)
                    .dung("sang_phai", sang_phai).xong();
        if (sang_phai) {
            trai = giua + 1;
        } else {
            phai = giua;
        }
    }
    const std::vector<const PhieuMuon*> gui(
        ds.begin(), ds.begin() + static_cast<std::ptrdiff_t>(std::min(ds.size(), PHIEU_TOI_DA)));
    return DoiTuong().so("tong", ds.size()).thuc("us", tg).so("hom_nay", bay_gio().ngay)
        .tho("ds", mang(gui, [](const PhieuMuon* p) { return json_phieu(*p); }))
        .tho("minh_hoa", DoiTuong().so("n", ca_mang.size()).so("dau", trai).so("cuoi", trai + ds.size())
                             .tho("buoc", buoc + "]").xong())
        .xong();
}

std::string Api::phieu_dang_muon(const std::string& thanh_vien) const {
    std::vector<const PhieuMuon*> ds;
    for (const PhieuMuon* p : tv_->phieu_trong_khoang(0, 99999999)) {
        if (p->ma_thanh_vien == thanh_vien) {
            ds.push_back(p);
        }
    }
    return DoiTuong().so("hom_nay", bay_gio().ngay)
        .tho("ds", mang(ds, [](const PhieuMuon* p) { return json_phieu(*p); })).xong();
}

std::string Api::cac_hang_cho() const {
    std::vector<std::pair<std::string, std::vector<std::string>>> ds;
    tv_->duyet_hang_cho([&](const std::string& ma, const std::vector<std::string>& cho) { ds.push_back({ma, cho}); });
    std::sort(ds.begin(), ds.end());
    return DoiTuong().tho("ds", mang(ds, [&](const std::pair<std::string, std::vector<std::string>>& x) {
        return DoiTuong().tho("tai_lieu", json_tai_lieu(*tv_->tra_cuu(x.first))).tho("cho", json_chu(x.second)).xong();
    })).xong();
}

std::string Api::gan_day() const {
    const auto dau = DongHo::now();
    const auto ds = tv_->gan_day(tv_->suc_chua_gan_day());
    const double tg = micro_giay(dau);
    return DoiTuong().so("n", tv_->suc_chua_gan_day()).thuc("us", tg).tho("ds", mang(ds, [&](const MucGanDay& m) {
        const TaiLieu* t = tv_->tra_cuu(m.ma_tai_lieu);
        return DoiTuong().chu("ma", m.ma_tai_lieu).chu("ten", t != nullptr ? t->ten : "")
            .chu("viec", m.thao_tac == ThaoTac::Muon ? "Mượn" : "Trả").so("giay", m.thoi_diem).xong();
    })).xong();
}

std::string Api::quan_tam(const YeuCau& yc) const {
    const int k = lay_so(yc, "k", 10);
    if (k < 1 || k > 100) {
        return DoiTuong().chu("loi", "K phải là số nguyên từ 1 đến 100.").xong();
    }
    const auto dau = DongHo::now();
    const auto ds = tv_->quan_tam_nhat(static_cast<std::size_t>(k));
    const double tg = micro_giay(dau);
    DoiTuong ra;
    ra.thuc("us", tg).so("n", tv_->so_tai_lieu()).tho("ds", mang(ds, [&](const MucQuanTam& m) {
        return json_tai_lieu(*tv_->tra_cuu(m.ma_tai_lieu));
    }));
    // Minh họa: gửi dãy (mã, lượt) đúng thứ tự duyệt để trang web dựng lại đống từng bước.
    if (lay(yc, "ve") == "1" && tv_->so_tai_lieu() <= VE_DONG_TOI_DA) {
        std::string day = "[";
        tv_->duyet_tai_lieu([&](const TaiLieu& t) {
            if (t.luot_muon > 0) {
                day += (day.size() > 1 ? ",[" : "[") + chuoi(t.ma) + "," + std::to_string(t.luot_muon) + "]";
            }
        });
        ra.tho("day", day + "]");
    }
    return ra.xong();
}

// So cách của nhóm với quét tuyến tính, ngay trên dữ liệu đang chạy.
std::string Api::do_truc_tiep() const {
    std::vector<const TaiLieu*> tl;
    std::vector<const PhieuMuon*> ph;
    tv_->duyet_tai_lieu([&](const TaiLieu& t) { tl.push_back(&t); });
    tv_->duyet_phieu([&](const PhieuMuon& p) { ph.push_back(&p); });
    if (tl.empty()) {
        return DoiTuong().chu("loi", "Chưa có tài liệu nào để đo.").xong();
    }
    std::size_t sai = 0;
    const std::size_t so_hoi = 200;
    std::vector<std::string> hoi;
    for (std::size_t i = 0; i < so_hoi; ++i) {
        hoi.push_back(tl[i * 7919 % tl.size()]->ma);
    }
    std::vector<const TaiLieu*> a, b;
    const int lap = 50;
    a.reserve(so_hoi * lap);
    auto dau = DongHo::now();
    for (int l = 0; l < lap; ++l) {
        for (const std::string& m : hoi) {
            a.push_back(tv_->tra_cuu(m));
        }
    }
    const double bam = micro_giay(dau) / static_cast<double>(so_hoi * lap);
    b.reserve(so_hoi);
    dau = DongHo::now();
    for (const std::string& m : hoi) {
        b.push_back(*std::find_if(tl.begin(), tl.end(), [&](const TaiLieu* t) { return t->ma == m; }));
    }
    const double quet = micro_giay(dau) / static_cast<double>(so_hoi);
    for (std::size_t i = 0; i < so_hoi; ++i) {
        sai += a[i] != b[i] ? 1u : 0u;
    }

    // MC2: 60 khoảng 7 ngày rải trong năm.
    double nhom = 0, tuyen_tinh = 0;
    std::size_t tong_phieu = 0;
    const int so_khoang = 60;
    for (int i = 0; i < so_khoang; ++i) {
        const int tu = ngay::cong(bay_gio().ngay, -6 * i), den = ngay::cong(tu, 6);
        dau = DongHo::now();
        const auto x = tv_->phieu_trong_khoang(tu, den);
        nhom += micro_giay(dau);
        dau = DongHo::now();
        std::vector<const PhieuMuon*> y;
        for (const PhieuMuon* p : ph) {
            if (!p->da_tra() && p->han_tra >= tu && p->han_tra <= den) {
                y.push_back(p);
            }
        }
        std::sort(y.begin(), y.end(), [](const PhieuMuon* p, const PhieuMuon* q) {
            return p->han_tra != q->han_tra ? p->han_tra < q->han_tra : p->ma_phieu < q->ma_phieu;
        });
        tuyen_tinh += micro_giay(dau);
        sai += x != y ? 1u : 0u;
        tong_phieu += x.size();
    }
    return DoiTuong().so("n", tl.size()).so("phieu", ph.size()).thuc("mc1", bam).thuc("mc1_quet", quet)
        .thuc("mc2", nhom / so_khoang).thuc("mc2_quet", tuyen_tinh / so_khoang)
        .thuc("mc2_tb", static_cast<double>(tong_phieu) / so_khoang).so("sai", sai).xong();
}

std::string Api::thay_doi(const std::string& viec, const YeuCau& yc) {
    const std::string ma = lay(yc, "ma"), thanh_vien = lay(yc, "thanh_vien");
    for (const auto& cap : yc.tham_so) {
        if (cap.second.size() > 300) {
            return DoiTuong().dung("ok", false).chu("tin", "Nội dung nhập quá dài.").xong();
        }
    }
    DoiTuong ra;
    KetQua k = KetQua::DuLieuSai;
    PhieuMuon p;
    const auto dau = DongHo::now();
    if (viec == "muon") {
        k = tv_->muon(ma, thanh_vien, bay_gio(), &p);
    } else if (viec == "tra") {
        k = tv_->tra(ma, bay_gio(), &p);
    } else if (viec == "gia-han") {
        k = tv_->gia_han(ma, lay_so(yc, "so_ngay", 7), bay_gio().ngay);
    } else if (viec == "dat-truoc") {
        k = tv_->dat_truoc(ma, thanh_vien);
    } else if (viec == "huy-dat-truoc") {
        k = tv_->huy_dat_truoc(ma, thanh_vien);
    } else if (viec == "them-tai-lieu") {
        TaiLieu t;
        t.ma = ma;
        t.ten = lay(yc, "ten");
        t.tac_gia = lay(yc, "tac_gia");
        t.so_ban = lay_so(yc, "so_ban", 1);
        k = tv_->them_tai_lieu(t);
    }
    ra.thuc("us", micro_giay(dau)).dung("ok", k == KetQua::ThanhCong).chu("tin", thong_bao(k));
    if (k == KetQua::ThanhCong) {
        chua_luu_ = true;
        if (viec == "tra" || viec == "gia-han") {
            ra.tho("phieu", json_phieu(*tv_->tra_cuu_phieu(ma)));
        }
        if (!p.ma_phieu.empty()) {
            ra.tho(viec == "tra" ? "trao_tiep" : "phieu", json_phieu(p));
        }
        if (viec == "dat-truoc") {
            ra.so("vi_tri", tv_->hang_cho(ma).size());
        }
    }
    return ra.xong();
}

TraLoi Api::xu_ly(const YeuCau& yc) {
    const std::string goc = "/api/";
    const std::string viec = yc.duong_dan.compare(0, goc.size(), goc) == 0 ? yc.duong_dan.substr(goc.size()) : "";
    TraLoi t;
    if (yc.phuong_thuc == "GET") {
        if (viec == "tong-quan") t.noi_dung = tong_quan();
        else if (viec == "tai-lieu") t.noi_dung = tai_lieu(lay(yc, "ma"));
        else if (viec == "danh-sach") t.noi_dung = danh_sach(yc);
        else if (viec == "han-tra") t.noi_dung = han_tra(yc);
        else if (viec == "phieu-dang-muon") t.noi_dung = phieu_dang_muon(lay(yc, "thanh_vien"));
        else if (viec == "hang-cho") t.noi_dung = cac_hang_cho();
        else if (viec == "gan-day") t.noi_dung = gan_day();
        else if (viec == "quan-tam") t.noi_dung = quan_tam(yc);
        else if (viec == "do") t.noi_dung = do_truc_tiep();
        else return loi(404, "Không có đường dẫn này.");
        return t;
    }
    if (yc.phuong_thuc != "POST" || !yc.tu_trang_web) {
        return loi(403, "Yêu cầu không được phép.");
    }
    if (viec == "luu") {
        const bool ok = luu_du_lieu(thu_muc_, *tv_);
        chua_luu_ = chua_luu_ && !ok;
        t.noi_dung = DoiTuong().dung("ok", ok).chu("tin", ok ? "Đã lưu dữ liệu ra file CSV." : "Lưu thất bại.").xong();
    } else if (viec == "nap-lai") {
        t.noi_dung = DoiTuong().dung("ok", true).chu("tin", nap_lai()).xong();
    } else if (viec == "muon" || viec == "tra" || viec == "gia-han" || viec == "dat-truoc" ||
               viec == "huy-dat-truoc" || viec == "them-tai-lieu") {
        t.noi_dung = thay_doi(viec, yc);
    } else {
        return loi(404, "Không có đường dẫn này.");
    }
    return t;
}
