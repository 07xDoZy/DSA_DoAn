// TV1: tạo file CSV dữ liệu giả lập.
// Cách chạy: sinh_du_lieu <thư mục> <số tài liệu> <số phiếu> [hạt giống]
#include <cstdlib>
#include <iostream>
#include <string>

#include "core/thu_vien.h"
#include "persistence/luu_tru.h"
#include "tools/du_lieu_gia.h"

int main(int argc, char* argv[]) {
    if (argc < 4) {
        std::cerr << "Cách dùng: sinh_du_lieu <thu_muc> <so_tai_lieu> <so_phieu> [hat_giong]\n";
        return 1;
    }
    const std::size_t so_tl = std::strtoul(argv[2], nullptr, 10);
    const std::size_t so_phieu = std::strtoul(argv[3], nullptr, 10);
    const unsigned hat = argc > 4 ? static_cast<unsigned>(std::strtoul(argv[4], nullptr, 10)) : 2026u;

    const DuLieuGia d = sinh_du_lieu_gia(so_tl, so_phieu, hat);
    ThuVien tv;
    for (const TaiLieu& t : d.tai_lieu) {
        tv.them_tai_lieu(t);
    }
    for (const PhieuMuon& p : d.phieu) {
        tv.nap_phieu(p);
    }
    tv.hoan_tat_nap();
    if (!luu_du_lieu(argv[1], tv)) {
        std::cerr << "Không ghi được vào " << argv[1] << "\n";
        return 1;
    }
    std::cout << "Đã tạo " << tv.so_tai_lieu() << " tài liệu, " << tv.so_phieu() << " phiếu ("
              << tv.so_phieu_chua_tra() << " chưa trả) trong " << argv[1] << "\n";
    return 0;
}
