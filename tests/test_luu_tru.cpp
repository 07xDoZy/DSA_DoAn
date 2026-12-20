// Test cho tầng lưu trữ CSV của TV3 (persistence/luu_tru.*). Gọi từ tests/test_main.cpp.
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

#include "core/thu_vien.h"
#include "persistence/luu_tru.h"
#include "tests/kiem_thu.h"

namespace fs = std::filesystem;

namespace {

// Thư mục tạm, tự xóa khi hết phạm vi.
struct ThuMucTam {
    fs::path duong_dan;
    explicit ThuMucTam(const std::string& ten) {
        duong_dan = fs::temp_directory_path() / ("dsa_yc3_" + ten);
        std::error_code ec;
        fs::remove_all(duong_dan, ec);
    }
    ~ThuMucTam() {
        std::error_code ec;
        fs::remove_all(duong_dan, ec);
    }
    std::string str() const { return duong_dan.string(); }
};

void viet_tep(const fs::path& p, const std::string& noi_dung) {
    std::ofstream ra(p, std::ios::binary);
    ra << noi_dung;
}

TaiLieu tai_lieu(const std::string& ma, const std::string& ten, const std::string& tac_gia, int so_ban) {
    TaiLieu t;
    t.ma = ma;
    t.ten = ten;
    t.tac_gia = tac_gia;
    t.so_ban = so_ban;
    return t;
}

bool co_loi_bat_dau_bang(const BaoCaoNap& bc, const std::string& tien_to) {
    for (const std::string& l : bc.loi) {
        if (l.compare(0, tien_to.size(), tien_to) == 0) return true;
    }
    return false;
}

bool con_file_tam(const fs::path& thu_muc) {
    for (const auto& e : fs::directory_iterator(thu_muc)) {
        if (e.path().extension() == ".tmp") return true;
    }
    return false;
}

void test_csv() {
    KIEM_TRA(tach_csv("a,b,c") == (std::vector<std::string>{"a", "b", "c"}));
    KIEM_TRA(tach_csv("a,\"b, c\",\"d \"\"x\"\"\",") == (std::vector<std::string>{"a", "b, c", "d \"x\"", ""}));
    KIEM_TRA(tach_csv("") == (std::vector<std::string>{""}));
    KIEM_TRA(tach_csv(",") == (std::vector<std::string>{"", ""}));
    KIEM_TRA(o_csv("Sách thường") == "Sách thường");
    KIEM_TRA(o_csv("a,b") == "\"a,b\"");
    KIEM_TRA(o_csv("nói \"hi\"") == "\"nói \"\"hi\"\"\"");
    KIEM_TRA(o_csv("dòng 1\ndòng 2") == "dòng 1 dòng 2");  // không để xuống dòng trong ô
    for (const char* o : {"x", "a,b", "\"", "\"\"", ",,", "a \"b\", c", " "}) {  // ghi rồi đọc lại
        KIEM_TRA(tach_csv(o_csv(o)) == (std::vector<std::string>{o}));
    }
}

void test_luu_roi_nap_lai() {
    ThuMucTam tam("luu_nap");
    ThuVien a;
    a.them_tai_lieu(tai_lieu("S1", "Sách \"A\", tập 1", "Nguyễn, Văn An", 2));
    a.them_tai_lieu(tai_lieu("S2", "Sách B", "Trần Bình", 1));
    PhieuMuon p1, p2;
    KIEM_TRA(a.muon("S2", "TV1", {20261201, 1}, &p1) == KetQua::ThanhCong);  // S2 hết bản
    KIEM_TRA(a.muon("S1", "TV2", {20261202, 2}, &p2) == KetQua::ThanhCong);
    KIEM_TRA(a.tra(p2.ma_phieu, {20261205, 3}) == KetQua::ThanhCong);        // phiếu đã trả
    KIEM_TRA(a.dat_truoc("S2", "TV8") == KetQua::ThanhCong);
    KIEM_TRA(a.dat_truoc("S2", "TV9") == KetQua::ThanhCong);
    KIEM_TRA(luu_du_lieu(tam.str(), a));
    KIEM_TRA(!con_file_tam(tam.duong_dan));

    ThuVien b;
    const BaoCaoNap bc = nap_du_lieu(tam.str(), b);
    KIEM_TRA(bc.co_du_lieu && bc.tai_lieu == 2 && bc.phieu == 2 && bc.hang_cho == 2 && bc.loi.empty());
    const TaiLieu* s1 = b.tra_cuu("S1");
    const TaiLieu* s2 = b.tra_cuu("S2");
    KIEM_TRA(s1 != nullptr && s2 != nullptr);
    if (s1 == nullptr || s2 == nullptr) return;
    KIEM_TRA(s1->ten == "Sách \"A\", tập 1" && s1->tac_gia == "Nguyễn, Văn An" && s1->so_ban == 2);
    KIEM_TRA(s1->so_ban_con == 2 && s1->luot_muon == 1);   // phiếu đã trả: bản về kệ, vẫn tính lượt
    KIEM_TRA(s2->so_ban_con == 0 && s2->luot_muon == 1);   // phiếu chưa trả: bản còn đang mượn
    KIEM_TRA(b.hang_cho("S2") == (std::vector<std::string>{"TV8", "TV9"}));  // đúng thứ tự
    KIEM_TRA(b.so_phieu() == 2 && b.so_phieu_chua_tra() == 1);
    KIEM_TRA(b.phieu_trong_khoang(20261215, 20261215).size() == 1);
    const PhieuMuon* da_tra = b.tra_cuu_phieu(p2.ma_phieu);
    KIEM_TRA(da_tra != nullptr && da_tra->da_tra() && da_tra->ngay_tra == 20261205);
    PhieuMuon moi;
    KIEM_TRA(b.muon("S1", "TV3", {20261210, 5}, &moi) == KetQua::ThanhCong);
    KIEM_TRA(moi.ma_phieu == "P0000003");  // mã mới không trùng mã đã nạp

    // Lưu lần nữa vào cùng thư mục: file cũ được thay, không để lại file tạm
    KIEM_TRA(luu_du_lieu(tam.str(), b));
    KIEM_TRA(!con_file_tam(tam.duong_dan));
    ThuVien c;
    nap_du_lieu(tam.str(), c);
    KIEM_TRA(c.tra_cuu("S1")->so_ban_con == 1 && c.so_phieu() == 3);
}

void test_dong_hong() {
    ThuMucTam tam("dong_hong");
    fs::create_directories(tam.duong_dan);
    viet_tep(tam.duong_dan / "tai_lieu.csv",
             "ma,ten,tac_gia,so_ban\n"
             "S1,Sách 1,An,2\n"
             "S2,Sách 2\n"          // dòng 3: thiếu cột
             "S3,Sách 3,Bình,abc\n" // dòng 4: số bản không phải số
             "S1,Trùng mã,An,1\n"   // dòng 5: trùng mã
             "S4,Sách 4,Chi,0\n");  // dòng 6: số bản không hợp lệ
    viet_tep(tam.duong_dan / "phieu_muon.csv",  // xuống dòng kiểu Windows
             "ma_phieu,ma_tai_lieu,ma_thanh_vien,ngay_muon,han_tra,ngay_tra\r\n"
             "P1,S1,TV1,20261201,20261215,0\r\n"
             "P9,S404,TV1,20261201,20261215,0\r\n"    // dòng 3: mã tài liệu không tồn tại
             "P10,S1,TV1,2026x,20261215,0\r\n"        // dòng 4: ngày không phải số
             "P11,S1,TV1\r\n"                         // dòng 5: thiếu cột
             "P12,S1,TV1,20261340,20261415,0\r\n"     // dòng 6: ngày không tồn tại
             "P13,S1,TV2,20261202,20261216,0\r\n"
             "P14,S1,TV3,20261203,20261217,0\r\n"     // dòng 8: quá số bản
             "P1,S1,TV9,20261201,20261215,20261203\r\n");  // dòng 9: trùng mã phiếu
    viet_tep(tam.duong_dan / "hang_cho.csv",
             "ma_tai_lieu,ma_thanh_vien\n"
             "S1,TV5\n"
             "S1,TV6\n"
             "S1,TV5\n"      // dòng 4: trùng người
             "S404,TV5\n"    // dòng 5: không có tài liệu
             "S1,\n");       // dòng 6: thiếu mã thành viên

    ThuVien tv;
    const BaoCaoNap bc = nap_du_lieu(tam.str(), tv);
    KIEM_TRA(bc.co_du_lieu);
    KIEM_TRA(bc.tai_lieu == 1 && bc.phieu == 2 && bc.hang_cho == 2);
    KIEM_TRA(bc.loi.size() == 4 + 6 + 3);  // dòng hỏng bị bỏ qua và được báo lại
    KIEM_TRA(co_loi_bat_dau_bang(bc, "tai_lieu.csv dòng 3:"));
    KIEM_TRA(co_loi_bat_dau_bang(bc, "phieu_muon.csv dòng 4:"));
    KIEM_TRA(co_loi_bat_dau_bang(bc, "hang_cho.csv dòng 5:"));
    KIEM_TRA(tv.so_tai_lieu() == 1 && tv.so_phieu() == 2 && tv.so_phieu_chua_tra() == 2);
    KIEM_TRA(tv.tra_cuu("S1")->so_ban_con == 0);
    KIEM_TRA(tv.hang_cho("S1") == (std::vector<std::string>{"TV5", "TV6"}));

    ThuMucTam bom("bom");  // file lưu từ Excel: có BOM ở đầu và xuống dòng \r\n
    fs::create_directories(bom.duong_dan);
    viet_tep(bom.duong_dan / "tai_lieu.csv", "\xEF\xBB\xBFma,ten,tac_gia,so_ban\r\nS1,Sách,An,1\r\n");
    ThuVien tv2;
    const BaoCaoNap bc2 = nap_du_lieu(bom.str(), tv2);
    KIEM_TRA(bc2.tai_lieu == 1 && bc2.loi.empty() && tv2.tra_cuu("S1") != nullptr);
}

void test_thu_muc_rong() {
    ThuMucTam khong_co("khong_co");  // thư mục chưa tồn tại
    ThuVien a;
    const BaoCaoNap bc = nap_du_lieu(khong_co.str(), a);
    KIEM_TRA(!bc.co_du_lieu && bc.tai_lieu == 0 && bc.phieu == 0 && bc.hang_cho == 0 && bc.loi.empty());
    KIEM_TRA(a.so_tai_lieu() == 0 && a.so_phieu() == 0);

    ThuMucTam rong("rong");  // thư mục có nhưng chưa có file nào
    fs::create_directories(rong.duong_dan);
    ThuVien b;
    KIEM_TRA(!nap_du_lieu(rong.str(), b).co_du_lieu && b.so_tai_lieu() == 0);
    KIEM_TRA(b.muon("X", "TV1", {20261201, 1}) == KetQua::KhongCoTaiLieu);  // vẫn dùng được

    // Lưu thư viện rỗng vào thư mục chưa có: tạo thư mục, nạp lại vẫn rỗng, không lỗi
    KIEM_TRA(luu_du_lieu(khong_co.str(), a));
    ThuVien c;
    const BaoCaoNap bc3 = nap_du_lieu(khong_co.str(), c);
    KIEM_TRA(bc3.co_du_lieu && bc3.tai_lieu == 0 && bc3.loi.empty());
}

void test_luu_that_bai() {
    ThuMucTam tam("that_bai");
    fs::create_directories(tam.duong_dan);
    viet_tep(tam.duong_dan / "la_mot_file", "x");  // một file, không phải thư mục
    ThuVien tv;
    tv.them_tai_lieu(tai_lieu("S1", "Sách", "An", 1));
    KIEM_TRA(!luu_du_lieu((tam.duong_dan / "la_mot_file" / "con").string(), tv));

    // Lưu thất bại giữa chừng thì dữ liệu cũ phải còn nguyên: file tai_lieu.csv.tmp bị chặn
    // bằng cách đặt một thư mục trùng tên file tạm của hang_cho.csv
    const fs::path dir = tam.duong_dan / "du_lieu";
    KIEM_TRA(luu_du_lieu(dir.string(), tv));
    const auto doc = [&](const char* ten) {
        std::ifstream vao(dir / ten, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(vao), std::istreambuf_iterator<char>());
    };
    const std::string cu = doc("tai_lieu.csv");
    tv.them_tai_lieu(tai_lieu("S2", "Sách mới", "Bình", 1));
    fs::create_directories(dir / "hang_cho.csv.tmp");  // ghi file tạm thứ 3 sẽ hỏng
    KIEM_TRA(!luu_du_lieu(dir.string(), tv));
    KIEM_TRA(doc("tai_lieu.csv") == cu);               // file cũ chưa bị đụng tới
    KIEM_TRA(!fs::exists(dir / "tai_lieu.csv.tmp") && !fs::exists(dir / "phieu_muon.csv.tmp"));
}

}  // namespace

void test_luu_tru() {
    test_csv();
    test_luu_roi_nap_lai();
    test_dong_hong();
    test_thu_muc_rong();
    test_luu_that_bai();
}
