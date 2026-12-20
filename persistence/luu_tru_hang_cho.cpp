#include "luu_tru_hang_cho.h"
#include <fstream>

static void cat_khoang_trang(std::string& s) {
    while (!s.empty() && (s.back() == '\r' || s.back() == '\n' || s.back() == ' '))
        s.pop_back();
    std::size_t i = 0;
    while (i < s.size() && s[i] == ' ') ++i;
    s.erase(0, i);
}

bool nap_hang_cho(const std::string& duong_dan, HangCho& hang_cho) {
    std::ifstream in(duong_dan);
    if (!in) return true;  // lần chạy đầu: chưa có file
    std::string dong;
    bool dong_dau = true;
    while (std::getline(in, dong)) {
        cat_khoang_trang(dong);
        if (dong.empty()) continue;
        if (dong_dau) {  // bỏ dòng tiêu đề nếu có
            dong_dau = false;
            if (dong.rfind("ma_tai_lieu", 0) == 0) continue;
        }
        std::size_t p = dong.find(',');
        if (p == std::string::npos) continue;
        std::string tl = dong.substr(0, p), tv = dong.substr(p + 1);
        cat_khoang_trang(tl);
        cat_khoang_trang(tv);
        if (tl.empty() || tv.empty()) continue;
        hang_cho.dat_truoc(tl, tv);  // đúng thứ tự dòng = đúng thứ tự hàng
    }
    return true;
}

bool luu_hang_cho(const std::string& duong_dan, const HangCho& hang_cho) {
    std::ofstream out(duong_dan);
    if (!out) return false;
    out << "ma_tai_lieu,ma_thanh_vien\n";
    for (const auto& c : hang_cho.xuat_tat_ca())
        out << c.first << ',' << c.second << '\n';
    return static_cast<bool>(out);
}
