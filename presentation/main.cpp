// Tầng giao diện: nạp dữ liệu, mở menu. Không chứa logic cấu trúc dữ liệu.
// Cách chạy: thu_vien [thư mục dữ liệu], mặc định là "du_lieu".
#include <iostream>
#include <string>

#include "core/thu_vien.h"
#include "persistence/luu_tru.h"
#include "presentation/menu.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace {
constexpr std::size_t SO_TAI_LIEU_GAN_DAY = 20;  // N của YC4
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    const std::string thu_muc = argc > 1 ? argv[1] : "du_lieu";
    ThuVien tv(SO_TAI_LIEU_GAN_DAY);
    const BaoCaoNap bc = nap_du_lieu(thu_muc, tv);
    if (!bc.co_du_lieu) {
        std::cout << "Chưa có dữ liệu trong \"" << thu_muc << "\", bắt đầu với thư viện rỗng.\n"
                  << "Tạo dữ liệu mẫu: sinh_du_lieu " << thu_muc << " 2000 4000\n";
    } else {
        std::cout << "Đã nạp " << bc.tai_lieu << " tài liệu, " << bc.phieu << " phiếu, "
                  << bc.hang_cho << " lượt chờ.\n";
        for (std::size_t i = 0; i < bc.loi.size() && i < 5; ++i) {
            std::cout << "  Bỏ qua " << bc.loi[i] << "\n";
        }
        if (bc.loi.size() > 5) {
            std::cout << "  ... và " << bc.loi.size() - 5 << " dòng lỗi khác.\n";
        }
    }
    chay_menu(std::cin, std::cout, tv, thu_muc);
    return 0;
}
