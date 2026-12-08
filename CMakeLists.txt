cmake_minimum_required(VERSION 3.16)

project(MinesweeperCourseProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

file(GLOB EGE_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/vendor/ege/src/*.cpp"
)

add_library(ege STATIC ${EGE_SOURCES})
target_include_directories(ege
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/vendor/ege/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/vendor/ege/src"
)
target_compile_definitions(ege PRIVATE EGE_ENABLE_CPP17=1)
target_link_libraries(ege PUBLIC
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

add_executable(minesweeper src/main.cpp)
target_link_libraries(minesweeper PRIVATE ege)
set_target_properties(minesweeper PROPERTIES
    OUTPUT_NAME main
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
)

if(MSVC)
    target_compile_options(minesweeper PRIVATE /utf-8 /MP)
    target_link_options(minesweeper PRIVATE /SUBSYSTEM:WINDOWS)
else()
    target_compile_options(minesweeper PRIVATE -D_FORTIFY_SOURCE=0)
    target_link_options(minesweeper PRIVATE
        -mwindows
        -static
        -static-libgcc
        -static-libstdc++
    )
endif()

add_custom_command(TARGET minesweeper POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:minesweeper>/assets"
)
