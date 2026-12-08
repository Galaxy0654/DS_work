#pragma once

#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "draw_board.hpp"

void render_current_game();

inline constexpr int kDx[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
inline constexpr int kDy[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

//判断一个未翻开格是否至少与一个已翻开格相邻
inline bool has_turned_neighbor(int x, int y){
    for (int direction = 0; direction < 8; ++direction) {
        const int nx = x + kDx[direction];
        const int ny = y + kDy[direction];
        if (nx >= 0 && nx < board_x &&
            ny >= 0 && ny < board_y &&
            board[nx][ny].turned) {
            return true;
        }
    }
    return false;
}

inline optional<pair<int, int>> deterministic_safe_hint(){
    for (int x = 0; x < board_x; x++) {
        for (int y = 0; y < board_y; y++) {
            const Grid& grid = board[x][y];
            if (!grid.turned || grid.is_bomb || grid.surrounding_bombs == 0) {
                continue;
            }

            int flags = 0;
            vector<pair<int, int>> candidates;
            for (int direction = 0; direction < 8; direction++) {
                const int nx = x + kDx[direction];
                const int ny = y + kDy[direction];
                if (nx < 0 || nx >= board_x || ny < 0 || ny >= board_y) {
                    continue;
                }

                const Grid& neighbor = board[nx][ny];
                if (neighbor.flagged) {
                    flags++;
                } else if (!neighbor.turned) {
                    candidates.push_back({nx, ny});
                }
            }

            if (flags != grid.surrounding_bombs) {
                continue;
            }

            for (const pair<int, int>& candidate : candidates) {
                const Grid& hint = board[candidate.first][candidate.second];
                if (!hint.is_bomb) {
                    return candidate;
                }
            }
        }
    }

    return nullopt;
}

inline optional<pair<int, int>> find_safe_hint(){
    const optional<pair<int, int>> deduced =
        deterministic_safe_hint();
    if (deduced.has_value()) {
        return deduced;
    }

    //优先收集与已翻开区域相邻的安全格
    vector<pair<int, int>> adjacent_candidates;
    vector<pair<int, int>> separated_candidates;
    for (int x = 0; x < board_x; x++) {
        for (int y = 0; y < board_y; y++) {
            const Grid& grid = board[x][y];
            if (!grid.turned && !grid.flagged && !grid.is_bomb) {
                if (has_turned_neighbor(x, y)) {
                    adjacent_candidates.push_back({x, y});
                } else {
                    separated_candidates.push_back({x, y});
                }
            }
        }
    }

    //没有相邻安全格时，才提示与已翻开区域相隔的安全格
    const vector<pair<int, int>>& candidates =
        !adjacent_candidates.empty()
            ? adjacent_candidates
            : separated_candidates;
    if (candidates.empty()) {
        return nullopt;
    }

    static mt19937 generator(random_device{}());
    uniform_int_distribution<size_t> distribution(
        0,
        candidates.size() - 1);
    return candidates[distribution(generator)];
}

//显示一个确定安全格，无法推理时随机提示安全格
bool show_hint(){
    if (game_status != 1) {
        return false;
    }

    //先执行确定推理，没有确定结果时由算法随机选择安全格
    const optional<pair<int, int>> hint = find_safe_hint();
    if (!hint.has_value()) {
        return false;
    }

    highlight_cell(hint->first, hint->second);
    render_current_game();
    return true;
}
