// Test YC4 theo ví dụ và trường hợp biên trong D2.
#include <random>
#include <stdexcept>
#include <string>
#include <vector>

#include "core/gan_day.h"
#include "tests/kiem_thu.h"

namespace {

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
    KIEM_TRA(cac_ma(ds) == "A");  // bước 1
    ds.ghi_nhan("B", ThaoTac::Muon, 2);
    KIEM_TRA(cac_ma(ds) == "B,A");  // bước 2
    ds.ghi_nhan("A", ThaoTac::Tra, 3);
    KIEM_TRA(cac_ma(ds) == "A,B");  // bước 3: chuyển lên đầu, không trùng
    KIEM_TRA(ds.lay(1)[0].thao_tac == ThaoTac::Tra && ds.lay(1)[0].thoi_diem == 3);
    ds.ghi_nhan("C", ThaoTac::Muon, 4);
    KIEM_TRA(cac_ma(ds) == "C,A,B");  // bước 4
    ds.ghi_nhan("D", ThaoTac::Muon, 5);
    KIEM_TRA(cac_ma(ds) == "D,C,A");  // bước 5: loại B
    ds.ghi_nhan("C", ThaoTac::Tra, 6);
    KIEM_TRA(cac_ma(ds) == "C,D,A");  // bước 6: không loại tài liệu nào
}

void test_truong_hop_bien() {
    DanhSachGanDay ds(3);
    KIEM_TRA(ds.lay(5).empty() && ds.so_luong() == 0);  // danh sách rỗng
    KIEM_TRA(!ds.ghi_nhan("", ThaoTac::Muon, 1) && ds.so_luong() == 0);  // mã rỗng
    KIEM_TRA(!ds.xoa("X"));  // xóa khi rỗng

    ds.ghi_nhan("A", ThaoTac::Muon, 1);
    ds.ghi_nhan("A", ThaoTac::Tra, 2);
    ds.ghi_nhan("A", ThaoTac::Muon, 3);
    KIEM_TRA(cac_ma(ds) == "A" && ds.so_luong() == 1);  // thao tác liên tiếp cùng tài liệu

    ds.ghi_nhan("B", ThaoTac::Muon, 4);
    KIEM_TRA(cac_ma(ds, 99) == "B,A");  // k lớn hơn số đang có
    KIEM_TRA(cac_ma(ds, 1) == "B");  // k nhỏ hơn số đang có
    KIEM_TRA(cac_ma(ds, 0).empty());  // k = 0

    ds.ghi_nhan("C", ThaoTac::Muon, 5);
    ds.ghi_nhan("A", ThaoTac::Tra, 5);
    KIEM_TRA(cac_ma(ds) == "A,C,B");  // đầy, thao tác lại tài liệu đứng cuối; cùng thời điểm

    DanhSachGanDay mot(1);
    mot.ghi_nhan("A", ThaoTac::Muon, 1);
    mot.ghi_nhan("B", ThaoTac::Muon, 2);
    KIEM_TRA(cac_ma(mot) == "B");  // N = 1

    bool co_loi = false;
    try {
        DanhSachGanDay khong(0);
    } catch (const std::invalid_argument&) {
        co_loi = true;
    }
    KIEM_TRA(co_loi);  // N = 0 bị từ chối
}

void test_xoa() {
    for (const std::string ma : {"A", "B", "C"}) {  // cuối, giữa, đầu
        DanhSachGanDay ds(3);
        ds.ghi_nhan("A", ThaoTac::Muon, 1);
        ds.ghi_nhan("B", ThaoTac::Muon, 2);
        ds.ghi_nhan("C", ThaoTac::Muon, 3);
        KIEM_TRA(ds.xoa(ma) && !ds.xoa(ma) && ds.so_luong() == 2);
        // Thêm đến khi đầy rồi vượt, để chắc chắn con trỏ cuối vẫn đúng.
        ds.ghi_nhan("X", ThaoTac::Muon, 4);
        ds.ghi_nhan("Y", ThaoTac::Muon, 5);
        ds.ghi_nhan("Z", ThaoTac::Muon, 6);
        KIEM_TRA(cac_ma(ds) == "Z,Y,X");
    }
}

// So với cách đơn giản: duyệt ngược toàn bộ lịch sử để tìm N mã khác nhau.
void test_ngau_nhien() {
    std::mt19937 rng(2026);
    for (std::size_t n : {1, 2, 5, 20}) {
        DanhSachGanDay ds(n);
        std::vector<std::string> lich_su;
        int sai = 0;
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
            sai += cac_ma(ds) != s || ds.so_luong() != mong_doi.size();
        }
        KIEM_TRA(sai == 0);
    }
}

}  // namespace

void test_gan_day() {
    test_vi_du_trong_d2();
    test_truong_hop_bien();
    test_xoa();
    test_ngau_nhien();
}
