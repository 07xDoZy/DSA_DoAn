// core/hang_cho.h  -- YC3 (TV3): Đặt trước / hàng chờ
//
// YÊU CẦU (diễn đạt không nêu cấu trúc):
//   (a) Khi tài liệu hết bản, thành viên được đặt trước và xếp hàng chờ.
//   (b) Khi có người trả sách, người chờ ĐẦU TIÊN (đến trước, phục vụ trước)
//       được mượn ngay.
//   (c) Tài liệu đang có người chờ thì KHÔNG cho gia hạn.
//
// PHÂN TÍCH Q1–Q4 (tóm tắt; bản đầy đủ đưa vào D3)
//   Q1 Cần thứ tự? Có, nhưng chỉ là thứ tự đến trước/phục vụ trước (FIFO),
//      không cần sắp theo giá trị -> không cần heap hay cây.
//   Q2 Thao tác chủ đạo: thêm ở cuối, lấy ở đầu, hỏi "hàng có rỗng không".
//      Cả ba đều cần O(1).
//   Q3 Worst-case: danh sách liên kết đơn có con trỏ đuôi cho O(1) thật sự
//      (không phải amortized). Mảng động phải dịch phần tử khi lấy đầu (O(n))
//      hoặc cần mảng vòng; với số lượng nhỏ, danh sách liên kết đơn giản hơn.
//   Q4 Phi tiệm cận: hàng chờ mỗi tài liệu rất ngắn (vài người) nên hằng số
//      và độ đơn giản quan trọng hơn tiệm cận.
//   Đánh đổi: hủy đặt trước giữa hàng và kiểm tra "đã đặt chưa" là O(k) với k
//      = độ dài hàng chờ của MỘT tài liệu (nhỏ), không phải toàn hệ thống.
//   Điều kiện lựa chọn không còn đúng: nếu hủy giữa hàng xảy ra thường xuyên
//      và k lớn (hàng chờ hàng nghìn người) -> chuyển sang danh sách liên kết
//      đôi + bảng băm trỏ tới nút (giống mô hình Chương 16).
//
// Ranh giới: lớp này KHÔNG biết số bản còn lại hay phiếu mượn. thu_vien.*
// (TV4) kiểm tra "hết bản" rồi mới gọi dat_truoc(); khi có người trả sách thì
// gọi tra_ve_nguoi_dau() và tự tạo phiếu mượn cho người đó.
#pragma once

#include <cstddef>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// ---------------------------------------------------------------------------
// HangDoi: hàng đợi FIFO, TỰ CÀI ĐẶT bằng danh sách liên kết đơn + con trỏ đuôi.
// ---------------------------------------------------------------------------
class HangDoi {
public:
    HangDoi() = default;
    ~HangDoi();
    HangDoi(const HangDoi&) = delete;
    HangDoi& operator=(const HangDoi&) = delete;
    HangDoi(HangDoi&& other) noexcept;
    HangDoi& operator=(HangDoi&& other) noexcept;

    bool rong() const { return n_ == 0; }
    std::size_t kich_thuoc() const { return n_; }

    void them(const std::string& ma);          // O(1): thêm vào cuối
    bool lay_dau(std::string& ma);             // O(1): lấy và bỏ phần tử đầu
    const std::string* xem_dau() const;        // O(1): xem đầu, nullptr nếu rỗng
    bool co(const std::string& ma) const;      // O(k)
    int vi_tri(const std::string& ma) const;   // O(k): 1 = đầu hàng, 0 = không có
    bool huy(const std::string& ma);           // O(k): xóa một phần tử bất kỳ
    std::vector<std::string> sao_chep() const; // O(k): theo thứ tự đầu -> cuối

private:
    struct Nut {
        std::string ma;
        Nut* tiep;
    };
    Nut* dau_ = nullptr;
    Nut* cuoi_ = nullptr;
    std::size_t n_ = 0;

    void giai_phong();
};

// ---------------------------------------------------------------------------
// HangCho: mỗi tài liệu có một HangDoi riêng; tra theo mã tài liệu bằng bảng băm.
// Hàng rỗng thì xóa khỏi bảng để bảng chỉ chứa tài liệu thật sự có người chờ.
// ---------------------------------------------------------------------------
enum class KetQuaDatTruoc {
    ThanhCong,
    DaCoTrongHang  // thành viên này đã đặt trước tài liệu này rồi
};

class HangCho {
public:
    // Thêm thành viên vào CUỐI hàng chờ của tài liệu.
    KetQuaDatTruoc dat_truoc(const std::string& ma_tai_lieu,
                             const std::string& ma_thanh_vien);

    // Có người trả sách: lấy người chờ đầu tiên ra khỏi hàng.
    // true  -> ma_thanh_vien là người được mượn ngay.
    // false -> không ai chờ (bản sách trả về kho bình thường).
    bool tra_ve_nguoi_dau(const std::string& ma_tai_lieu,
                          std::string& ma_thanh_vien);

    // YC3(c): có người chờ thì không cho gia hạn. O(1).
    bool co_nguoi_cho(const std::string& ma_tai_lieu) const;

    // Hủy đặt trước (thành viên bỏ cuộc).
    bool huy_dat_truoc(const std::string& ma_tai_lieu,
                       const std::string& ma_thanh_vien);

    std::size_t so_nguoi_cho(const std::string& ma_tai_lieu) const;
    int vi_tri(const std::string& ma_tai_lieu,
               const std::string& ma_thanh_vien) const;  // 1-based, 0 = không có
    std::size_t so_tai_lieu_co_nguoi_cho() const { return hang_.size(); }

    // Cho tầng persistence: trả về mọi cặp (tài liệu, thành viên), trong từng
    // tài liệu thì đúng thứ tự hàng chờ. Nạp lại bằng cách gọi dat_truoc lần lượt.
    std::vector<std::pair<std::string, std::string>> xuat_tat_ca() const;

private:
    std::unordered_map<std::string, HangDoi> hang_;
};
