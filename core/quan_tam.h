// YC5 (TV5): K tài liệu được mượn nhiều nhất.
// Cài đặt: đống nhỏ nhất (binary min-heap) tự viết, giữ tối đa K phần tử (Chương 14).
//
// Xung đột với MC1: MC1 cần tìm theo mã (không cần thứ tự), YC5 cần thứ tự theo
// lượt mượn, mà lượt mượn thay đổi mỗi lần mượn. Nhóm chọn đánh đổi: KHÔNG duy trì
// thứ tự theo lượt mượn; lượt mượn nằm ngay trong bản ghi của MC1 (cập nhật O(1)),
// còn khi cần báo cáo thì quét một lượt qua n tài liệu với đống kích thước K: O(n log K).
#pragma once

#include <cstddef>
#include <string>
#include <vector>

struct MucQuanTam {
    std::string ma_tai_lieu;
    int luot_muon;
};

// a xếp sau b: ít lượt hơn, hoặc cùng lượt mà mã lớn hơn.
bool xep_sau(const MucQuanTam& a, const MucQuanTam& b);

// Đống nhỏ nhất theo xep_sau: gốc là phần tử "kém nhất" trong đống.
class DongNhoNhat {
public:
    void day_vao(MucQuanTam m);      // O(log n)
    void bo_goc();                   // O(log n), đống phải khác rỗng
    const MucQuanTam& goc() const;   // O(1), đống phải khác rỗng
    std::size_t so_luong() const { return a_.size(); }
    bool rong() const { return a_.empty(); }

private:
    void vun_len(std::size_t i);
    void vun_xuong(std::size_t i);

    std::vector<MucQuanTam> a_;  // cây nhị phân đầy đủ lưu trong mảng: con của i là 2i+1, 2i+2
};

// Chọn K phần tử tốt nhất trong một dãy đưa vào lần lượt.
class BoChonTopK {
public:
    explicit BoChonTopK(std::size_t k) : k_(k) {}
    void xet(const std::string& ma, int luot_muon);  // O(log K)
    std::vector<MucQuanTam> ket_qua();               // tốt nhất trước, làm rỗng bộ chọn

private:
    std::size_t k_;
    DongNhoNhat dong_;
};

