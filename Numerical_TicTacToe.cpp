#include "Numerical_TicTacToe.h"
#include <iostream>
#include <limits>

NumericalBoard::NumericalBoard()
    : bgf::Board<int>(3, 3, Blank) {
}

bool NumericalBoard::is_valid_number_for_symbol(int num, int symbol) const {
    if (num < 1 || num > 9) {
        return false;
    }

    if (symbol == 1) {
        return (num % 2) == 1;
    }

    if (symbol == 2) {
        return (num % 2) == 0;
    }

    return false;
}

bool NumericalBoard::update_board(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != Blank) {
        return false;
    }

    if (num < 1 || num > 9 || is_number_used(num)) {
        return false;
    }

    int expected_player = (n_moves % 2 == 0) ? 1 : 2;

    if (!is_valid_number_for_symbol(num, expected_player)) {
        return false;
    }

    board[x][y] = num;
    used_numbers.insert(num);
    ++n_moves;

    return true;
}

bool NumericalBoard::undo_move(const bgf::Move<int>& move) {
    int x = move.get_x();
    int y = move.get_y();
    int num = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != num) {
        return false;
    }

    board[x][y] = Blank;
    used_numbers.erase(num);
    --n_moves;

    return true;
}

bool NumericalBoard::is_win(const bgf::Player<int>& player) const {
    (void)player;

    auto line_sums_to_15 = [this](int x1, int y1, int x2, int y2, int x3, int y3) -> bool {
        int a = board[x1][y1];
        int b = board[x2][y2];
        int c = board[x3][y3];

        if (a == Blank || b == Blank || c == Blank) {
            return false;
        }

        return (a + b + c) == 15;
    };

    for (int i = 0; i < 3; ++i) {
        if (line_sums_to_15(i, 0, i, 1, i, 2) ||
            line_sums_to_15(0, i, 1, i, 2, i)) {
            return true;
        }
    }

    return line_sums_to_15(0, 0, 1, 1, 2, 2) ||
           line_sums_to_15(0, 2, 1, 1, 2, 0);
}

bool NumericalBoard::is_draw(const bgf::Player<int>& player) const {
    return n_moves == 9 && !is_win(player);
}

std::unique_ptr<bgf::Board<int>> NumericalBoard::clone() const {
    return std::make_unique<NumericalBoard>(*this);
}

std::vector<bgf::Move<int>> NumericalBoard::get_valid_moves(int symbol) const {
    std::vector<bgf::Move<int>> moves;

    int expected_player = (n_moves % 2 == 0) ? 1 : 2;
    int active_role = (symbol == 1 || symbol == 2) ? symbol : expected_player;

    std::vector<int> avail_nums = get_remaining_numbers(active_role);

    if (avail_nums.empty()) {
        return moves;
    }

    moves.reserve((9 - n_moves) * avail_nums.size());

    for (int i = 0; i < rows; ++i) {
        for (int j = 0; j < columns; ++j) {
            if (board[i][j] == Blank) {
                for (int num : avail_nums) {
                    moves.emplace_back(i, j, num);
                }
            }
        }
    }

    return moves;
}

bool NumericalBoard::is_number_used(int num) const {
    return used_numbers.find(num) != used_numbers.end();
}

std::vector<int> NumericalBoard::get_remaining_numbers(int symbol) const {
    std::vector<int> remaining;

    for (int num = 1; num <= 9; ++num) {
        if (is_valid_number_for_symbol(num, symbol) && !is_number_used(num)) {
            remaining.push_back(num);
        }
    }
return remaining;

}

NumericalConsoleUI::NumericalConsoleUI()
: bgf::ConsoleUI<int>(3) {
}

std::array<std::shared_ptr<bgf::Player<int>>, 2>
NumericalConsoleUI::setup_players() {

auto create_player = [this](const std::string& label, int symbol)
    -> std::shared_ptr<bgf::Player<int>> {

    std::string name = prompt_player_name(label);
    bgf::PlayerType type = prompt_player_type(label);

    switch (type) {

    case bgf::PlayerType::RANDOM:
        return std::make_shared<bgf::RandomPlayer<int>>(name, symbol);

    case bgf::PlayerType::AI:
        return std::make_shared<NumericalAIPlayer>(name, symbol);

    case bgf::PlayerType::HUMAN:
    default:
        return std::make_shared<bgf::Player<int>>(
            name, symbol, bgf::PlayerType::HUMAN);
    }
};

return {
    create_player("Player 1", 1),
    create_player("Player 2", 2)
};

}

std::optional<bgf::Move<int>>
NumericalConsoleUI::get_human_move(const bgf::Player<int>& player) {

int x, y, num;

std::cout << "\n" << player.get_name() << "'s turn\n";

std::cout << "Enter row: ";

if (!(std::cin >> x)) {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return std::nullopt;
}

std::cout << "Enter column: ";

if (!(std::cin >> y)) {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return std::nullopt;
}

std::cout << "Enter number: ";

if (!(std::cin >> num)) {
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    return std::nullopt;
}

return bgf::Move<int>(x, y, num);

}

NumericalAIPlayer::NumericalAIPlayer(std::string name, int symbol)
    : bgf::Player<int>(std::move(name), symbol, bgf::PlayerType::AI) {
}
std::optional<bgf::Move<int>> NumericalAIPlayer::choose_move() {
    const bgf::Board<int>* base_board = get_board_ptr();
    if (!base_board) return std::nullopt;

    auto moves = base_board->get_valid_moves(symbol);
    if (moves.empty()) return std::nullopt;

    return moves.front();
}