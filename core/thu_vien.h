// Điểm ghép (TV4): giữ mọi cấu trúc và giữ chúng đồng bộ với nhau.
// Tầng giao diện và tầng lưu trữ chỉ làm việc qua lớp này.
//
//   tai_lieu_  (MC1, bảng băm)   mã tài liệu -> bản ghi, kèm số bản còn và lượt mượn (YC5)
//   phieu_     (bảng băm)        mã phiếu -> phiếu, để trả/gia hạn theo mã phiếu
//   han_tra_   (MC2, mảng sắp)   phiếu chưa trả theo (hạn trả, mã phiếu)
//   hang_cho_  (YC3)             hàng chờ của mọi tài liệu, lớp HangCho tự tra theo mã
//   gan_day_   (YC4)             N tài liệu vừa mượn/trả
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "core/ban_ghi.h"
#include "core/bang_bam.h"
#include "core/gan_day.h"
#include "core/hang_cho.h"
#include "core/han_tra.h"
#include "core/quan_tam.h"

enum class KetQua {
    ThanhCong,
    KhongCoTaiLieu,
    KhongCoPhieu,
    TrungMa,
    DuLieuSai,
    HetBan,           // mượn khi không còn bản trên kệ
    ConBan,           // đặt trước khi vẫn còn bản: hãy mượn luôn
    PhieuDaTra,
    DaTrongHangCho,
    KhongTrongHangCho,
    CoNguoiCho,       // không cho gia hạn vì có người đang chờ
    QuaHan,           // không cho gia hạn phiếu đã quá hạn
    DangMuon,         // đặt trước tài liệu mà chính người đó đang mượn
};

// Thời điểm của một thao tác, do tầng giao diện đưa vào.
struct LucNay {
    int ngay;          // yyyymmdd, dùng cho hạn trả
    long long giay;    // mốc giây, dùng cho YC4
};

class ThuVien {
public:
    static constexpr int SO_NGAY_MUON = 14;

    explicit ThuVien(std::size_t so_tai_lieu_gan_day = 20);

    // ----- Nạp dữ liệu: tầng lưu trữ gọi lúc khởi động -----
    KetQua them_tai_lieu(TaiLieu tl);
    KetQua nap_phieu(const PhieuMuon& p);
    KetQua nap_hang_cho(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien);
    void hoan_tat_nap();  // sắp xếp các phiếu chưa trả một lần cho MC2

    // ----- MC1: tra cứu theo mã -----
    const TaiLieu* tra_cuu(const std::string& ma_tai_lieu) const;
    const PhieuMuon* tra_cuu_phieu(const std::string& ma_phieu) const;

    // ----- MC2: phiếu chưa trả có hạn trả trong [tu, den], theo thứ tự -----
    // Trả con trỏ thay vì bản sao: m phiếu mỗi lần hỏi, chép cả phiếu tốn hơn phần tìm.
    // Con trỏ còn đúng đến lần thay đổi dữ liệu kế tiếp.
    std::vector<const PhieuMuon*> phieu_trong_khoang(int tu, int den) const;

    // ----- Mượn, trả, gia hạn -----
    KetQua muon(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien, LucNay luc,
                PhieuMuon* phieu_moi = nullptr);
    // Nếu tài liệu có người chờ, người đầu hàng được mượn ngay và phieu_trao_tiep được điền.
    KetQua tra(const std::string& ma_phieu, LucNay luc, PhieuMuon* phieu_trao_tiep = nullptr);
    KetQua gia_han(const std::string& ma_phieu, int so_ngay, int hom_nay);

    // ----- YC3: đặt trước -----
    KetQua dat_truoc(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien);
    KetQua huy_dat_truoc(const std::string& ma_tai_lieu, const std::string& ma_thanh_vien);
    std::vector<std::string> hang_cho(const std::string& ma_tai_lieu) const;

    // ----- YC4, YC5 -----
    std::vector<MucGanDay> gan_day(std::size_t k) const { return gan_day_.lay(k); }
    std::size_t suc_chua_gan_day() const { return gan_day_.suc_chua(); }
    std::vector<MucQuanTam> quan_tam_nhat(std::size_t k) const;

    // ----- Cho tầng lưu trữ ghi ra -----
    template <class F>
    void duyet_tai_lieu(F f) const {
        tai_lieu_.duyet([&](const std::string&, const TaiLieu& t) { f(t); });
    }
    template <class F>
    void duyet_phieu(F f) const {
        phieu_.duyet([&](const std::string&, const PhieuMuon& p) { f(p); });
    }
    template <class F>
    void duyet_hang_cho(F f) const {
        // xuat_tat_ca() trả các cặp của cùng một tài liệu nằm liền nhau, đúng thứ tự hàng.
        const auto cap = hang_cho_.xuat_tat_ca();
        for (std::size_t i = 0; i < cap.size();) {
            const std::string& ma = cap[i].first;
            std::vector<std::string> ds;
            for (; i < cap.size() && cap[i].first == ma; ++i) {
                ds.push_back(cap[i].second);
            }
            f(ma, ds);
        }
    }

    std::size_t so_tai_lieu() const { return tai_lieu_.so_luong(); }
    std::size_t so_phieu() const { return phieu_.so_luong(); }
    std::size_t so_phieu_chua_tra() const { return han_tra_.so_luong() + cho_nap_.size(); }

    // Số liệu về bảng băm tài liệu, để giao diện web minh họa MC1.
    std::size_t so_o_tai_lieu() const { return tai_lieu_.so_o(); }
    std::size_t chuoi_dai_nhat_tai_lieu() const { return tai_lieu_.chuoi_dai_nhat(); }

private:
    std::string tao_ma_phieu();
    void cho_muon(TaiLieu& tl, const std::string& ma_thanh_vien, LucNay luc, PhieuMuon* ra);

    BangBam<TaiLieu> tai_lieu_;
    BangBam<PhieuMuon> phieu_;
    HangCho hang_cho_;
    DanhMucHanTra han_tra_;
    std::vector<MucHanTra> cho_nap_;  // phiếu chưa trả đọc từ file, chờ hoan_tat_nap()
    DanhSachGanDay gan_day_;
    long long dem_phieu_ = 0;
};
