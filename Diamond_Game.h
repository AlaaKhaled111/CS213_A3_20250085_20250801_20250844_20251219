#pragma once
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>


class DiamondBoard : public bgf::Board<char> {
private:
    static constexpr char BLANK = '.';  
    static constexpr char INVALID = ' ';  
    static constexpr int  PLAYABLE_CELLS = 13;


    static bool is_playable_cell(int r, int c);

    bool has_run(int r, int c, int dr, int dc, int len, char s) const;

public:
    DiamondBoard();

    bool update_board(const bgf::Move<char>& move) override;
    bool undo_move(const bgf::Move<char>& move) override;
    bool is_win(const bgf::Player<char>& player) const override;
    bool is_draw(const bgf::Player<char>& player) const override;

    std::unique_ptr<bgf::Board<char>> clone() const override;
    std::vector<bgf::Move<char>> get_valid_moves(char symbol) const override;
};



class DiamondMinimaxPlayer : public bgf::Player<char> {
private:
    static constexpr int MAX_DEPTH = 6;

    char opponent_symbol() const;
    int minimax(bgf::Board<char>& sim_board, int depth, int alpha, int beta,
        bool is_maximizing, const bgf::Player<char>& opp) const;

public:
    DiamondMinimaxPlayer(std::string name, char symbol);
    std::optional<bgf::Move<char>> choose_move() override;
};

class DiamondConsoleUI : public bgf::ConsoleUI<char> {
public:
    DiamondConsoleUI();

    std::array<std::shared_ptr<bgf::Player<char>>, 2> setup_players() override;
    std::optional<bgf::Move<char>> get_human_move(const bgf::Player<char>& player) override;
};
