// TV1: sinh dữ liệu giả lập dùng chung cho công cụ sinh file và công cụ đo hiệu năng.
// Cùng hạt giống (seed) thì cùng dữ liệu, để kết quả đo lặp lại được.
#pragma once

#include <cstdio>
#include <random>
#include <string>
#include <vector>

#include "core/ban_ghi.h"

struct DuLieuGia {
    std::vector<TaiLieu> tai_lieu;
    std::vector<PhieuMuon> phieu;
};

// Khoảng một nửa số phiếu còn đang mượn, không vượt số bản của mỗi tài liệu.
inline DuLieuGia sinh_du_lieu_gia(std::size_t so_tai_lieu, std::size_t so_phieu, unsigned hat_giong) {
    static const char* chu_de[] = {"Cấu trúc dữ liệu", "Giải thuật", "Lập trình C++", "Cơ sở dữ liệu",
                                   "Mạng máy tính", "Hệ điều hành", "Toán rời rạc", "Trí tuệ nhân tạo",
                                   "Kinh tế học", "Lịch sử Việt Nam", "Văn học", "Vật lý đại cương"};
    static const char* tac_gia[] = {"Nguyễn Văn An", "Trần Thị Bình", "Lê Hoàng Cường", "Phạm Minh Dũng",
                                    "Hoàng Thu Hà", "Võ Quốc Khánh", "Đặng Mai Lan", "Bùi Thanh Long"};
    std::mt19937 ngau_nhien(hat_giong);
    auto trong = [&](int a, int b) { return std::uniform_int_distribution<int>(a, b)(ngau_nhien); };

    DuLieuGia d;
    d.tai_lieu.reserve(so_tai_lieu);
    d.phieu.reserve(so_phieu);

    char ma[24];
    for (std::size_t i = 0; i < so_tai_lieu; ++i) {
        TaiLieu t;
        std::snprintf(ma, sizeof(ma), "TL%06zu", i + 1);
        t.ma = ma;
        t.ten = std::string(chu_de[trong(0, 11)]) + " - tập " + std::to_string(trong(1, 20));
        t.tac_gia = tac_gia[trong(0, 7)];
        t.so_ban = trong(1, 5);
        d.tai_lieu.push_back(t);
    }
    std::vector<int> dang_muon(so_tai_lieu, 0);
    const int ngay_dau = 20260101;
    for (std::size_t j = 0; j < so_phieu && so_tai_lieu > 0; ++j) {
        const std::size_t i = static_cast<std::size_t>(trong(0, static_cast<int>(so_tai_lieu) - 1));
        PhieuMuon p;
        std::snprintf(ma, sizeof(ma), "P%07zu", j + 1);
        p.ma_phieu = ma;
        p.ma_tai_lieu = d.tai_lieu[i].ma;
        std::snprintf(ma, sizeof(ma), "TV%05d", trong(1, static_cast<int>(so_tai_lieu / 2) + 1));
        p.ma_thanh_vien = ma;
        p.ngay_muon = ngay::cong(ngay_dau, trong(0, 350));
        p.han_tra = ngay::cong(p.ngay_muon, 14);
        if (dang_muon[i] < d.tai_lieu[i].so_ban && trong(0, 1) == 0) {
            ++dang_muon[i];  // chưa trả
        } else {
            p.ngay_tra = ngay::cong(p.ngay_muon, trong(0, 20));
        }
        d.phieu.push_back(p);
    }
    return d;
}
