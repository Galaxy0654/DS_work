#pragma once

#include <graphics.h>
#include <vector>

#include <cerrno>
#include <cwchar>
#include <cwctype>
using namespace std;

const int window_width = 1200;
const int window_height = 800;
inline int board_x = 9;
inline int board_y = 9;
inline int total_bombs = 10;

namespace{
constexpr int dOptionLeft = 420;
constexpr int dOptionRight = 780;
constexpr int dOptionTop = 300;
constexpr int dOptionHeight = 64;
constexpr int dOptionGap = 16;

struct DifficultyOption
{
    const wchar_t* title;
    const wchar_t* detail;
};

//难度预设
inline constexpr DifficultyOption dOptions[] = {
    {L"简单", L"长9 × 宽9，10个雷"},
    {L"中等", L"长16 × 宽16，40个雷"},
    {L"专家", L"长 30 × 宽 16，99个雷"},
    {L"自定义", L"长最大 30，宽最大20"}
};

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

//判断鼠标是否在某个坐标范围内
inline bool point_in_rect(int x, int y, int left, int right, int top, int bottom)
{
    return x >= left && x <= right && y >= top && y <= bottom;
}
//计算某个边框的上边界坐标
inline int option_top(int index)
{
    return dOptionTop + index * (dOptionHeight + dOptionGap);
}
//自定义难度时，读入数据
inline bool read_integer(
    const wchar_t* title,
    const wchar_t* prompt,
    int minimum,
    int maximum,
    int& value)
{
    wchar_t message[256] = {};
    std::swprintf(
        message,
        sizeof(message) / sizeof(message[0]),
        L"%ls\n请输入 %d 到 %d 之间的整数。",
        prompt,
        minimum,
        maximum);

    while (is_run()) {
        wchar_t buffer[32] = {};
        if (!inputbox_getline(title, message, buffer, 32)) {
            return false;
        }

        wchar_t* end = nullptr;
        errno = 0;
        const long parsed = std::wcstol(buffer, &end, 10);
        while (end != nullptr && std::iswspace(*end)) {
            ++end;
        }

        if (end != buffer && end != nullptr && *end == L'\0' &&
            errno != ERANGE && parsed >= minimum && parsed <= maximum) {
            value = static_cast<int>(parsed);
            return true;
        }

        MessageBoxW(
            getHWnd(),
            L"输入无效，请填写范围内的整数。",
            L"扫雷设置",
            MB_OK | MB_ICONWARNING);
    }

    return false;
}
//自定义难度界面
inline bool configure_custom_difficulty(){
    int custom_x = 0;
    int custom_y = 0;
    //读入长宽
    if (!read_integer(L"自定义棋盘", L"棋盘长度（列数）：", 1, 30, custom_x)) {
        return false;
    }
    if (!read_integer(L"自定义棋盘", L"棋盘宽度（行数）：", 1, 20, custom_y)) {
        return false;
    }
    //确定最大雷数不多于格数一半，然后读入
    const int maximum_bombs = custom_x * custom_y / 2;
    int custom_bombs = 0;
    if (!read_integer(
            L"自定义雷数",
            L"雷数（不能超过格数的一半）：",
            1,
            maximum_bombs,
            custom_bombs)) {
        return false;
    }

    board_x = custom_x;
    board_y = custom_y;
    total_bombs = custom_bombs;
    return true;
}
//应用预设难度
inline void apply_preset(int index){
    switch (index) {
    case 0:
        board_x = 9;
        board_y = 9;
        total_bombs = 10;
        break;
    case 1:
        board_x = 16;
        board_y = 16;
        total_bombs = 40;
        break;
    case 2:
        board_x = 30;
        board_y = 16;
        total_bombs = 99;
        break;
    default:
        break;
    }
}
} // namespace
//设置字体
inline void set_ui_font(int height){
    setfont(height, 0, L"Source Han Sans SC");
}
//难度选择界面
inline void difficulty_setting(){
    cleardevice();
    flushmouse();
    flushkey();
    settextcolor(BLACK);
    set_ui_font(44);
    outtextxy(dOptionLeft, 250, L"难度选择");

    //绘制四个难度选项
    for (int i = 0; i < 4; ++i) {
        const int top = option_top(i);

        setfillcolor(EGERGB(192,192,192));
        setcolor(BLACK);
        fillrect(dOptionLeft, top, dOptionRight, top + dOptionHeight);

        set_ui_font(25);
        outtextxy(dOptionLeft + 24, top + 15, dOptions[i].title);

        outtextxy(dOptionLeft + 130, top + 15, dOptions[i].detail);
    }

    //鼠标选难度
    int hovered;   //记录鼠标在哪个难度选项框内
    while (is_run()) {
        if (mousemsg()) {
            const mouse_msg message = getmouse();   //记录鼠标信息
            hovered = -1;
            for (int i = 0; i < 4; ++i) {       //判断难度选项框
                const int top = option_top(i);
                if (point_in_rect(
                        message.x,
                        message.y,
                        dOptionLeft,
                        dOptionRight,
                        top,
                        top + dOptionHeight)) {
                    hovered = i;
                    break;
                }
            }
            //如果是点下鼠标左键，设定对应难度，创建棋盘
            if (message.is_down() && message.is_left() && hovered >= 0) {
                if (hovered == 3) {
                    configure_custom_difficulty();
                    flushmouse();
                    flushkey();
                }
                else {
                    apply_preset(hovered);
                }
                return;
            }
        }

        delay_fps(120);
    }
}
