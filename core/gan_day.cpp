#include "core/gan_day.h"

#include <stdexcept>

DanhSachGanDay::DanhSachGanDay(std::size_t suc_chua) : suc_chua_(suc_chua) {
    if (suc_chua == 0) {
        throw std::invalid_argument("Suc chua N phai lon hon 0");
    }
}

DanhSachGanDay::~DanhSachGanDay() {
    while (dau_ != nullptr) {
        Nut* ke_tiep = dau_->sau;  // lưu lại trước khi xóa nút hiện tại
        delete dau_;
        dau_ = ke_tiep;
    }
}

DanhSachGanDay::Nut* DanhSachGanDay::tim(const std::string& ma) const {
    for (Nut* x = dau_; x != nullptr; x = x->sau) {
        if (x->muc.ma_tai_lieu == ma) {
            return x;
        }
    }
    return nullptr;
}

void DanhSachGanDay::go_ra(Nut* x) {
    if (x->truoc != nullptr) {
        x->truoc->sau = x->sau;
    } else {
        dau_ = x->sau;  // x đang đứng đầu
    }

    if (x->sau != nullptr) {
        x->sau->truoc = x->truoc;
    } else {
        cuoi_ = x->truoc;  // x đang đứng cuối
    }
    --so_luong_;
}

void DanhSachGanDay::chen_dau(Nut* x) {
    x->truoc = nullptr;
    x->sau = dau_;
    if (dau_ != nullptr) {
        dau_->truoc = x;
    } else {
        cuoi_ = x;  // danh sách đang rỗng
    }
    dau_ = x;
    ++so_luong_;
}

bool DanhSachGanDay::ghi_nhan(const std::string& ma, ThaoTac thao_tac, long long thoi_diem) {
    if (ma.empty()) {
        return false;
    }

    // Đã có trong danh sách: cập nhật rồi chuyển nút đó lên đầu.
    if (Nut* x = tim(ma)) {
        x->muc.thao_tac = thao_tac;
        x->muc.thoi_diem = thoi_diem;
        go_ra(x);
        chen_dau(x);
        return true;
    }

    // Chưa có: tạo nút mới trước, để nếu hết bộ nhớ thì danh sách cũ vẫn nguyên vẹn.
    Nut* moi = new Nut{{ma, thao_tac, thoi_diem}, nullptr, nullptr};
    if (so_luong_ == suc_chua_) {
        Nut* cu_nhat = cuoi_;
        go_ra(cu_nhat);
        delete cu_nhat;
    }
    chen_dau(moi);
    return true;
}

std::vector<MucGanDay> DanhSachGanDay::lay(std::size_t k) const {
    std::vector<MucGanDay> ket_qua;
    for (Nut* x = dau_; x != nullptr && ket_qua.size() < k; x = x->sau) {
        ket_qua.push_back(x->muc);
    }
    return ket_qua;
}

bool DanhSachGanDay::xoa(const std::string& ma) {
    Nut* x = tim(ma);
    if (x == nullptr) {
        return false;
    }
    go_ra(x);
    delete x;
    return true;
}
