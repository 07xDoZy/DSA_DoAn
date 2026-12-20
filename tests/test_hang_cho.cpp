// Test cho YC3 (TV3): HangDoi (hàng đợi tự cài đặt), HangCho và quy tắc đặt trước.
// Được gọi từ tests/test_main.cpp. Dùng khung chung tests/kiem_thu.h.
#include <string>
#include <utility>
#include <vector>

#include "core/hang_cho.h"
#include "core/thu_vien.h"
#include "tests/kiem_thu.h"

static void test_hang_doi() {
    HangDoi q;
    std::string s;
    KIEM_TRA(q.rong());
    KIEM_TRA(!q.lay_dau(s));  // lấy từ hàng rỗng
    KIEM_TRA(q.xem_dau() == nullptr);

    q.them("a"); q.them("b"); q.them("c");
    KIEM_TRA(q.kich_thuoc() == 3);
    KIEM_TRA(*q.xem_dau() == "a");
    KIEM_TRA(q.lay_dau(s) && s == "a");  // FIFO
    KIEM_TRA(q.lay_dau(s) && s == "b");
    KIEM_TRA(q.lay_dau(s) && s == "c");
    KIEM_TRA(q.rong());
    q.them("d");  // dùng lại sau khi rỗng (con trỏ đuôi đã được đặt lại)
    KIEM_TRA(q.kich_thuoc() == 1 && *q.xem_dau() == "d");

    HangDoi h;  // hủy ở giữa / đuôi / đầu / không có
    h.them("1"); h.them("2"); h.them("3"); h.them("4");
    KIEM_TRA(!h.huy("x"));
    KIEM_TRA(h.huy("2"));  // giữa
    KIEM_TRA(h.huy("4"));  // đuôi: cuoi_ phải lùi về nút "3"
    h.them("5");           // nếu cuoi_ sai, nút "5" sẽ không nối vào hàng
    KIEM_TRA(h.huy("1"));  // đầu
    const auto v = h.sao_chep();
    KIEM_TRA(v.size() == 2 && v[0] == "3" && v[1] == "5");
    KIEM_TRA(h.vi_tri("3") == 1 && h.vi_tri("5") == 2 && h.vi_tri("9") == 0);

    HangDoi mot;  // hủy phần tử duy nhất: cả đầu lẫn đuôi về rỗng
    mot.them("x");
    KIEM_TRA(mot.huy("x") && mot.rong() && mot.xem_dau() == nullptr);
    mot.them("y");
    KIEM_TRA(mot.kich_thuoc() == 1 && *mot.xem_dau() == "y");

    HangDoi m = std::move(h);  // chuyển quyền sở hữu
    KIEM_TRA(m.kich_thuoc() == 2 && h.rong());
}

static void test_lop_hang_cho() {
    HangCho hc;
    std::string tv;
    KIEM_TRA(!hc.co_nguoi_cho("TL1"));  // chưa ai chờ -> được gia hạn
    KIEM_TRA(!hc.tra_ve_nguoi_dau("TL1", tv));
    KIEM_TRA(hc.dat_truoc("TL1", "A") == KetQuaDatTruoc::ThanhCong);
    KIEM_TRA(hc.dat_truoc("TL1", "B") == KetQuaDatTruoc::ThanhCong);
    KIEM_TRA(hc.dat_truoc("TL1", "A") == KetQuaDatTruoc::DaCoTrongHang);
    KIEM_TRA(hc.dat_truoc("TL2", "A") == KetQuaDatTruoc::ThanhCong);  // tài liệu khác
    KIEM_TRA(hc.co_nguoi_cho("TL1") && hc.so_nguoi_cho("TL1") == 2);
    KIEM_TRA(hc.vi_tri("TL1", "B") == 2);

    KIEM_TRA(hc.tra_ve_nguoi_dau("TL1", tv) && tv == "A");  // đến trước được trước
    KIEM_TRA(hc.co_nguoi_cho("TL1"));                       // B còn chờ -> cấm gia hạn
    KIEM_TRA(hc.tra_ve_nguoi_dau("TL1", tv) && tv == "B");
    KIEM_TRA(!hc.co_nguoi_cho("TL1"));                      // hết người -> gia hạn lại được
    KIEM_TRA(hc.so_tai_lieu_co_nguoi_cho() == 1);

    hc.dat_truoc("TL3", "X"); hc.dat_truoc("TL3", "Y"); hc.dat_truoc("TL3", "Z");
    KIEM_TRA(hc.huy_dat_truoc("TL3", "Y"));
    KIEM_TRA(!hc.huy_dat_truoc("TL3", "Y"));
    KIEM_TRA(hc.tra_ve_nguoi_dau("TL3", tv) && tv == "X");
    KIEM_TRA(hc.tra_ve_nguoi_dau("TL3", tv) && tv == "Z");
    KIEM_TRA(!hc.co_nguoi_cho("TL3"));
    KIEM_TRA(hc.huy_dat_truoc("TL2", "A"));  // hủy người duy nhất
    KIEM_TRA(hc.so_tai_lieu_co_nguoi_cho() == 0);

    // xuat_tat_ca: các cặp của cùng một tài liệu nằm liền nhau, đúng thứ tự hàng
    hc.dat_truoc("P", "1"); hc.dat_truoc("Q", "9"); hc.dat_truoc("P", "2"); hc.dat_truoc("Q", "8");
    const auto cap = hc.xuat_tat_ca();
    KIEM_TRA(cap.size() == 4);
    std::vector<std::string> p, q;
    for (const auto& c : cap) (c.first == "P" ? p : q).push_back(c.second);
    KIEM_TRA(p == (std::vector<std::string>{"1", "2"}) && q == (std::vector<std::string>{"9", "8"}));
}

// Quy tắc ở ThuVien::dat_truoc: người đang mượn tài liệu thì không được đặt trước chính nó.
static void test_dat_truoc_dang_muon() {
    ThuVien tv;
    TaiLieu a;
    a.ma = "S1"; a.ten = "Sách 1"; a.so_ban = 1;
    TaiLieu b;
    b.ma = "S2"; b.ten = "Sách 2"; b.so_ban = 2;
    tv.them_tai_lieu(a);
    tv.them_tai_lieu(b);
    tv.hoan_tat_nap();

    PhieuMuon p1, p2;
    KIEM_TRA(tv.muon("S1", "TV1", {20261201, 1}, &p1) == KetQua::ThanhCong);  // S1 hết bản
    KIEM_TRA(tv.dat_truoc("S1", "TV1") == KetQua::DangMuon);                  // chính TV1 đang giữ
    KIEM_TRA(tv.hang_cho("S1").empty());
    KIEM_TRA(tv.dat_truoc("S1", "TV2") == KetQua::ThanhCong);                 // người khác thì được

    // TV1 trả: TV2 (đầu hàng) được mượn ngay, TV1 không còn giữ bản nào nên đặt trước được
    KIEM_TRA(tv.tra(p1.ma_phieu, {20261205, 2}, &p2) == KetQua::ThanhCong && p2.ma_thanh_vien == "TV2");
    KIEM_TRA(tv.dat_truoc("S1", "TV2") == KetQua::DangMuon);
    KIEM_TRA(tv.dat_truoc("S1", "TV1") == KetQua::ThanhCong);
    KIEM_TRA(tv.hang_cho("S1") == (std::vector<std::string>{"TV1"}));

    // Còn bản trên kệ thì vẫn báo ConBan (mượn luôn), không phải DangMuon
    KIEM_TRA(tv.muon("S2", "TV1", {20261201, 3}) == KetQua::ThanhCong);
    KIEM_TRA(tv.dat_truoc("S2", "TV1") == KetQua::ConBan);
}

void test_hang_cho() {
    test_hang_doi();
    test_lop_hang_cho();
    test_dat_truoc_dang_muon();
}
