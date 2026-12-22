// Máy chủ HTTP nhỏ cho giao diện web: chỉ nhận yêu cầu từ chính máy này (127.0.0.1).
// Không biết gì về thư viện; mọi yêu cầu được chuyển cho một hàm xử lý.
#pragma once

#include <functional>
#include <map>
#include <string>

struct YeuCau {
    std::string phuong_thuc;                    // GET, POST
    std::string duong_dan;                      // ví dụ /api/muon
    std::map<std::string, std::string> tham_so;  // từ ?a=b hoặc thân dạng a=b&c=d
    bool tu_trang_web = false;                  // có tiêu đề X-Thu-Vien, xem api.h
};

struct TraLoi {
    int ma = 200;
    std::string loai = "application/json; charset=utf-8";
    std::string noi_dung;
};

using XuLy = std::function<TraLoi(const YeuCau&)>;

// Tìm cổng trống từ cong_dau, gọi khi_san_sang(cổng) rồi phục vụ mãi.
// Mỗi kết nối một luồng, nhưng xu_ly chỉ chạy một lần tại một thời điểm.
// Trả về false nếu không mở được cổng nào.
bool chay_may_chu(int cong_dau, const std::function<void(int)>& khi_san_sang, const XuLy& xu_ly);
