#include <graphics.h>
#include <unordered_map>
#include <queue>
#include <random>
#include <algorithm>
#include <utility>
#include <cwchar>

#include "difficulty_setting.hpp"
#include "draw_board.hpp"
using namespace std;

//游戏结局，2=胜利，1=失败，0=进行中
int victory;
// 八邻域：dx 是列偏移，dy 是行偏移
const int BFS_dx[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
const int BFS_dy[8] = {-1, 0, 1, -1, 1, -1, 0, 1};
//判断点击范围是否有效
bool valid_select(int &x, int &y){
    x/=grid_x;
    y/=grid_y;
    return x>=0 && y>=0 && x<board_x && y<board_y;
}

//插旗or取消插旗
void set_flag(int x, int y){
    if(board[x][y].turned) return;  //已翻开就跳过
    if (board[x][y].flagged){
        board[x][y].flagged=false;
        putimage(board[x][y].x,board[x][y].y,unknown_image);
        available_flag++;
    }
    else{
        if(available_flag==0){ //插旗数达到上限就不能再插
            return;
        }
        board[x][y].flagged=true;
        putimage(board[x][y].x,board[x][y].y,flag_image);
        available_flag--;
    }
    //更新剩余旗数
    print_available_flag();
}
// 从安全格 (x, y) 开始 BFS 泛洪翻开
void BFS_fill(int start_x, int start_y) {
    // 起点越界检查
    if (start_x < 0 || start_x >= board_x || start_y < 0 || start_y >= board_y) {
        return;
    }

    // 已翻开或已插旗，不处理
    if (board[start_x][start_y].turned || board[start_x][start_y].flagged) {
        return;
    }

    queue<pair<int, int>> q;  // 存 (x, y)
    q.push(make_pair(start_x, start_y));

    //队列实现宽度优先搜索
    while (!q.empty()) {
        pair<int, int> cur = q.front();
        q.pop();

        int x = cur.first;
        int y = cur.second;

        Grid &g = board[x][y];

        // 可能被重复入队；已翻开或已插旗则跳过
        if (g.turned || g.flagged) {
            continue;
        }
        // 翻开当前格
        g.turned = true;
        putimage(board[x][y].x,board[x][y].y,safe_images[g.surrounding_bombs]);
        //还需翻开的格数减1
        rest_safe--;

        // 数字格：只翻开，不继续扩散
        if (g.surrounding_bombs != 0) {
            continue;
        }
        // 空白格：把八邻域中未翻开、未插旗的格子入队
        for (int k = 0; k < 8; ++k) {
            int nx = x + BFS_dx[k];
            int ny = y + BFS_dy[k];

            if (nx < 0 || nx >= board_x || ny < 0 || ny >= board_y) {
                continue;
            }

            Grid &nb = board[nx][ny];
            if (!nb.turned && !nb.flagged) q.push({nx, ny});
        }
    }
}
//点击方格
void click_grid(int x, int y){
    if(board[x][y].is_bomb){    //是地雷，直接失败
        victory=1;
        board[x][y].turned=true;
        game_lose();
        return;
    }
    if(board[x][y].turned){     //是已翻开的数字格
        int s_flags=0;    //检查周围已插旗数是否等于该格数字
        vector<pair<int,int>> s_clicks;     //记录批量翻开的格子
        bool bomb_no_flag=false;        //记录周围有没有雷未插旗
        pair<int,int> clicked_bomb;
        for (int k = 0; k < 8; ++k) {
            int nx = x + BFS_dx[k];
            int ny = y + BFS_dy[k];
            if (nx < 0 || nx >= board_x || ny < 0 || ny >= board_y) {
                continue;
            }

            if (board[nx][ny].flagged) {
                s_flags++;
                continue;
            }
            else if(board[nx][ny].is_bomb){
                bomb_no_flag=true;
                clicked_bomb={nx,ny};
                continue;
            }
            else if(!board[nx][ny].turned){
                s_clicks.push_back({nx,ny});
            }
        }
        //数量相等，就批量翻开
        if(s_flags==board[x][y].surrounding_bombs){
            if(bomb_no_flag){   //有旗插错了，翻开雷，游戏失败
                click_grid(clicked_bomb.first,clicked_bomb.second);
                return;
            }
            //都插对了
            for(auto& g : s_clicks){
                BFS_fill(g.first,g.second);
            }
        }
    }
    BFS_fill(x,y);  //不是地雷，翻开
    
    //刷新还需翻开几格
    print_rest_safe();

    if(rest_safe==0){   //没有需要翻开的，即胜利
        victory=2;
        game_win();
    }
}

//点开第一个方格后，初始化棋盘
bool first_click(){
    int dx,dy;   //记录鼠标选择了哪个方格，x，y
    while (is_run()) {
        if (mousemsg()) {
            const mouse_msg message = getmouse();   //记录鼠标信息
            if(message.is_down()){              //有点击才处理
                dx=message.x;
                dy=message.y;
                //新游戏？
                if(point_in_rect(dx,dy,window_width-100,window_width,window_height-50,window_height)){
                    return true;    //重新开始
                }
                //在棋盘上的操作？
                dx-=board[0][0].x;
                dy-=board[0][0].y; //相对棋盘左上角的偏移量
                if(dx>=0 && dy>=0){
                    //如果是点下鼠标左键
                    if (message.is_left() && valid_select(dx,dy)) {
                        if(!board[dx][dy].flagged){  //如果已插旗，则无反应
                            break;
                        }
                    }
                    //如果是点下鼠标右键，插旗
                    else if (message.is_right() && valid_select(dx,dy)) {
                        set_flag(dx,dy);
                    }
                }
            }
        }

        delay_fps(120);
    }

    //随机产生地雷
    vector<array<int,2>> bombs;
    for (int i = 0; i < board_x; ++i) {
        for (int j = 0; j < board_y; ++j) {
            if(i>=dx-1 &&i<=dx+1 && j>=dy-1 && j<=dy+1){ //排除第一个翻开的格子及其周围8格
                continue;
            }
            bombs.push_back({i,j});
        }
    }

    //将剩余格子打乱排序，选取前total_bombs个
    random_device rd;
    mt19937 gen(rd());
    shuffle(bombs.begin(), bombs.end(), gen);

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
    return false;   //不重新开始，进入后续流程
}
bool new_game(){
    victory=0;
    difficulty_setting();
    draw_board();
    //翻开第一个格子，初始化
    if(first_click()) return true;

    //正式游戏
    int dx,dy;
    while (is_run() && victory==0) {
        if (mousemsg()) {
            const mouse_msg message = getmouse();   //记录鼠标信息
            if(message.is_down()){              //有点击才处理
                dx=message.x;
                dy=message.y;
                //新游戏？
                if(point_in_rect(dx,dy,window_width-100,window_width,window_height-50,window_height)){
                    return true;
                }
                //在棋盘上的操作？
                dx-=board[0][0].x;
                dy-=board[0][0].y; //相对棋盘左上角的偏移量
                if(dx>=0 && dy>=0){
                    //如果是点下鼠标左键
                    if (message.is_left() && valid_select(dx,dy)) {
                        if(!board[dx][dy].flagged){  //没插旗才能翻开，不然锁定
                            click_grid(dx,dy);
                        }
                    }
                    //如果是点下鼠标右键，插旗或取消插旗
                    else if (message.is_right() && valid_select(dx,dy)) {
                        set_flag(dx,dy);
                    }
                }
            }
        }

        delay_fps(120);
    }
    //游戏结束，等待开始新游戏
    while (is_run()) {
        if (mousemsg()) {
            const mouse_msg message = getmouse();   //记录鼠标信息
            if(message.is_down()){          //有点击才处理
                //新游戏
                if(point_in_rect(message.x,message.y,window_width-100,window_width,window_height-50,window_height)){
                    return true;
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
