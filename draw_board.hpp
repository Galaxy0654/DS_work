#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>

#include <graphics.h>

#include "difficulty_setting.hpp"
using namespace std;

//图像对象通过PIMAGE句柄管理
inline PIMAGE unknown_image = nullptr;
inline PIMAGE flag_image = nullptr;
inline PIMAGE flag_false_image = nullptr;
inline PIMAGE bomb_image = nullptr;
inline PIMAGE bomb_click_image = nullptr;
inline array<PIMAGE, 9> safe_images{};

inline filesystem::path icon_directory;
inline wstring image_load_error;



inline filesystem::path find_icon_directory(){
    wchar_t executable_path[32768] = {};
    const DWORD path_length = GetModuleFileNameW(
        nullptr,
        executable_path,
        static_cast<DWORD>(size(executable_path)));

    const filesystem::path executable_directory =
        path_length > 0
            ? filesystem::path(executable_path).parent_path()
            : filesystem::path();
    const filesystem::path current_directory =
        filesystem::current_path();

    const filesystem::path candidates[] = {
        executable_directory / "icons",
        executable_directory / "assets" / "icons",
        executable_directory / ".." / ".." / "assets" / "icons",
        current_directory / "icons",
        current_directory / "assets" / "icons",
    };

    for (const filesystem::path& candidate : candidates) {
        error_code error;
        if (filesystem::is_directory(candidate, error)) {
            return filesystem::absolute(candidate).lexically_normal();
        }
    }

    return {};
}
//释放图像内存
inline void release_images(){
    const auto release = [](PIMAGE& image) {
        if (image != nullptr) {
            delimage(image);
            image = nullptr;
        }
    };

    release(unknown_image);
    release(flag_image);
    release(flag_false_image);
    release(bomb_image);
    release(bomb_click_image);

    for (PIMAGE& image : safe_images) {
        release(image);
    }
}
//加载单个图像
inline bool load_image(PIMAGE& destination, const wchar_t* file_name){
    const filesystem::path file_path = icon_directory / file_name;
    PIMAGE image = newimage(grid_x, grid_y);
    if (image == nullptr) {
        image_load_error = L"无法为图标分配内存：" + file_path.wstring();
        return false;
    }

    const int result = getimage(
        image,
        file_path.wstring().c_str(),
        grid_x,
        grid_y);
    if (result != grOk) {
        delimage(image);
        image_load_error = L"无法加载图标：" + file_path.wstring();
        return false;
    }

    destination = image;
    return true;
}
//加载所有图像
inline bool load_images(){
    release_images();
    image_load_error.clear();
    icon_directory = find_icon_directory();

    if (icon_directory.empty()) {
        image_load_error = L"找不到 icons 资源目录";
        return false;
    }

    const wchar_t* safe_image_names[] = {
        L"grid_safe_0.png",
        L"grid_safe_1.png",
        L"grid_safe_2.png",
        L"grid_safe_3.png",
        L"grid_safe_4.png",
        L"grid_safe_5.png",
        L"grid_safe_6.png",
        L"grid_safe_7.png",
        L"grid_safe_8.png",
    };

    bool loaded =
        load_image(unknown_image, L"grid_unknown.png") &&
        load_image(flag_image, L"grid_flag.png") &&
        load_image(flag_false_image, L"grid_flag_false.png") &&
        load_image(bomb_image, L"grid_bomb.png") &&
        load_image(bomb_click_image, L"grid_bomb_clicked.png");

    for (int i = 0; loaded && i < static_cast<int>(safe_images.size()); ++i) {
        loaded = load_image(safe_images[i], safe_image_names[i]);
    }

    if (!loaded) {
        release_images();
        return false;
    }

    return true;
}
//绘制初始的棋盘
inline void draw_board(){
    //初始化棋盘
    board.assign(board_x,vector<Grid>(board_y,{false,false,false,0,0,0}));
    board[0][0].x=(window_width-board_x*grid_x)/2;

    cleardevice();
    flushmouse();
    for (int i = 0; i < board_x; ++i) {
        for (int j = 0; j < board_y; ++j) {
            board[i][j].x = board[0][0].x + i*grid_x;
            board[i][j].y = j*grid_y;
            putimage(board[i][j].x, board[i][j].y, unknown_image);
        }
    }
}
//刷新棋盘
inline void refresh_board(){
    cleardevice();
    flushmouse();
    for (int i = 0; i < board_x; ++i) {
        for (int j = 0; j < board_y; ++j) {
            putimage(board[i][j].x, board[i][j].y, unknown_image);
        }
    }
}
