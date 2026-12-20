// Test ghép nối: mọi cấu trúc phải đồng bộ sau mỗi thao tác.
#include <string>
#include <vector>

#include "core/thu_vien.h"
#include "tests/kiem_thu.h"

namespace {
std::vector<std::string> ma_phieu(const std::vector<const PhieuMuon*>& ds) {
    std::vector<std::string> kq;
    for (const PhieuMuon* p : ds) kq.push_back(p->ma_phieu);
    return kq;
}
TaiLieu tai_lieu(const std::string& ma, int so_ban) {
    TaiLieu t;
    t.ma = ma;
    t.ten = "Sách " + ma;
    t.tac_gia = "Tác giả";
    t.so_ban = so_ban;
    return t;
}
}  // namespace

void test_thu_vien() {
    ThuVien tv(3);
    KIEM_TRA(tv.them_tai_lieu(tai_lieu("S1", 1)) == KetQua::ThanhCong);
    KIEM_TRA(tv.them_tai_lieu(tai_lieu("S2", 2)) == KetQua::ThanhCong);
    KIEM_TRA(tv.them_tai_lieu(tai_lieu("S1", 3)) == KetQua::TrungMa);
    KIEM_TRA(tv.them_tai_lieu(tai_lieu("S3", 0)) == KetQua::DuLieuSai);
    tv.hoan_tat_nap();

    // MC1
    KIEM_TRA(tv.tra_cuu("S9") == nullptr);
    KIEM_TRA(tv.tra_cuu("S2")->so_ban_con == 2);

    // Mượn hết bản, hạn trả = ngày mượn + 14
    PhieuMuon p1, p2, p3;
    KIEM_TRA(tv.muon("S1", "TV1", {20261201, 1}, &p1) == KetQua::ThanhCong);
    KIEM_TRA(p1.han_tra == 20261215 && tv.tra_cuu("S1")->so_ban_con == 0);
    KIEM_TRA(tv.muon("S1", "TV2", {20261201, 2}) == KetQua::HetBan);
    KIEM_TRA(tv.muon("S9", "TV2", {20261201, 2}) == KetQua::KhongCoTaiLieu);
    KIEM_TRA(tv.muon("S2", "", {20261201, 2}) == KetQua::DuLieuSai);
    KIEM_TRA(tv.muon("S2", "TV3", {20261220, 3}, &p2) == KetQua::ThanhCong);   // hạn 03/01/2027
    KIEM_TRA(p2.han_tra == 20270103);
    KIEM_TRA(tv.dat_truoc("S2", "TV5") == KetQua::ConBan);  // còn 1 bản: không cho đặt trước
    KIEM_TRA(tv.muon("S2", "TV4", {20261201, 4}, &p3) == KetQua::ThanhCong);   // hạn 15/12/2026

    // MC2: trùng hạn trả xếp theo mã phiếu, khoảng qua năm mới
    KIEM_TRA(ma_phieu(tv.phieu_trong_khoang(20261215, 20261215)) == (std::vector<std::string>{p1.ma_phieu, p3.ma_phieu}));
    KIEM_TRA(tv.phieu_trong_khoang(20261201, 20270131).size() == 3);

    // YC3: hết bản thì được đặt trước, theo thứ tự đến
    KIEM_TRA(tv.dat_truoc("S1", "TV5") == KetQua::ThanhCong);
    KIEM_TRA(tv.dat_truoc("S1", "TV6") == KetQua::ThanhCong);
    KIEM_TRA(tv.dat_truoc("S1", "TV5") == KetQua::DaTrongHangCho);
    KIEM_TRA(tv.huy_dat_truoc("S1", "TV7") == KetQua::KhongTrongHangCho);
    KIEM_TRA(tv.hang_cho("S1") == (std::vector<std::string>{"TV5", "TV6"}));

    // Có người chờ thì không cho gia hạn; quá hạn cũng không
    KIEM_TRA(tv.gia_han(p1.ma_phieu, 7, 20261210) == KetQua::CoNguoiCho);
    KIEM_TRA(tv.gia_han(p3.ma_phieu, 7, 20261216) == KetQua::QuaHan);
    KIEM_TRA(tv.gia_han(p3.ma_phieu, 7, 20261214) == KetQua::ThanhCong);
    KIEM_TRA(tv.tra_cuu_phieu(p3.ma_phieu)->han_tra == 20261222);
    KIEM_TRA(ma_phieu(tv.phieu_trong_khoang(20261215, 20261215)) == (std::vector<std::string>{p1.ma_phieu}));

    // Trả S1: bản chuyển ngay cho TV5, hàng chờ còn TV6
    PhieuMuon tiep;
    KIEM_TRA(tv.tra(p1.ma_phieu, {20261205, 10}, &tiep) == KetQua::ThanhCong);
    KIEM_TRA(tiep.ma_thanh_vien == "TV5" && tiep.han_tra == 20261219);
    KIEM_TRA(tv.tra_cuu("S1")->so_ban_con == 0 && tv.tra_cuu("S1")->luot_muon == 2);
    KIEM_TRA(tv.hang_cho("S1") == (std::vector<std::string>{"TV6"}));
    KIEM_TRA(tv.tra(p1.ma_phieu, {20261206, 11}) == KetQua::PhieuDaTra);
    KIEM_TRA(tv.tra("P404", {20261206, 11}) == KetQua::KhongCoPhieu);
    KIEM_TRA(tv.phieu_trong_khoang(20261215, 20261215).empty());  // phiếu đã trả rời MC2

    // Hủy người cuối: hàng chờ biến mất, lần trả sau không trao cho ai
    KIEM_TRA(tv.huy_dat_truoc("S1", "TV6") == KetQua::ThanhCong && tv.hang_cho("S1").empty());
    PhieuMuon khong_ai;
    KIEM_TRA(tv.tra(tiep.ma_phieu, {20261206, 12}, &khong_ai) == KetQua::ThanhCong && khong_ai.ma_phieu.empty());
    KIEM_TRA(tv.tra_cuu("S1")->so_ban_con == 1);

    // YC4: N = 3, S1 vừa trả nằm đầu
    const auto gd = tv.gan_day(10);
    KIEM_TRA(gd.size() == 2 && gd[0].ma_tai_lieu == "S1" && gd[0].thao_tac == ThaoTac::Tra && gd[1].ma_tai_lieu == "S2");

    // YC5: S1 2 lượt, S2 2 lượt -> cùng lượt thì mã nhỏ trước
    const auto qt = tv.quan_tam_nhat(5);
    KIEM_TRA(qt.size() == 2 && qt[0].ma_tai_lieu == "S1" && qt[1].ma_tai_lieu == "S2");

    // Mã phiếu mới không trùng mã đã nạp
    ThuVien tv2;
    tv2.them_tai_lieu(tai_lieu("A", 5));
    PhieuMuon cu;
    cu.ma_phieu = "P0000041"; cu.ma_tai_lieu = "A"; cu.ma_thanh_vien = "TV1";
    cu.ngay_muon = 20261101; cu.han_tra = 20261115;
    KIEM_TRA(tv2.nap_phieu(cu) == KetQua::ThanhCong);
    KIEM_TRA(tv2.nap_phieu(cu) == KetQua::TrungMa);
    cu.ma_phieu = "P0000050"; cu.han_tra = 20261031;  // hạn trước ngày mượn
    KIEM_TRA(tv2.nap_phieu(cu) == KetQua::DuLieuSai);
    tv2.hoan_tat_nap();
    PhieuMuon moi;
    KIEM_TRA(tv2.muon("A", "TV2", {20261201, 1}, &moi) == KetQua::ThanhCong && moi.ma_phieu == "P0000042");

    // Nhiều tài liệu cùng có người chờ: không lẫn hàng, duyệt ra đúng thứ tự để lưu
    ThuVien tv3;
    for (const char* ma : {"A", "B", "C"}) {
        tv3.them_tai_lieu(tai_lieu(ma, 1));
    }
    tv3.nap_hang_cho("A", "TV2"); tv3.nap_hang_cho("B", "TV9"); tv3.nap_hang_cho("A", "TV1");
    KIEM_TRA(tv3.nap_hang_cho("A", "TV2") == KetQua::DaTrongHangCho);
    KIEM_TRA(tv3.nap_hang_cho("X", "TV2") == KetQua::KhongCoTaiLieu);
    KIEM_TRA(tv3.hang_cho("A") == (std::vector<std::string>{"TV2", "TV1"}));
    KIEM_TRA(tv3.hang_cho("B") == (std::vector<std::string>{"TV9"}) && tv3.hang_cho("C").empty());
    int so_hang = 0, dung = 0;
    tv3.duyet_hang_cho([&](const std::string& ma, const std::vector<std::string>& ds) {
        ++so_hang;
        dung += ds == tv3.hang_cho(ma);
    });
    KIEM_TRA(so_hang == 2 && dung == 2);
}
