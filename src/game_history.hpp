#pragma once

#include <utility>
#include <vector>

#include "draw_board.hpp"

//CellChange:
//  first  = 格子坐标(x,y)
//  second = (变化前Grid,变化后Grid)
using CellChange = pair<pair<int, int>, pair<Grid, Grid>>;
using StepChanges = vector<CellChange>;

//HistoryStep:
//  first  = 动作类型
//  second = 该步骤发生变化的格子
using HistoryStep = pair<int, StepChanges>;

//动作类型：1=开局，2=首次翻开，3=翻开，4=快速展开，5=插旗
constexpr int kMoveStart = 1;
constexpr int kMoveFirstReveal = 2;
constexpr int kMoveReveal = 3;
constexpr int kMoveChordReveal = 4;
constexpr int kMoveToggleFlag = 5;

constexpr size_t kMaxUndoStates = 1024;

inline vector<HistoryStep> undo_history;
inline vector<HistoryStep> redo_history;
inline vector<HistoryStep> replay_history;
inline vector<vector<Grid>> replay_initial_board;

inline void refresh_game_state(){
    int flagged = 0;
    bool bomb_hit = false;
    int safe_remaining = 0;

    for (int x = 0; x < board_x; x++) {
        for (int y = 0; y < board_y; y++) {
            const Grid& grid = board[x][y];
            if (grid.flagged) {
                flagged++;
            }
            if (grid.is_bomb && grid.turned) {
                bomb_hit = true;
            }
            if (!grid.is_bomb && !grid.turned) {
                safe_remaining++;
            }
        }
    }

    available_flag = total_bombs - flagged;
    rest_safe = safe_remaining;
    game_status = bomb_hit ? 2 : (safe_remaining == 0 ? 3 : 1);
}

inline void record_cell_change(
    StepChanges& changes,
    int x,
    int y,
    const Grid& before,
    const Grid& after)
{
    changes.push_back({{x, y}, {before, after}});
}

inline void apply_before(const StepChanges& changes){
    for (auto it = changes.rbegin(); it != changes.rend(); it++) {
        board[it->first.first][it->first.second] = it->second.first;
    }
}

inline void apply_after(const StepChanges& changes){
    for (const CellChange& change : changes) {
        board[change.first.first][change.first.second] = change.second.second;
    }
}

inline void reset_history(){
    undo_history.clear();
    redo_history.clear();
    replay_history.clear();
    replay_initial_board = board;
}

inline void record_action(int kind, const StepChanges& changes){
    if (changes.empty()) return;

    undo_history.push_back({kind, changes});
    if (undo_history.size() > kMaxUndoStates) {
        undo_history.erase(undo_history.begin());
    }

    redo_history.clear();
    replay_history.push_back({kind, changes});
    refresh_game_state();
}

inline bool can_undo(){
    return !undo_history.empty();
}

inline bool can_redo(){
    return !redo_history.empty();
}

inline bool undo_last_action(){
    if (undo_history.empty()) {
        return false;
    }

    HistoryStep step = std::move(undo_history.back());
    undo_history.pop_back();
    redo_history.push_back(step);
    apply_before(step.second);
    if (!replay_history.empty()) {
        replay_history.pop_back();
    }
    refresh_game_state();
    return true;
}

inline bool redo_last_action(){
    if (redo_history.empty()) {
        return false;
    }

    HistoryStep step = std::move(redo_history.back());
    redo_history.pop_back();
    undo_history.push_back(step);
    if (undo_history.size() > kMaxUndoStates) {
        undo_history.erase(undo_history.begin());
    }
    apply_after(step.second);
    replay_history.push_back(step);
    refresh_game_state();
    return true;
}

inline void restore_replay_frame(size_t frame_index){
    board = replay_initial_board;
    const size_t action_count = min(frame_index, replay_history.size());
    for (size_t i = 0; i < action_count; i++) {
        apply_after(replay_history[i].second);
    }
    refresh_game_state();
}

inline const wchar_t* move_kind_name(int kind){
    switch (kind) {
    case kMoveStart:
        return L"开局";
    case kMoveFirstReveal:
        return L"首次翻开";
    case kMoveReveal:
        return L"翻开";
    case kMoveChordReveal:
        return L"快速展开";
    case kMoveToggleFlag:
        return L"插旗";
    }
    return L"操作";
}
