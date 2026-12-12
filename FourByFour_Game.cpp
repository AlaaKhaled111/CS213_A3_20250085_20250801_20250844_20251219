#include "FourByFour_Game.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <limits>

namespace {
    const int DIRS[4][2] = { {-1, 0}, {1, 0}, {0, -1}, {0, 1} };

    bool is_orthogonal_step(int fx, int fy, int tx, int ty) {
        return (std::abs(fx - tx) + std::abs(fy - ty)) == 1;
    }

    bool checks_three_in_row(const std::vector<std::vector<char>>& grid, char s) {
        
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j <= 1; ++j) {
                if (grid[i][j] == s && grid[i][j + 1] == s && grid[i][j + 2] == s)
                    return true;
            }
        }
        
        for (int j = 0; j < 4; ++j) {
            for (int i = 0; i <= 1; ++i) {
                if (grid[i][j] == s && grid[i + 1][j] == s && grid[i + 2][j] == s)
                    return true;
            }
        }
        
        for (int i = 0; i <= 1; ++i) {
            for (int j = 0; j <= 1; ++j) {
                if (grid[i][j] == s && grid[i + 1][j + 1] == s && grid[i + 2][j + 2] == s)
                    return true;
            }
        }
        
        for (int i = 0; i <= 1; ++i) {
            for (int j = 2; j < 4; ++j) {
                if (grid[i][j] == s && grid[i + 1][j - 1] == s && grid[i + 2][j - 2] == s)
                    return true;
            }
        }
        return false;
    }
}

FourByFourBoard::FourByFourBoard() : bgf::Board<char>(4, 4, BLANK) {
    board[0][0] = 'O'; board[0][1] = 'X'; board[0][2] = 'O'; board[0][3] = 'X';
    board[3][0] = 'X'; board[3][1] = 'O'; board[3][2] = 'X'; board[3][3] = 'O';
}

bool FourByFourBoard::update_board(const bgf::Move<char>& move) {
    int tx = move.get_x();
    int ty = move.get_y();
    char sym = move.get_symbol();

    if (!in_bounds(tx, ty) || board[tx][ty] != BLANK) {
        return false;
    }

    if (move.has_origin()) {
        int fx = *move.get_from_x();
        int fy = *move.get_from_y();

        if (!in_bounds(fx, fy) || board[fx][fy] != sym || !is_orthogonal_step(fx, fy, tx, ty)) {
            return false;
        }

        board[fx][fy] = BLANK;
        board[tx][ty] = sym;
        ++n_moves;
        return true;
    }

    for (const auto& d : DIRS) {
        int fx = tx + d[0];
        int fy = ty + d[1];
        if (in_bounds(fx, fy) && board[fx][fy] == sym) {
            board[fx][fy] = BLANK;
            board[tx][ty] = sym;
            ++n_moves;
            return true;
        }
    }

    return false;
}

bool FourByFourBoard::undo_move(const bgf::Move<char>& move) {
    int tx = move.get_x();
    int ty = move.get_y();
    if (!move.has_origin() || !in_bounds(tx, ty)) return false;

    int fx = *move.get_from_x();
    int fy = *move.get_from_y();
    if (!in_bounds(fx, fy)) return false;

    char sym = board[tx][ty];
    board[tx][ty] = BLANK;
    board[fx][fy] = sym;
    if (n_moves > 0) --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> FourByFourBoard::clone() const {
    return std::make_unique<FourByFourBoard>(*this);
}

bool FourByFourBoard::is_win(const bgf::Player<char>& player) const {
    return checks_three_in_row(board, player.get_symbol());
}

bool FourByFourBoard::is_draw(const bgf::Player<char>& player) const {
    return get_valid_moves(player.get_symbol()).empty() || n_moves >= 120;
}

std::vector<bgf::Move<char>> FourByFourBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 4; ++i) {
        for (int j = 0; j < 4; ++j) {
            if (board[i][j] == symbol) {
                for (const auto& d : DIRS) {
                    int nx = i + d[0];
                    int ny = j + d[1];
                    if (in_bounds(nx, ny) && board[nx][ny] == BLANK) {
                        moves.emplace_back(nx, ny, symbol, i, j);
                    }
                }
            }
        }
    }
    return moves;
}

// ==================== Smart AI (Minimax with Alpha-Beta) ====================

FourByFourMinimaxPlayer::FourByFourMinimaxPlayer(std::string name, char symbol, int depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI), max_depth(depth) {
}

char FourByFourMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

bool FourByFourMinimaxPlayer::has_three_in_row(const bgf::Board<char>& b, char sym) const {
    return checks_three_in_row(b.get_board_matrix(), sym);
}

int FourByFourMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    char opp = opponent_symbol();
    if (has_three_in_row(b, this->symbol)) return 1000;
    if (has_three_in_row(b, opp)) return -1000;

    const auto& g = b.get_board_matrix();
    int score = 0;
    auto count_pairs = [&](char s) {
        int pairs = 0;
        for (int i = 0; i < 4; ++i) {
            for (int j = 0; j < 3; ++j) {
                if (g[i][j] == s && g[i][j + 1] == s) ++pairs;
                if (g[j][i] == s && g[j + 1][i] == s) ++pairs;
            }
        }
        return pairs;
    };
    score += count_pairs(this->symbol) * 10;
    score -= count_pairs(opp) * 10;
    return score;
}

int FourByFourMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing) {
    char opp = opponent_symbol();
    if (has_three_in_row(b, this->symbol)) return 1000 + depth;
    if (has_three_in_row(b, opp)) return -1000 - depth;
    if (depth == 0) return evaluate(b);

    char turn_sym = maximizing ? this->symbol : opp;
    auto moves = b.get_valid_moves(turn_sym);
    if (moves.empty()) return 0;

    if (maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& m : moves) {
            if (!b.update_board(m)) continue;
            int val = minimax(b, depth - 1, alpha, beta, false);
            b.undo_move(m);
            best = std::max(best, val);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break;
        }
        return best;
    } else {
        int best = std::numeric_limits<int>::max();
        for (const auto& m : moves) {
            if (!b.update_board(m)) continue;
            int val = minimax(b, depth - 1, alpha, beta, true);
            b.undo_move(m);
            best = std::min(best, val);
            beta = std::min(beta, best);
            if (beta <= alpha) break;
        }
        return best;
    }
}

std::optional<bgf::Move<char>> FourByFourMinimaxPlayer::choose_move() {
    const bgf::Board<char>* current = this->get_board_ptr();
    if (!current) return std::nullopt;

    auto moves = current->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    auto sim_board = current->clone();
    if (!sim_board) return moves.front();

    int best_score = std::numeric_limits<int>::min();
    bgf::Move<char> best_move = moves.front();

    for (const auto& m : moves) {
        if (!sim_board->update_board(m)) continue;
        int score = minimax(*sim_board, max_depth - 1,
                            std::numeric_limits<int>::min(),
                            std::numeric_limits<int>::max(),
                            false);
        sim_board->undo_move(m);
        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }

    return best_move;
}

// ==================== Console UI ====================

FourByFourConsoleUI::FourByFourConsoleUI() : bgf::ConsoleUI<char>(1) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourByFourConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };
    const std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType ptype = prompt_player_type(labels[i]);

        if (ptype == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else if (ptype == bgf::PlayerType::AI) {
            players[i] = std::make_shared<FourByFourMinimaxPlayer>(name, symbols[i], 3);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> FourByFourConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int fx, fy, tx, ty;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter FROM (row col) and TO (row col) [0-3]: ";
    if (!(std::cin >> fx >> fy >> tx >> ty)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(tx, ty, player.get_symbol(), fx, fy);
}