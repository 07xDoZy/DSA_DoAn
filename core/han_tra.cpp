#include "core/han_tra.h"

#include <utility>

bool dung_truoc(const MucHanTra& a, const MucHanTra& b) {
    if (a.han_tra != b.han_tra) {
        return a.han_tra < b.han_tra;
    }
    return a.ma_phieu < b.ma_phieu;
}

namespace {

// Trộn hai đoạn đã sắp [trai, giua) và [giua, phai).
void tron(std::vector<MucHanTra>& a, std::vector<MucHanTra>& tam, std::size_t trai,
          std::size_t giua, std::size_t phai) {
    std::size_t i = trai, j = giua, k = trai;
    while (i < giua && j < phai) {
        // Chỉ lấy bên phải khi nó đứng trước hẳn: giữ tính ổn định.
        if (dung_truoc(a[j], a[i])) {
            tam[k++] = std::move(a[j++]);
        } else {
            tam[k++] = std::move(a[i++]);
        }
    }
    while (i < giua) {
        tam[k++] = std::move(a[i++]);
    }
    while (j < phai) {
        tam[k++] = std::move(a[j++]);
    }
    for (k = trai; k < phai; ++k) {
        a[k] = std::move(tam[k]);
    }
}

void sap_xep(std::vector<MucHanTra>& a, std::vector<MucHanTra>& tam, std::size_t trai,
             std::size_t phai) {
    if (phai - trai < 2) {
        return;
    }
    const std::size_t giua = trai + (phai - trai) / 2;
    sap_xep(a, tam, trai, giua);
    sap_xep(a, tam, giua, phai);
    // Hai nửa đã nối tiếp đúng thứ tự thì không cần trộn:
    // nhờ vậy dữ liệu nạp vào đã sắp sẵn chỉ tốn O(n).
    if (!dung_truoc(a[giua], a[giua - 1])) {
        return;
    }
    tron(a, tam, trai, giua, phai);
}

}  // namespace

void sap_xep_tron(std::vector<MucHanTra>& ds) {
    std::vector<MucHanTra> tam(ds.size());
    sap_xep(ds, tam, 0, ds.size());
}

void DanhMucHanTra::nap(std::vector<MucHanTra> ds) {
    for (MucHanTra& m : ds_) {
        ds.push_back(std::move(m));
    }
    sap_xep_tron(ds);
    ds_ = std::move(ds);
}

std::size_t DanhMucHanTra::can_duoi(const MucHanTra& m) const {
    std::size_t trai = 0, phai = ds_.size();
    while (trai < phai) {
        const std::size_t giua = trai + (phai - trai) / 2;
        if (dung_truoc(ds_[giua], m)) {
            trai = giua + 1;
        } else {
            phai = giua;
        }
    }
    return trai;
}

void DanhMucHanTra::them(const MucHanTra& m) {
    ds_.insert(ds_.begin() + static_cast<std::ptrdiff_t>(can_duoi(m)), m);
}

bool DanhMucHanTra::xoa(const MucHanTra& m) {
    const std::size_t i = can_duoi(m);
    if (i == ds_.size() || ds_[i].han_tra != m.han_tra || ds_[i].ma_phieu != m.ma_phieu) {
        return false;
    }
    ds_.erase(ds_.begin() + static_cast<std::ptrdiff_t>(i));
    return true;
}

std::vector<MucHanTra> DanhMucHanTra::trong_khoang(int tu, int den) const {
    std::vector<MucHanTra> kq;
    if (tu > den) {
        return kq;
    }
    // Mã phiếu rỗng đứng trước mọi mã khác, nên đây là phiếu đầu tiên có hạn >= tu.
    for (std::size_t i = can_duoi({tu, ""}); i < ds_.size() && ds_[i].han_tra <= den; ++i) {
        kq.push_back(ds_[i]);
    }
    return kq;
}
