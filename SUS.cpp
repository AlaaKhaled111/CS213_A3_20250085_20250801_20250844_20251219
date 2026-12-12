#include "SUS.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <cctype>

// ==================== SUS Board ====================

SUSBoard::SUSBoard()
    : bgf::Board<char>(3, 3, BLANK) {
}

int SUSBoard :: count_sus() const{
    int count = 0;
    //Rows
    for (int i=0; i<3 ; i++){
        if (board[i][0] == 'S' && board[i][1] == 'U' && board[i][2] == 'S' ){
            count++;
        }
    }

    //Columns
    for (int i=0; i<3 ; i++){
        if (board[0][i] == 'S' && board[1][i] == 'U' && board[2][i] == 'S' ){
            count++;
        }
    }

    //Diagonal
    
    if (board[0][0] == 'S' && board[1][1] == 'U' && board[2][2] == 'S'){
        count++;
    }
    if (board[2][0] == 'S' && board[1][1] == 'U' && board[0][2] == 'S'){
        count++;
    }
    return count;
}

bool SUSBoard::update_board(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != BLANK) {
        return false;
    }
    if (symbol != 'S' && symbol != 'U') {
        return false;
    }

    int old_count = count_sus();
    board[x][y] = symbol;
    n_moves++;

    int new_count = count_sus();
    int points = new_count - old_count;
    if (symbol == 'S'){
        s_score += points;
    }
    else{
        u_score += points;
    }
    return true;
}

bool SUSBoard::undo_move(const bgf::Move<char>& move) {
    int x = move.get_x();
    int y = move.get_y();

    char symbol = move.get_symbol();

    if (!in_bounds(x, y) || board[x][y] != symbol) {
        return false;
    }

    int old_count = count_sus();
    board[x][y] = BLANK;
    n_moves--;

    int new_count = count_sus();
    int points = old_count - new_count;
    if (symbol == 'S'){
        s_score -= points;
    }
    else{
        u_score -= points;
    }
    return true;
}

int SUSBoard::get_score(char symbol) const{
    if (symbol == 'S'){
        return s_score;
    }
    if(symbol == 'U'){
        return u_score;
    }
    return 0;
}

bool SUSBoard::is_win(const bgf::Player<char>& player) const {
    if (n_moves < 9){
        return false;
    }

    char symbol = player.get_symbol();
    char opponent = (symbol == 'S') ? 'U' : 'S';
    return get_score(symbol) > get_score(opponent);
}

bool SUSBoard::is_lose(const bgf::Player<char>& player) const {
    if (n_moves < 9){
        return false;
    }

    char symbol = player.get_symbol();
    char opponent = (symbol == 'S') ? 'U' : 'S';
    return get_score(symbol) < get_score(opponent);
}

bool SUSBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == 9 && s_score == u_score;
}

std::unique_ptr<bgf::Board<char>> SUSBoard::clone() const {
    return std:: make_unique<SUSBoard>(*this);
}

std::vector<bgf::Move<char>> SUSBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 3; j++) {
            if (board[i][j] == BLANK) {
                moves.emplace_back(i, j, symbol);
            }
        }
    }
    return moves;
};

//===============SUS MinimaxPlayer=================

SUSMinimaxPlayer::SUSMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char SUSMinimaxPlayer::opponent_symbol() const {

    if (this->symbol == 'S') {
        return 'U';
    }

    return 'S';
}
// Minimax algorithm
int SUSMinimaxPlayer::minimax(
    SUSBoard& sim_board,
    bool is_maximizing) const {

    if (sim_board.get_valid_moves(this->symbol).empty()) {
        return sim_board.get_score(this->symbol) - sim_board.get_score(opponent_symbol());
    }

    if (is_maximizing) {

        int best_score = std::numeric_limits<int>::min();

        std::vector<bgf::Move<char>> moves =
            sim_board.get_valid_moves(this->symbol);

        for (const auto& move : moves) {

            sim_board.update_board(move);

            int score = minimax(sim_board, false);

            sim_board.undo_move(move);

            best_score = std::max(best_score, score);
        }

        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();

        std::vector<bgf::Move<char>> moves =
            sim_board.get_valid_moves(opponent_symbol());

        for (const auto& move : moves) {
            sim_board.update_board(move);
            int score = minimax(sim_board, true);
            sim_board.undo_move(move);
            best_score = std::min(best_score, score);
        }

        return best_score;
    }
}

std::optional<bgf::Move<char>>
SUSMinimaxPlayer::choose_move() {

    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) {
        return std::nullopt;
    }
    std::unique_ptr<bgf::Board<char>> copy = board->clone();
    if (!copy) {
        return std::nullopt;
    }

    SUSBoard* sim_board = dynamic_cast<SUSBoard*>(copy.get());
    if (!sim_board) {
        return std::nullopt;
    }

    std::vector<bgf::Move<char>> moves =
        sim_board->get_valid_moves(this->symbol);

    if (moves.empty()) {
        return std::nullopt;
    }

    int best_score = std::numeric_limits<int>::min();

    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : moves) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, false);
        sim_board->undo_move(move);
        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }

    return best_move;
}

// ==================== SUS ConsoleUI ====================

SUSConsoleUI::SUSConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> SUSConsoleUI::setup_players() {
    std::string name1 = prompt_player_name("Player S");
    bgf::PlayerType type1 = prompt_player_type("Player S");

    std::string name2 = prompt_player_name("Player U");
    bgf::PlayerType type2 = prompt_player_type("Player U");

    std::shared_ptr<bgf::Player<char>>player1;
    std::shared_ptr<bgf::Player<char>>player2;
        
    if (type1 == bgf::PlayerType::AI){
        player1 = std::make_shared<SUSMinimaxPlayer>(name1, 'S');
    }
    else {
        player1 = std::make_shared<bgf::Player<char>>(name1, 'S', bgf::PlayerType::HUMAN);
    }

    if (type2 == bgf::PlayerType::RANDOM){
        player2 = std::make_shared<bgf::RandomPlayer<char>>(name2, 'U');
    }
    else if (type2 == bgf::PlayerType::AI){
        player2 = std::make_shared<SUSMinimaxPlayer>(name2, 'U');
    }
    else {
        player2 = std::make_shared<bgf::Player<char>>(name2, 'U', bgf::PlayerType::HUMAN);
    }

    return{player1, player2};
}

std::optional<bgf::Move<char>> SUSConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int x, y;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), enter row and column (0 to 2): ";

    while (!(std::cin >> x >> y) || x < 0 || x > 2 || y < 0 || y > 2) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid input. Please enter two numbers between 0 and 2: ";
    }

    return bgf::Move<char>(x, y, player.get_symbol());
}