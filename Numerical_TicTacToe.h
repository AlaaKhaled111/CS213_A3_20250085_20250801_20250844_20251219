#pragma once
  
#include "BoardGame_Framework.h"
#include <array>
#include <memory>
#include <optional>
#include <set> 
#include <string>
#include <vector>

class NumericalBoard : public bgf::Board<int> {
private:
  static constexpr int Blank=0;
  std::set<int> used_numbers;

  bool is_valid_number_for_symbol(int num, int symbol) const;

public:
  NumericalBoard();
  bool update_board(const bgf::Move<int>& move) override;
  bool undo_move(const bgf::Move<int>& move) override;
  bool is_win(const bgf::Player<int>& player) const override;
  bool is_draw(const bgf::Player<int>& player) const override;

  std::unique_ptr<bgf::Board<int>> clone() const override;
    std::vector<bgf::Move<int>> get_valid_moves(int symbol) const override;

    bool is_number_used(int num) const;
    std::vector<int> get_remaining_numbers(int symbol) const;
};

class NumericalAIPlayer : public bgf::Player<int> {
public:
    NumericalAIPlayer(std::string name, int symbol);

    std::optional<bgf::Move<int>> choose_move() override;
};

class NumericalConsoleUI : public bgf::ConsoleUI<int> {
public:
    NumericalConsoleUI();

    std::array<std::shared_ptr<bgf::Player<int>>, 2> setup_players() override;

    std::optional<bgf::Move<int>> get_human_move(
        const bgf::Player<int>& player) override;
};
