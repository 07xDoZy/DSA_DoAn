// Khung test chung của nhóm (TV5). Mỗi file test_*.cpp dùng KIEM_TRA(điều kiện).
#pragma once

#include <iostream>

namespace kiem_thu {
inline int& so_sai() { static int n = 0; return n; }
inline int& so_lan() { static int n = 0; return n; }
inline void ghi(bool dung, const char* bieu_thuc, const char* tep, int dong) {
    ++so_lan();
    if (!dung) {
        ++so_sai();
        std::cout << "  SAI: " << bieu_thuc << "  (" << tep << ":" << dong << ")\n";
    }
}
}  // namespace kiem_thu

#define KIEM_TRA(bt) ::kiem_thu::ghi(static_cast<bool>(bt), #bt, __FILE__, __LINE__)

