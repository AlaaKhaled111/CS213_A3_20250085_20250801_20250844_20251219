#include "BoardGame_Framework.h"
#include "SUS.h"
#include "Connect_Four.h"
#include "Tictactoe5-5.h"
#include "WordGame.h"
#include "Misere-Game.h"
#include "Diamond_Game.h"
#include "Fourbyfour_Game.h"
#include "Pyramid_Tictactoe.h"
#include "Numerical_Tictactoe.h"
#include "Infinity_Game.h"
#include "Memory_Game.h"
#include "XO_Game.h"
#include <iostream>
#include <limits>
#include <memory>

void play_SUS() {
    auto ui = std::make_shared<SUSConsoleUI>();
    auto board = std::make_shared<SUSBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_FourInARow() {
    auto ui = std::make_shared<FourInARowConsoleUI>();
    auto board = std::make_shared<FourInARowBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_five_by_five() {
    auto ui = std::make_shared<UI5x5>();
    auto board = std::make_shared<Board5x5>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_word_xo() {
    auto ui = std::make_shared<WordUI>();
    auto board = std::make_shared<WordBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_misere() {
    auto ui = std::make_shared<MisereConsoleUI>();
    auto board = std::make_shared<MisereBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_diamond() {
    auto ui = std::make_shared<DiamondConsoleUI>();
    auto board = std::make_shared<DiamondBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_four_by_four() {
    auto ui = std::make_shared<FourByFourConsoleUI>();
    auto board = std::make_shared<FourByFourBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_pyramid() {
    auto ui = std::make_shared<PyramidConsoleUI>();
    auto board = std::make_shared<PyramidBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_numerical() {
    auto ui = std::make_shared<NumericalConsoleUI>();
    auto board = std::make_shared<NumericalBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<int> game(board, players, ui);
    game.run();
}

void play_infinity() {
    auto ui = std::make_shared<InfinityConsoleUI>();
    auto board = std::make_shared<InfinityBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}

void play_memory() {
    auto ui = std::make_shared<MemoryConsoleUI>();
    auto board = std::make_shared<MemoryBoard>();
    auto players = ui->setup_players();

    bgf::GameEngine<char> game(board, players, ui);
    game.run();
}


int main() {
    while (true) {
        std::cout << "\n==============================\n"
            << "   FCAI Board Games Menu\n"
            << "==============================\n"
            << "1. SUS\n"
            << "2. Four-in-a-row\n"
            << "3. 5 x 5 Tic Tac Toe\n"
            << "4. Word Tic-tac-toe\n"
            << "5. Misere Tic Tac Toe\n"
            << "6. Diamond Tic-Tac-Toe\n"
            << "7. 4 x 4 Tic-Tac-Toe\n"
            << "8. Pyramid Tic-Tac-Toe\n"
            << "9. Numerical Tic-Tac-Toe (Group)\n"
            << "10. Infinity Tic-Tac Toe (Group)\n"
            << "11. Memory Tic-Tac-Toe (Group)\n"
            << "0. Exit\n"
            << "Choose a game: ";

        int choice;
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            continue;
        }

        if (choice == 0) break;

        switch (choice) {
        case 1:
            play_SUS();
            break;
        case 2:
            play_FourInARow();
            break;
        case 3:
            play_five_by_five();
            break;
        case 4:
            play_word_xo();
            break;
        case 5:
            play_misere();
            break;
        case 6:
            play_diamond();
            break;
        case 7:
            play_four_by_four();
            break;
        case 8:
            play_pyramid();
            break;
        case 9:
            play_numerical();
            break;
        case 10:
            play_infinity();
            break;
        case 11:
            play_memory();
            break;
        default:
            std::cout << "Invalid choice. Try again.\n";
            break;
        }
    }
    return 0;
}