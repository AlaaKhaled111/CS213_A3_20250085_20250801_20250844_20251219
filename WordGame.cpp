#include "WordGame.h"
#include <algorithm>
#include <cctype>
#include <fstream>
#include <iostream>
#include <limits>

WordBoard::WordBoard() : bgf::Board<char>(3, 3, BLANK) {
    load_dict();
}

void WordBoard::load_dict() {
    std::ifstream file("dic.txt");
    if (!file) file.open("../dic.txt");
    std::string word;
    while (file >> word) {
        word.erase(std::remove(word.begin(), word.end(), '\r'), word.end());
        word.erase(std::remove(word.begin(), word.end(), '\n'), word.end());
        if (word.size() == 3) {
            for (char& c : word) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            dict.insert(word);
        }
    }
}

bool WordBoard::has_word() const {
    auto check = [&](char a, char b, char c) {
        if (a == BLANK || b == BLANK || c == BLANK) return false;
        std::string w = { a, b, c };
        return dict.count(w) > 0;
    };

    for (int i = 0; i < 3; ++i) {
        if (check(board[i][0], board[i][1], board[i][2])) return true;
        if (check(board[0][i], board[1][i], board[2][i])) return true;
    }
    return check(board[0][0], board[1][1], board[2][2]) ||
           check(board[0][2], board[1][1], board[2][0]);
}

bool WordBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    char sym = static_cast<char>(std::toupper(static_cast<unsigned char>(move.get_symbol())));
    if (!in_bounds(x, y) || board[x][y] != BLANK || sym < 'A' || sym > 'Z') return false;
    board[x][y] = sym;
    ++n_moves;
    return true;
}

bool WordBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x(), y = move.get_y();
    if (!in_bounds(x, y) || board[x][y] == BLANK) return false;
    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool WordBoard::is_win(const bgf::Player<char>&) const {
    return has_word();
}

bool WordBoard::is_draw(const bgf::Player<char>&) const {
    return n_moves == 9 && !has_word();
}

std::unique_ptr<bgf::Board<char>> WordBoard::clone() const {
    return std::make_unique<WordBoard>(*this);
}

std::vector<bgf::Move<char>> WordBoard::get_valid_moves(char) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board[i][j] == BLANK)
                for (char c = 'A'; c <= 'Z'; ++c)
                    moves.emplace_back(i, j, c);
    return moves;
}

WordAIPlayer::WordAIPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {}

int WordAIPlayer::minimax(bgf::Board<char>& sim, int depth, int max_depth, bool maximizing) const {
    auto* b = dynamic_cast<WordBoard*>(&sim);
    if (!b) return 0;

    bgf::Player<char> p1("P1", 'A', bgf::PlayerType::AI);
    bgf::Player<char> p2("P2", 'B', bgf::PlayerType::HUMAN);

    if (b->is_win(p1)) return maximizing ? (10 - depth) : (depth - 10);
    if (b->is_draw(p1) || depth == max_depth) return 0;

    auto moves = sim.get_valid_moves('A');
    if (moves.empty()) return 0;

    int best = maximizing ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
    for (const auto& m : moves) {
        sim.update_board(m);
        int val = minimax(sim, depth + 1, max_depth, !maximizing);
        sim.undo_move(m);
        best = maximizing ? std::max(best, val) : std::min(best, val);
    }
    return best;
}

std::optional<bgf::Move<char>> WordAIPlayer::choose_move() {
    const auto* board = this->get_board_ptr();
    if (!board) return std::nullopt;
    auto sim = board->clone();

    std::vector<bgf::Move<char>> cells;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            if (board->get_cell(i, j) == ' ')
                for (char c : {'A', 'E', 'I', 'O', 'U', 'T', 'S', 'N', 'R', 'D'})
                    cells.emplace_back(i, j, c);

    if (cells.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = cells[0];
    for (const auto& m : cells) {
        sim->update_board(m);
        int score = minimax(*sim, 0, 2, false);
        sim->undo_move(m);
        if (score > best_score) {
            best_score = score;
            best_move = m;
        }
    }
    return best_move;
}

WordUI::WordUI() : bgf::ConsoleUI<char>(3) {}

std::array<std::shared_ptr<bgf::Player<char>>, 2> WordUI::setup_players() {
    auto make_p = [this](const std::string& label, char sym) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType t = prompt_player_type(label);
        if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
        if (t == bgf::PlayerType::AI) return std::make_shared<WordAIPlayer>(name, sym);
        return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
    };
    return { make_p("Player 1", 'A'), make_p("Player 2", 'B') };
}

std::optional<bgf::Move<char>> WordUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    char ch;
    std::cout << "\n" << player.get_name() << ", enter x, y (0 to 2) and letter (A-Z): ";
    while (!(std::cin >> x >> y >> ch) || x < 0 || x > 2 || y < 0 || y > 2 || !std::isalpha(static_cast<unsigned char>(ch))) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Enter x, y (0 to 2) and a letter: ";
    }
    return bgf::Move<char>(x, y, static_cast<char>(std::toupper(static_cast<unsigned char>(ch))));
};