#include "Connect_Four.h"
#include <algorithm>
#include <iostream>
#include <limits>
#include <vector>
#include <optional>

// ==================== FourInARow Board ====================

FourInARowBoard::FourInARowBoard()
    : bgf::Board<char>(6, 7, BLANK) {
}

bool FourInARowBoard::update_board(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();
    char symbol = move.get_symbol();

    if (!in_bounds(row, col) || board[row][col] != BLANK) {
        return false;
    }

    for (int i=row+1; i<rows ;i++){
        if (board[i][col] == BLANK){
            return false;
        }
    }

    board[row][col] = symbol;
    n_moves++;

    return true;
}

bool FourInARowBoard::undo_move(const bgf::Move<char>& move) {
    int row = move.get_x();
    int col = move.get_y();

    if (!in_bounds(row, col) || board[row][col] != move.get_symbol()) {
        return false;
    }

    for (int i=0 ; i<row ;i++){
        if (board[i][col] != BLANK){
            return false;
        }
    }

    board[row][col] = BLANK;
    n_moves--;

    return true;
}

bool FourInARowBoard::is_win(const bgf::Player<char>& player) const {
    char symbol = player.get_symbol();

    int dx[] = {0, 1, 1, 1};
    int dy[] = {1, 0, 1, -1};

    for (int row = 0; row < rows; row++){
        for (int col = 0; col < columns; col++) {
            if (board[row][col] != symbol){
                continue;
        }
        for (int d = 0; d < 4; d++) {
            bool connected = true;
            for (int k = 1; k < 4; k++){
                int newRow = row + dx[d] * k;
                int newCol = col + dy[d] * k;

                if (!in_bounds(newRow, newCol) || board[newRow][newCol] != symbol){
                    connected = false;
                    break;
                }
            }
            if (connected){return true;}
            }
        }
    }
    
    return false;
}

bool FourInARowBoard::is_draw(const bgf::Player<char>& player) const {
    return n_moves == rows * columns && !is_win(player);
}

std::unique_ptr<bgf::Board<char>> FourInARowBoard::clone() const {
    return std::make_unique<FourInARowBoard>(*this);
}

std::vector<bgf::Move<char>> FourInARowBoard::get_valid_moves(char symbol) const {
    std::vector<bgf::Move<char>> moves;

    for (int col = 0; col < columns; col++) {
        for (int row = rows-1; row >= 0 ; row--) {
            if (board[row][col] == BLANK) {
                moves.emplace_back(row, col, symbol);
                break;
            }
        }
    }
    return moves;
}

// ==================== Smart AI Player ====================

FourInARowMinimaxPlayer::FourInARowMinimaxPlayer(std::string name, char symbol)
    : bgf::Player<char>(name, symbol, bgf::PlayerType::AI) {
}

char FourInARowMinimaxPlayer::opponent_symbol() const {
    if(this->symbol == 'X'){
        return 'O';
    }
    return 'X';
}

int FourInARowMinimaxPlayer::evaluate_board(
    const bgf::Board<char>& board) const {

    int score = 0;

    char ai = this->symbol;
    char opponent = opponent_symbol();
    int center = board.get_columns() / 2;

    for (int row = 0; row < board.get_rows(); row++) {
        if (board.get_cell(row, center) == ai) {
            score += 3;
        }
    }

    int dx[] = {0, 1, 1, 1};
    int dy[] = {1, 0, 1, -1};

    for (int row = 0; row < board.get_rows(); row++) {
        for (int col = 0; col < board.get_columns(); col++) {
            for (int d = 0; d < 4; d++) {
                int endRow = row + 3 * dx[d];
                int endCol = col + 3 * dy[d];

                if (endRow < 0 || endRow >= board.get_rows() ||
                    endCol < 0 || endCol >= board.get_columns()) {
                    continue;
                }

                int aiCount = 0;
                int opponentCount = 0;
                int emptyCount = 0;

                for (int k = 0; k < 4; k++) {
                    char cell = board.get_cell(
                        row + k * dx[d],
                        col + k * dy[d]
                    );

                    if (cell == ai) {
                        aiCount++;
                    }
                    else if (cell == opponent) {
                        opponentCount++;
                    }
                    else {
                        emptyCount++;
                    }
                }

                if (aiCount == 4) {
                    score += 10000;
                }
                else if (aiCount == 3 && emptyCount == 1) {
                    score += 50;
                }
                else if (aiCount == 2 && emptyCount == 2) {
                    score += 10;
                }

                if (opponentCount == 4) {
                    score -= 10000;
                }
                else if (opponentCount == 3 && emptyCount == 1) {
                    score -= 80;
                }
                else if (opponentCount == 2 && emptyCount == 2) {
                    score -= 10;
                }
            }
        }
    }

    return score;
}

int FourInARowMinimaxPlayer::minimax(bgf::Board<char>& sim_board, int depth, bool is_maximizing) const {
    const int MAX_DEPTH = 4;
    
    bgf::Player<char> aiPlayer("AI", this->symbol, bgf::PlayerType::AI);
    bgf::Player<char> opponentPlayer("Opponent", opponent_symbol(), bgf::PlayerType::HUMAN);

    if (sim_board.is_win(aiPlayer)) return 100000 - depth * 100;
    if (sim_board.is_win(opponentPlayer)) return depth * 100 - 100000;
    if (sim_board.is_draw(aiPlayer)) return 0;
    if(depth >= MAX_DEPTH) return evaluate_board(sim_board);
    
    if (is_maximizing) {
        int best_score = std::numeric_limits<int>::min();
        for (const auto& move : sim_board.get_valid_moves(this->symbol)) {

            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth+1, false);
            best_score = std::max(best_score, score);
            sim_board.undo_move(move);
        }
        return best_score;
    }
    else {
        int best_score = std::numeric_limits<int>::max();
        for (const auto& move : sim_board.get_valid_moves(opponent_symbol())) {
            if (!sim_board.update_board(move)) continue;
            int score = minimax(sim_board, depth + 1, true);
            best_score = std::min(best_score, score);
            sim_board.undo_move(move);
        }
        return best_score;
    }
}
 
std::optional<bgf::Move<char>> FourInARowMinimaxPlayer::choose_move() {
    const bgf::Board<char>* board = this->get_board_ptr();
    if (!board) return std::nullopt;

    std::unique_ptr<bgf::Board<char>> sim_board = board->clone();
    if (!sim_board) return std::nullopt;

    std::vector<bgf::Move<char>> candidates = sim_board->get_valid_moves(this->symbol);
    if (candidates.empty()) return std::nullopt;

    int best_score = std::numeric_limits<int>::min();
    std::optional<bgf::Move<char>> best_move = std::nullopt;

    for (const auto& move : candidates) {
        sim_board->update_board(move);
        int score = minimax(*sim_board, 0, false);
        sim_board->undo_move(move);

        if (score > best_score) {
            best_score = score;
            best_move = move;
        }
    }
    return best_move;
}

// ==================== FourInARow ConsoleUI ====================

FourInARowConsoleUI::FourInARowConsoleUI()
    : bgf::ConsoleUI<char>(3) {
}

std::array<std::shared_ptr<bgf::Player<char>>, 2> FourInARowConsoleUI::setup_players() {
    auto create_player = [this](const std::string& label, char symbol) -> std::shared_ptr<bgf::Player<char>> {
        std::string name = prompt_player_name(label);
        bgf::PlayerType type = prompt_player_type(label);

        switch (type) {
        case bgf::PlayerType::RANDOM:
            return std::make_shared<bgf::RandomPlayer<char>>(name, symbol);
        case bgf::PlayerType::AI:
            return std::make_shared<FourInARowMinimaxPlayer>(name, symbol);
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

std::optional<bgf::Move<char>> FourInARowConsoleUI::get_human_move(const bgf::Player<char>& player) {
    int col;
    std::cout << "\n" << player.get_name() << " (" << player.get_symbol()
        << "), choose a column (0 to 6): ";

    while (!(std::cin >> col) || col < 0 || col > 6) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << "Invalid column. Please enter  a number from 0 to 6: ";
    }

    const bgf::Board<char>* board = player.get_board_ptr();
    if(!board){
        return std::nullopt;
    }
    for (int row = board->get_rows() - 1; row >= 0; row--) {

        if (board->get_cell(row, col) == ' ') {

            return bgf::Move<char>(row, col, player.get_symbol());
        }
    }

    return std::nullopt;
}