#pragma once

#include <array>
#include <filesystem>
#include <string>
#include <vector>

#include <graphics.h>

#include "difficulty_setting.hpp"

using namespace std;
//游戏窗口大小
constexpr int window_width = 900;
constexpr int window_height = 700;
//方格图标的尺寸
constexpr int grid_x = 30;
constexpr int grid_y = 30;
//操作按钮的上下界
constexpr int kButtonTop = window_height - 50;
constexpr int kButtonBottom = window_height - 8;
//撤销左右界
constexpr int kUndoLeft = 220;
constexpr int kUndoRight = 320;
//重做左右界
constexpr int kRedoLeft = 330;
constexpr int kRedoRight = 430;
//提示左右界
constexpr int kHintLeft = 440;
constexpr int kHintRight = 540;
//回放左右界
constexpr int kReplayLeft = 550;
constexpr int kReplayRight = 650;
//回放：上一步左右界
constexpr int kPrevLeft = 220;
constexpr int kPrevRight = 340;
//回放：下一步左右界
constexpr int kNextLeft = 350;
constexpr int kNextRight = 470;
//回放：退出左右界
constexpr int kExitReplayLeft = 480;
constexpr int kExitReplayRight = 600;
//新游戏左右界
constexpr int kNewGameLeft = 800;
constexpr int kNewGameRight = 900;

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

//棋盘，在难度选择后创建
inline vector<vector<Grid>> board;

//剩余可用旗数
inline int available_flag = 0;

//还需翻开的格数
inline int rest_safe = 0;

//游戏状态：1=进行中，2=失败，3=胜利
inline int game_status = 1;

inline filesystem::path icon_directory;
inline wstring image_load_error;

//查找图标资源目录
inline filesystem::path find_icon_directory()
{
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
inline void release_images()
{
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
    setfillcolor(EGERGB(192, 192, 192));
    bar(38, window_height - 35, 200, window_height - 8);

    wchar_t flag_num[4] = {};
    swprintf(
        flag_num,
        size(flag_num),
        L"%d",
        available_flag);
    settextcolor(BLACK);
    set_ui_font(30);
    outtextxy(38, window_height - 35, flag_num);
}

//提示还需翻开几格
inline void print_rest_safe(){
    setfillcolor(EGERGB(192, 192, 192));
    bar(38, window_height - 70, 200, window_height - 38);

    wchar_t safe_num[4] = {};
    swprintf(
        safe_num,
        size(safe_num),
        L"%d",
        rest_safe);
    settextcolor(BLACK);
    set_ui_font(30);
    outtextxy(38, window_height - 70, safe_num);
}

//绘制操作按钮
inline void print_button(int left, int right, const wchar_t* text, bool enabled){
    //所有操作按钮使用相同填充色，仅通过描边区分可用状态
    setfillcolor(EGERGB(192, 192, 192));
    setcolor(enabled ? EGERGB(70, 110, 160) : EGERGB(150, 150, 150));
    fillrect(left, kButtonTop, right, kButtonBottom);

    settextcolor(BLACK);
    set_ui_font(22);
    outtextxy(left + 13, kButtonTop + 5, text);
}

//新游戏选项
inline void print_new_game(){
    //新游戏始终可用
    print_button(kNewGameLeft, kNewGameRight, L"新游戏", true);
}

//根据当前游戏状态绘制所有方格
inline void render_cells(){
    //刷新棋盘，揭晓所有格子
    for (int i = 0; i < board_x; ++i) {
        for (int j = 0; j < board_y; ++j) {
            const Grid& grid = board[i][j];

            if (game_status == 2 && grid.is_bomb) {
                if (grid.turned) {
                    putimage(grid.x, grid.y, bomb_click_image);
                } else if (grid.flagged) {
                    putimage(grid.x, grid.y, flag_image);
                } else {
                    putimage(grid.x, grid.y, bomb_image);
                }
                continue;
            }

            if (game_status == 3 && grid.is_bomb) {
                putimage(grid.x, grid.y, flag_image);
                continue;
            }

            if (grid.turned && !grid.is_bomb) {
                putimage(grid.x, grid.y, safe_images[grid.surrounding_bombs]);
            } else if (
                game_status == 2 &&
                grid.flagged &&
                !grid.is_bomb) {
                putimage(grid.x, grid.y, flag_false_image);
            } else if (grid.flagged) {
                putimage(grid.x, grid.y, flag_image);
            } else {
                putimage(grid.x, grid.y, unknown_image);
            }
        }
    }
}

//根据游戏状态绘制撤销、重做、提示和回放按钮
inline void render_game_controls(bool can_undo, bool can_redo){
    if (game_status == 1) {
        print_button(kUndoLeft, kUndoRight, L"撤销", can_undo);
        print_button(kRedoLeft, kRedoRight, L"重做", can_redo);
        print_button(kHintLeft, kHintRight, L"提示", true);
    } else if (game_status == 2) {
        print_button(kUndoLeft, kUndoRight, L"撤销", can_undo);
        print_button(kReplayLeft, kReplayRight, L"回放", true);
    } else {
        print_button(kReplayLeft, kReplayRight, L"回放", true);
    }
}

//重绘完整游戏界面
inline void render_game_screen(bool can_undo, bool can_redo)
{
    cleardevice();
    render_cells();

    setfillcolor(EGERGB(192, 192, 192));
    setcolor(BLACK);
    fillrect(0, window_height - 100, window_width, window_height);

    putimage(5, window_height - 35, flag_image);
    putimage(5, window_height - 70, unknown_image);
    print_available_flag();
    print_rest_safe();
    //新游戏按钮
    print_new_game();
    render_game_controls(can_undo, can_redo);

    //失败界面
    if (game_status == 2) {
        settextcolor(RED);
        set_ui_font(34);
        outtextxy(260, window_height - 96, L"踩到雷了");
    //胜利界面
    } else if (game_status == 3) {
        settextcolor(RED);
        set_ui_font(34);
        outtextxy(300, window_height - 96, L"胜利了");
    }
}

//绘制手动回放界面
inline void render_replay_screen(
    size_t index,
    size_t total,
    const wchar_t* action_name)
{
    cleardevice();
    render_cells();

    setfillcolor(EGERGB(192, 192, 192));
    setcolor(BLACK);
    fillrect(0, window_height - 100, window_width, window_height);

    wchar_t progress[64] = {};
    swprintf(
        progress,
        size(progress),
        L"回放 %zu / %zu：%ls",
        index,
        total == 0 ? 0 : total - 1,
        action_name);
    settextcolor(BLACK);
    set_ui_font(24);
    outtextxy(20, window_height - 90, progress);

    print_button(kPrevLeft, kPrevRight, L"上一步", index > 0);
    print_button(kNextLeft, kNextRight, L"下一步", index + 1 < total);
    print_button(kExitReplayLeft, kExitReplayRight, L"退出", true);
}

//短暂高亮智能提示选中的方格
inline void highlight_cell(int x, int y)
{
    if (x < 0 || x >= board_x || y < 0 || y >= board_y) {
        return;
    }

    setcolor(YELLOW);
    rectangle(
        board[x][y].x,
        board[x][y].y,
        board[x][y].x + grid_x - 1,
        board[x][y].y + grid_y - 1);
    delay_ms(1200);
}

//绘制初始的棋盘
inline void draw_board()
{
    //初始化棋盘
    board.assign(board_x, vector<Grid>(board_y));
    const int board_left = (window_width - board_x * grid_x) / 2;
    for (int i = 0; i < board_x; ++i) {
        for (int j = 0; j < board_y; ++j) {
            board[i][j].x = board_left + i * grid_x;
            board[i][j].y = j * grid_y;
        }
    }

    available_flag = total_bombs;
    rest_safe = board_x * board_y - total_bombs;
    game_status = 1;
    flushmouse();
    //绘制初始棋盘和底部状态栏
    render_game_screen(false, false);
}
