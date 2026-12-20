// tests/test_hang_cho.cpp -- TV3. Gọi test_hang_cho() trong tests/test_main.cpp.
// Trả về số kiểm tra thất bại (0 = đạt hết).
#include <cstdio>
#include <utility>
#include <string>
#include "../core/hang_cho.h"
#include "../persistence/luu_tru_hang_cho.h"

static int g_loi = 0;
#define KIEM_TRA(dk) do { if (!(dk)) { ++g_loi; \
    std::printf("  [FAIL] %s (dong %d)\n", #dk, __LINE__); } } while (0)

static void test_hang_doi() {
    HangDoi q;
    std::string s;
    KIEM_TRA(q.rong());
    KIEM_TRA(!q.lay_dau(s));                 // lấy từ hàng rỗng
    KIEM_TRA(q.xem_dau() == nullptr);
    q.them("a"); q.them("b"); q.them("c");
    KIEM_TRA(q.kich_thuoc() == 3);
    KIEM_TRA(*q.xem_dau() == "a");
    KIEM_TRA(q.lay_dau(s) && s == "a");      // FIFO
    KIEM_TRA(q.lay_dau(s) && s == "b");
    KIEM_TRA(q.lay_dau(s) && s == "c");
    KIEM_TRA(q.rong());
    q.them("d");                             // dùng lại sau khi rỗng (đuôi được reset)
    KIEM_TRA(q.kich_thuoc() == 1 && *q.xem_dau() == "d");

    HangDoi h;                               // hủy: đầu / giữa / đuôi / không có
    h.them("1"); h.them("2"); h.them("3"); h.them("4");
    KIEM_TRA(!h.huy("x"));
    KIEM_TRA(h.huy("2"));                    // giữa
    KIEM_TRA(h.huy("4"));                    // đuôi
    h.them("5");                             // đuôi phải được cập nhật đúng
    KIEM_TRA(h.huy("1"));                    // đầu
    auto v = h.sao_chep();
    KIEM_TRA(v.size() == 2 && v[0] == "3" && v[1] == "5");
    KIEM_TRA(h.vi_tri("3") == 1 && h.vi_tri("5") == 2 && h.vi_tri("9") == 0);

    HangDoi m = std::move(h);                // move
    KIEM_TRA(m.kich_thuoc() == 2 && h.rong());
}

static void test_lop_hang_cho() {
    HangCho hc;
    std::string tv;
    KIEM_TRA(!hc.co_nguoi_cho("TL1"));       // chưa ai chờ -> được gia hạn
    KIEM_TRA(!hc.tra_ve_nguoi_dau("TL1", tv));
    KIEM_TRA(hc.dat_truoc("TL1", "A") == KetQuaDatTruoc::ThanhCong);
    KIEM_TRA(hc.dat_truoc("TL1", "B") == KetQuaDatTruoc::ThanhCong);
    KIEM_TRA(hc.dat_truoc("TL1", "A") == KetQuaDatTruoc::DaCoTrongHang);
    KIEM_TRA(hc.dat_truoc("TL2", "A") == KetQuaDatTruoc::ThanhCong); // khác tài liệu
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
    KIEM_TRA(hc.huy_dat_truoc("TL2", "A"));                 // hủy người duy nhất
    KIEM_TRA(hc.so_tai_lieu_co_nguoi_cho() == 0);
}

static void test_luu_tru() {
    const std::string f = "hang_cho_test.csv";
    HangCho a;
    KIEM_TRA(nap_hang_cho("khong_ton_tai_123.csv", a) && a.so_tai_lieu_co_nguoi_cho() == 0);
    a.dat_truoc("TL1", "C"); a.dat_truoc("TL1", "A"); a.dat_truoc("TL1", "B");
    a.dat_truoc("TL2", "Z");
    KIEM_TRA(luu_hang_cho(f, a));
    HangCho b;
    KIEM_TRA(nap_hang_cho(f, b));
    KIEM_TRA(b.so_nguoi_cho("TL1") == 3 && b.so_nguoi_cho("TL2") == 1);
    KIEM_TRA(b.vi_tri("TL1", "C") == 1 && b.vi_tri("TL1", "A") == 2 && b.vi_tri("TL1", "B") == 3);
    std::remove(f.c_str());
}

int test_hang_cho() {
    g_loi = 0;
    std::printf("[YC3] test_hang_doi\n");   test_hang_doi();
    std::printf("[YC3] test_lop_hang_cho\n"); test_lop_hang_cho();
    std::printf("[YC3] test_luu_tru\n");    test_luu_tru();
    std::printf("[YC3] %s (%d loi)\n", g_loi ? "THAT BAI" : "DAT", g_loi);
    return g_loi;
}

#ifdef HANG_CHO_TEST_STANDALONE
int main() { return test_hang_cho(); }
#endif
