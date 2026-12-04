cmake_minimum_required(VERSION 3.13)

project(DSWork_EGE LANGUAGES CXX)

if(NOT WIN32)
    message(FATAL_ERROR "This EGE setup targets Windows only.")
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(EGE_HOME "${CMAKE_CURRENT_SOURCE_DIR}/ege")

add_library(EGE::Graphics STATIC IMPORTED GLOBAL)
set_target_properties(EGE::Graphics PROPERTIES
    IMPORTED_LOCATION "${EGE_HOME}/lib/libgraphics.a"
)
target_include_directories(EGE::Graphics INTERFACE "${EGE_HOME}/include")
target_link_libraries(EGE::Graphics INTERFACE
    user32
    gdiplus
    gdi32
    imm32
    msimg32
    ole32
    oleaut32
    winmm
    uuid
)
target_link_options(EGE::Graphics INTERFACE
    -mwindows
    -static
    -static-libgcc
    -static-libstdc++
)

add_executable(hello_ege examples/hello_ege.cpp)
target_link_libraries(hello_ege PRIVATE EGE::Graphics)

add_executable(ege_smoke_test tests/ege_smoke_test.cpp)
target_link_libraries(ege_smoke_test PRIVATE EGE::Graphics)

add_executable(ccap_avx2_smoke_test tests/ccap_avx2_smoke_test.cpp)
target_include_directories(ccap_avx2_smoke_test PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/third_party/xege/3rdparty/ccap/include"
)
target_link_libraries(ccap_avx2_smoke_test PRIVATE EGE::Graphics)
