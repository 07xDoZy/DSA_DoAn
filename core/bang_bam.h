// MC1 (TV1): bảng băm tự cài đặt, xử lý đụng độ bằng nối chuỗi (Chương 8).
// Khóa là chuỗi (mã tài liệu, mã phiếu), giá trị là bản ghi.
//
// - Tìm, thêm, xóa: trung bình O(1), xấu nhất O(n) khi mọi khóa rơi vào cùng một ô.
// - Hệ số tải giữ <= 1: khi số phần tử vượt số ô thì gấp đôi số ô.
// - Mỗi phần tử là một nút cấp phát riêng, nên con trỏ trả về từ tim()/them()
//   vẫn đúng sau khi giãn nở (chỉ nối lại nút, không chép giá trị).
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

template <class V>
class BangBam {
public:
    explicit BangBam(std::size_t so_o_ban_dau = 16) : o_(lam_tron(so_o_ban_dau), nullptr) {}
    ~BangBam() { xoa_het(); }

    BangBam(const BangBam&) = delete;
    BangBam& operator=(const BangBam&) = delete;

    // Thêm khóa mới. Trả về con trỏ tới giá trị vừa thêm, nullptr nếu khóa đã có.
    V* them(const std::string& khoa, V gia_tri) {
        if (tim(khoa) != nullptr) {
            return nullptr;
        }
        if (so_luong_ + 1 > o_.size()) {
            gian_no();
        }
        const std::size_t i = vi_tri(khoa, o_.size());
        o_[i] = new Nut{khoa, std::move(gia_tri), o_[i]};
        ++so_luong_;
        return &o_[i]->gia_tri;
    }

    const V* tim(const std::string& khoa) const {
        for (const Nut* p = o_[vi_tri(khoa, o_.size())]; p != nullptr; p = p->sau) {
            if (p->khoa == khoa) {
                return &p->gia_tri;
            }
        }
        return nullptr;
    }

    V* tim(const std::string& khoa) {
        return const_cast<V*>(static_cast<const BangBam&>(*this).tim(khoa));
    }

    bool xoa(const std::string& khoa) {
        Nut** p = &o_[vi_tri(khoa, o_.size())];
        while (*p != nullptr) {
            if ((*p)->khoa == khoa) {
                Nut* bo = *p;
                *p = bo->sau;
                delete bo;
                --so_luong_;
                return true;
            }
            p = &(*p)->sau;
        }
        return false;
    }

    std::size_t so_luong() const { return so_luong_; }
    std::size_t so_o() const { return o_.size(); }

    // Gọi f(khoa, gia_tri) cho mọi phần tử, không theo thứ tự nào. O(n + số ô).
    template <class F>
    void duyet(F f) const {
        for (const Nut* dau : o_) {
            for (const Nut* p = dau; p != nullptr; p = p->sau) {
                f(p->khoa, p->gia_tri);
            }
        }
    }

    // Độ dài chuỗi dài nhất: dùng để kiểm tra hàm băm có rải đều không.
    std::size_t chuoi_dai_nhat() const {
        std::size_t lon_nhat = 0;
        for (const Nut* dau : o_) {
            std::size_t dai = 0;
            for (const Nut* p = dau; p != nullptr; p = p->sau) {
                ++dai;
            }
            lon_nhat = dai > lon_nhat ? dai : lon_nhat;
        }
        return lon_nhat;
    }

private:
    struct Nut {
        std::string khoa;
        V gia_tri;
        Nut* sau;
    };

    // Số ô luôn là lũy thừa của 2 để lấy vị trí bằng phép AND.
    static std::size_t lam_tron(std::size_t n) {
        std::size_t k = 1;
        while (k < n) {
            k <<= 1;
        }
        return k;
    }

    // Hàm băm FNV-1a 64 bit.
    static std::size_t vi_tri(const std::string& s, std::size_t so_o) {
        std::uint64_t h = 14695981039346656037ull;
        for (const unsigned char c : s) {
            h ^= c;
            h *= 1099511628211ull;
        }
        return static_cast<std::size_t>(h & (so_o - 1));
    }

    // Gấp đôi số ô và chuyển từng nút sang ô mới. O(n).
    void gian_no() {
        std::vector<Nut*> moi(o_.size() * 2, nullptr);
        for (Nut* dau : o_) {
            while (dau != nullptr) {
                Nut* tiep = dau->sau;
                const std::size_t i = vi_tri(dau->khoa, moi.size());
                dau->sau = moi[i];
                moi[i] = dau;
                dau = tiep;
            }
        }
        o_.swap(moi);
    }

    void xoa_het() {
        for (Nut*& dau : o_) {
            while (dau != nullptr) {
                Nut* tiep = dau->sau;
                delete dau;
                dau = tiep;
            }
        }
        so_luong_ = 0;
    }

    std::vector<Nut*> o_;
    std::size_t so_luong_ = 0;
};
