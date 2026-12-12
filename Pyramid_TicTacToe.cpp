#include "Pyramid_TicTacToe.h"
#include <algorithm>
#include <iomanip>
#include <iostream>
#include <limits>

namespace {
    constexpr int WIN_LINES[7][3][2] = {
        { {0, 2}, {1, 2}, {2, 2} },
        { {0, 2}, {1, 1}, {2, 0} },
        { {0, 2}, {1, 3}, {2, 4} },
        { {1, 1}, {1, 2}, {1, 3} },
        { {2, 0}, {2, 1}, {2, 2} },
        { {2, 1}, {2, 2}, {2, 3} },
        { {2, 2}, {2, 3}, {2, 4} }
    };

    bool checks_win_on_grid(const std::vector<std::vector<char>>& g, char s) {
        for (const auto& line : WIN_LINES) {
            int r0 = line[0][0], c0 = line[0][1];
            int r1 = line[1][0], c1 = line[1][1];
            int r2 = line[2][0], c2 = line[2][1];
            if (g[r0][c0] == s && g[r1][c1] == s && g[r2][c2] == s) {
                return true;
            }
        }
        return false;
    }
}

PyramidBoard::PyramidBoard() : bgf::Board<char>(3, 5, BLANK) {
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            board[r][c] = is_pyramid_cell(r, c) ? BLANK : INVALID;
        }
    }
}

bool PyramidBoard::is_pyramid_cell(int x, int y) const {
    if (!in_bounds(x, y)) return false;
    if (x == 0) return y == 2;
    if (x == 1) return y >= 1 && y <= 3;
    if (x == 2) return y >= 0 && y <= 4;
    return false;
}

bool PyramidBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char sym = move.get_symbol();

    if (!is_pyramid_cell(x, y)) return false;
    if (board[x][y] != BLANK) return false;

    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool PyramidBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    if (!is_pyramid_cell(x, y) || board[x][y] == BLANK) return false;

    board[x][y] = BLANK;
    if (n_moves > 0) --n_moves;
    return true;
}

std::unique_ptr<bgf::Board<char>> PyramidBoard::clone() const {
    return std::make_unique<PyramidBoard>(*this);
}

bool PyramidBoard::is_win(const bgf::Player<char>& player) const {
    return checks_win_on_grid(board, player.get_symbol());
}

bool PyramidBoard::is_draw(const bgf::Player<char>& player) const {
    (void)player;
    return !checks_win_on_grid(board, 'X') &&
           !checks_win_on_grid(board, 'O') &&
           n_moves >= 9;
}

std::vector<bgf::Move<char>> PyramidBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (is_pyramid_cell(r, c) && board[r][c] == BLANK) {
                moves.emplace_back(r, c, symbol);
            }
        }
    }
    return moves;
}

std::vector<std::vector<char>> PyramidBoard::get_display_matrix() const {
    return board;
}

PyramidMinimaxPlayer::PyramidMinimaxPlayer(std::string name, char symbol, int depth)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI), max_depth(depth) {
}

char PyramidMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

bool PyramidMinimaxPlayer::has_winning_line(const bgf::Board<char>& b, char sym) const {
    return checks_win_on_grid(b.get_board_matrix(), sym);
}

int PyramidMinimaxPlayer::evaluate(const bgf::Board<char>& b) const {
    char opp = opponent_symbol();
    if (has_winning_line(b, this->symbol)) return 100;
    if (has_winning_line(b, opp)) return -100;

    const auto& g = b.get_board_matrix();
    int score = 0;
    for (const auto& line : WIN_LINES) {
        int my_cnt = 0, opp_cnt = 0;
        for (int k = 0; k < 3; ++k) {
            char cell = g[line[k][0]][line[k][1]];
            if (cell == this->symbol) ++my_cnt;
            else if (cell == opp) ++opp_cnt;
        }
        if (my_cnt > 0 && opp_cnt == 0) {
            score += (my_cnt == 2) ? 10 : 2;
        } else if (opp_cnt > 0 && my_cnt == 0) {
            score -= (opp_cnt == 2) ? 10 : 2;
        }
    }
    return score;
}

int PyramidMinimaxPlayer::minimax(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing) {
    char opp = opponent_symbol();
    if (has_winning_line(b, this->symbol)) return 100 + depth;
    if (has_winning_line(b, opp)) return -100 - depth;
    if (b.get_n_moves() >= 9 || depth == 0) return evaluate(b);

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

std::optional<bgf::Move<char>> PyramidMinimaxPlayer::choose_move() {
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

PyramidConsoleUI::PyramidConsoleUI() : bgf::ConsoleUI<char>(1) {}

void PyramidConsoleUI::display_board_matrix(const std::vector<std::vector<char>>& matrix) const {
    std::cout << "\n=== Pyramid Tic-Tac-Toe (row col) ===\n";
    char c02 = (matrix[0][2] == ' ') ? '_' : matrix[0][2];
    std::cout << "            [0,2]: " << c02 << "\n\n";

    std::cout << "      ";
    for (int col = 1; col <= 3; ++col) {
        char ch = (matrix[1][col] == ' ') ? '_' : matrix[1][col];
        std::cout << "[1," << col << "]: " << ch << "   ";
    }
    std::cout << "\n\n";

    for (int col = 0; col <= 4; ++col) {
        char ch = (matrix[2][col] == ' ') ? '_' : matrix[2][col];
        std::cout << "[2," << col << "]: " << ch << "  ";
    }
    std::cout << "\n\n";
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> PyramidConsoleUI::setup_players() {
    std::array<std::shared_ptr<bgf::Player<char>>, 2> players;
    const char symbols[2] = { 'X', 'O' };
    const std::string labels[2] = { "Player 1 (X)", "Player 2 (O)" };

    for (int i = 0; i < 2; ++i) {
        std::string name = prompt_player_name(labels[i]);
        bgf::PlayerType ptype = prompt_player_type(labels[i]);

        if (ptype == bgf::PlayerType::RANDOM) {
            players[i] = std::make_shared<bgf::RandomPlayer<char>>(name, symbols[i]);
        } else if (ptype == bgf::PlayerType::AI) {
            players[i] = std::make_shared<PyramidMinimaxPlayer>(name, symbols[i], 6);
        } else {
            players[i] = std::make_shared<bgf::Player<char>>(name, symbols[i], bgf::PlayerType::HUMAN);
        }
    }
    return players;
}

std::optional<bgf::Move<char>> PyramidConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int r, c;
    std::cout << player.get_name() << " (" << player.get_symbol()
              << "), enter row and col (e.g. 0 2 or 1 2 or 2 4): ";
    if (!(std::cin >> r >> c)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        return std::nullopt;
    }
    return bgf::Move<char>(r, c, player.get_symbol());
}