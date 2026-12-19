// Test YC4 theo ví dụ và trường hợp biên trong D2.
#include <iostream>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/gan_day.h"

namespace {

int so_sai = 0;

void kiem_tra(bool dung, const std::string& ten) {
    if (!dung) {
        ++so_sai;
        std::cout << "SAI: " << ten << "\n";
    }
}

// Ghép các mã thành chuỗi "C,A,B" để dễ so sánh.
std::string cac_ma(const DanhSachGanDay& ds, std::size_t k = 1000000) {
    std::string s;
    for (const MucGanDay& m : ds.lay(k)) {
        s += (s.empty() ? "" : ",") + m.ma_tai_lieu;
    }
    return s;
}

void test_vi_du_trong_d2() {
    DanhSachGanDay ds(3);
    ds.ghi_nhan("A", ThaoTac::Muon, 1);
    kiem_tra(cac_ma(ds) == "A", "buoc 1");
    ds.ghi_nhan("B", ThaoTac::Muon, 2);
    kiem_tra(cac_ma(ds) == "B,A", "buoc 2");
    ds.ghi_nhan("A", ThaoTac::Tra, 3);
    kiem_tra(cac_ma(ds) == "A,B", "buoc 3: chuyen len dau, khong trung");
    kiem_tra(ds.lay(1)[0].thao_tac == ThaoTac::Tra && ds.lay(1)[0].thoi_diem == 3,
             "buoc 3: cap nhat thao tac va thoi diem");
    ds.ghi_nhan("C", ThaoTac::Muon, 4);
    kiem_tra(cac_ma(ds) == "C,A,B", "buoc 4");
    ds.ghi_nhan("D", ThaoTac::Muon, 5);
    kiem_tra(cac_ma(ds) == "D,C,A", "buoc 5: loai B");
    ds.ghi_nhan("C", ThaoTac::Tra, 6);
    kiem_tra(cac_ma(ds) == "C,D,A", "buoc 6: khong loai tai lieu nao");
}

void test_truong_hop_bien() {
    DanhSachGanDay ds(3);
    kiem_tra(ds.lay(5).empty() && ds.so_luong() == 0, "danh sach rong");
    kiem_tra(!ds.ghi_nhan("", ThaoTac::Muon, 1) && ds.so_luong() == 0, "ma rong");
    kiem_tra(!ds.xoa("X"), "xoa khi rong");

    ds.ghi_nhan("A", ThaoTac::Muon, 1);
    ds.ghi_nhan("A", ThaoTac::Tra, 2);
    ds.ghi_nhan("A", ThaoTac::Muon, 3);
    kiem_tra(cac_ma(ds) == "A" && ds.so_luong() == 1, "thao tac lien tiep cung tai lieu");

    ds.ghi_nhan("B", ThaoTac::Muon, 4);
    kiem_tra(cac_ma(ds, 99) == "B,A", "k lon hon so dang co");
    kiem_tra(cac_ma(ds, 1) == "B", "k nho hon so dang co");
    kiem_tra(cac_ma(ds, 0).empty(), "k = 0");

    ds.ghi_nhan("C", ThaoTac::Muon, 5);
    ds.ghi_nhan("A", ThaoTac::Tra, 5);
    kiem_tra(cac_ma(ds) == "A,C,B", "day, thao tac lai tai lieu dung cuoi; cung thoi diem");

    DanhSachGanDay mot(1);
    mot.ghi_nhan("A", ThaoTac::Muon, 1);
    mot.ghi_nhan("B", ThaoTac::Muon, 2);
    kiem_tra(cac_ma(mot) == "B", "N = 1");

    bool co_loi = false;
    try {
        DanhSachGanDay khong(0);
    } catch (const std::invalid_argument&) {
        co_loi = true;
    }
    kiem_tra(co_loi, "N = 0 bi tu choi");
}

void test_xoa() {
    for (const std::string ma : {"A", "B", "C"}) {  // cuối, giữa, đầu
        DanhSachGanDay ds(3);
        ds.ghi_nhan("A", ThaoTac::Muon, 1);
        ds.ghi_nhan("B", ThaoTac::Muon, 2);
        ds.ghi_nhan("C", ThaoTac::Muon, 3);
        kiem_tra(ds.xoa(ma) && !ds.xoa(ma) && ds.so_luong() == 2, "xoa " + ma);
        // Thêm đến khi đầy rồi vượt, để chắc chắn con trỏ cuối vẫn đúng.
        ds.ghi_nhan("X", ThaoTac::Muon, 4);
        ds.ghi_nhan("Y", ThaoTac::Muon, 5);
        ds.ghi_nhan("Z", ThaoTac::Muon, 6);
        kiem_tra(cac_ma(ds) == "Z,Y,X", "dung tiep sau khi xoa " + ma);
    }
}

// So với cách đơn giản: duyệt ngược toàn bộ lịch sử để tìm N mã khác nhau.
void test_ngau_nhien() {
    std::mt19937 rng(2026);
    for (std::size_t n : {1, 2, 5, 20}) {
        DanhSachGanDay ds(n);
        std::vector<std::string> lich_su;
        for (int i = 0; i < 2000; ++i) {
            const std::string ma = "TL" + std::to_string(rng() % 30);
            ds.ghi_nhan(ma, rng() % 2 ? ThaoTac::Muon : ThaoTac::Tra, i);
            lich_su.push_back(ma);

            std::vector<std::string> mong_doi;
            for (std::size_t j = lich_su.size(); j-- > 0 && mong_doi.size() < n;) {
                bool da_co = false;
                for (const std::string& m : mong_doi) da_co = da_co || m == lich_su[j];
                if (!da_co) mong_doi.push_back(lich_su[j]);
            }
            std::string s;
            for (const std::string& m : mong_doi) s += (s.empty() ? "" : ",") + m;
            if (cac_ma(ds) != s || ds.so_luong() != mong_doi.size()) {
                kiem_tra(false, "ngau nhien, N = " + std::to_string(n) + ", luot " + std::to_string(i));
                return;
            }
        }
    }
}

}  // namespace

int test_gan_day() {
    so_sai = 0;
    test_vi_du_trong_d2();
    test_truong_hop_bien();
    test_xoa();
    test_ngau_nhien();
    std::cout << "YC4: " << (so_sai == 0 ? "dat" : std::to_string(so_sai) + " kiem tra sai") << "\n";
    return so_sai;
}
