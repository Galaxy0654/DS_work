#pragma once

#include <optional>
#include <random>
#include <utility>
#include <vector>

#include "draw_board.hpp"

void render_current_game();

inline constexpr int kDx[8] = {-1, -1, -1, 0, 0, 1, 1, 1};
inline constexpr int kDy[8] = {-1, 0, 1, -1, 1, -1, 0, 1};

inline optional<pair<int, int>> deterministic_safe_hint(){
    for (int x = 0; x < board_x; ++x) {
        for (int y = 0; y < board_y; ++y) {
            const Grid& grid = board[x][y];
            if (!grid.turned || grid.is_bomb || grid.surrounding_bombs == 0) {
                continue;
            }

            int flags = 0;
            vector<pair<int, int>> candidates;
            for (int direction = 0; direction < 8; ++direction) {
                const int nx = x + kDx[direction];
                const int ny = y + kDy[direction];
                if (nx < 0 || nx >= board_x || ny < 0 || ny >= board_y) {
                    continue;
                }

                const Grid& neighbor = board[nx][ny];
                if (neighbor.flagged) {
                    ++flags;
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

    vector<pair<int, int>> candidates;
    for (int x = 0; x < board_x; ++x) {
        for (int y = 0; y < board_y; ++y) {
            const Grid& grid = board[x][y];
            if (!grid.turned && !grid.flagged && !grid.is_bomb) {
                candidates.push_back({x, y});
            }
        }
    }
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