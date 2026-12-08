#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>

#include <graphics.h>

#include "difficulty_setting.hpp"
using namespace std;

const int window_width = 900;
const int window_height = 700;
//图像对象通过PIMAGE句柄管理
inline PIMAGE unknown_image = nullptr;
inline PIMAGE flag_image = nullptr;
inline PIMAGE flag_false_image = nullptr;
inline PIMAGE bomb_image = nullptr;
inline PIMAGE bomb_click_image = nullptr;
inline array<PIMAGE, 9> safe_images{};

struct Grid{
    bool is_bomb = false;       //是否为炸弹
    bool flagged = false;       //是否已插旗
    bool turned = false;        //是否已翻开
    int surrounding_bombs = 0;  //周围炸弹数
    int x = 0;                  //像素x坐标
    int y = 0;                  //像素y坐标
};

//方格图标的尺寸
constexpr int grid_x = 30;
constexpr int grid_y = 30;

// 棋盘，在难度选择后创建
inline vector<vector<Grid>> board;
//剩余可用旗数
inline int available_flag;
//还需翻开的格数
inline int rest_safe;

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
//提示还能插多少旗
inline void print_available_flag(){
    setfillcolor(EGERGB(192,192,192)); 
    bar(38, window_height-35, 200, window_height-2);

    wchar_t flag_num[4] = {};
    swprintf(
        flag_num,
        sizeof(flag_num) / sizeof(flag_num[0]),
        L"%d", available_flag
    );
    settextcolor(BLACK);
    set_ui_font(30);
    outtextxy(38, window_height-35, flag_num);
}
//提示还需翻开几格
inline void print_rest_safe(){
    setfillcolor(EGERGB(192,192,192)); 
    bar(38, window_height-70, 200, window_height-38);

    wchar_t safe_num[4] = {};
    swprintf(
        safe_num,
        sizeof(safe_num) / sizeof(safe_num[0]),
        L"%d", rest_safe
    );
    settextcolor(BLACK);
    set_ui_font(30);
    outtextxy(38, window_height-70, safe_num);
}
//新游戏选项
inline void print_new_game(){//文字提示
    setfillcolor(EGERGB(192,192,192)); 
    setcolor(YELLOW);
    fillrect(window_width-100, window_height-50, window_width, window_height);
    
    settextcolor(BLACK);
    set_ui_font(40);
    outtextxy(window_width-90, window_height-45, L"新游戏");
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
    available_flag = total_bombs;
    rest_safe = board_x*board_y-total_bombs;
    setfillcolor(EGERGB(192,192,192)); 
    setcolor(BLACK);
    fillrect(0, window_height-100, window_width, window_height);
    putimage(5, window_height-35 , flag_image);
    putimage(5, window_height-70 , unknown_image);
    //提示还能插多少旗
    print_available_flag();
    //提示还需翻开几格
    print_rest_safe();
    //新游戏按钮
    print_new_game();

}
//失败界面
inline void game_lose(){
    cleardevice();
    //刷新棋盘，揭晓所有格子
    for (int i = 0; i < board_x; ++i) {
        for (int j = 0; j < board_y; ++j) {
            Grid g = board[i][j];
            if(g.is_bomb){
                if (g.turned){
                    putimage(g.x, g.y, bomb_click_image);
                    continue;
                }
                else if(g.flagged){
                    putimage(g.x, g.y, flag_image);
                    continue;
                }
                putimage(g.x, g.y, bomb_image);
                continue;
            }
            else{
                if(g.flagged){
                    putimage(g.x, g.y, flag_false_image);
                    continue;
                }
                putimage(g.x, g.y, safe_images[g.surrounding_bombs]);
            }
        }
    }

    //文字提示
    setfillcolor(EGERGB(192,192,192)); 
    setcolor(BLACK);
    fillrect(0, window_height-100, window_width, window_height);
    
    settextcolor(RED);
    set_ui_font(50);
    outtextxy(50, window_height-75, L"失败了！");
    print_new_game();

}
//胜利界面
inline void game_win(){
    //文字提示
    setfillcolor(EGERGB(192,192,192)); 
    bar(1, window_height-99, 300, window_height-1);
    
    settextcolor(RED);
    set_ui_font(50);
    outtextxy(50, window_height-75, L"胜利了！");
}
