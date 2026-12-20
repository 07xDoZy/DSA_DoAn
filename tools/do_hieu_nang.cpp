// TV1: đo hiệu năng MC1, MC2 và bước nạp dữ liệu ở hai mốc quy mô (Mục 5.3).
// Mỗi phép đo so sánh cách làm của nhóm với cách quét tuyến tính (naive),
// và kiểm tra hai cách cho CÙNG kết quả trước khi tin vào thời gian.
// Hãy chạy bản Release: do_hieu_nang [mốc 1] [mốc 2] ...   (mặc định 10000 100000)
#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <string>
#include <vector>

#include "core/thu_vien.h"
#include "tools/du_lieu_gia.h"

namespace {

using DongHo = std::chrono::steady_clock;

double ms_tu(DongHo::time_point bat_dau) {
    return std::chrono::duration<double, std::milli>(DongHo::now() - bat_dau).count();
}

void do_mot_moc(std::size_t n) {
    std::printf("\n## Mốc n = %zu tài liệu, %zu phiếu\n\n", n, 2 * n);
    const DuLieuGia d = sinh_du_lieu_gia(n, 2 * n, 2026);
    std::mt19937 ngau_nhien(7);

    // ---- Nạp hàng loạt ----
    auto t = DongHo::now();
    ThuVien tv;
    for (const TaiLieu& x : d.tai_lieu) tv.them_tai_lieu(x);
    for (const PhieuMuon& p : d.phieu) tv.nap_phieu(p);
    tv.hoan_tat_nap();
    const double ms_nap = ms_tu(t);

    std::vector<MucHanTra> chua_tra;
    for (const PhieuMuon& p : d.phieu) {
        if (!p.da_tra() && tv.tra_cuu_phieu(p.ma_phieu) != nullptr) chua_tra.push_back({p.han_tra, p.ma_phieu});
    }
    std::vector<MucHanTra> ban_sao = chua_tra;
    t = DongHo::now();
    sap_xep_tron(ban_sao);
    const double ms_tron = ms_tu(t);
    t = DongHo::now();
    DanhMucHanTra tung_cai;
    for (const MucHanTra& m : chua_tra) tung_cai.them(m);
    const double ms_tung_cai = ms_tu(t);

    std::printf("| Nạp dữ liệu | Thời gian |\n|---|---|\n");
    std::printf("| Nạp toàn bộ vào ThuVien (%zu phiếu chưa trả) | %.1f ms |\n", tv.so_phieu_chua_tra(), ms_nap);
    std::printf("| Chỉ sắp xếp trộn %zu phiếu chưa trả | %.1f ms |\n", chua_tra.size(), ms_tron);
    std::printf("| Naive: chèn từng phiếu vào mảng sắp | %.1f ms |\n\n", ms_tung_cai);

    // ---- MC1: tra cứu theo mã ----
    std::vector<std::string> khoa;
    for (int i = 0; i < 200000; ++i) {
        const std::size_t j = ngau_nhien() % (n + n / 10);  // ~9% mã không tồn tại
        char ma[24];
        std::snprintf(ma, sizeof(ma), "TL%06zu", j + 1);
        khoa.push_back(ma);
    }
    std::size_t tim_thay = 0;
    t = DongHo::now();
    for (const std::string& k : khoa) tim_thay += tv.tra_cuu(k) != nullptr;
    const double ns_bam = ms_tu(t) * 1e6 / static_cast<double>(khoa.size());

    const std::size_t so_tim_quet = 2000;
    std::size_t tim_thay_quet = 0, tim_thay_bam_dau = 0;
    t = DongHo::now();
    for (std::size_t i = 0; i < so_tim_quet; ++i) {
        for (const TaiLieu& x : d.tai_lieu) {
            if (x.ma == khoa[i]) { ++tim_thay_quet; break; }
        }
    }
    const double ns_quet = ms_tu(t) * 1e6 / static_cast<double>(so_tim_quet);
    for (std::size_t i = 0; i < so_tim_quet; ++i) tim_thay_bam_dau += tv.tra_cuu(khoa[i]) != nullptr;

    // ---- MC2: phiếu chưa trả theo khoảng [tu, den] ----
    // Naive: quét mọi phiếu chưa trả, lọc theo khoảng rồi sắp xếp kết quả.
    std::vector<const PhieuMuon*> chua_tra_phieu;
    for (const MucHanTra& m : chua_tra) chua_tra_phieu.push_back(tv.tra_cuu_phieu(m.ma_phieu));
    auto truoc = [](const PhieuMuon* a, const PhieuMuon* b) {
        return a->han_tra != b->han_tra ? a->han_tra < b->han_tra : a->ma_phieu < b->ma_phieu;
    };
    const std::size_t so_truy_van = 2000;
    double us_mang[2], us_quet[2], tb_phieu[2];
    std::size_t sai_khac = 0;
    const int do_rong[2] = {1, 7};
    for (int w = 0; w < 2; ++w) {
        std::vector<std::pair<int, int>> khoang;
        for (std::size_t i = 0; i < so_truy_van; ++i) {
            const int tu = ngay::cong(20260101, static_cast<int>(ngau_nhien() % 345));
            khoang.push_back({tu, ngay::cong(tu, do_rong[w] - 1)});
        }
        std::size_t tong_mang = 0;
        t = DongHo::now();
        for (const auto& k : khoang) tong_mang += tv.phieu_trong_khoang(k.first, k.second).size();
        us_mang[w] = ms_tu(t) * 1e3 / static_cast<double>(so_truy_van);
        std::vector<std::vector<const PhieuMuon*>> ket_quet;
        t = DongHo::now();
        for (const auto& k : khoang) {
            std::vector<const PhieuMuon*> kq;
            for (const PhieuMuon* p : chua_tra_phieu) {
                if (p->han_tra >= k.first && p->han_tra <= k.second) kq.push_back(p);
            }
            std::sort(kq.begin(), kq.end(), truoc);
            if (ket_quet.size() < 50) ket_quet.push_back(kq);
        }
        us_quet[w] = ms_tu(t) * 1e3 / static_cast<double>(so_truy_van);
        tb_phieu[w] = static_cast<double>(tong_mang) / static_cast<double>(so_truy_van);
        for (std::size_t i = 0; i < ket_quet.size(); ++i) {  // hai cách phải ra cùng danh sách
            sai_khac += tv.phieu_trong_khoang(khoang[i].first, khoang[i].second) != ket_quet[i];
        }
    }

    std::printf("| Truy vấn | Cách của nhóm | Naive (quét tuyến tính) | Nhanh hơn |\n|---|---|---|---|\n");
    std::printf("| MC1: tìm 1 tài liệu theo mã | %.0f ns | %.0f ns | %.0f lần |\n", ns_bam, ns_quet, ns_quet / ns_bam);
    for (int w = 0; w < 2; ++w) {
        std::printf("| MC2: hạn trả trong %d ngày (TB %.0f phiếu) | %.1f µs | %.1f µs | %.0f lần |\n", do_rong[w],
                    tb_phieu[w], us_mang[w], us_quet[w], us_quet[w] / us_mang[w]);
    }
    std::printf("\n");
    std::printf("Kiểm tra: MC1 tìm thấy %zu/%zu mã (quét: %zu, băm: %zu trên %zu mã đầu); "
                "MC2: %zu chỗ sai khác giữa hai cách trên 100 truy vấn.\n",
                tim_thay, khoa.size(), tim_thay_quet, tim_thay_bam_dau, so_tim_quet, sai_khac);
}

}  // namespace

int main(int argc, char* argv[]) {
#ifndef NDEBUG
    std::printf("CẢNH BÁO: đang chạy bản Debug, số đo không đại diện. Hãy biên dịch Release.\n");
#endif
    std::vector<std::size_t> moc;
    for (int i = 1; i < argc; ++i) moc.push_back(std::strtoul(argv[i], nullptr, 10));
    if (moc.empty()) moc = {10000, 100000};
    std::printf("# Kết quả đo hiệu năng\n");
    for (std::size_t n : moc) do_mot_moc(n);
    return 0;
}
