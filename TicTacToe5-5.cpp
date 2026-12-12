#include "TicTacToe5-5.h"
#include <algorithm>
#include <iostream>
#include <limits>

Board5x5::Board5x5() : bgf::Board<char>(5, 5, BLANK) {}

int Board5x5::count_three(char sym) const {
    int cnt = 0;
    for (int i = 0; i < 5; ++i) {
        for (int j = 0; j < 5; ++j) {
            if (j + 2 < 5 && board[i][j] == sym && board[i][j + 1] == sym && board[i][j + 2] == sym) ++cnt;
            if (i + 2 < 5 && board[i][j] == sym && board[i + 1][j] == sym && board[i + 2][j] == sym) ++cnt;
            if (i + 2 < 5 && j + 2 < 5 && board[i][j] == sym && board[i + 1][j + 1] == sym && board[i + 2][j + 2] == sym) ++cnt;
            if (i + 2 < 5 && j - 2 >= 0 && board[i][j] == sym && board[i + 1][j - 1] == sym && board[i + 2][j - 2] == sym) ++cnt;
        }
    }
    return cnt;
}

bool Board5x5::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] != BLANK || n_moves >= 24) return false;
    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool Board5x5::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool Board5x5::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return count_three(player.get_symbol()) > count_three(opp);
}

bool Board5x5::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 24) return false;
    char opp = (player.get_symbol() == 'X') ? 'O' : 'X';
    return count_three(player.get_symbol()) < count_three(opp);
}

bool Board5x5::is_draw(const bgf::Player<char>&) const {
    if (n_moves < 24) return false;
    return count_three('X') == count_three('O');
}

std::unique_ptr<bgf::Board<char>> Board5x5::clone() const {
    return std::make_unique<Board5x5>(*this);
}

std::vector<bgf::Move<char>> Board5x5::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    if (n_moves >= 24) return moves;
    for (int i = 0; i < 5; ++i)
        for (int j = 0; j < 5; ++j)
            if (board[i][j] == BLANK) moves.emplace_back(i, j, symbol);
    return moves;
}

AI5x5Player::AI5x5Player(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

char AI5x5Player::opp_sym() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int AI5x5Player::minimax(bgf::Board<char>& sim, int depth, int max_depth, bool maximizing) const {
    auto* b = dynamic_cast<Board5x5*>(&sim);
    if (!b || depth == max_depth || b->get_n_moves() >= 24) {
        return b ? (b->count_three(this->symbol) - b->count_three(opp_sym())) : 0;
    }
    char sym = maximizing ? this->symbol : opp_sym();
    auto moves = sim.get_valid_moves(sym);
    if (moves.empty()) return b->count_three(this->symbol) - b->count_three(opp_sym());

    int best = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& m : moves) {
        sim.update_board(m);
        int val = minimax(sim, depth + 1, max_depth, !maximizing);
        sim.undo_move(m);
        best = maximizing ? std::max(best, val) : std::min(best, val);
    }
    return best;
}

std::optional<bgf::Move<char>> AI5x5Player::choose_move() {
    const auto* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto sim = board->clone();
    auto moves = sim->get_valid_moves(this->symbol);
    if (moves.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = moves[0];
    for (const auto& m : moves) {
        sim->update_board(m);
        int score = minimax(*sim, 0, 4, false);
        sim->undo_move(m);
        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

UI5x5::UI5x5() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> UI5x5::setup_players() {
    auto make_p = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType t = prompt_player_type(label);
        if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (t == bgf::PlayerType::AI) return std::make_shared<AI5x5Player>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    };
    return { make_p("Player X", 'X'), make_p("Player O", 'O') };
}

std::optional<bgf::Move<char>> UI5x5::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol() << "), enter x and y (0 to 4): ";
    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter two numbers (0 to 4): ";
    }
    return bgf::Move<char>(x, y, player.get_symbol());
};