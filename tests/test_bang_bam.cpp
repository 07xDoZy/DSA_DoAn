// Test MC1 (TV1): kiểm tra ca biên và so bảng băm với std::map qua chuỗi thao tác ngẫu nhiên.
#include <cstddef>
#include <map>
#include <random>
#include <string>

#include "core/bang_bam.h"
#include "tests/kiem_thu.h"

void test_bang_bam() {
    BangBam<int> b(1);
    KIEM_TRA(b.tim("A") == nullptr && b.so_luong() == 0);
    KIEM_TRA(!b.xoa("A"));
    KIEM_TRA(b.them("A", 1) != nullptr);
    KIEM_TRA(b.them("A", 2) == nullptr && *b.tim("A") == 1);  // trùng khóa: giữ giá trị cũ
    KIEM_TRA(b.them("", 5) != nullptr && *b.tim("") == 5);    // khóa rỗng vẫn là khóa hợp lệ

    // Con trỏ phải còn đúng sau khi giãn nở nhiều lần.
    int* giu = b.tim("A");
    for (int i = 0; i < 1000; ++i) b.them("K" + std::to_string(i), i);
    KIEM_TRA(giu == b.tim("A") && *giu == 1);
    KIEM_TRA(b.so_luong() <= b.so_o());  // hệ số tải <= 1

    BangBam<int> bang;
    std::map<std::string, int> doi_chung;
    std::mt19937 r(1);
    int sai = 0;
    for (int buoc = 0; buoc < 20000; ++buoc) {
        const std::string k = "TL" + std::to_string(r() % 3000);
        switch (r() % 3) {
            case 0: sai += (bang.them(k, buoc) != nullptr) != doi_chung.emplace(k, buoc).second; break;
            case 1: sai += bang.xoa(k) != (doi_chung.erase(k) == 1); break;
            default: {
                const int* v = bang.tim(k);
                auto it = doi_chung.find(k);
                sai += (v == nullptr) != (it == doi_chung.end()) || (v != nullptr && *v != it->second);
            }
        }
    }
    KIEM_TRA(sai == 0);
    KIEM_TRA(bang.so_luong() == doi_chung.size());
    std::size_t dem = 0;
    bang.duyet([&](const std::string& k, int v) { dem += doi_chung.count(k) == 1 && doi_chung[k] == v; });
    KIEM_TRA(dem == doi_chung.size());

    // Hàm băm rải đều: 100.000 mã liên tiếp không được dồn vào một ô.
    BangBam<int> lon;
    for (int i = 0; i < 100000; ++i) lon.them("TL" + std::to_string(100000 + i), i);
    KIEM_TRA(lon.chuoi_dai_nhat() <= 12);

    // Ca biên bổ sung: bảng rỗng, cập nhật qua con trỏ và xóa rồi thêm lại đúng mã đó.
    BangBam<int> rong;
    std::size_t dem_rong = 0;
    rong.duyet([&](const std::string&, int) { ++dem_rong; });
    KIEM_TRA(dem_rong == 0 && rong.chuoi_dai_nhat() == 0);

    int* con_tro = rong.them("TL000001", 10);
    KIEM_TRA(con_tro != nullptr);
    *con_tro = 99;
    KIEM_TRA(*rong.tim("TL000001") == 99);
    KIEM_TRA(rong.xoa("TL000001") && rong.tim("TL000001") == nullptr && rong.so_luong() == 0);
    KIEM_TRA(rong.them("TL000001", 20) != nullptr && *rong.tim("TL000001") == 20);
}
