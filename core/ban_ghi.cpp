#include "core/ban_ghi.h"

#include <cstdio>
#include <sstream>

namespace {

int so_ngay_trong_thang(int nam, int thang) {
    static const int bang[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool nhuan = (nam % 4 == 0 && nam % 100 != 0) || nam % 400 == 0;
    return (thang == 2 && nhuan) ? 29 : bang[thang - 1];
}

// Đổi ngày sang số ngày kể từ 01/01/1970 và ngược lại (thuật toán lịch Gregory).
long long dem_ngay(int y, int m, int d) {
    y -= m <= 2;
    const long long era = (y >= 0 ? y : y - 399) / 400;
    const long long yoe = y - era * 400;
    const long long doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const long long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe - 719468;
}

void tu_dem_ngay(long long z, int& y, int& m, int& d) {
    z += 719468;
    const long long era = (z >= 0 ? z : z - 146096) / 146097;
    const long long doe = z - era * 146097;
    const long long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const long long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const long long mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = static_cast<int>(yoe + era * 400 + (m <= 2 ? 1 : 0));
}

}  // namespace

namespace ngay {

bool hop_le(int v) {
    const int y = v / 10000, m = v / 100 % 100, d = v % 100;
    return y >= 1900 && y <= 9999 && m >= 1 && m <= 12 && d >= 1 && d <= so_ngay_trong_thang(y, m);
}

int doc(const std::string& s) {
    std::istringstream vao(s);
    int d = 0, m = 0, y = 0;
    char g1 = 0, g2 = 0;
    if (!(vao >> d >> g1 >> m >> g2 >> y) || g1 != '/' || g2 != '/') {
        return -1;
    }
    std::string con_lai;
    if (vao >> con_lai) {
        return -1;
    }
    const int v = y * 10000 + m * 100 + d;
    return (m >= 1 && m <= 12 && d >= 1 && hop_le(v)) ? v : -1;
}

std::string viet(int v) {
    char chu[16];
    std::snprintf(chu, sizeof(chu), "%02d/%02d/%04d", v % 100, v / 100 % 100, v / 10000);
    return chu;
}

int cong(int v, int so_ngay) {
    int y = 0, m = 0, d = 0;
    tu_dem_ngay(dem_ngay(v / 10000, v / 100 % 100, v % 100) + so_ngay, y, m, d);
    return y * 10000 + m * 100 + d;
}

}  // namespace ngay
