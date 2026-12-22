// Giao diện web: nạp dữ liệu, mở máy chủ trên máy này rồi mở trình duyệt.
// Cách chạy: thu_vien_web [thư mục dữ liệu] [--khong-mo]
// Thư mục dữ liệu mặc định là "du_lieu" trong thư mục project. Nhấn Ctrl+C để tắt.
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#include "presentation/web/api.h"
#include "presentation/web/may_chu.h"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shellapi.h>
#endif

namespace fs = std::filesystem;

namespace {

constexpr std::size_t SO_TAI_LIEU_GAN_DAY = 20;  // N của YC4, giống main.cpp
constexpr int CONG = 8080;
const char* const TRANG = "presentation/web/static";

fs::path thu_muc_chuong_trinh(const char* argv0) {
#ifdef _WIN32
    (void)argv0;
    wchar_t ten[4096];
    const DWORD n = GetModuleFileNameW(nullptr, ten, 4096);
    return fs::path(std::wstring(ten, n)).parent_path();
#else
    std::error_code ec;
    return fs::absolute(argv0, ec).parent_path();
#endif
}

// Đi ngược lên từ một thư mục đến khi thấy các file của trang web.
bool tim_goc(fs::path p, fs::path& goc) {
    std::error_code ec;
    while (true) {
        if (fs::exists(p / TRANG / "index.html", ec)) {
            goc = p;
            return true;
        }
        if (!p.has_parent_path() || p.parent_path() == p) {
            return false;
        }
        p = p.parent_path();
    }
}

// Chỉ phục vụ đúng ba file này, nên không có đường dẫn nào ra khỏi thư mục static.
TraLoi file_tinh(const std::string& duong_dan) {
    std::string ten, loai;
    if (duong_dan == "/" || duong_dan == "/index.html") {
        ten = "index.html";
        loai = "text/html; charset=utf-8";
    } else if (duong_dan == "/style.css") {
        ten = "style.css";
        loai = "text/css; charset=utf-8";
    } else if (duong_dan == "/app.js") {
        ten = "app.js";
        loai = "text/javascript; charset=utf-8";
    }
    std::ifstream vao;
    if (!ten.empty()) {
        vao.open(fs::path(TRANG) / ten, std::ios::binary);
    }
    if (!vao.is_open()) {
        return {404, "text/plain; charset=utf-8", "Không có trang này."};
    }
    std::ostringstream chu;
    chu << vao.rdbuf();
    return {200, loai, chu.str()};
}

void mo_trinh_duyet(const std::string& dia_chi) {
#ifdef _WIN32
    ShellExecuteA(nullptr, "open", dia_chi.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
#else
    if (std::system(("xdg-open " + dia_chi + " >/dev/null 2>&1").c_str()) != 0) {
        std::cout << "Hãy tự mở địa chỉ trên bằng trình duyệt.\n";
    }
#endif
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    std::string thu_muc = "du_lieu";
    bool mo = true;
    for (int i = 1; i < argc; ++i) {
        if (std::string(argv[i]) == "--khong-mo") {
            mo = false;
        } else {
            thu_muc = argv[i];
        }
    }
    fs::path goc;
    if (!tim_goc(fs::current_path(), goc) && !tim_goc(thu_muc_chuong_trinh(argv[0]), goc)) {
        std::cerr << "Không tìm thấy " << TRANG << ". Hãy chạy trong thư mục project.\n";
        return 1;
    }
    fs::current_path(goc);

    Api api(thu_muc, SO_TAI_LIEU_GAN_DAY);
    std::cout << api.nap_lai() << "\n";
    const bool ok = chay_may_chu(
        CONG,
        [&](int cong) {
            const std::string dia_chi = "http://127.0.0.1:" + std::to_string(cong) + "/";
            std::cout << "Giao diện web: " << dia_chi << "\nGiữ cửa sổ này mở khi dùng. Nhấn Ctrl+C để tắt.\n"
                      << std::flush;
            if (mo) {
                mo_trinh_duyet(dia_chi);
            }
        },
        [&](const YeuCau& yc) {
            return yc.duong_dan.compare(0, 5, "/api/") == 0 ? api.xu_ly(yc) : file_tinh(yc.duong_dan);
        });
    if (!ok) {
        std::cerr << "Không mở được cổng nào từ " << CONG << " đến " << CONG + 19 << ".\n";
    }
    return ok ? 0 : 1;
}
