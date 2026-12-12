#include "BoardGame_Framework.h"
#include <memory>
#include <vector>

class PyramidBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = ' ';
    static constexpr char INVALID = '.';

public:
    PyramidBoard();

    bool is_pyramid_cell(int x, int y) const;

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    std::unique_ptr<bgf::Board<char>> clone() const override;

    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
    std::vector<std::vector<char>> get_display_matrix() const override;
};

class PyramidMinimaxPlayer : public bgf::Player<char> {
private:
    int max_depth;

    char opponent_symbol() const;
    bool has_winning_line(const bgf::Board<char>& b, char sym) const;
    int evaluate(const bgf::Board<char>& b) const;
    int minimax(bgf::Board<char>& b, int depth, int alpha, int beta, bool maximizing);

public:
    PyramidMinimaxPlayer(std::string name, char symbol, int depth = 6);
    std::optional<bgf::Move<char>> choose_move() override;
};

class PyramidConsoleUI : public bgf::ConsoleUI<char> {
public:
    PyramidConsoleUI();

    void display_board_matrix(const std::vector<std::vector<char>>& matrix) const override;
    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};