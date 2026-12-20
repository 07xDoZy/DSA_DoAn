// Test YC5: đống nhỏ nhất và chọn top K, so với sắp xếp toàn bộ.
#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "core/quan_tam.h"
#include "tests/kiem_thu.h"

void test_quan_tam() {
    BoChonTopK k0(0);
    k0.xet("A", 5);
    KIEM_TRA(k0.ket_qua().empty());

    BoChonTopK b(3);
    b.xet("C", 5); b.xet("A", 5); b.xet("B", 9); b.xet("D", 1);
    const auto kq = b.ket_qua();
    KIEM_TRA(kq.size() == 3 && kq[0].ma_tai_lieu == "B" && kq[1].ma_tai_lieu == "A" && kq[2].ma_tai_lieu == "C");

    BoChonTopK it(10);  // K lớn hơn số tài liệu
    it.xet("X", 1); it.xet("Y", 2);
    const auto kq2 = it.ket_qua();
    KIEM_TRA(kq2.size() == 2 && kq2[0].ma_tai_lieu == "Y");

    std::mt19937 r(5);
    int sai = 0;
    for (int lan = 0; lan < 200; ++lan) {
        std::vector<MucQuanTam> tat_ca;
        const std::size_t n = r() % 300, k = r() % 40;
        BoChonTopK chon(k);
        for (std::size_t i = 0; i < n; ++i) {
            tat_ca.push_back({"TL" + std::to_string(i), static_cast<int>(r() % 20)});  // nhiều lượt bằng nhau
            chon.xet(tat_ca.back().ma_tai_lieu, tat_ca.back().luot_muon);
        }
        std::sort(tat_ca.begin(), tat_ca.end(), [](const MucQuanTam& a, const MucQuanTam& c) { return xep_sau(c, a); });
        tat_ca.resize(std::min(n, k));
        const auto ket = chon.ket_qua();
        sai += ket.size() != tat_ca.size();
        for (std::size_t i = 0; i < ket.size() && i < tat_ca.size(); ++i) sai += ket[i].ma_tai_lieu != tat_ca[i].ma_tai_lieu;
    }
    KIEM_TRA(sai == 0);
}

