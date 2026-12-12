#include "Diamond_Game.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <limits>


bool DiamondBoard::is_playable_cell(int r, int c) {
    return std::abs(r - 2) + std::abs(c - 2) <= 2;
}

DiamondBoard::DiamondBoard()
    : bgf::Board<char>(5, 5, INVALID) {
    for (int r = 0; r < 5; ++r)
        for (int c = 0; c < 5; ++c)
            if (is_playable_cell(r, c))
                board[r][c] = BLANK;
}

bool DiamondBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();


    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
         }

    board[x][y] = move.get_symbol();
    ++n_moves;
    return true;
}

bool DiamondBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || !is_playable_cell(x, y) || board[x][y] == BLANK) {
        return false;
    }

    board[x][y] = BLANK;
    --n_moves;
    return true;
}

bool DiamondBoard::has_run(int r, int c, int dr, int dc, int len, char s) const {
    for (int k = 0; k < len; ++k) {
        int rr = r + k * dr;
        int cc = c + k * dc;
        if (!in_bounds(rr, cc) || board[rr][cc] != s) return false;
    }
    return true;
}

bool DiamondBoard::is_win(const bgf::Player<char>& player) const {
    char s = player.get_symbol();



    static const int DR[4] = { 0, 1, 1,  1 };
    static const int DC[4] = { 1, 0, 1, -1 };

    bool has3[4] = { false, false, false, false };
    bool has4[4] = { false, false, false, false };

    for (int r = 0; r < rows; ++r) {
        for (int c = 0; c < columns; ++c) {
            if (board[r][c] != s) continue;
            for (int d = 0; d < 4; ++d) {
                if (has_run(r, c, DR[d], DC[d], 3, s)) has3[d] = true;
                if (has_run(r, c, DR[d], DC[d], 4, s)) has4[d] = true;
            }
        }
    }


    for (int a = 0; a < 4; ++a)
        for (int b = 0; b < 4; ++b)
            if (a != b && has3[a] && has4[b])
                return true;

    return false;
}

bool DiamondBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == PLAYABLE_CELLS && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> DiamondBoard::clone() const {
    return std::make_unique<DiamondBoard>(*this);
}

std::vector<bgf::Move<char>> DiamondBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;
    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
}



DiamondMinimaxPlayer::DiamondMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char DiamondMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int DiamondMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta,
    bool is_maximizing, const bgf::Player<char>& opp) const {
    if (sim_board.is_win(*this)) return 100 - depth;
    if (sim_board.is_win(opp))   return depth - 100;
    if (sim_board.is_draw(*this)) return 0;
    if (depth >= MAX_DEPTH) return 0; 

    char sym = is_maximizing ? this->symbol : opponent_symbol();
    std::vector<bgf::Move<char>> moves = sim_board.get_valid_moves(sym);
    if (moves.empty()) return 0;

    if (is_maximizing) {
        int best = std::numeric_limits<int>::min();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best = std::max(best, minimax(sim_board, depth + 1, alpha, beta, false, opp));
            sim_board.undo_move(move);
            alpha = std::max(alpha, best);
            if (beta <= alpha) break; 
        }
        return best;
    }
    else {
        int best = std::numeric_limits<int>::max();
        for (const auto& move : moves) {
            sim_board.update_board(move);
            best = std::min(best, minimax(sim_board, depth + 1, alpha, beta, true, opp));
            sim_board.undo_move(move);
            beta = std::min(beta, best);
            if (beta <= alpha) break; 
        }
        return best;
    }
}

std::optional<bgf::Move<char>> DiamondMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> opp("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(), false, opp);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}



DiamondConsoleUI::DiamondConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> DiamondConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<DiamondMinimaxPlayer>(name, symbol);
        case bgf::PlayerType::HUMAN:
        default:
            return std::make_shared<bgf::Player<char>>(name, symbol, bgf::PlayerType::HUMAN);
        }
        };

    return {
        create_player("Player X", 'X'),
        create_player("Player O", 'O')
    };
}

std::optional<bgf::Move<char>> DiamondConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 4, inside the diamond): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 4 || y < 0 || y > 4) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 4: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
