// Test MC2: sắp xếp trộn và truy vấn khoảng, so với cách làm đơn giản.
#include <algorithm>
#include <random>
#include <string>
#include <vector>

#include "core/han_tra.h"
#include "core/ban_ghi.h"
#include "tests/kiem_thu.h"


namespace {
std::vector<std::string> ma(const std::vector<MucHanTra>& ds) {
    std::vector<std::string> kq;
    for (const auto& m : ds) kq.push_back(m.ma_phieu);
    return kq;
}
std::vector<MucHanTra> loc(const std::vector<MucHanTra>& ds, int tu, int den) {
    std::vector<MucHanTra> kq;
    for (const auto& m : ds) if (m.han_tra >= tu && m.han_tra <= den) kq.push_back(m);
    std::sort(kq.begin(), kq.end(), dung_truoc);
    return kq;
}
void test_ngay() {
    // doc: ngày hợp lệ
    KIEM_TRA(ngay::doc("01/01/2026") == 20260101);
    KIEM_TRA(ngay::doc("29/02/2024") == 20240229);

    // doc: ngày không tồn tại hoặc sai định dạng thì trả về -1
    KIEM_TRA(ngay::doc("29/02/2026") == -1);
    KIEM_TRA(ngay::doc("30/02/2026") == -1);
    KIEM_TRA(ngay::doc("31/04/2026") == -1);
    KIEM_TRA(ngay::doc("32/01/2026") == -1);
    KIEM_TRA(ngay::doc("1-1-2026") == -1);
    KIEM_TRA(ngay::doc("") == -1);

    // hop_le: năm nhuận và ngày ngoài phạm vi
    KIEM_TRA(ngay::hop_le(20240229));
    KIEM_TRA(ngay::hop_le(20000229));
    KIEM_TRA(!ngay::hop_le(20260229));
    KIEM_TRA(!ngay::hop_le(19000229));
    KIEM_TRA(!ngay::hop_le(20261301));
    KIEM_TRA(!ngay::hop_le(20260100));

    // cong: qua tháng, qua năm, năm nhuận
    KIEM_TRA(ngay::cong(20261231, 1) == 20270101);
    KIEM_TRA(ngay::cong(20260228, 1) == 20260301);
    KIEM_TRA(ngay::cong(20240228, 1) == 20240229);
    KIEM_TRA(ngay::cong(20240229, 1) == 20240301);
    KIEM_TRA(ngay::cong(20261218, 14) == 20270101);

    // viet: có số 0 đứng đầu
    KIEM_TRA(ngay::viet(20260305) == "05/03/2026");
}
}  // namespace

void test_han_tra() {
    test_ngay();
    // Sắp xếp trộn: mảng rỗng, 1 phần tử, đã sắp, ngược, ngẫu nhiên.
    std::vector<MucHanTra> rong;
    sap_xep_tron(rong);
    KIEM_TRA(rong.empty());
    std::mt19937 r(2);
    for (int kieu = 0; kieu < 3; ++kieu) {
        std::vector<MucHanTra> a;
        for (int i = 0; i < 5000; ++i) a.push_back({20260101 + static_cast<int>(r() % 28), "P" + std::to_string(i)});
        if (kieu == 1) std::sort(a.begin(), a.end(), dung_truoc);
        if (kieu == 2) std::sort(a.begin(), a.end(), [](const MucHanTra& x, const MucHanTra& y) { return dung_truoc(y, x); });
        std::vector<MucHanTra> b = a;
        sap_xep_tron(a);
        std::sort(b.begin(), b.end(), dung_truoc);
        KIEM_TRA(ma(a) == ma(b));
    }

    // Ví dụ có biên: khoảng đóng, trùng hạn xếp theo mã phiếu.
    DanhMucHanTra d;
    d.nap({{20261210, "P3"}, {20261205, "P2"}, {20261210, "P1"}, {20261220, "P4"}});
    KIEM_TRA(ma(d.trong_khoang(20261205, 20261210)) == (std::vector<std::string>{"P2", "P1", "P3"}));
    KIEM_TRA(ma(d.trong_khoang(20261210, 20261210)) == (std::vector<std::string>{"P1", "P3"}));  // A = B
    KIEM_TRA(d.trong_khoang(20261211, 20261219).empty());   // khoảng rỗng ở giữa
    KIEM_TRA(d.trong_khoang(20270101, 20271231).empty());   // ngoài dữ liệu
    KIEM_TRA(d.trong_khoang(20261220, 20261201).empty());   // A > B
    KIEM_TRA(d.xoa({20261210, "P1"}) && !d.xoa({20261210, "P1"}));
    KIEM_TRA(!d.xoa({20261211, "P3"}));                      // đúng mã, sai hạn
    d.them({20261201, "P9"});
    KIEM_TRA(ma(d.trong_khoang(20261101, 20261231)) == (std::vector<std::string>{"P9", "P2", "P3", "P4"}));

    // Thêm/xóa ngẫu nhiên rồi truy vấn, so với lọc + sắp xếp toàn bộ.
    DanhMucHanTra dm;
    std::vector<MucHanTra> doi_chung;
    int sai = 0;
    for (int buoc = 0; buoc < 4000; ++buoc) {
        if (r() % 3 != 0 || doi_chung.empty()) {
            MucHanTra m{20260101 + static_cast<int>(r() % 28), "P" + std::to_string(buoc)};
            dm.them(m);
            doi_chung.push_back(m);
        } else {
            const std::size_t i = r() % doi_chung.size();
            sai += !dm.xoa(doi_chung[i]);
            doi_chung.erase(doi_chung.begin() + static_cast<std::ptrdiff_t>(i));
        }
        const int tu = 20260101 + static_cast<int>(r() % 28), den = tu + static_cast<int>(r() % 5);
        sai += ma(dm.trong_khoang(tu, den)) != ma(loc(doi_chung, tu, den));
    }
    KIEM_TRA(sai == 0);
    KIEM_TRA(dm.so_luong() == doi_chung.size());
}
