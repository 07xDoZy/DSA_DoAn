#include "presentation/web/may_chu.h"

#include <cctype>
#include <cstdlib>
#include <mutex>
#include <thread>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
using OCam = SOCKET;
constexpr OCam O_CAM_HONG = INVALID_SOCKET;
#else
#include <arpa/inet.h>
#include <csignal>
#include <netinet/in.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
using OCam = int;
constexpr OCam O_CAM_HONG = -1;
#endif

namespace {

constexpr std::size_t KICH_THUOC_TOI_DA = 64 * 1024;  // một yêu cầu không cần dài hơn

void dong(OCam s) {
#ifdef _WIN32
    closesocket(s);
#else
    close(s);
#endif
}

// Trình duyệt có thể mở sẵn kết nối rồi không gửi gì: quá 5 giây thì bỏ.
void dat_gioi_han_cho(OCam s) {
#ifdef _WIN32
    const DWORD ms = 5000;
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, reinterpret_cast<const char*>(&ms), sizeof(ms));
#else
    const timeval tv{5, 0};
    setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
#endif
}

int so_hex(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

std::string giai_ma(const std::string& s) {
    std::string ra;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '+') {
            ra += ' ';
        } else if (s[i] == '%' && i + 2 < s.size() && so_hex(s[i + 1]) >= 0 && so_hex(s[i + 2]) >= 0) {
            ra += static_cast<char>(so_hex(s[i + 1]) * 16 + so_hex(s[i + 2]));
            i += 2;
        } else {
            ra += s[i];
        }
    }
    return ra;
}

void tach_tham_so(const std::string& s, std::map<std::string, std::string>& ra) {
    for (std::size_t dau = 0; dau < s.size();) {
        std::size_t cuoi = s.find('&', dau);
        if (cuoi == std::string::npos) {
            cuoi = s.size();
        }
        const std::string cap = s.substr(dau, cuoi - dau);
        const std::size_t bang = cap.find('=');
        if (bang != std::string::npos) {
            ra[giai_ma(cap.substr(0, bang))] = giai_ma(cap.substr(bang + 1));
        }
        dau = cuoi + 1;
    }
}

std::string chu_thuong(std::string s) {
    for (char& c : s) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return s;
}

// Giá trị của một tiêu đề, rỗng nếu không có. ten viết thường.
std::string tieu_de(const std::string& dau_thu, const std::string& ten) {
    std::size_t i = dau_thu.find("\r\n");
    while (i != std::string::npos && i + 2 < dau_thu.size()) {
        const std::size_t dau = i + 2;
        i = dau_thu.find("\r\n", dau);
        const std::string dong_nay = dau_thu.substr(dau, i == std::string::npos ? i : i - dau);
        const std::size_t cham = dong_nay.find(':');
        if (cham != std::string::npos && chu_thuong(dong_nay.substr(0, cham)) == ten) {
            const std::size_t gt = dong_nay.find_first_not_of(' ', cham + 1);
            return gt == std::string::npos ? "" : dong_nay.substr(gt);
        }
    }
    return "";
}

void gui(OCam s, const TraLoi& t) {
    const char* chu = t.ma == 200 ? "OK" : t.ma == 404 ? "Not Found" : t.ma == 403 ? "Forbidden" : "Bad Request";
    std::string tin = "HTTP/1.1 " + std::to_string(t.ma) + " " + chu + "\r\nContent-Type: " + t.loai +
                      "\r\nContent-Length: " + std::to_string(t.noi_dung.size()) +
                      "\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\n"
                      "Connection: close\r\n\r\n" + t.noi_dung;
    for (std::size_t da_gui = 0; da_gui < tin.size();) {
        const auto n = send(s, tin.data() + da_gui, static_cast<int>(tin.size() - da_gui), 0);
        if (n <= 0) {
            return;
        }
        da_gui += static_cast<std::size_t>(n);
    }
}

// Đọc trọn một yêu cầu. Trả về false nếu kết nối hỏng, quá dài hoặc sai định dạng.
bool doc_yeu_cau(OCam s, YeuCau& yc, std::string& may) {
    std::string tin;
    char dem[4096];
    std::size_t het_dau = std::string::npos, can = 0;
    while (het_dau == std::string::npos || tin.size() < can) {
        const auto n = recv(s, dem, sizeof(dem), 0);
        if (n <= 0 || tin.size() + static_cast<std::size_t>(n) > KICH_THUOC_TOI_DA) {
            return false;
        }
        tin.append(dem, static_cast<std::size_t>(n));
        if (het_dau == std::string::npos) {
            het_dau = tin.find("\r\n\r\n");
            if (het_dau != std::string::npos) {
                const std::string dai = tieu_de(tin.substr(0, het_dau), "content-length");
                const unsigned long so = std::strtoul(dai.c_str(), nullptr, 10);
                if (so > KICH_THUOC_TOI_DA) {
                    return false;
                }
                can = het_dau + 4 + so;
            }
        }
    }
    const std::string dau_thu = tin.substr(0, het_dau);
    const std::size_t c1 = dau_thu.find(' ');
    const std::size_t c2 = c1 == std::string::npos ? c1 : dau_thu.find(' ', c1 + 1);
    if (c2 == std::string::npos) {
        return false;
    }
    yc.phuong_thuc = dau_thu.substr(0, c1);
    yc.duong_dan = dau_thu.substr(c1 + 1, c2 - c1 - 1);
    const std::size_t hoi = yc.duong_dan.find('?');
    if (hoi != std::string::npos) {
        tach_tham_so(yc.duong_dan.substr(hoi + 1), yc.tham_so);
        yc.duong_dan.resize(hoi);
    }
    tach_tham_so(tin.substr(het_dau + 4, can - het_dau - 4), yc.tham_so);
    yc.tu_trang_web = !tieu_de(dau_thu, "x-thu-vien").empty();
    may = chu_thuong(tieu_de(dau_thu, "host"));
    return true;
}

void phuc_vu(OCam s, const XuLy& xu_ly) {
    static std::mutex khoa;  // ThuVien không dùng được từ nhiều luồng cùng lúc
    dat_gioi_han_cho(s);
    YeuCau yc;
    std::string may;
    if (doc_yeu_cau(s, yc, may)) {
        const std::string ten_may = may.substr(0, may.find(':'));
        TraLoi t;
        if (ten_may != "127.0.0.1" && ten_may != "localhost") {
            t = {403, "text/plain; charset=utf-8", "Chỉ dùng được trên máy này."};
        } else {
            const std::lock_guard<std::mutex> giu(khoa);
            t = xu_ly(yc);
        }
        gui(s, t);
    }
    dong(s);
}

}  // namespace

bool chay_may_chu(int cong_dau, const std::function<void(int)>& khi_san_sang, const XuLy& xu_ly) {
#ifdef _WIN32
    WSADATA d;
    if (WSAStartup(MAKEWORD(2, 2), &d) != 0) {
        return false;
    }
#else
    std::signal(SIGPIPE, SIG_IGN);  // trình duyệt đóng sớm thì send() báo lỗi, không tắt chương trình
#endif
    for (int cong = cong_dau; cong < cong_dau + 20; ++cong) {
        const OCam nghe = socket(AF_INET, SOCK_STREAM, 0);
        if (nghe == O_CAM_HONG) {
            return false;
        }
        const int bat = 1;
#ifdef _WIN32
        // Trên Windows, SO_REUSEADDR cho hai chương trình cùng chiếm một cổng: không dùng.
        setsockopt(nghe, SOL_SOCKET, SO_EXCLUSIVEADDRUSE, reinterpret_cast<const char*>(&bat), sizeof(bat));
#else
        setsockopt(nghe, SOL_SOCKET, SO_REUSEADDR, &bat, sizeof(bat));
#endif
        sockaddr_in dc{};
        dc.sin_family = AF_INET;
        dc.sin_port = htons(static_cast<unsigned short>(cong));
        dc.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
        if (bind(nghe, reinterpret_cast<sockaddr*>(&dc), sizeof(dc)) != 0 || listen(nghe, 32) != 0) {
            dong(nghe);
            continue;
        }
        khi_san_sang(cong);
        while (true) {
            const OCam s = accept(nghe, nullptr, nullptr);
            if (s != O_CAM_HONG) {
                std::thread(phuc_vu, s, std::cref(xu_ly)).detach();
            }
        }
    }
    return false;
}
