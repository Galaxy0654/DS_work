#include <graphics.h>
#include <unordered_map>
#include <random>
#include <algorithm>
#include <utility>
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

//点击方格结果
void click_grid(int x, int y){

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
                        break;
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

    //随机产生地雷
    vector<array<int,2>> bombs;
    for (int i = 0; i < board_x; ++i) {
        for (int j = 0; j < board_y; ++j) {
            if(i!=dx && j!=dy){ //排除第一个翻开的格子
                bombs.push_back({i,j});
            }
        }
    }

    //将剩余格子打乱排序，选取前total_bombs个
    random_device rd;
    mt19937 gen(rd());
    std::shuffle(bombs.begin(), bombs.end(), gen);

    //将该方格设为地雷，周围8个格子的surrounding_bombs+1
    for(int i=0;i<total_bombs;i++){
        int bombx=bombs[i][0],bomby=bombs[i][1];
        board[bombx][bomby].is_bomb=true;
        for (int j = -1; j < 2; ++j) {
            for (int k = -1; k < 2; ++k) {
                if((j!=0 || k!=0) && bombx+j>=0 && bombx+j<board_x && bomby+k>=0 && bomby+k<board_y){
                    board[bombx+j][bomby+k].surrounding_bombs++;
                }
            }
        }
    }

    //点开第一个格子，正式开始游戏
    click_grid(dx,dy);
}
bool new_game(){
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
                    if(!board[dx][dy].flagged){  //没插旗才能翻开，不然锁定
                        click_grid(dx,dy);
                    }
                }
                //如果是点下鼠标右键，插旗或取消插旗
                else if (message.is_down() && message.is_right() && valid_select(dx,dy)) {
                    set_flag(dx,dy);
                }
            }
        }

        delay_fps(120);
    }
    return false;
}

int main()
{
    //创建窗口，加载资源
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

    while(new_game());
    
    release_images();
    closegraph();
    return 0;
}
