// Nối trang web với lớp ThuVien: đọc tham số, gọi ThuVien, trả kết quả dạng JSON.
// Cùng tầng với menu.cpp: không tự lưu, tự sắp xếp hay tự tìm thay cho tầng core.
//
// Các phần "minh_hoa" chỉ để vẽ lại cấu trúc đang chạy (ô băm, các bước tìm nhị phân),
// được tính riêng và không nằm trong thời gian đo.
#pragma once

#include <memory>
#include <string>

#include "core/thu_vien.h"
#include "presentation/web/may_chu.h"

class Api {
public:
    Api(std::string thu_muc, std::size_t so_gan_day);

    // Yêu cầu làm thay đổi dữ liệu phải là POST và có tiêu đề X-Thu-Vien,
    // để một trang web khác mở trong cùng trình duyệt không gọi được.
    TraLoi xu_ly(const YeuCau& yc);

    // Nạp lại từ file, bỏ mọi thay đổi chưa lưu. Trả về câu mô tả kết quả.
    std::string nap_lai();

private:
    std::string tong_quan() const;
    std::string tai_lieu(const std::string& ma) const;
    std::string danh_sach(const YeuCau& yc) const;
    std::string han_tra(const YeuCau& yc) const;
    std::string phieu_dang_muon(const std::string& thanh_vien) const;
    std::string cac_hang_cho() const;
    std::string gan_day() const;
    std::string quan_tam(const YeuCau& yc) const;
    std::string do_truc_tiep() const;
    std::string thay_doi(const std::string& viec, const YeuCau& yc);

    std::string thu_muc_;
    std::size_t so_gan_day_;
    std::unique_ptr<ThuVien> tv_;
    bool chua_luu_ = false;
};
