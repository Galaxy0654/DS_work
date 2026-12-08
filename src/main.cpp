#include <graphics.h>

#include <algorithm>
#include <array>
#include <optional>
#include <queue>
#include <random>
#include <utility>
#include <vector>

#include "difficulty_setting.hpp"
#include "draw_board.hpp"
#include "game_ai.hpp"
#include "game_history.hpp"

// 八邻域：dx 是列偏移，dy 是行偏移
const int BFS_dx[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
const int BFS_dy[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

//判断鼠标是否在底部操作按钮范围内
bool point_in_control(int x, int y, int left, int right){
    return x >= left && x <= right &&
           y >= kButtonTop && y <= kButtonBottom;
}
bool select_undo(int x, int y){
    return point_in_control(x, y, kUndoLeft, kUndoRight);
}
bool select_redo(int x, int y){
    return point_in_control(x, y, kRedoLeft, kRedoRight);
}
bool select_hint(int x, int y){
    return point_in_control(x, y, kHintLeft, kHintRight);
}
bool select_new(int x, int y){
    return point_in_control(x, y, kNewGameLeft, kNewGameRight);
}
//判断点击范围是否有效
bool valid_select(int& x, int& y)
{
    if (x < 0 || y < 0) {
        return false;
    }
    x /= grid_x;
    y /= grid_y;
    return x < board_x && y < board_y;
}

//插旗or取消插旗
bool set_flag(int x, int y, StepChanges& changes)
{
    if (x < 0 || x >= board_x || y < 0 || y >= board_y) {
        return false;
    }
    if (board[x][y].turned) {  //已翻开就跳过
        return false;
    }

    if (board[x][y].flagged) {  //已插旗，则取消
        const Grid before = board[x][y];
        board[x][y].flagged = false;
        ++available_flag;
        record_cell_change(changes, x, y, before, board[x][y]);
        return true;
    }

    if (available_flag == 0) {  //插旗数达到上限就不能再插
        return false;
    }
    //未插旗，则插旗
    const Grid before = board[x][y];
    board[x][y].flagged = true;
    available_flag--;
    record_cell_change(changes, x, y, before, board[x][y]);
    //更新剩余旗数
    return true;
}

// 从安全格 (x, y) 开始 BFS 泛洪翻开
bool BFS_fill(int start_x, int start_y, StepChanges& changes){
    //起点越界检查
    if (start_x < 0 || start_x >= board_x ||
        start_y < 0 || start_y >= board_y) {
        return false;
    }
    //已翻开或已插旗，不处理
    if (board[start_x][start_y].turned ||
        board[start_x][start_y].flagged) {
        return false;
    }

    bool changed = false;
    //队列实现宽度优先搜索
    queue<pair<int, int>> q;  // 存 (x, y)
    q.push({start_x, start_y});

    while (!q.empty()) {
        const pair<int, int> current = q.front();
        q.pop();

        const int x = current.first;
        const int y = current.second;
        Grid& grid = board[x][y];

        // 可能被重复入队；已翻开或已插旗则跳过
        if (grid.turned || grid.flagged || grid.is_bomb) {
            continue;
        }

        //翻开当前格
        const Grid before = grid;
        grid.turned = true;
        record_cell_change(changes, x, y, before, grid);
        //还需翻开的格数减1
        rest_safe--;
        changed = true;

        //数字格：只翻开，不继续扩散
        if (grid.surrounding_bombs != 0) {
            continue;
        }

        // 空白格：把八邻域中未翻开、未插旗的格子入队
        for (int direction = 0; direction < 8; direction++) {
            const int nx = x + BFS_dx[direction];
            const int ny = y + BFS_dy[direction];
            if (nx < 0 || nx >= board_x || ny < 0 || ny >= board_y) {
                continue;
            }

            const Grid& neighbor = board[nx][ny];
            if (!neighbor.turned && !neighbor.flagged && !neighbor.is_bomb) {
                q.push({nx, ny});
            }
        }
    }

    return changed;
}

//点击方格
bool click_grid(int x, int y, StepChanges& changes){
    if (game_status != 1 ||
        x < 0 || x >= board_x || y < 0 || y >= board_y) {
        return false;
    }

    if (board[x][y].is_bomb) {  //是地雷，直接失败
        Grid before = board[x][y];
        board[x][y].turned = true;
        game_status = 2;
        record_cell_change(changes, x, y, before, board[x][y]);
        return true;
    }

    if (board[x][y].turned) {  //是已翻开的数字格
        int surrounding_flags = 0;  //检查周围已插旗数是否等于该格数字
        vector<pair<int, int>> safe_neighbors;  //记录批量翻开的格子
        bool has_unflagged_bomb = false;  //记录周围有没有雷未插旗
        pair<int, int> clicked_bomb;

        for (int direction = 0; direction < 8; direction++) {
            const int nx = x + BFS_dx[direction];
            const int ny = y + BFS_dy[direction];
            if (nx < 0 || nx >= board_x || ny < 0 || ny >= board_y) {
                continue;
            }

            const Grid& neighbor = board[nx][ny];
            if (neighbor.flagged) {
                surrounding_flags++;
            } else if (neighbor.is_bomb) {
                has_unflagged_bomb = true;
                clicked_bomb = {nx, ny};
            } else if (!neighbor.turned) {
                safe_neighbors.push_back({nx, ny});
            }
        }

        //数量相等，就批量翻开
        if (surrounding_flags != board[x][y].surrounding_bombs) return false;
        if (has_unflagged_bomb) {  //有旗插错了，翻开雷，游戏失败
            return click_grid(
                clicked_bomb.first,
                clicked_bomb.second,
                changes);
        }

        //都插对了
        bool changed = false;
        for (const pair<int, int>& neighbor : safe_neighbors) {
            changed =
                BFS_fill(neighbor.first, neighbor.second, changes) ||
                changed;
        }
        if (changed && rest_safe == 0) {
            //没有需要翻开的，即胜利
            game_status = 3;
        }
        return changed;
    }

    const bool changed = BFS_fill(x, y, changes);  //不是地雷，翻开
    if (changed && rest_safe == 0) {
        //没有需要翻开的，即胜利
        game_status = 3;
    }
    return changed;
}

//重新绘制当前完整状态
void render_current_game(){
    render_game_screen(
        can_undo(),
        can_redo());
}

//撤销一整步操作
bool undo_action(){
    if (game_status == 3 || !undo_last_action()) {
        return false;
    }
    render_current_game();
    return true;
}

//重做一整步操作
bool redo_action(){
    if (game_status == 3 || !redo_last_action()) {
        return false;
    }
    render_current_game();
    return true;
}


//点开第一个方格后，初始化棋盘
bool first_click(){
    int dx,dy;
    while (is_run()) {
        if (!mousemsg()) {
            delay_fps(120);
            continue;
        }

        const mouse_msg message = getmouse();  //记录鼠标信息
        //有点击才处理
        if (!message.is_down()) {
            delay_fps(120);
            continue;
        }

        int click_x = message.x;
        int click_y = message.y;
        
        //新游戏？
        if (select_new(click_x,click_y)) return true;

        //在棋盘上的操作？
        //相对棋盘左上角的偏移量
        click_x -= board[0][0].x;
        click_y -= board[0][0].y;
        if (message.is_left() &&
            valid_select(click_x, click_y) &&
            //如果已插旗，则无反应
            !board[click_x][click_y].flagged
        ){
            dx = click_x;
            dy = click_y;
            break;
        }

        delay_fps(120);
    }
    if (!is_run()) return false;

    //随机产生地雷
    vector<array<int, 2>> random_bombs;
    for (int x = 0; x < board_x; x++) {
        for (int y = 0; y < board_y; y++) {
            //排除第一个翻开的格子及其周围8格
            if (x >= dx - 1 && x <= dx + 1 &&
                y >= dy - 1 && y <= dy + 1) {
                continue;
            }
            random_bombs.push_back({x, y});
        }
    }

    //将剩余格子打乱排序，选取前total_bombs个
    mt19937 generator(random_device{}());
    std::shuffle(random_bombs.begin(), random_bombs.end(), generator);

    int bomb_x,bomb_y,nx,ny;
    for (int i = 0; i < total_bombs; i++) {
        bomb_x = random_bombs[i][0];
        bomb_y = random_bombs[i][1];
        //将该方格设为地雷
        board[bomb_x][bomb_y].is_bomb = true;

        //周围格子的surrounding_bombs+1
        for (int offset_x = -1; offset_x <= 1;offset_x++) {
            for (int offset_y = -1; offset_y <= 1; offset_y++) {
                if (offset_x == 0 && offset_y == 0) {
                    continue;
                }
                nx = bomb_x + offset_x;
                ny = bomb_y + offset_y;
                if (nx >= 0 && nx < board_x && ny >= 0 && ny < board_y) {
                    board[nx][ny].surrounding_bombs++;
                }
            }
        }
    }

    //保存首次翻格前的局面，供撤销和回放使用
    reset_history();
    StepChanges changes;
    //点开第一个格子，正式开始游戏
    const bool changed = click_grid(dx, dy, changes);
    if (changed) {
        //刷新还需翻开几格
        record_action(kMoveFirstReveal, changes);
    }
    render_current_game();
    return false;  //不重新开始，进入后续流程
}

//手动逐步回放已结束的对局
void replay_game(){
    if (game_status == 1 || replay_history.empty()) return;

    const vector<vector<Grid>> final_board = board;
    const size_t frame_count = replay_history.size() + 1;
    size_t frame_index = 0;
    bool redraw = true;

    while (is_run()) {
        if (redraw) {
            restore_replay_frame(frame_index);
            const wchar_t* action_name =
                frame_index == 0
                    ? move_kind_name(kMoveStart)
                    : move_kind_name(replay_history[frame_index - 1].first);
            render_replay_screen(
                frame_index,
                frame_count,
                action_name);
            redraw = false;
        }

        if (mousemsg()) {
            const mouse_msg message = getmouse();
            if (message.is_down()) {
                if (point_in_control(
                        message.x,
                        message.y,
                        kPrevLeft,
                        kPrevRight) &&
                    frame_index > 0) {
                    frame_index--;
                    redraw = true;
                } else if (point_in_control(
                               message.x,
                               message.y,
                               kNextLeft,
                               kNextRight) &&
                           frame_index + 1 < frame_count) {
                    frame_index++;
                    redraw = true;
                } else if (point_in_control(
                               message.x,
                               message.y,
                               kExitReplayLeft,
                               kExitReplayRight)) {
                    break;
                }
            }
        }

        delay_fps(120);
    }

    board = final_board;
    refresh_game_state();
    render_current_game();
}

//开始一局新游戏
bool new_game(){
    difficulty_setting();
    if (!is_run()) {
        return false;
    }

    draw_board();
    reset_history();
    //翻开第一个格子，初始化
    if (first_click()) {
        return true;
    }
    if (!is_run()) {
        return false;
    }

    //正式游戏
    while (is_run()) {
        if (mousemsg()) {
            const mouse_msg message = getmouse();  //记录鼠标信息
            if (!message.is_down()) {   //只处理有点击时的信息
                delay_fps(120);
                continue;
            }
            //新游戏
            if (select_new(message.x, message.y)) return true;

            if (game_status == 1 && message.is_left()) {
                //撤销、重做和提示
                bool handled_control = false;
                if (select_undo(message.x, message.y)) {
                    undo_action();
                    handled_control = true;
                } else if (select_redo(message.x, message.y)) {
                    redo_action();
                    handled_control = true;
                } else if (select_hint(message.x, message.y)) {
                    show_hint();
                    handled_control = true;
                }
                if (handled_control) {
                    delay_fps(120);
                    continue;
                }
            }
            //失败后允许撤销踩雷，或进入回放
            else if (game_status == 2 && message.is_left() && select_undo(message.x, message.y)) {
                undo_action();
                delay_fps(120);
                continue;
            }

            //游戏结束，等待开始新游戏或回放
            //胜负结算界面可以进入回放
            if (game_status != 1 &&
                message.is_left() &&
                point_in_control(
                    message.x,
                    message.y,
                    kReplayLeft,
                    kReplayRight)) {
                replay_game();
                delay_fps(120);
                continue;
            }

            if (game_status == 1) {
                //在棋盘上的操作
                int click_x = message.x;
                int click_y = message.y;
                click_x -= board[0][0].x;
                click_y -= board[0][0].y;

                if (valid_select(click_x, click_y)) {
                    //如果是点下鼠标左键
                    //没插旗才能翻开，不然锁定
                    if (message.is_left() &&
                        !board[click_x][click_y].flagged) {
                        const int kind =
                            board[click_x][click_y].turned
                                ? 4
                                : 3;
                        StepChanges changes;
                        if (click_grid(click_x, click_y, changes)) {
                            record_action(kind, changes);
                            render_current_game();
                        }
                    } else if (message.is_right()) {
                        //如果是点下鼠标右键，插旗或取消插旗
                        StepChanges changes;
                        if (set_flag(click_x, click_y, changes)) {
                            record_action(kMoveToggleFlag, changes);
                            render_current_game();
                        }
                    }
                }
            }
        }

        delay_fps(120);
    }

    return false;
}

int main(){
    //创建窗口，加载资源
    initgraph(window_width, window_height, INIT_RENDERMANUAL);
    setcaption(L"扫雷");

    if (!load_images()) {
        MessageBoxW(
            getHWnd(),
            image_load_error.c_str(),
            L"图像资源加载失败",
            MB_OK | MB_ICONERROR
        );
        closegraph();
        return 1;
    }

    setbkcolor(EGERGB(192, 192, 192));
    //循环开始新游戏，直到窗口关闭
    while (new_game());

    release_images();
    closegraph();
    return 0;
}
