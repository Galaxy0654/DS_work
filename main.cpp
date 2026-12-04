#include <graphics.h>
#include <unordered_map>
#include <cwchar>

#include "difficulty_setting.hpp"
#include "draw_board.hpp"
using namespace std;

//判断点击范围是否有效
bool valid_select(int &x, int &y){
    x/=grid_x;
    y/=grid_y;
    return x>=0 && y>=0 && x<board_x && y<board_y;
}
//插旗or取消插旗
void set_flag(int x, int y){
    if (board[x][y].flagged){
        board[x][y].flagged=false;
        putimage(board[x][y].x,board[x][y].y,unknown_image);
    }
    else{
        board[x][y].flagged=true;
        putimage(board[x][y].x,board[x][y].y,flag_image);
    }
}
//判定点击方格结果
void click_grid(int x, int y){

}
//初始化棋盘
void init_board(int x, int y){

}
//点开第一个方格后，初始化棋盘
void first_click(){
    int dx,dy;   //记录鼠标选择了哪个方格，x，y
    while (is_run()) {
        if (mousemsg()) {
            const mouse_msg message = getmouse();   //记录鼠标信息
            dx=message.x-board[0][0].x;
            dy=message.y-board[0][0].y; //相对棋盘左上角的偏移量
            if(dx>=0 && dy>=0){
                //如果是点下鼠标左键
                if (message.is_down() && message.is_left() && valid_select(dx,dy)) {
                    if(!board[dx][dy].flagged){  //如果已插旗，则无反应
                        init_board(dx,dy);
                    }
                }
                //如果是点下鼠标右键，插旗
                else if (message.is_down() && message.is_right() && valid_select(dx,dy)) {
                    set_flag(dx,dy);
                }
            }
        }

        delay_fps(120);
    }

}
void new_game(){
    difficulty_setting();
    draw_board();
    first_click();

    int dx,dy;   //记录鼠标选择了哪个方格，x，y
    while (is_run()) {
        if (mousemsg()) {
            const mouse_msg message = getmouse();   //记录鼠标信息
            dx=message.x-board[0][0].x;
            dy=message.y-board[0][0].y; //相对棋盘左上角的偏移量
            if(dx>=0 && dy>=0){
                //如果是点下鼠标左键
                if (message.is_down() && message.is_left() && valid_select(dx,dy)) {
                    if(!board[dx][dy].flagged){  //如果已插旗，无反应
                        click_grid(dx,dy);
                    }
                    
                }
            }
        }

        delay_fps(120);
    }
}

int main()
{
    initgraph(window_width, window_height, INIT_RENDERMANUAL);
    setcaption(L"扫雷");
    if (!load_images()) {
        MessageBoxW(
            getHWnd(),
            image_load_error.c_str(),
            L"图像资源加载失败",
            MB_OK | MB_ICONERROR);
        closegraph();
        return 1;
    }
    setbkcolor(EGERGB(192,192,192));


    settextcolor(BLACK);
    set_ui_font(24);
    new_game();
    wchar_t summary[128] = {};
    std::swprintf(
        summary,
        sizeof(summary) / sizeof(summary[0]),
        L"棋盘：长 %d × 宽 %d    雷数：%d",
        board_x,
        board_y,
        total_bombs);
    outtextxy(225, 285, summary);

    delay_fps(60);
    getch();
    release_images();
    closegraph();
    return 0;
}
