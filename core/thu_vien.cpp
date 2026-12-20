#include "core/thu_vien.h"

#include <cctype>
#include <cstdio>
#include <utility>

ThuVien::ThuVien(std::size_t so_tai_lieu_gan_day) : gan_day_(so_tai_lieu_gan_day) {}

KetQua ThuVien::them_tai_lieu(TaiLieu tl) {
    if (tl.ma.empty() || tl.so_ban < 1) {
        return KetQua::DuLieuSai;
    }
    tl.so_ban_con = tl.so_ban;
    tl.luot_muon = 0;
    const std::string ma = tl.ma;
    return tai_lieu_.them(ma, std::move(tl)) != nullptr ? KetQua::ThanhCong : KetQua::TrungMa;
}

KetQua ThuVien::nap_phieu(const PhieuMuon& p) {
    TaiLieu* tl = tai_lieu_.tim(p.ma_tai_lieu);
    if (tl == nullptr) {
        return KetQua::KhongCoTaiLieu;
    }
    const bool ngay_dung = ngay::hop_le(p.ngay_muon) && ngay::hop_le(p.han_tra) &&
                           p.han_tra >= p.ngay_muon &&
                           (!p.da_tra() || (ngay::hop_le(p.ngay_tra) && p.ngay_tra >= p.ngay_muon));
    if (p.ma_phieu.empty() || p.ma_thanh_vien.empty() || !ngay_dung) {
        return KetQua::DuLieuSai;
    }
    if (!p.da_tra() && tl->so_ban_con == 0) {
        return KetQua::HetBan;  // nhiều phiếu chưa trả hơn số bản
    }
    if (phieu_.them(p.ma_phieu, p) == nullptr) {
        return KetQua::TrungMa;
    }
    ++tl->luot_muon;
    if (!p.da_tra()) {
        --tl->so_ban_con;
        cho_nap_.push_back({p.han_tra, p.ma_phieu});
    }
    // Ghi nhớ số lớn nhất trong mã "P0000123" để mã mới không trùng.
    long long so = 0;
    bool toan_so = p.ma_phieu.size() > 1 && p.ma_phieu.size() < 18;
    for (std::size_t i = 1; toan_so && i < p.ma_phieu.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(p.ma_phieu[i]);
        toan_so = std::isdigit(c) != 0;
        so = so * 10 + (c - '0');
    }
    if (toan_so && so > dem_phieu_) {
        dem_phieu_ = so;
    }
    return KetQua::ThanhCong;
}

KetQua ThuVien::nap_hang_cho(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien) {
    if (tai_lieu_.tim(ma_tai_lieu) == nullptr) {
        return KetQua::KhongCoTaiLieu;
    }
    if (ma_thanh_vien.empty()) {
        return KetQua::DuLieuSai;
    }
    return hang_cho_.dat_truoc(ma_tai_lieu, ma_thanh_vien) == KetQuaDatTruoc::ThanhCong
               ? KetQua::ThanhCong
               : KetQua::DaTrongHangCho;
}

void ThuVien::hoan_tat_nap() {
    han_tra_.nap(std::move(cho_nap_));
    cho_nap_.clear();
}

const TaiLieu* ThuVien::tra_cuu(const std::string& ma) const { return tai_lieu_.tim(ma); }

const PhieuMuon* ThuVien::tra_cuu_phieu(const std::string& ma) const { return phieu_.tim(ma); }

std::vector<const PhieuMuon*> ThuVien::phieu_trong_khoang(int tu, int den) const {
    std::vector<const PhieuMuon*> kq;
    for (const MucHanTra& m : han_tra_.trong_khoang(tu, den)) {
        kq.push_back(phieu_.tim(m.ma_phieu));
    }
    return kq;
}

std::string ThuVien::tao_ma_phieu() {
    char chu[24];
    do {
        std::snprintf(chu, sizeof(chu), "P%07lld", ++dem_phieu_);
    } while (phieu_.tim(chu) != nullptr);
    return chu;
}

void ThuVien::cho_muon(TaiLieu& tl, const std::string& ma_thanh_vien, LucNay luc, PhieuMuon* ra) {
    PhieuMuon p;
    p.ma_phieu = tao_ma_phieu();
    p.ma_tai_lieu = tl.ma;
    p.ma_thanh_vien = ma_thanh_vien;
    p.ngay_muon = luc.ngay;
    p.han_tra = ngay::cong(luc.ngay, SO_NGAY_MUON);
    han_tra_.them({p.han_tra, p.ma_phieu});
    --tl.so_ban_con;
    ++tl.luot_muon;
    gan_day_.ghi_nhan(tl.ma, ThaoTac::Muon, luc.giay);
    if (ra != nullptr) {
        *ra = p;
    }
    const std::string ma = p.ma_phieu;
    phieu_.them(ma, std::move(p));
}

KetQua ThuVien::muon(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien, LucNay luc,
                     PhieuMuon* phieu_moi) {
    TaiLieu* tl = tai_lieu_.tim(ma_tai_lieu);
    if (tl == nullptr) {
        return KetQua::KhongCoTaiLieu;
    }
    if (ma_thanh_vien.empty() || !ngay::hop_le(luc.ngay)) {
        return KetQua::DuLieuSai;
    }
    if (tl->so_ban_con == 0) {
        return KetQua::HetBan;
    }
    cho_muon(*tl, ma_thanh_vien, luc, phieu_moi);
    return KetQua::ThanhCong;
}

KetQua ThuVien::tra(const std::string& ma_phieu, LucNay luc, PhieuMuon* phieu_trao_tiep) {
    PhieuMuon* p = phieu_.tim(ma_phieu);
    if (p == nullptr) {
        return KetQua::KhongCoPhieu;
    }
    if (p->da_tra()) {
        return KetQua::PhieuDaTra;
    }
    if (!ngay::hop_le(luc.ngay) || luc.ngay < p->ngay_muon) {
        return KetQua::DuLieuSai;
    }
    TaiLieu* tl = tai_lieu_.tim(p->ma_tai_lieu);
    p->ngay_tra = luc.ngay;
    han_tra_.xoa({p->han_tra, p->ma_phieu});
    ++tl->so_ban_con;
    gan_day_.ghi_nhan(tl->ma, ThaoTac::Tra, luc.giay);

    // Có người chờ: bản vừa trả chuyển ngay cho người đầu hàng.
    std::string nguoi_tiep;
    if (hang_cho_.tra_ve_nguoi_dau(tl->ma, nguoi_tiep)) {
        cho_muon(*tl, nguoi_tiep, luc, phieu_trao_tiep);
    }
    return KetQua::ThanhCong;
}

KetQua ThuVien::gia_han(const std::string& ma_phieu, int so_ngay, int hom_nay) {
    PhieuMuon* p = phieu_.tim(ma_phieu);
    if (p == nullptr) {
        return KetQua::KhongCoPhieu;
    }
    if (p->da_tra()) {
        return KetQua::PhieuDaTra;
    }
    if (so_ngay < 1 || so_ngay > 30 || !ngay::hop_le(hom_nay)) {
        return KetQua::DuLieuSai;
    }
    if (hom_nay > p->han_tra) {
        return KetQua::QuaHan;
    }
    if (hang_cho_.co_nguoi_cho(p->ma_tai_lieu)) {
        return KetQua::CoNguoiCho;
    }
    // Đổi khóa của MC2: gỡ ra rồi chèn lại đúng chỗ mới.
    han_tra_.xoa({p->han_tra, p->ma_phieu});
    p->han_tra = ngay::cong(p->han_tra, so_ngay);
    han_tra_.them({p->han_tra, p->ma_phieu});
    return KetQua::ThanhCong;
}

KetQua ThuVien::dat_truoc(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien) {
    const TaiLieu* tl = tai_lieu_.tim(ma_tai_lieu);
    if (tl == nullptr) {
        return KetQua::KhongCoTaiLieu;
    }
    if (ma_thanh_vien.empty()) {
        return KetQua::DuLieuSai;
    }
    if (tl->so_ban_con > 0) {
        return KetQua::ConBan;
    }
    // Đang giữ một bản của tài liệu này thì không được xếp hàng chờ chính nó.
    // Chỉ quét khi tài liệu đã hết bản, nên hiếm khi chạy; chi phí O(số phiếu) mỗi lần.
    // Nếu sau này thao tác này thành điểm nóng, thêm chỉ mục "tài liệu -> phiếu đang mượn".
    bool dang_muon = false;
    phieu_.duyet([&](const std::string&, const PhieuMuon& p) {
        if (!p.da_tra() && p.ma_tai_lieu == ma_tai_lieu && p.ma_thanh_vien == ma_thanh_vien) {
            dang_muon = true;
        }
    });
    if (dang_muon) {
        return KetQua::DangMuon;
    }
    return hang_cho_.dat_truoc(ma_tai_lieu, ma_thanh_vien) == KetQuaDatTruoc::ThanhCong
               ? KetQua::ThanhCong
               : KetQua::DaTrongHangCho;
}

KetQua ThuVien::huy_dat_truoc(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien) {
    if (!hang_cho_.huy_dat_truoc(ma_tai_lieu, ma_thanh_vien)) {
        return tai_lieu_.tim(ma_tai_lieu) == nullptr ? KetQua::KhongCoTaiLieu
                                                     : KetQua::KhongTrongHangCho;
    }
    return KetQua::ThanhCong;
}

std::vector<std::string> ThuVien::hang_cho(const std::string& ma_tai_lieu) const {
    std::vector<std::string> ds;
    if (!hang_cho_.co_nguoi_cho(ma_tai_lieu)) {
        return ds;
    }
    // HangCho chưa có hàm lấy riêng một tài liệu nên lọc từ danh sách chung:
    // O(tổng số lượt chờ), chỉ dùng khi hiển thị.
    for (const auto& cap : hang_cho_.xuat_tat_ca()) {
        if (cap.first == ma_tai_lieu) {
            ds.push_back(cap.second);
        }
    }
    return ds;
}

std::vector<MucQuanTam> ThuVien::quan_tam_nhat(std::size_t k) const {
    BoChonTopK chon(k);
    tai_lieu_.duyet([&](const std::string& ma, const TaiLieu& t) {
        if (t.luot_muon > 0) {
            chon.xet(ma, t.luot_muon);
        }
    });
    return chon.ket_qua();
}
