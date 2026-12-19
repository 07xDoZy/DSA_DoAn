// YC4: N tài liệu khác nhau vừa được mượn/trả, mới nhất đứng đầu.
// Cài đặt: danh sách liên kết đôi tự viết (Chương 6).
//   dau (mới nhất) <-> ... <-> cuoi (lâu nhất chưa thao tác)
#pragma once

#include <cstddef>
#include <string>
#include <vector>

enum class ThaoTac { Muon, Tra };

struct MucGanDay {
    std::string ma_tai_lieu;
    ThaoTac thao_tac;
    long long thoi_diem;  // số giây, do nơi gọi truyền vào
};

class DanhSachGanDay {
public:
    // suc_chua là N. Ném std::invalid_argument nếu N = 0.
    explicit DanhSachGanDay(std::size_t suc_chua);
    ~DanhSachGanDay();

    // Không cho sao chép: hai danh sách sẽ cùng trỏ vào và cùng xóa các nút.
    DanhSachGanDay(const DanhSachGanDay&) = delete;
    DanhSachGanDay& operator=(const DanhSachGanDay&) = delete;

    // Ghi nhận một lượt mượn/trả THÀNH CÔNG. Trả về false nếu mã rỗng.
    // Việc mã có tồn tại hay không do MC1 kiểm tra trước khi gọi.
    // O(N): tìm theo mã O(N), nối lại con trỏ O(1).
    bool ghi_nhan(const std::string& ma, ThaoTac thao_tac, long long thoi_diem);

    // Tối đa k mục, mới nhất trước. O(min(k, N)).
    std::vector<MucGanDay> lay(std::size_t k) const;

    // Bỏ một tài liệu (khi nó bị xóa khỏi thư viện). O(N).
    bool xoa(const std::string& ma);

    std::size_t so_luong() const { return so_luong_; }
    std::size_t suc_chua() const { return suc_chua_; }

private:
    struct Nut {
        MucGanDay muc;
        Nut* truoc;  // nút mới hơn
        Nut* sau;    // nút cũ hơn
    };

    Nut* tim(const std::string& ma) const;  // O(N)
    void go_ra(Nut* x);                     // O(1), không giải phóng bộ nhớ
    void chen_dau(Nut* x);                  // O(1)

    Nut* dau_ = nullptr;
    Nut* cuoi_ = nullptr;
    std::size_t so_luong_ = 0;
    std::size_t suc_chua_;
};
