#include "hang_cho.h"

// ------------------------------ HangDoi ------------------------------------
void HangDoi::giai_phong() {
    while (dau_) {
        Nut* t = dau_;
        dau_ = dau_->tiep;
        delete t;
    }
    cuoi_ = nullptr;
    n_ = 0;
}

HangDoi::~HangDoi() { giai_phong(); }

HangDoi::HangDoi(HangDoi&& o) noexcept : dau_(o.dau_), cuoi_(o.cuoi_), n_(o.n_) {
    o.dau_ = o.cuoi_ = nullptr;
    o.n_ = 0;
}

HangDoi& HangDoi::operator=(HangDoi&& o) noexcept {
    if (this != &o) {
        giai_phong();
        dau_ = o.dau_;
        cuoi_ = o.cuoi_;
        n_ = o.n_;
        o.dau_ = o.cuoi_ = nullptr;
        o.n_ = 0;
    }
    return *this;
}

void HangDoi::them(const std::string& ma) {
    Nut* nut = new Nut{ma, nullptr};
    if (cuoi_) cuoi_->tiep = nut;
    else dau_ = nut;
    cuoi_ = nut;
    ++n_;
}

bool HangDoi::lay_dau(std::string& ma) {
    if (!dau_) return false;
    Nut* t = dau_;
    ma = t->ma;
    dau_ = t->tiep;
    if (!dau_) cuoi_ = nullptr;  // vừa lấy phần tử cuối cùng
    delete t;
    --n_;
    return true;
}

const std::string* HangDoi::xem_dau() const { return dau_ ? &dau_->ma : nullptr; }

bool HangDoi::co(const std::string& ma) const { return vi_tri(ma) != 0; }

int HangDoi::vi_tri(const std::string& ma) const {
    int i = 1;
    for (const Nut* p = dau_; p; p = p->tiep, ++i)
        if (p->ma == ma) return i;
    return 0;
}

bool HangDoi::huy(const std::string& ma) {
    Nut* truoc = nullptr;
    for (Nut* p = dau_; p; truoc = p, p = p->tiep) {
        if (p->ma != ma) continue;
        if (truoc) truoc->tiep = p->tiep;
        else dau_ = p->tiep;
        if (p == cuoi_) cuoi_ = truoc;  // xóa đúng nút đuôi -> lùi đuôi
        delete p;
        --n_;
        return true;
    }
    return false;
}

std::vector<std::string> HangDoi::sao_chep() const {
    std::vector<std::string> kq;
    kq.reserve(n_);
    for (const Nut* p = dau_; p; p = p->tiep) kq.push_back(p->ma);
    return kq;
}

// ------------------------------ HangCho ------------------------------------
KetQuaDatTruoc HangCho::dat_truoc(const std::string& tl, const std::string& tv) {
    HangDoi& h = hang_[tl];  // tạo hàng rỗng nếu chưa có
    if (h.co(tv)) return KetQuaDatTruoc::DaCoTrongHang;
    h.them(tv);
    return KetQuaDatTruoc::ThanhCong;
}

bool HangCho::tra_ve_nguoi_dau(const std::string& tl, std::string& tv) {
    auto it = hang_.find(tl);
    if (it == hang_.end()) return false;
    it->second.lay_dau(tv);          // hàng trong bảng luôn không rỗng
    if (it->second.rong()) hang_.erase(it);
    return true;
}

bool HangCho::co_nguoi_cho(const std::string& tl) const {
    return hang_.find(tl) != hang_.end();
}

bool HangCho::huy_dat_truoc(const std::string& tl, const std::string& tv) {
    auto it = hang_.find(tl);
    if (it == hang_.end()) return false;
    bool xoa = it->second.huy(tv);
    if (it->second.rong()) hang_.erase(it);
    return xoa;
}

std::size_t HangCho::so_nguoi_cho(const std::string& tl) const {
    auto it = hang_.find(tl);
    return it == hang_.end() ? 0 : it->second.kich_thuoc();
}

int HangCho::vi_tri(const std::string& tl, const std::string& tv) const {
    auto it = hang_.find(tl);
    return it == hang_.end() ? 0 : it->second.vi_tri(tv);
}

std::vector<std::pair<std::string, std::string>> HangCho::xuat_tat_ca() const {
    std::vector<std::pair<std::string, std::string>> kq;
    for (const auto& kv : hang_)
        for (const std::string& tv : kv.second.sao_chep())
            kq.emplace_back(kv.first, tv);
    return kq;
}
