// Chạy toàn bộ test của nhóm. Mã thoát 0 nghĩa là mọi test đều đạt.
#include <iostream>

#include "tests/kiem_thu.h"

void test_bang_bam();   // TV1 - MC1
void test_han_tra();    // TV2 - MC2
void test_hang_cho();   // TV3 - YC3
int test_gan_day();     // TV4 - YC4 (trả về số kiểm tra sai)
void test_quan_tam();   // TV5 - YC5
void test_thu_vien();   // TV4 - ghép nối các phần
void test_luu_tru();    // TV3 - nạp/lưu CSV

int main() {
    struct { const char* ten; void (*ham)(); } ds[] = {
        {"MC1 bang bam", test_bang_bam}, {"MC2 han tra", test_han_tra},
        {"YC3 hang cho", test_hang_cho}, {"YC5 quan tam", test_quan_tam},
        {"Ghep noi", test_thu_vien},     {"Luu tru", test_luu_tru},
    };
    for (const auto& t : ds) {
        const int truoc = kiem_thu::so_sai();
        t.ham();
        std::cout << (kiem_thu::so_sai() == truoc ? "[DAT] " : "[SAI] ") << t.ten << "\n";
    }
    const int sai_yc4 = test_gan_day();
    kiem_thu::so_sai() += sai_yc4;
    std::cout << (sai_yc4 == 0 ? "[DAT] " : "[SAI] ") << "YC4 gan day\n";

    std::cout << "\n" << kiem_thu::so_lan() << " kiem tra (chua tinh YC4), "
              << kiem_thu::so_sai() << " sai\n"
              << (kiem_thu::so_sai() == 0 ? "TAT CA TEST DAT\n" : "CO TEST BI SAI\n");
    return kiem_thu::so_sai() == 0 ? 0 : 1;
}

