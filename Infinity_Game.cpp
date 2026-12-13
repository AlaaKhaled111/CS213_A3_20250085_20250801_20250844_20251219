#include "Infinity_Game.h"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <limits>


InfinityBoard::InfinityBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

bool InfinityBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }

    board[x][y] = move.get_symbol();
    alive.push_back({ x, y });
    ++n_moves;

    HistoryEntry entry{ x, y, false, Cell{ 0, 0 }, BLANK };

    if (alive.size() > MAX_MARKS) {
        Cell oldest = alive.front();
        alive.pop_front();

        entry.vanished = true;
        entry.gone = oldest;
        entry.gone_symbol = board[oldest.x][oldest.y];
        board[oldest.x][oldest.y] = BLANK;
    }

    history.push_back(entry);
    return true;
}

bool InfinityBoard::undo_move(const bgf::Move<char>& move) {
    if (history.empty()) return false;

    const HistoryEntry entry = history.back();
    if (entry.x != move.get_x() || entry.y != move.get_y()) return false;

    history.pop_back();

    board[entry.x][entry.y] = BLANK;
    alive.pop_back();
    --n_moves;

    if (entry.vanished) {
        board[entry.gone.x][entry.gone.y] = entry.gone_symbol;
        alive.push_front(entry.gone);
    }
    return true;
}

bool InfinityBoard::has_line(char s) const {
    for (int i = 0; i < 3; ++i) {
        if ((board[i][0] == s && board[i][1] == s && board[i][2] == s) ||
            (board[0][i] == s && board[1][i] == s && board[2][i] == s)) {
            return true;
        }
    }
    return (board[0][0] == s && board[1][1] == s && board[2][2] == s) ||
        (board[0][2] == s && board[1][1] == s && board[2][0] == s);
}

bool InfinityBoard::is_win(const bgf::Player<char>& player) const {
    return has_line(player.get_symbol());
}

bool InfinityBoard::is_draw(const bgf::Player<char>&) const {
    return false;
}

std::unique_ptr<bgf::Board<char>> InfinityBoard::clone() const {
    return std::make_unique<InfinityBoard>(*this);
}

std::vector<bgf::Move<char>> InfinityBoard::get_valid_moves(char symbol) const {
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

std::vector<std::vector<char>> InfinityBoard::get_display_matrix() const {
    std::vector<std::vector<char>> shown = board;

    if (alive.size() == MAX_MARKS) {
        const Cell& c = alive.front();
        shown[c.x][c.y] = static_cast<char>(std::tolower(static_cast<unsigned char>(shown[c.x][c.y])));
    }
    return shown;
}


InfinityMinimaxPlayer::InfinityMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(std::move(name), symbol, bgf::PlayerType::AI) {
}

char InfinityMinimaxPlayer::opponent_symbol() const {
    return (this->symbol == 'X') ? 'O' : 'X';
}

int InfinityMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta,
    bool is_maximizing, const bgf::Player<char>& opp) const {
    if (sim_board.is_win(*this)) return 100 - depth;
    if (sim_board.is_win(opp))   return depth - 100;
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

std::optional<bgf::Move<char>> InfinityMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    bgf::Player<char> opp("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    int best_score = std::numeric_limits<int>::min();
    std::vector<bgf::Move<char>> best_moves;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 1, std::numeric_limits<int>::min(),
            std::numeric_limits<int>::max(), false, opp);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_moves.clear();
        }
        if (score == best_score) best_moves.push_back(move);
    }

    std::uniform_int_distribution<int> dist(0, static_cast<int>(best_moves.size()) - 1);
    return best_moves[dist(rng)];
}


InfinityConsoleUI::InfinityConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> InfinityConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<InfinityMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> InfinityConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter x and y (0 to 2) [a lowercase mark will vanish on the next move]: ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}
