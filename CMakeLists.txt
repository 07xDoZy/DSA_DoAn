cmake_minimum_required(VERSION 3.16)
project(ThuVienDSA LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(MSVC)
  add_compile_options(/W4 /utf-8)
else()
  add_compile_options(-Wall -Wextra)
endif()
include_directories(${CMAKE_SOURCE_DIR})

# Tầng DSA core và tầng lưu trữ: file .cpp mới trong hai thư mục này được tự nhận
file(GLOB LOI CONFIGURE_DEPENDS core/*.cpp persistence/*.cpp)
add_library(thu_vien_loi STATIC ${LOI})

file(GLOB GIAO_DIEN CONFIGURE_DEPENDS presentation/*.cpp)
file(GLOB KIEM_THU CONFIGURE_DEPENDS tests/*.cpp)

add_executable(thu_vien ${GIAO_DIEN})                 # chương trình chính
add_executable(chay_test ${KIEM_THU})                 # toàn bộ test
add_executable(sinh_du_lieu tools/sinh_du_lieu.cpp)   # tạo dữ liệu giả lập
add_executable(do_hieu_nang tools/do_hieu_nang.cpp)   # đo hiệu năng (chạy bản Release)
foreach(t thu_vien chay_test sinh_du_lieu do_hieu_nang)
  target_link_libraries(${t} thu_vien_loi)
endforeach()

# Giao diện web: máy chủ nhỏ chạy trên máy, gọi cùng lớp ThuVien với menu dòng lệnh
find_package(Threads REQUIRED)
file(GLOB GIAO_DIEN_WEB CONFIGURE_DEPENDS presentation/web/*.cpp)
add_executable(thu_vien_web ${GIAO_DIEN_WEB})
target_link_libraries(thu_vien_web thu_vien_loi Threads::Threads)
if(WIN32)
  target_link_libraries(thu_vien_web ws2_32 shell32)
endif()
