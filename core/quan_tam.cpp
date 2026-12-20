#include "core/quan_tam.h"

#include <utility>

bool xep_sau(const MucQuanTam& a, const MucQuanTam& b) {
    if (a.luot_muon != b.luot_muon) {
        return a.luot_muon < b.luot_muon;
    }
    return a.ma_tai_lieu > b.ma_tai_lieu;
}

void DongNhoNhat::day_vao(MucQuanTam m) {
    a_.push_back(std::move(m));
    vun_len(a_.size() - 1);
}

const MucQuanTam& DongNhoNhat::goc() const { return a_.front(); }

void DongNhoNhat::bo_goc() {
    a_.front() = std::move(a_.back());
    a_.pop_back();
    if (!a_.empty()) {
        vun_xuong(0);
    }
}

void DongNhoNhat::vun_len(std::size_t i) {
    while (i > 0) {
        const std::size_t cha = (i - 1) / 2;
        if (!xep_sau(a_[i], a_[cha])) {
            break;
        }
        std::swap(a_[i], a_[cha]);
        i = cha;
    }
}

void DongNhoNhat::vun_xuong(std::size_t i) {
    const std::size_t n = a_.size();
    while (true) {
        std::size_t nho = i;
        const std::size_t trai = 2 * i + 1, phai = 2 * i + 2;
        if (trai < n && xep_sau(a_[trai], a_[nho])) {
            nho = trai;
        }
        if (phai < n && xep_sau(a_[phai], a_[nho])) {
            nho = phai;
        }
        if (nho == i) {
            return;
        }
        std::swap(a_[i], a_[nho]);
        i = nho;
    }
}

void BoChonTopK::xet(const std::string& ma, int luot_muon) {
    if (k_ == 0) {
        return;
    }
    MucQuanTam m{ma, luot_muon};
    if (dong_.so_luong() < k_) {
        dong_.day_vao(std::move(m));
    } else if (xep_sau(dong_.goc(), m)) {
        // m tốt hơn phần tử kém nhất đang giữ: thay nó.
        dong_.bo_goc();
        dong_.day_vao(std::move(m));
    }
}

std::vector<MucQuanTam> BoChonTopK::ket_qua() {
    std::vector<MucQuanTam> kq(dong_.so_luong());
    // Lấy ra từ kém nhất đến tốt nhất, nên ghi từ cuối mảng lên.
    for (std::size_t i = kq.size(); i-- > 0;) {
        kq[i] = dong_.goc();
        dong_.bo_goc();
    }
    return kq;
}

