

#include "BoardGame_Framework.h"
#include <memory>
#include <vector>

class FourByFourBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';

public:
    FourByFourBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};

class FourByFourMinimaxPlayer : public bgf::Player<char> {
private:
    int max_depth;

    char opponent_symbol() const;
    bool has_three_in_row(const bgf::Board<char>& b, char sym) const;
    int evaluate(const bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing);

public:
    FourByFourMinimaxPlayer(std::string name, char symbol, int depth = 3);
    std::optional<bgf::Move<char>> choose_move() override;
};

class FourByFourConsoleUI : public bgf::ConsoleUI<char> {
public:
    FourByFourConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};