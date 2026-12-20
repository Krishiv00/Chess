#include <algorithm>
#include <iostream>
#include <sstream>
#include <vector>

#include "../include/Chess/Chess.hpp"

struct BookEntry {
    uint64_t Hash;
    uint8_t StartSquare;
    uint8_t TargetSquare;
    uint16_t Flag;
};

static std::vector<BookEntry> s_BookEntries;

// plies in the longest line, the book is never probed past this
static unsigned int s_MaxPly = 0u;

static void AddLine(const std::string& moves) {
    Chess::Game game;

    std::istringstream iss(moves);
    std::string uciMove;

    unsigned int numMovesAdded = 0u;

    while (iss >> uciMove) {
        const std::optional<Chess::Move> move = Chess::Notation::ParseUci(game.GetBoard(), uciMove);

        // illegal move: keep the legal part of the line
        if (!move) break;

        s_BookEntries.emplace_back(
            game.GetBoard().GetHash(),
            move->StartingSquare, move->TargetSquare,
            static_cast<uint16_t>(move->Flag)
        );

        ++numMovesAdded;

        game.DoMove(*move);
    }

    s_MaxPly = std::max(s_MaxPly, numMovesAdded);
}

static void AddAllOpenings() {
    // 1. e4

    // Zukertort Opening: Tennison Gambit
    AddLine("e2e4 d7d5 g1f3");

    // Zukertort Opening: Tennison Gambit, Brigg's Trap
    AddLine("e2e4 d7d5 g1f3 d5e4 f3g5 g8f6 b1c3 c8f5 d1e2 d8d4");

    // King's Indian Attack: Sicilian Variation
    AddLine("e2e4 e7e6 d2d3 d7d5 b1d2 g8f6 g1f3 c7c5 g2g3 b8c6 f1g2 f8e7 e1g1 e8g8 f1e1");

    // Benoni Defense: French Benoni
    AddLine("e2e4 e7e6 d2d4 c7c5 d4d5");

    // Rat Defense: Balogh Defense
    AddLine("e2e4 d7d6 d2d4 f7f5");

    // Barnes Defense
    AddLine("e2e4 f7f6");

    // Borg Defense
    AddLine("e2e4 g7g5");

    // Borg Defense: Borg Gambit
    AddLine("e2e4 g7g5 d2d4 f8g7");

    // Borg Defense: Troon Gambit
    AddLine("e2e4 g7g5 d2d4 h7h6 h2h4 g5g4");

    // Borg Defense: Zilbermints Gambit
    AddLine("e2e4 g7g5 d2d4 e7e5");

    // Carr Defense
    AddLine("e2e4 h7h6");

    // Carr Defense: Zilbermints Gambit
    AddLine("e2e4 h7h6 d2d4 e7e5");

    // Duras Gambit
    AddLine("e2e4 f7f5");

    // Fried Fox Defense
    AddLine("e2e4 f7f6 d2d4 e8f7");

    // Goldsmith Defense
    AddLine("e2e4 h7h5");

    // Goldsmith Defense: Picklepuss Defense
    AddLine("e2e4 h7h5 d2d4 g8f6");

    // Hippopotamus Defense
    AddLine("e2e4 g8h6");

    // Hippopotamus Defense
    AddLine("e2e4 g8h6 d2d4 g7g6 c2c4 f7f6");

    // King's Pawn Game
    AddLine("e2e4");

    // Lemming Defense
    AddLine("e2e4 b8a6");

    // Lion Defense: Lion's Jaw
    AddLine("e2e4 d7d6 d2d4 g8f6 f2f3");

    // Nimzowitsch Defense
    AddLine("e2e4 b8c6");

    // Nimzowitsch Defense
    AddLine("e2e4 b8c6 d2d4");

    // Nimzowitsch Defense: Breyer Variation
    AddLine("e2e4 b8c6 b1c3 g8f6 d2d4 e7e5");

    // Nimzowitsch Defense: Colorado Countergambit
    AddLine("e2e4 b8c6 g1f3 f7f5");

    // Nimzowitsch Defense: Colorado Countergambit Accepted
    AddLine("e2e4 b8c6 g1f3 f7f5 e4f5");

    // Nimzowitsch Defense: Declined Variation
    AddLine("e2e4 b8c6 g1f3");

    // Nimzowitsch Defense: El Columpio Defense
    AddLine("e2e4 b8c6 g1f3 g8f6 e4e5 f6g4");

    // Nimzowitsch Defense: El Columpio Defense, El Columpio Gambit
    AddLine("e2e4 b8c6 g1f3 g8f6 e4e5 f6g4 d2d4 d7d6 h2h3 g4h6 e5e6");

    // Nimzowitsch Defense: El Columpio Defense, Exchange Variation
    AddLine("e2e4 b8c6 g1f3 g8f6 e4e5 f6g4 d2d4 d7d6 h2h3 g4h6 e5d6");

    // Nimzowitsch Defense: El Columpio Defense, Pin Variation
    AddLine("e2e4 b8c6 g1f3 g8f6 e4e5 f6g4 d2d4 d7d6 h2h3 g4h6 f1b5");

    // Nimzowitsch Defense: Franco-Nimzowitsch Variation
    AddLine("e2e4 b8c6 g1f3 e7e6");

    // Nimzowitsch Defense: French Connection
    AddLine("e2e4 b8c6 b1c3 e7e6");

    // Nimzowitsch Defense: Hornung Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 c1e3");

    // Nimzowitsch Defense: Kennedy Variation
    AddLine("e2e4 b8c6 d2d4 e7e5");

    // Nimzowitsch Defense: Kennedy Variation, Bielefelder Gambit
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 f8c5");

    // Nimzowitsch Defense: Kennedy Variation, Hammer Gambit
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 f7f6");

    // Nimzowitsch Defense: Kennedy Variation, Herford Gambit
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 d8h4");

    // Nimzowitsch Defense: Kennedy Variation, Keres Attack
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 c6e5 b1c3");

    // Nimzowitsch Defense: Kennedy Variation, Linksspringer Variation
    AddLine("e2e4 b8c6 d2d4 e7e5 d4d5");

    // Nimzowitsch Defense: Kennedy Variation, Main Line
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 c6e5 f2f4 e5g6");

    // Nimzowitsch Defense: Kennedy Variation, Paulsen Attack
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 c6e5 g1f3");

    // Nimzowitsch Defense: Kennedy Variation, Riemann Defense
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 c6e5 f2f4 e5c6");

    // Nimzowitsch Defense: Kennedy Variation, de Smet Gambit
    AddLine("e2e4 b8c6 d2d4 e7e5 d4e5 d7d6");

    // Nimzowitsch Defense: Mikenas Variation
    AddLine("e2e4 b8c6 d2d4 d7d6");

    // Nimzowitsch Defense: Neo-Mongoloid Defense
    AddLine("e2e4 b8c6 d2d4 f7f6");

    // Nimzowitsch Defense: Pirc Connection
    AddLine("e2e4 b8c6 b1c3 g7g6");

    // Nimzowitsch Defense: Pseudo-Spanish Variation
    AddLine("e2e4 b8c6 f1b5");

    // Nimzowitsch Defense: Scandinavian Variation
    AddLine("e2e4 b8c6 d2d4 d7d5");

    // Nimzowitsch Defense: Scandinavian Variation, Aachen Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 e4d5 c6b4");

    // Nimzowitsch Defense: Scandinavian Variation, Advance Variation
    AddLine("e2e4 b8c6 d2d4 d7d5 e4e5");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 d5e4");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation, Brandics Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 a7a6");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation, Erben Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 g7g6");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation, Heinola-Deppe Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 e7e5");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation, Nimzowitsch Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 d5e4 d4d5 c6e5");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation, Richter Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 d5e4 d4d5 c6b8 f2f3");

    // Nimzowitsch Defense: Scandinavian Variation, Bogoljubow Variation, Vehre Variation
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 g8f6");

    // Nimzowitsch Defense: Scandinavian Variation, Exchange Variation
    AddLine("e2e4 b8c6 d2d4 d7d5 e4d5 d8d5");

    // Nimzowitsch Defense: Scandinavian Variation, Exchange Variation, Marshall Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 e4d5 d8d5 b1c3");

    // Nimzowitsch Defense: Wheeler Gambit
    AddLine("e2e4 b8c6 b2b4");

    // Nimzowitsch Defense: Williams Variation
    AddLine("e2e4 b8c6 g1f3 d7d6");

    // Nimzowitsch Defense: Woodchuck Variation
    AddLine("e2e4 b8c6 d2d4 a7a6");

    // Owen Defense
    AddLine("e2e4 b7b6");

    // Owen Defense: Guatemala Defense
    AddLine("e2e4 b7b6 d2d4 c8a6");

    // Owen Defense: Hekili-Loa Gambit
    AddLine("e2e4 b7b6 d2d4 c7c5 d4c5 b8c6");

    // Owen Defense: Matovinsky Gambit
    AddLine("e2e4 b7b6 d2d4 c8b7 f1d3 f7f5 e4f5 b7g2 d1h5 g7g6");

    // Owen Defense: Naselwaus Gambit
    AddLine("e2e4 b7b6 d2d4 c8b7 c1g5");

    // Owen Defense: Smith Gambit
    AddLine("e2e4 b7b6 d2d4 c8b7 g1f3");

    // Owen Defense: Unicorn Variation
    AddLine("e2e4 f7f6 d2d4 b7b6 c2c4 c8b7");

    // Owen Defense: Wind Gambit
    AddLine("e2e4 b7b6 d2d4 c8b7 f2f3 e7e5");

    // Pirc Defense
    AddLine("e2e4 d7d6");

    // Pirc Defense
    AddLine("e2e4 d7d6 d2d4");

    // Pirc Defense
    AddLine("e2e4 d7d6 d2d4 g8f6");

    // Pirc Defense: Roscher Gambit
    AddLine("e2e4 d7d6 d2d4 g8f6 g1f3");

    // Rat Defense: Antal Defense
    AddLine("e2e4 d7d6 d2d4 b8d7");

    // Rat Defense: Fuller Gambit
    AddLine("e2e4 d7d6 f2f4 d6d5 e4d5 g8f6");

    // Rat Defense: Harmonist
    AddLine("e2e4 d7d6 f2f4");

    // Rat Defense: Petruccioli Attack
    AddLine("e2e4 d7d6 h2h4");

    // Rat Defense: Spike Attack
    AddLine("e2e4 d7d6 g2g4");

    // St. George Defense
    AddLine("e2e4 a7a6");

    // St. George Defense: Polish Variation
    AddLine("e2e4 a7a6 d2d4 b7b5 g1f3 c8b7 f1d3 e7e6");

    // St. George Defense: San Jorge Variation
    AddLine("e2e4 a7a6 d2d4 b7b5 g1f3 c8b7 f1d3 d7d6 e1g1 g7g6 c2c3 f8g7");

    // St. George Defense: Zilbermints Gambit
    AddLine("e2e4 a7a6 d2d4 e7e5");

    // Van Geet Opening: Berlin Gambit
    AddLine("e2e4 b8c6 d2d4 d7d5 b1c3 d5e4 d4d5");

    // Ware Defense
    AddLine("e2e4 a7a5");

    // Ware Defense: Snagglepuss Defense
    AddLine("e2e4 a7a5 d2d4 b8c6");

    // Scandinavian Defense
    AddLine("e2e4 d7d5");

    // Scandinavian Defense
    AddLine("e2e4 d7d5 b2b3");

    // Scandinavian Defense: Anderssen Counterattack
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 e7e5");

    // Scandinavian Defense: Anderssen Counterattack, Collijn Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 e7e5 g1f3 c8g4");

    // Scandinavian Defense: Anderssen Counterattack, Goteborg System
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 e7e5 g1f3");

    // Scandinavian Defense: Anderssen Counterattack, Orthodox Attack
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 e7e5 d4e5 b8c6 g1f3 f8b4 c1d2");

    // Scandinavian Defense: Blackburne Gambit
    AddLine("e2e4 d7d5 e4d5 c7c6 d5c6 b8c6");

    // Scandinavian Defense: Blackburne-Kloosterboer Gambit
    AddLine("e2e4 d7d5 e4d5 c7c6");

    // Scandinavian Defense: Boehnke Gambit
    AddLine("e2e4 d7d5 e4d5 e7e5 d5e6 c8e6");

    // Scandinavian Defense: Bronstein Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5d6 d2d4 g8f6 g1f3 a7a6");

    // Scandinavian Defense: Classical Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 g8f6 g1f3 c8f5");

    // Scandinavian Defense: Grünfeld Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 g8f6 g1f3 c8f5 f3e5 c7c6 g2g4");

    // Scandinavian Defense: Gubinsky-Melts Defense
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5d6");

    // Scandinavian Defense: Icelandic-Palme Gambit
    AddLine("e2e4 d7d5 e4d5 g8f6 c2c4 e7e6");

    // Scandinavian Defense: Kiel Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 f6d5 c2c4 d5b4");

    // Scandinavian Defense: Kloosterboer Gambit
    AddLine("e2e4 d7d5 e4d5 c7c6 d5c6 e7e5");

    // Scandinavian Defense: Kádas Gambit
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c7c6 d5c6 e7e5");

    // Scandinavian Defense: Lasker Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 g8f6 g1f3 c8g4 h2h3");

    // Scandinavian Defense: Main Line
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5");

    // Scandinavian Defense: Main Line, Leonhardt Gambit
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 b2b4");

    // Scandinavian Defense: Main Line, Mieses Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5a5 d2d4 g8f6");

    // Scandinavian Defense: Marshall Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 f6d5");

    // Scandinavian Defense: Mieses-Kotrč Variation
    AddLine("e2e4 d7d5 e4d5 d8d5");

    // Scandinavian Defense: Modern Variation
    AddLine("e2e4 d7d5 e4d5 g8f6");

    // Scandinavian Defense: Modern Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4");

    // Scandinavian Defense: Modern Variation, Gipslis Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 f6d5 g1f3 c8g4");

    // Scandinavian Defense: Modern Variation, Wing Gambit
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 g7g6 c2c4 b7b5");

    // Scandinavian Defense: Panov Transfer
    AddLine("e2e4 d7d5 e4d5 g8f6 c2c4 c7c6");

    // Scandinavian Defense: Portuguese Gambit
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4");

    // Scandinavian Defense: Portuguese Gambit, Banker Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 f2f3 g4f5 c2c4");

    // Scandinavian Defense: Portuguese Gambit, Classical Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 g1f3");

    // Scandinavian Defense: Portuguese Gambit, Correspondence Refutation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 f2f3 g4f5 g2g4");

    // Scandinavian Defense: Portuguese Gambit, Elbow Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 f1b5 c7c6");

    // Scandinavian Defense: Portuguese Gambit, Jadoul Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 f2f3 g4f5 f1b5 b8d7 c2c4");

    // Scandinavian Defense: Portuguese Gambit, Lusophobe Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 f1b5 b8d7 b5e2");

    // Scandinavian Defense: Portuguese Gambit, Melbourne Shuffle Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 f2f3 g4f5 f1b5 b8d7 b1c3");

    // Scandinavian Defense: Portuguese Gambit, Wuss Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 c8g4 f1e2");

    // Scandinavian Defense: Richter Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 f6d5 g1f3 g7g6");

    // Scandinavian Defense: Richter Variation
    AddLine("e2e4 d7d5 e4d5 g8f6 d2d4 g7g6");

    // Scandinavian Defense: Schiller-Pytel Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5d6 d2d4 c7c6");

    // Scandinavian Defense: Schiller-Pytel Variation, Modern Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5d6 d2d4 g8f6 f1c4 c7c6 g1e2 c8f5 c1f4 d6b4");

    // Scandinavian Defense: Valencian Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5d8");

    // Scandinavian Defense: Valencian Variation, Ilundain Variation
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5d8 d2d4 g8f6 g1f3 c7c6");

    // Scandinavian Defense: Valencian Variation, Main Line
    AddLine("e2e4 d7d5 e4d5 d8d5 b1c3 d5d8 d2d4 g8f6 g1f3 c8g4");

    // Scandinavian Defense: Zilbermints Gambit
    AddLine("e2e4 d7d5 b2b4");

    // Van Geet Opening: Grünfeld Defense
    AddLine("e2e4 d7d5 b1c3 d5e4 c3e4 e7e5");

    // Alekhine Defense
    AddLine("e2e4 g8f6");

    // Alekhine Defense: Brooklyn Variation
    AddLine("e2e4 g8f6 e4e5 f6g8");

    // Alekhine Defense: Brooklyn Variation, Everglades Variation
    AddLine("e2e4 g8f6 e4e5 f6g8 d2d4 f7f5");

    // Alekhine Defense: Buckley Attack
    AddLine("e2e4 g8f6 e4e5 f6d5 b1a3");

    // Alekhine Defense: Hunt Variation, Lasker Simul Gambit
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5b6 c4c5 b6d5 f1c4 e7e6 b1c3");

    // Alekhine Defense: Hunt Variation, Matsukevich Gambit
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5b6 c4c5 b6d5 b1c3 d5c3 d2c3 d7d6 c1g5");

    // Alekhine Defense: Hunt Variation, Mikenas Gambit
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5b6 c4c5 b6d5 f1c4 e7e6 b1c3 d7d6 c3d5 e6d5 c4d5");

    // Alekhine Defense: Kmoch Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 f1c4 d5b6 c4b3 c7c5 d2d3");

    // Alekhine Defense: Krejcik Variation
    AddLine("e2e4 g8f6 f1c4");

    // Alekhine Defense: Krejcik Variation, Krejcik Gambit
    AddLine("e2e4 g8f6 f1c4 f6e4 c4f7");

    // Alekhine Defense: Maróczy Variation
    AddLine("e2e4 g8f6 d2d3");

    // Alekhine Defense: Mokele Mbembe
    AddLine("e2e4 g8f6 e4e5 f6e4");

    // Alekhine Defense: Mokele Mbembe, Modern Line
    AddLine("e2e4 g8f6 e4e5 f6e4 d2d4 f7f6");

    // Alekhine Defense: Mokele Mbembe, Vavra Defense
    AddLine("e2e4 g8f6 e4e5 f6e4 d2d4 e7e6");

    // Alekhine Defense: Normal Variation
    AddLine("e2e4 g8f6 e4e5 f6d5");

    // Alekhine Defense: Scandinavian Variation
    AddLine("e2e4 g8f6 b1c3 d7d5");

    // Alekhine Defense: Scandinavian Variation, Geschev Gambit
    AddLine("e2e4 g8f6 b1c3 d7d5 e4d5 c7c6");

    // Alekhine Defense: Scandinavian Variation, Myers Gambit
    AddLine("e2e4 g8f6 b1c3 d7d5 d2d3 d5e4 c1g5");

    // Alekhine Defense: Spielmann Gambit
    AddLine("e2e4 g8f6 b1c3 d7d5 e4e5 f6d7 e5e6");

    // Alekhine Defense: Steiner Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5b6 b2b3");

    // Alekhine Defense: Sämisch Attack
    AddLine("e2e4 g8f6 e4e5 f6d5 b1c3");

    // Alekhine Defense: The Squirrel
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5f4");

    // Alekhine Defense: Two Pawns Attack
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4");

    // Alekhine Defense: Two Pawns Attack, Lasker Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5b6 c4c5");

    // Alekhine Defense: Two Pawns Attack, Mikenas Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5b6 c4c5 b6d5 f1c4 e7e6 b1c3 d7d6");

    // Alekhine Defense: Two Pawns Attack, Tate Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 c2c4 d5b6 a2a4");

    // Alekhine Defense: Welling Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 b2b3");

    // Alekhine Defense
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4");

    // Alekhine Defense
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6");

    // Alekhine Defense
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4");

    // Alekhine Defense: Balogh Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 f1c4");

    // Alekhine Defense: Exchange Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 e5d6");

    // Alekhine Defense: Exchange Variation, Karpov Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 e5d6 c7d6 b1c3 g7g6 h2h3 f8g7 g1f3 e8g8 f1e2 b8c6 e1g1 c8f5 c1f4");

    // Alekhine Defense: Exchange Variation, Voronezh Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 e5d6 c7d6 b1c3 g7g6 c1e3 f8g7 a1c1 e8g8 b2b3");

    // Alekhine Defense: Four Pawns Attack
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4");

    // Alekhine Defense: Four Pawns Attack, Cambridge Gambit
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4 g7g5");

    // Alekhine Defense: Four Pawns Attack, Fianchetto Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4 g7g6");

    // Alekhine Defense: Four Pawns Attack, Ilyin-Zhenevsky Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4 d6e5 f4e5 b8c6 g1f3 c8g4 e5e6 f7e6 c4c5");

    // Alekhine Defense: Four Pawns Attack, Korchnoi Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4 d6e5 f4e5 c8f5 b1c3 e7e6 g1f3 f8e7 f1e2 e8g8 e1g1 f7f6");

    // Alekhine Defense: Four Pawns Attack, Main Line
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4 d6e5 f4e5 b8c6 c1e3");

    // Alekhine Defense: Four Pawns Attack, Tartakower Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4 d6e5 f4e5 b8c6 c1e3 c8f5 b1c3 e7e6 g1f3 d8d7 f1e2 e8c8 e1g1 f8e7");

    // Alekhine Defense: Four Pawns Attack, Trifunovic Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 f2f4 c8f5");

    // Alekhine Defense: Hunt Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 c4c5");

    // Alekhine Defense: Modern Variation, Alekhine Gambit
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 c2c4 d5b6 g1f3 c8g4 f1e2");

    // Alekhine Defense: O'Sullivan Gambit
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 b7b5");

    // Alekhine Defense: Modern Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3");

    // Alekhine Defense: Modern Variation, Alburt Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 g7g6");

    // Alekhine Defense: Modern Variation, Keres Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 g7g6 f1c4 d5b6 c4b3 f8g7 a2a4");

    // Alekhine Defense: Modern Variation, Larsen Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 d6e5");

    // Alekhine Defense: Modern Variation, Larsen-Haakert Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 b8c6");

    // Alekhine Defense: Modern Variation, Schmid Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 d5b6");

    // Alekhine Defense: Modern Variation, Alekhine Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 c8g4 c2c4");

    // Alekhine Defense: Modern Variation, Flohr Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 c8g4 f1e2 c7c6");

    // Alekhine Defense: Modern Variation, Main Line
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 c8g4");

    // Alekhine Defense: Modern Variation, Panov Variation
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 c8g4 h2h3");

    // Alekhine Defense: Modern Variation, Vitolins Attack
    AddLine("e2e4 g8f6 e4e5 f6d5 d2d4 d7d6 g1f3 c8g4 c2c4 d5b6 d4d5");

    // Modern Defense
    AddLine("e2e4 g7g6");

    // Modern Defense
    AddLine("e2e4 g7g6 d2d4 f8g7");

    // Modern Defense: Anti-Modern
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c6 f1c4 d7d6 d1e2");

    // Modern Defense: Bishop Attack
    AddLine("e2e4 g7g6 d2d4 f8g7 f1c4");

    // Modern Defense: Bishop Attack, Bücker Gambit
    AddLine("e2e4 g7g6 d2d4 f8g7 f1c4 b7b5");

    // Modern Defense: Bishop Attack, Monkey's Bum
    AddLine("e2e4 g7g6 f1c4 f8g7 d1f3 e7e6 d2d4 g7d4");

    // Modern Defense: Dunworthy Variation
    AddLine("e2e4 g7g6 d2d4 f8g7 c2c4 d7d5 e4d5 c7c6 d5c6 g7d4");

    // Modern Defense: Fianchetto Gambit
    AddLine("e2e4 g7g6 d2d4 f7f5");

    // Modern Defense: Gurgenidze Defense
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c6 f2f4 d7d5 e4e5 h7h5");

    // Modern Defense: Lizard Defense, Mittenberger Gambit
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 d7d5");

    // Modern Defense: Masur Gambit
    AddLine("e2e4 g7g6 d2d4 g8h6 b1c3 f7f5 c1h6 f8h6 e4f5 e8g8");

    // Modern Defense: Modern Pterodactyl
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c5");

    // Modern Defense: Mongredien Defense, with Nc3
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 b7b6");

    // Modern Defense: Mongredien Defense, with Nf3
    AddLine("e2e4 g7g6 d2d4 f8g7 g1f3 b7b6");

    // Modern Defense: Norwegian Defense
    AddLine("e2e4 g7g6 d2d4 g8f6");

    // Modern Defense: Norwegian Defense, Norwegian Gambit
    AddLine("e2e4 g7g6 d2d4 g8f6 e4e5 f6h5 f1e2 d7d6");

    // Modern Defense: Pseudo-Austrian Attack
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 d7d6 f2f4");

    // Modern Defense: Semi-Averbakh Variation, Pterodactyl Variation Declined
    AddLine("e2e4 g7g6 d2d4 f8g7 c2c4 c7c5 g1f3 d7d6 f1e2 d8a5");

    // Modern Defense: Standard Defense
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 d7d6");

    // Modern Defense: Standard Line
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3");

    // Modern Defense: Three Pawns Attack
    AddLine("e2e4 g7g6 d2d4 f8g7 f2f4");

    // Modern Defense: Two Knights Variation
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 d7d6 g1f3");

    // Modern Defense: Two Knights Variation, Suttles Variation
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c6 g1f3 d7d6");

    // Modern Defense: Two Knights Variation, Suttles Variation, Tal Gambit
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 d7d6 g1f3 c7c6 c1g5 d8b6 d1d2 b6b2");

    // Modern Defense: Westermann Gambit
    AddLine("e2e4 g7g6 d2d4 f8g7 c1d2");

    // Modern Defense: Wind Gambit
    AddLine("e2e4 g7g6 d2d4 f8g7 f1d3");

    // Pterodactyl Defense: Austrian, Austriadactylus Western
    AddLine("e2e4 g7g6 d2d4 f8g7 f2f4 c7c5 g1f3 d8a5");

    // Pterodactyl Defense: Austrian, Grand Prix Pterodactyl
    AddLine("e2e4 g7g6 b1c3 f8g7 f2f4 c7c5 g1f3 d8a5");

    // Pterodactyl Defense: Austrian, Pteranodon
    AddLine("e2e4 g7g6 d2d4 f8g7 f2f4 c7c5 c2c3 d8a5");

    // Pterodactyl Defense: Central, Anhanguera
    AddLine("e2e4 g7g6 d2d4 f8g7 c2c4 c7c5 b1c3 d7d6 c1e3 d8a5");

    // Pterodactyl Defense: Central, Benoni Quetzalcoatlus
    AddLine("e2e4 g7g6 d2d4 f8g7 c2c4 c7c5 d4d5 d7d6 b1c3 d8a5");

    // Pterodactyl Defense: Central, Quetzalcoatlus Gambit
    AddLine("e2e4 g7g6 d2d4 f8g7 c2c4 c7c5 b1c3 d7d6 d4c5 d8a5");

    // Pterodactyl Defense: Eastern, Anhanguera
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c5 c1e3");

    // Pterodactyl Defense: Eastern, Benoni Pteranodon
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c5 d4d5 g7c3 b2c3 d8a5");

    // Pterodactyl Defense: Eastern, Pteranodon
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c5 d4c5 g7c3 b2c3 d8a5");

    // Pterodactyl Defense: Eastern, Rhamphorhynchus
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c5 d4c5 d8a5");

    // Pterodactyl Defense: Fianchetto, King Pterodactyl
    AddLine("e2e4 g7g6 d2d4 f8g7 g2g3 c7c5 g1f3 d8a5");

    // Pterodactyl Defense: Fianchetto, Rhamphorhynchus
    AddLine("e2e4 g7g6 d2d4 f8g7 g2g3 c7c5 d4c5 d8a5");

    // Pterodactyl Defense: Sicilian, Quetzalcoatlus
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c5 g1f3 d8a5 f1e2 d7d6");

    // Pterodactyl Defense: Sicilian, Siroccopteryx
    AddLine("e2e4 g7g6 d2d4 f8g7 b1c3 c7c5 g1f3 d8a5 f1c4");

    // Pterodactyl Defense: Western, Anhanguera
    AddLine("e2e4 g7g6 d2d4 f8g7 g1f3 c7c5 c1e3 d8a5");

    // Pterodactyl Defense: Western, Siroccopteryx
    AddLine("e2e4 g7g6 g1f3 f8g7 d2d4 c7c5 f1c4 c5d4 f3d4 d8a5");

    // Rat Defense: Accelerated Gurgenidze
    AddLine("e2e4 g7g6 d2d4 d7d6 b1c3 c7c6");

    // Czech Defense
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 c7c6");

    // King's Pawn Game: Maróczy Defense
    AddLine("e2e4 d7d6 d2d4 e7e5");

    // Lion Defense
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 b8d7");

    // Lion Defense: Anti-Philidor
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 b8d7 f2f4");

    // Lion Defense: Anti-Philidor, Lion's Cave
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 b8d7 f2f4 e7e5");

    // Lion Defense: Anti-Philidor, Lion's Cave, Lion Claw Gambit
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 b8d7 f2f4 e7e5 g1f3 e5d4 d1d4 c7c6 f1c4 d6d5");

    // Lion Defense: Bayonet Attack
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 b8d7 g2g4");

    // Modern Defense: Geller's System
    AddLine("e2e4 g7g6 d2d4 f8g7 g1f3 d7d6 c2c3");

    // Pirc Defense
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6");

    // Pirc Defense: 150 Attack
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 c1e3 c7c6 d1d2");

    // Pirc Defense: 150 Attack, Inner Doll Defense
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 c1e3 c7c6 d1d2 c8g4");

    // Pirc Defense: 150 Attack, Sveshnikov-Jansa Attack
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 c1e3 c7c6 h2h3");

    // Pirc Defense: Bayonet Attack
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f1e2 f8g7 h2h4");

    // Pirc Defense: Byrne Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 c1g5");

    // Pirc Defense: Chinese Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f1e2 f8g7 g2g4");

    // Pirc Defense: Kholmov System
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f1c4");

    // Pirc Defense: Sveshnikov System
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g2g3");

    // Pirc Defense: Classical Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3");

    // Pirc Defense: Classical Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3 f8g7");

    // Pirc Defense: Classical Variation, Quiet System
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3 f8g7 f1e2");

    // Pirc Defense: Classical Variation, Quiet System, Chigorin Line
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 b8c6");

    // Pirc Defense: Classical Variation, Quiet System, Czech Defense
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 c7c6");

    // Pirc Defense: Classical Variation, Quiet System, Parma Defense
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 c8g4");

    // Pirc Defense: Classical Variation, Schlechter Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 g1f3 f8g7 h2h3");

    // Pirc Defense: Austrian Attack
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4");

    // Pirc Defense: Austrian Attack
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4 f8g7 g1f3 e8g8");

    // Pirc Defense: Austrian Attack, Dragon Formation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4 f8g7 g1f3 c7c5");

    // Pirc Defense: Austrian Attack, Kurajica Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4 f8g7 g1f3 e8g8 c1e3");

    // Pirc Defense: Austrian Attack, Ljubojevic Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4 f8g7 f1c4");

    // Pirc Defense: Austrian Attack, Unzicker Attack
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4 f8g7 g1f3 e8g8 e4e5");

    // Pirc Defense: Austrian Attack, Unzicker Attack, Bronstein Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4 f8g7 g1f3 e8g8 e4e5 f6d7 h2h4");

    // Pirc Defense: Austrian Attack, Weiss Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 g7g6 f2f4 f8g7 g1f3 e8g8 f1d3");

    // Caro-Kann Defense
    AddLine("e2e4 c7c6");

    // Caro-Kann Defense
    AddLine("e2e4 c7c6 b1c3");

    // Caro-Kann Defense
    AddLine("e2e4 c7c6 b1c3 d7d5");

    // Caro-Kann Defense: Accelerated Panov Attack
    AddLine("e2e4 c7c6 c2c4");

    // Caro-Kann Defense: Accelerated Panov Attack
    AddLine("e2e4 c7c6 c2c4 d7d5");

    // Caro-Kann Defense: Accelerated Panov Attack, Modern Variation
    AddLine("e2e4 c7c6 c2c4 d7d5 e4d5 c6d5 c4d5 g8f6");

    // Caro-Kann Defense: Accelerated Panov Attack, Open Variation
    AddLine("e2e4 c7c6 c2c4 e7e5");

    // Caro-Kann Defense: Accelerated Panov Attack, Pseudo-Scandinavian
    AddLine("e2e4 c7c6 c2c4 d7d5 e4d5 c6d5 c4d5 d8d5");

    // Caro-Kann Defense: Accelerated Panov Attack, Van Weersel Attack
    AddLine("e2e4 c7c6 c2c4 d7d5 c4d5 c6d5 d1b3");

    // Caro-Kann Defense: Apocalypse Attack
    AddLine("e2e4 c7c6 g1f3 d7d5 e4d5 c6d5 f3e5");

    // Caro-Kann Defense: Breyer Variation
    AddLine("e2e4 c7c6 d2d3");

    // Caro-Kann Defense: Breyer Variation, Stein Attack
    AddLine("e2e4 c7c6 d2d3 d7d5 b1d2 g7g6 g1f3 f8g7 g2g3 e7e5 f1g2 g8e7 e1g1 e8g8 b2b4");

    // Caro-Kann Defense: Dinic Gambit
    AddLine("e2e4 c7c6 g1f3 d7d5 d2d3 d5e4 f3g5");

    // Caro-Kann Defense: Endgame Offer
    AddLine("e2e4 c7c6 g1f3 d7d5 d2d3");

    // Caro-Kann Defense: Endgame Variation
    AddLine("e2e4 c7c6 g1f3 d7d5 d2d3 d5e4 d3e4 d8d1 e1d1");

    // Caro-Kann Defense: Euwe Attack
    AddLine("e2e4 c7c6 b2b3");

    // Caro-Kann Defense: Goldman Variation
    AddLine("e2e4 c7c6 b1c3 d7d5 d1f3");

    // Caro-Kann Defense: Hector Gambit
    AddLine("e2e4 c7c6 b1c3 d7d5 g1f3 d5e4 f3g5");

    // Caro-Kann Defense: Hillbilly Attack
    AddLine("e2e4 c7c6 f1c4");

    // Caro-Kann Defense: Hillbilly Attack, Schaeffer Gambit
    AddLine("e2e4 c7c6 f1c4 d7d5 c4b3 d5e4 d1h5");

    // Caro-Kann Defense: Labahn Attack
    AddLine("e2e4 c7c6 b2b4");

    // Caro-Kann Defense: Labahn Attack, Double Gambit
    AddLine("e2e4 c7c6 b2b4 d7d5 b4b5");

    // Caro-Kann Defense: Labahn Attack, Polish Variation
    AddLine("e2e4 c7c6 b2b4 e7e5 c1b2");

    // Caro-Kann Defense: Scorpion-Horus Gambit
    AddLine("e2e4 c7c6 b1c3 d7d5 d2d3 d5e4 c1g5");

    // Caro-Kann Defense: Spike Variation
    AddLine("e2e4 c7c6 g2g4");

    // Caro-Kann Defense: Spike Variation, Scorpion-Grob Gambit
    AddLine("e2e4 c7c6 g2g4 d7d5 b1c3 d5e4 d2d3");

    // Caro-Kann Defense: St. Patrick's Attack
    AddLine("e2e4 c7c6 b1c3 d7d5 h2h3");

    // Caro-Kann Defense: Toikkanen Gambit
    AddLine("e2e4 c7c6 c2c4 d7d5 e4e5");

    // Caro-Kann Defense: Two Knights Attack
    AddLine("e2e4 c7c6 b1c3 d7d5 g1f3");

    // Caro-Kann Defense: Two Knights Attack, Mindeno Variation
    AddLine("e2e4 c7c6 b1c3 d7d5 g1f3 c8g4");

    // Caro-Kann Defense: Two Knights Attack, Mindeno Variation, Exchange Line
    AddLine("e2e4 c7c6 b1c3 d7d5 g1f3 c8g4 h2h3 g4f3");

    // Caro-Kann Defense: Two Knights Attack, Mindeno Variation, Retreat Line
    AddLine("e2e4 c7c6 b1c3 d7d5 g1f3 c8g4 h2h3 g4h5");

    // Caro-Kann Defense
    AddLine("e2e4 c7c6 d2d4");

    // Caro-Kann Defense
    AddLine("e2e4 c7c6 d2d4 d7d5");

    // Caro-Kann Defense: Advance Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5");

    // Caro-Kann Defense: Advance Variation, Bayonet Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 g2g4");

    // Caro-Kann Defense: Advance Variation, Botvinnik-Carls Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c6c5");

    // Caro-Kann Defense: Advance Variation, Bronstein Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 g1e2");

    // Caro-Kann Defense: Advance Variation, Prins Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 b2b4");

    // Caro-Kann Defense: Advance Variation, Short Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 g1f3");

    // Caro-Kann Defense: Advance Variation, Tal Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 h2h4");

    // Caro-Kann Defense: Advance Variation, Van der Wiel Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 b1c3");

    // Caro-Kann Defense: Advance Variation, Van der Wiel Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 b1c3 e7e6 g2g4 f5g6 g1e2 c6c5 h2h4");

    // Caro-Kann Defense: Advance Variation, Van der Wiel Attack, Dreyev Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 b1c3 d8b6");

    // Caro-Kann Defense: Advance, Short Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4e5 c8f5 c2c3 e7e6 f1e2");

    // Caro-Kann Defense: De Bruycker Defense
    AddLine("e2e4 c7c6 d2d4 b8a6");

    // Caro-Kann Defense: De Bruycker Defense
    AddLine("e2e4 c7c6 d2d4 b8a6 b1c3 a6c7");

    // Caro-Kann Defense: Edinburgh Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d8b6");

    // Caro-Kann Defense: Maróczy Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 f2f3");

    // Caro-Kann Defense: Maróczy Variation, Maróczy Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 f2f3 d5e4 f3e4 e7e5 g1f3 e5d4 f1c4");

    // Caro-Kann Defense: Masi Variation
    AddLine("e2e4 c7c6 d2d4 g8f6");

    // Caro-Kann Defense: Massachusetts Defense
    AddLine("e2e4 c7c6 d2d4 f7f5");

    // Caro-Kann Defense: Mieses Attack, Landau Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 f1d3 g8f6 e4e5 f6d7 e5e6");

    // Caro-Kann Defense: Mieses Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 c1e3");

    // Caro-Kann Defense: Modern Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2");

    // Caro-Kann Defense: Ulysses Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 g1f3 d5e4 f3g5");

    // Caro-Kann Defense: Exchange Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5");

    // Caro-Kann Defense: Exchange Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5");

    // Caro-Kann Defense: Exchange Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c1f4");

    // Caro-Kann Defense: Exchange Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 g1f3 b8c6");

    // Caro-Kann Defense: Exchange Variation, Bulla Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 g2g4");

    // Caro-Kann Defense: Exchange Variation, Rubinstein Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 f1d3 b8c6 c2c3 g8f6 c1f4");

    // Caro-Kann Defense: Panov Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4");

    // Caro-Kann Defense: Panov Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3");

    // Caro-Kann Defense: Panov Attack, Gunderam Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 c4c5");

    // Caro-Kann Defense: Panov Attack, Modern Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 b8c6");

    // Caro-Kann Defense: Panov Attack, Modern Defense, Carlsbad Line
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 b8c6 c1g5 e7e6");

    // Caro-Kann Defense: Panov Attack, Modern Defense, Czerniak Line
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 b8c6 c1g5 d8a5");

    // Caro-Kann Defense: Panov Attack, Modern Defense, Mieses Line
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 b8c6 g1f3 c8g4");

    // Caro-Kann Defense: Panov Attack, Modern Defense, Reifir-Spielmann Line
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 b8c6 c1g5 d8b6");

    // Caro-Kann Defense: Panov-Botvinnik, Herzog Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 b8c6 c1g5 d5c4 d4d5 c6a5");

    // Caro-Kann Defense: Panov Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 e7e6");

    // Caro-Kann Defense: Panov Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 b8c6 b1c3 g8f6 g1f3 e7e6 c4d5 e6d5 f1b5 c8g4");

    // Caro-Kann Defense: Panov Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 b8c6 b1c3 g8f6 g1f3 e7e6 c4d5 e6d5 f1b5 f8d6 c1g5 e8g8 e1g1");

    // Caro-Kann Defense: Panov Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 b8c6 g1f3 e7e6 c4c5");

    // Caro-Kann Defense: Panov Attack, Fianchetto Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 g7g6");

    // Caro-Kann Defense: Panov Attack, Fianchetto Defense, Fianchetto Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 g7g6 c4d5 f8g7");

    // Caro-Kann Defense: Panov Attack, Main Line
    AddLine("e2e4 c7c6 d2d4 d7d5 e4d5 c6d5 c2c4 g8f6 b1c3 e7e6 g1f3 f8b4");

    // Caro-Kann Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3");

    // Caro-Kann Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4");

    // Caro-Kann Defense: Alekhine Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 g8f6 f1d3");

    // Caro-Kann Defense: Alien Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 g8f6 e4g5 h7h6 g5f7");

    // Caro-Kann Defense: Campomanes Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 g8f6");

    // Caro-Kann Defense: Forgacs Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 g8f6 e4f6 e7f6 f1c4");

    // Caro-Kann Defense: Gurgenidze Counterattack
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 b7b5");

    // Caro-Kann Defense: Gurgenidze System
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 g7g6");

    // Caro-Kann Defense: Main Line
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4");

    // Caro-Kann Defense: Rasa-Studier Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 f2f3");

    // Caro-Kann Defense: Tartakower Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 g8f6 e4f6 e7f6");

    // Caro-Kann Defense: Tartakower Variation, Perlis Line
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 g8f6 e4f6 e7f6 c2c3 f8d6 f1d3 e8g8 d1c2 h7h6");

    // Caro-Kann Defense: von Hennig Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 f1c4");

    // Caro-Kann Defense: Bronstein-Larsen Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 g8f6 e4f6 g7f6");

    // Caro-Kann Defense: Finnish Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 h7h6");

    // Caro-Kann Defense: Karpov Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7");

    // Caro-Kann Defense: Karpov Variation, Modern Main Line
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7 e4g5 g8f6 f1d3 e7e6 g1f3 f8d6 d1e2 h7h6 g5e4 f6e4 e2e4");

    // Caro-Kann Defense: Karpov Variation, Modern Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7 e4g5");

    // Caro-Kann Defense: Karpov Variation, Modern Variation, Ivanchuk Defense
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7 e4g5 d7f6");

    // Caro-Kann Defense: Karpov Variation, Modern Variation, Kasparov Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 b1c3 d5e4 c3e4 b8d7 g1f3 g8f6 e4g3");

    // Caro-Kann Defense: Karpov Variation, Smyslov Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7 f1c4 g8f6 e4g5 e7e6 d1e2 d7b6");

    // Caro-Kann Defense: Karpov Variation, Smyslov Variation, Main Line
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7 f1c4 g8f6 e4g5 e7e6 d1e2 d7b6 c4b3");

    // Caro-Kann Defense: Karpov Variation, Tiviakov-Fischer Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7 f1c4 g8f6 e4f6 d7f6");

    // Caro-Kann Defense: Classical Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5");

    // Caro-Kann Defense: Classical Variation, Flohr Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g3 f5g6 g1h3");

    // Caro-Kann Defense: Classical Variation, Main Line
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g3 f5g6 h2h4");

    // Caro-Kann Defense: Classical Variation, Maróczy Attack
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g3 f5g6 f2f4");

    // Caro-Kann Defense: Martian Gambit
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g5 f5g6 g1f3 h7h6 g5e6");

    // Caro-Kann Defense: Classical Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g3 f5g6 h2h4 h7h6 g1f3 b8d7");

    // Caro-Kann Defense: Classical Variation, Lobron System
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g3 f5g6 h2h4 h7h6 g1f3 b8d7 h4h5 g6h7 f1d3 h7d3 d1d3 e7e6 c1d2 g8f6 e1c1 f8e7");

    // Caro-Kann Defense: Classical Variation, Seirawan Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g3 f5g6 h2h4 h7h6 g1f3 b8d7 h4h5 g6h7 f1d3 h7d3 d1d3 g8f6 c1d2 e7e6 e1c1 f8d6");

    // Caro-Kann Defense: Classical Variation, Spassky Variation
    AddLine("e2e4 c7c6 d2d4 d7d5 b1d2 d5e4 d2e4 c8f5 e4g3 f5g6 h2h4 h7h6 g1f3 b8d7 h4h5");

    // Sicilian Defense
    AddLine("e2e4 c7c5");

    // Sicilian Defense: Amazon Attack
    AddLine("e2e4 c7c5 d1g4");

    // Sicilian Defense: Big Clamp Formation
    AddLine("e2e4 c7c5 d2d3 b8c6 c2c3 d7d6 f2f4");

    // Sicilian Defense: Bowdler Attack
    AddLine("e2e4 c7c5 f1c4");

    // Sicilian Defense: Brick Variation
    AddLine("e2e4 c7c5 g1h3");

    // Sicilian Defense: Czerniak Attack
    AddLine("e2e4 c7c5 b2b3");

    // Sicilian Defense: Czerniak Attack, Queen Fianchetto Variation
    AddLine("e2e4 c7c5 b2b3 b7b6");

    // Sicilian Defense: Euwe Attack, Prins Gambit
    AddLine("e2e4 c7c5 b2b3 d7d5 c1b2");

    // Sicilian Defense: Gloria Variation
    AddLine("e2e4 c7c5 c2c4 d7d6 b1c3 b8c6 g2g3 h7h5");

    // Sicilian Defense: Grob Variation
    AddLine("e2e4 c7c5 g2g4");

    // Sicilian Defense: Keres Variation
    AddLine("e2e4 c7c5 g1e2");

    // Sicilian Defense: King David's Opening
    AddLine("e2e4 c7c5 e1e2");

    // Sicilian Defense: Kronberger Variation
    AddLine("e2e4 c7c5 b1a3");

    // Sicilian Defense: Kronberger Variation, Nemeth Gambit
    AddLine("e2e4 c7c5 b1a3 b8c6 d2d4 c5d4 f1c4");

    // Sicilian Defense: Lasker-Dunne Attack
    AddLine("e2e4 c7c5 g2g3");

    // Sicilian Defense: Mengarini Variation
    AddLine("e2e4 c7c5 a2a3");

    // Sicilian Defense: Myers Attack, with a4
    AddLine("e2e4 c7c5 a2a4");

    // Sicilian Defense: Myers Attack, with h4
    AddLine("e2e4 c7c5 h2h4");

    // Sicilian Defense: Staunton-Cochrane Variation
    AddLine("e2e4 c7c5 c2c4");

    // Sicilian Defense: Wing Gambit
    AddLine("e2e4 c7c5 b2b4");

    // Sicilian Defense: Wing Gambit, Abrahams Variation
    AddLine("e2e4 c7c5 b2b4 c5b4 c1b2");

    // Sicilian Defense: Wing Gambit, Carlsbad Variation
    AddLine("e2e4 c7c5 b2b4 c5b4 a2a3 b4a3");

    // Sicilian Defense: Wing Gambit, Marienbad Variation
    AddLine("e2e4 c7c5 b2b4 c5b4 a2a3 d7d5 e4d5 d8d5 c1b2");

    // Sicilian Defense: Wing Gambit, Marshall Variation
    AddLine("e2e4 c7c5 b2b4 c5b4 a2a3");

    // Sicilian Defense: Wing Gambit, Nanu Gambit
    AddLine("e2e4 c7c5 b2b4 c5b4 a2a3 d7d5 e4d5 d8d5 g1f3 e7e5 c2c4 d5e6 f1d3");

    // Sicilian Defense: Wing Gambit, Romanian Defense
    AddLine("e2e4 c7c5 b2b4 c5b4 a2a3 d7d5 e4d5 d8d5 g1f3 e7e5 c1b2 b8c6 c2c4 d5e6");

    // Sicilian Defense: Wing Gambit, Santasiere Variation
    AddLine("e2e4 c7c5 b2b4 c5b4 c2c4");

    // Bird Opening: Dutch Variation, Batavo Gambit
    AddLine("e2e4 c7c5 f2f4 d7d5 g1f3 d5e4");

    // Sicilian Defense: Coles Sicilian Gambit
    AddLine("e2e4 c7c5 d2d4 c5d4 d1d4 b8c6 d4d1 g8f6 f1c4");

    // Sicilian Defense: Halasz Gambit
    AddLine("e2e4 c7c5 d2d4 c5d4 f2f4");

    // Sicilian Defense: McDonnell Attack
    AddLine("e2e4 c7c5 f2f4");

    // Sicilian Defense: McDonnell Attack
    AddLine("e2e4 c7c5 f2f4 b8c6 g1f3 e7e6");

    // Sicilian Defense: McDonnell Attack
    AddLine("e2e4 c7c5 f2f4 b8c6 g1f3 e7e6 d2d3");

    // Sicilian Defense: McDonnell Attack
    AddLine("e2e4 c7c5 f2f4 b8c6 g1f3 g7g6 f1b5 f8g7");

    // Sicilian Defense: McDonnell Attack
    AddLine("e2e4 c7c5 f2f4 b8c6 g1f3 g7g6 f1b5 f8g7 c2c3 g8f6");

    // Sicilian Defense: McDonnell Attack
    AddLine("e2e4 c7c5 f2f4 b8c6 g1f3 g7g6 f1b5 f8g7 b5c6 b7c6 e1g1 d7d6 d2d3 g8f6");

    // Sicilian Defense: McDonnell Attack, Tal Gambit
    AddLine("e2e4 c7c5 f2f4 d7d5 e4d5 g8f6");

    // Sicilian Defense: McDonnell Attack, Toilet Variation
    AddLine("e2e4 c7c5 f2f4 d7d5 b1c3");

    // Sicilian Defense: Morphy Gambit
    AddLine("e2e4 c7c5 d2d4 c5d4 g1f3");

    // Sicilian Defense: Morphy Gambit, Andreaschek Gambit
    AddLine("e2e4 c7c5 d2d4 c5d4 g1f3 e7e5 c2c3");

    // Sicilian Defense: Smith-Morra Gambit
    AddLine("e2e4 c7c5 d2d4");

    // Sicilian Defense: Smith-Morra Gambit
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3");

    // Sicilian Defense: Smith-Morra Gambit Accepted
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Chicago Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 f1c4 e7e6 g1f3 d7d6 e1g1 a7a6 d1e2 b7b5 c4b3 a8a7");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Chicago Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 d7d6 g1f3 e7e6 f1c4 g8f6 e1g1 a7a6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Classical Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 d7d6 f1c4 a7a6 e1g1 g8f6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Danish Variation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 g1f3");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Fianchetto Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 g7g6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Fianchetto Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 g7g6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Fianchetto Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 d7d6 f1c4 g7g6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Fianchetto Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 d7d6 g1f3 g7g6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Finegold Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 e7e6 g1f3 d7d6 f1c4 a7a6 e1g1 f8e7 d1e2 g8f6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Kan Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 e7e6 g1f3 a7a6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Larsen Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 e7e6 f1c4 d8c7 d1e2 a7a6 e1g1 f8d6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Morphy Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 e7e6 f1c4 f8c5");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Morphy Defense Deferred
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 e7e6 f1c4 a7a6 e1g1 b7b5 c4b3 f8c5");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Paulsen Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 e7e6 f1c4 a7a6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Pin Defense
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 e7e6 f1c4 f8b4");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Scheveningen Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 d7d6 f1c4 e7e6");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Siberian Variation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 e7e6 f1c4 d8c7");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Siberian Variation, Siberian Trap
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 g1f3 e7e6 f1c4 d8c7 d1e2 g8f6 e1g1 f6g4");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Sozin Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 b8c6 f1c4 e7e6 g1f3 d7d6 e1g1 a7a6 d1e2 b7b5");

    // Sicilian Defense: Smith-Morra Gambit Accepted, Taimanov Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4c3 b1c3 e7e6 f1c4 a7a6 g1f3 g8e7");

    // Sicilian Defense: Smith-Morra Gambit Declined, Alapin Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 g8f6");

    // Sicilian Defense: Smith-Morra Gambit Declined, Center Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 e7e5");

    // Sicilian Defense: Smith-Morra Gambit Declined, Dubois Variation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4d3 c3c4");

    // Sicilian Defense: Smith-Morra Gambit Declined, Push Variation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d4d3");

    // Sicilian Defense: Smith-Morra Gambit Declined, Scandinavian Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d7d5");

    // Sicilian Defense: Smith-Morra Gambit Declined, Wing Formation
    AddLine("e2e4 c7c5 d2d4 c5d4 c2c3 d8a5");

    // Sicilian Defense: Alapin Variation
    AddLine("e2e4 c7c5 c2c3");

    // Sicilian Defense: Alapin Variation, Anti-Alapin Gambit
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 g8f6");

    // Sicilian Defense: Alapin Variation, Barmen Defense
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 d8d5");

    // Sicilian Defense: Alapin Variation, Barmen Defense
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 g7g6 g1f3");

    // Sicilian Defense: Alapin Variation, Barmen Defense
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 b8c6 g1f3");

    // Sicilian Defense: Alapin Variation, Barmen Defense, Central Exchange
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 c5d4 c3d4 b8c6 g1f3 c8g4");

    // Sicilian Defense: Alapin Variation, Barmen Defense, Endgame Variation
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 c5d4 c3d4 b8c6 g1f3 c8g4 b1c3 g4f3 g2f3 d5d4 d1d4 c6d4");

    // Sicilian Defense: Alapin Variation, Barmen Defense, Milner-Barry Attack
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 b8c6 g1f3 c5d4 c3d4 e7e5 b1c3 f8b4 f1e2");

    // Sicilian Defense: Alapin Variation, Barmen Defense, Modern Line
    AddLine("e2e4 c7c5 c2c3 d7d5 e4d5 d8d5 d2d4 g8f6 g1f3 c8g4");

    // Sicilian Defense: Alapin Variation, Smith-Morra Declined
    AddLine("e2e4 c7c5 c2c3 g8f6 e4e5 f6d5 d2d4 c5d4");

    // Sicilian Defense: Alapin Variation, Stoltz Attack
    AddLine("e2e4 c7c5 c2c3 g8f6 e4e5 f6d5 g1f3 b8c6 f1c4 d5b6 c4b3");

    // Sicilian Defense: Alapin Variation, Stoltz Attack, Ivanchuk Line
    AddLine("e2e4 c7c5 c2c3 g8f6 e4e5 f6d5 g1f3 b8c6 f1c4 d5b6 c4b3 c5c4 b3c2 d8c7 d1e2 g7g5");

    // Sicilian Defense: Delayed Alapin Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 c2c3 d7d5 e4d5 d8d5 d2d4 g8f6");

    // Sicilian Defense: Delayed Alapin Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 c2c3 d7d5 e4d5 e6d5 f1b5 b8c6 e1g1 f8d6 d2d4");

    // Sicilian Defense: Heidenfeld Variation
    AddLine("e2e4 c7c5 c2c3 g8f6 e4e5 f6d5 g1f3 b8c6 b1a3");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 e7e6");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 e7e6 g2g3");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 e7e6 f2f4 b8c6 g1f3 d7d5");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 e7e6 f2f4 b8c6 g1f3 d7d5 f1b5");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 e7e6 g1e2 a7a6 g2g3");

    // Sicilian Defense: Closed, Carlsen Variation
    AddLine("e2e4 c7c5 b1c3 d7d6 d2d4 c5d4 d1d4 b8c6 d4d2");

    // Sicilian Defense: Closed, Chameleon Variation
    AddLine("e2e4 c7c5 b1c3 b8c6 g1e2");

    // Sicilian Defense: Closed, Grob Attack
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g4");

    // Sicilian Defense: Closed, Korchnoi Defense
    AddLine("e2e4 c7c5 b1c3 e7e6 g2g3 d7d5");

    // Sicilian Defense: Closed, Portland Attack
    AddLine("e2e4 c7c5 b1c3 b8c6 d2d3 g7g6 g2g4");

    // Sicilian Defense: Closed, Traditional
    AddLine("e2e4 c7c5 b1c3 b8c6");

    // Sicilian Defense: Grand Prix Attack
    AddLine("e2e4 c7c5 b1c3 b8c6 f2f4");

    // Sicilian Defense: Grand Prix Attack, Schofman Variation
    AddLine("e2e4 c7c5 b1c3 b8c6 f2f4 g7g6 g1f3 f8g7 f1c4 e7e6 f4f5");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7");

    // Sicilian Defense: Closed, Fianchetto Variation
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3");

    // Sicilian Defense: Closed, Smyslov Variation
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 e7e6 c1e3 c6d4 c3e2");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 f2f4");

    // Sicilian Defense: Closed, Botvinnik Defense, Edge Variation
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 f2f4 e7e5 g1h3 g8e7");

    // Sicilian Defense: Closed, Botvinnik Defense, with Nge2
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 g1e2 e7e5");

    // Sicilian Defense: Closed, Botvinnik Defense, with f4
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 f2f4 e7e5");

    // Sicilian Defense: Closed
    AddLine("e2e4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 c1e3");

    // Modern Defense: Pterodactyl Variation
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 b1c3 d8a5");

    // Pterodactyl Defense: Sicilian, Anhanguera
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 b1c3 d8a5 c1e3");

    // Pterodactyl Defense: Sicilian, Benoni Gambit
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 b1c3 d8a5 d4d5");

    // Pterodactyl Defense: Sicilian, Pteranodon
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 d4c5 d8a5 b1c3 g7c3 b2c3");

    // Pterodactyl Defense: Sicilian, Rhamphorhynchus
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 d4c5 d8a5 b1c3");

    // Pterodactyl Defense: Sicilian, Unpin
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 b1c3 d8a5 c1d2");

    // Pterodactyl Defense: Western, Pterodactyl
    AddLine("e2e4 c7c5 g1f3 g7g6 c2c3 f8g7 d2d4 d8a5");

    // Pterodactyl Defense: Western, Rhamphorhynchus
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 d4c5 d8a5");

    // Sicilian Defense
    AddLine("e2e4 c7c5 g1f3");

    // Sicilian Defense: Acton Extension
    AddLine("e2e4 c7c5 g1f3 g7g6 c2c4 f8h6");

    // Sicilian Defense: Brussels Gambit
    AddLine("e2e4 c7c5 g1f3 f7f5");

    // Sicilian Defense: Bücker Variation
    AddLine("e2e4 c7c5 g1f3 h7h6");

    // Sicilian Defense: Double-Dutch Gambit
    AddLine("e2e4 c7c5 g1f3 f7f5 e4f5 g8h6");

    // Sicilian Defense: Frederico Variation
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f7f5");

    // Sicilian Defense: Hyperaccelerated Dragon
    AddLine("e2e4 c7c5 g1f3 g7g6");

    // Sicilian Defense: Hyperaccelerated Dragon
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4");

    // Sicilian Defense: Hyperaccelerated Pterodactyl
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7");

    // Sicilian Defense: Hyperaccelerated Pterodactyl, Exchange Variation
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 f8g7 d4c5 d8a5 b1c3 g7c3 b2c3 a5c3");

    // Sicilian Defense: Jalalabad Variation
    AddLine("e2e4 c7c5 g1f3 e7e5");

    // Sicilian Defense: Katalimov Variation
    AddLine("e2e4 c7c5 g1f3 b7b6");

    // Sicilian Defense: Mongoose Variation
    AddLine("e2e4 c7c5 g1f3 d8a5");

    // Sicilian Defense: Polish Gambit
    AddLine("e2e4 c7c5 g1f3 b7b5");

    // Sicilian Defense: Quinteros Variation
    AddLine("e2e4 c7c5 g1f3 d8c7");

    // Sicilian Defense: O'Kelly Variation
    AddLine("e2e4 c7c5 g1f3 a7a6");

    // Sicilian Defense: O'Kelly Variation, Aronin System
    AddLine("e2e4 c7c5 g1f3 a7a6 f1e2");

    // Sicilian Defense: O'Kelly Variation, Kieseritzky System
    AddLine("e2e4 c7c5 g1f3 a7a6 b2b3");

    // Sicilian Defense: O'Kelly Variation, Maróczy Bind
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c4");

    // Sicilian Defense: O'Kelly Variation, Maróczy Bind, Paulsen Line
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c4 e7e6");

    // Sicilian Defense: O'Kelly Variation, Maróczy Bind, Robatsch Line
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c4 d7d6");

    // Sicilian Defense: O'Kelly Variation, Normal System
    AddLine("e2e4 c7c5 g1f3 a7a6 d2d4");

    // Sicilian Defense: O'Kelly Variation, Normal System, Cortlever Gambit
    AddLine("e2e4 c7c5 g1f3 a7a6 d2d4 c5d4 f1c4");

    // Sicilian Defense: O'Kelly Variation, Normal System, Smith-Morra Line
    AddLine("e2e4 c7c5 g1f3 a7a6 d2d4 c5d4 c2c3");

    // Sicilian Defense: O'Kelly Variation, Normal System, Taimanov Line
    AddLine("e2e4 c7c5 g1f3 a7a6 d2d4 c5d4 f3d4 e7e5");

    // Sicilian Defense: O'Kelly Variation, Normal System, Zagorovsky Line
    AddLine("e2e4 c7c5 g1f3 a7a6 d2d4 c5d4 d1d4");

    // Sicilian Defense: O'Kelly Variation, Quiet System
    AddLine("e2e4 c7c5 g1f3 a7a6 d2d3");

    // Sicilian Defense: O'Kelly Variation, Réti System
    AddLine("e2e4 c7c5 g1f3 a7a6 g2g3");

    // Sicilian Defense: O'Kelly Variation, Venice System
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c3");

    // Sicilian Defense: O'Kelly Variation, Venice System, Barcza Line
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c3 g8f6");

    // Sicilian Defense: O'Kelly Variation, Venice System, Gambit Line
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c3 d7d5 e4d5 g8f6");

    // Sicilian Defense: O'Kelly Variation, Venice System, Ljubojevic Line
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c3 b7b5");

    // Sicilian Defense: O'Kelly Variation, Venice System, Steiner Line
    AddLine("e2e4 c7c5 g1f3 a7a6 c2c3 d7d6");

    // Sicilian Defense: O'Kelly Variation, Wing Gambit
    AddLine("e2e4 c7c5 g1f3 a7a6 b2b4");

    // Sicilian Defense: O'Kelly Variation, Yerevan System
    AddLine("e2e4 c7c5 g1f3 a7a6 b1c3");

    // Sicilian Defense: Nimzowitsch Variation
    AddLine("e2e4 c7c5 g1f3 g8f6");

    // Sicilian Defense: Nimzowitsch Variation, Advance Variation
    AddLine("e2e4 c7c5 g1f3 g8f6 e4e5");

    // Sicilian Defense: Nimzowitsch Variation, Closed Variation
    AddLine("e2e4 c7c5 g1f3 g8f6 b1c3");

    // Sicilian Defense: Nimzowitsch Variation, Exchange Variation
    AddLine("e2e4 c7c5 g1f3 g8f6 e4e5 f6d5 b1c3 d5c3");

    // Sicilian Defense: Nimzowitsch Variation, Main Line
    AddLine("e2e4 c7c5 g1f3 g8f6 e4e5 f6d5 b1c3 e7e6 c3d5 e6d5 d2d4 b8c6");

    // Sicilian Defense: Closed, Anti-Sveshnikov Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 b1c3 e7e5");

    // Sicilian Defense: Closed, Anti-Sveshnikov Variation, Kharlov-Kramnik Line
    AddLine("e2e4 c7c5 g1f3 b8c6 b1c3 e7e5 f1c4 f8e7 d2d3 d7d6 f3d2 e7g5");

    // Sicilian Defense: Closed, Anti-Sveshnikov Variation, with Nf6
    AddLine("e2e4 c7c5 g1f3 b8c6 b1c3 e7e5 f1c4 f8e7 d2d3 g8f6");

    // Sicilian Defense: Closed, Anti-Sveshnikov Variation, with d6
    AddLine("e2e4 c7c5 g1f3 b8c6 b1c3 e7e5 f1c4 f8e7 d2d3 d7d6");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack, Brooklyn Retreat Defense
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5 c6b8");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack, San Francisco Gambit
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5 c6a5 b2b4");

    // Sicilian Defense: Old Sicilian
    AddLine("e2e4 c7c5 g1f3 b8c6");

    // Sicilian Defense: Portsmouth Gambit
    AddLine("e2e4 c7c5 g1f3 b8c6 b2b4");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack, Fianchetto Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5 g7g6");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack, Fianchetto Variation, Gufeld Gambit
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5 g7g6 e1g1 f8g7 c2c3 e7e5 d2d4");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack, Fianchetto Variation, Lutikov Gambit
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5 g7g6 e1g1 f8g7 c2c3 g8f6 d2d4");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack, Fianchetto Variation, Totsky Attack
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5 g7g6 e1g1 f8g7 c2c3 g8f6 d1a4");

    // Sicilian Defense: Nyezhmetdinov-Rossolimo Attack, Gurgenidze Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 f1b5 g7g6 e1g1 f8g7 f1e1 e7e5 b2b4");

    // Sicilian Defense: Accelerated Dragon
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6");

    // Sicilian Defense: Flohr Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 d8c7");

    // Sicilian Defense: Franco-Sicilian Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 e7e6");

    // Sicilian Defense: Godiva Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 d8b6");

    // Sicilian Defense: Kalashnikov Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 e7e5 d4b5 d7d6");

    // Sicilian Defense: Löwenthal Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 e7e5");

    // Sicilian Defense: Nimzo-American Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 d7d5");

    // Sicilian Defense: O'Kelly Variation, Maróczy Bind, Geller Line
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 a7a6 c2c4 e7e5");

    // Sicilian Defense: Open
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4");

    // Sicilian Defense: Open
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4");

    // Sicilian Defense: Open
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4");

    // Sicilian Defense: Lasker-Pelikan Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5");

    // Sicilian Defense: Lasker-Pelikan Variation, Bird Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4b5 d7d6 c1g5 a7a6 b5a3 c8e6");

    // Sicilian Defense: Lasker-Pelikan Variation, Exchange Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4c6");

    // Sicilian Defense: Lasker-Pelikan Variation, Retreat Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4f3");

    // Sicilian Defense: Lasker-Pelikan Variation, Schlechter Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4b3");

    // Sicilian Defense: Lasker-Pelikan Variation, Sveshnikov Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4b5 d7d6 c1g5 a7a6 b5a3 b7b5");

    // Sicilian Defense: Lasker-Pelikan Variation, Sveshnikov Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4b5 d7d6 c1g5 a7a6 b5a3 b7b5 g5f6 g7f6 c3d5 f6f5");

    // Sicilian Defense: Lasker-Pelikan Variation, Sveshnikov Variation, Chelyabinsk Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4b5 d7d6 c1g5 a7a6 b5a3 b7b5 c3d5");

    // Sicilian Defense: Lasker-Pelikan Variation, Sveshnikov Variation, Novosibirsk Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4b5 d7d6 c1g5 a7a6 b5a3 b7b5 g5f6 g7f6 c3d5 f8g7");

    // Sicilian Defense: Lasker-Pelikan Variation, Sveshnikov Variation, Peresypkin's Sacrifice
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 d4b5 d7d6 c1g5 a7a6 b5a3 b7b5 g5f6 g7f6 c3d5 f6f5 f1b5");

    // Sicilian Defense: Open
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6");

    // Sicilian Defense: Accelerated Dragon, Exchange Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 d4c6");

    // Sicilian Defense: Accelerated Dragon, Modern Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 b1c3");

    // Sicilian Defense: Accelerated Dragon, Modern Bc4 Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 b1c3 f8g7 c1e3 g8f6 f1c4");

    // Sicilian Defense: Dragon Variation, Modern Bc4 Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 b1c3 f8g7 c1e3 g8f6 f1c4 d7d6");

    // Sicilian Defense: Accelerated Dragon, Maróczy Bind
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 c2c4");

    // Sicilian Defense: Accelerated Dragon, Maróczy Bind, Gurgenidze Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 c2c4 g8f6 b1c3 c6d4 d1d4 d7d6");

    // Sicilian Defense: Accelerated Dragon, Maróczy Bind
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 c2c4 f8g7");

    // Sicilian Defense: Accelerated Dragon, Simagin Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 c2c4 f8g7 d4c2 d7d6 f1e2 g8h6");

    // Sicilian Defense: Accelerated Dragon, Maróczy Bind
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 c2c4 f8g7 c1e3");

    // Sicilian Defense: Accelerated Dragon, Maróczy Bind, Breyer Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 c2c4 f8g7 c1e3 g8f6 b1c3 f6g4");

    // Sicilian Defense: Alapin Variation, Sherzer Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 c2c3 g8f6 e4e5 f6d5 d2d4 b8c6");

    // Sicilian Defense: Delayed Alapin Variation, with e6
    AddLine("e2e4 c7c5 g1f3 e7e6 c2c3");

    // Sicilian Defense: Drazic Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 a7a6");

    // Sicilian Defense: French Variation
    AddLine("e2e4 c7c5 g1f3 e7e6");

    // Sicilian Defense: French Variation, Normal
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6");

    // Sicilian Defense: French Variation, Open
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4");

    // Sicilian Defense: French Variation, Westerinen Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 b2b3");

    // Sicilian Defense: Gaw-Paw Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d8b6");

    // Sicilian Defense: Kan Variation, Wing Attack, Fianchetto Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 b1c3 a7a6 g2g3 b7b5 d2d4 c5d4 f3d4");

    // Sicilian Defense: Kramnik Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 c2c4");

    // Sicilian Defense: Kveinis Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 d8b6");

    // Sicilian Defense: Marshall Counterattack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 d7d5");

    // Sicilian Defense: Paulsen-Basman Defense
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 f8c5");

    // Sicilian Defense: Pin Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 f8b4");

    // Sicilian Defense: Pin Variation, Jaffe Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 f8b4 f1d3 e6e5");

    // Sicilian Defense: Pin Variation, Koch Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 f8b4 e4e5");

    // Sicilian Defense: Smith-Morra Gambit Deferred
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 c2c3");

    // Sicilian Defense: Wing Gambit Deferred
    AddLine("e2e4 c7c5 g1f3 e7e6 b2b4");

    // Sicilian Defense: Kan Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6");

    // Sicilian Defense: Kan Variation, Maróczy Bind, Bronstein Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 c2c4 g8f6 b1c3 f8b4 f1d3 b8c6");

    // Sicilian Defense: Kan Variation, Maróczy Bind, Bronstein Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 c2c4 g8f6 b1c3 f8b4 f1d3 b8c6 d3c2");

    // Sicilian Defense: Kan Variation, Maróczy Bind, Hedgehog Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 c2c4 g7g6");

    // Sicilian Defense: Kan Variation, Maróczy Bind, Réti Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 c2c4");

    // Sicilian Defense: Kan Variation, Gipslis Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 f1d3 g8f6 e1g1 d7d6 c2c4 g7g6");

    // Sicilian Defense: Kan Variation, Modern Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 f1d3");

    // Sicilian Defense: Kan Variation, Polugaevsky Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 f1d3 f8c5");

    // Sicilian Defense: Kan Variation, Swiss Cheese Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 f1d3 g7g6");

    // Sicilian Defense: Kan Variation, Knight Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 b1c3");

    // Sicilian Defense: Kan Variation, Knight Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 b1c3 b7b5 g2g3 c8b7 f1g2");

    // Sicilian Defense: Kan Variation, Wing Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 b1c3 b7b5");

    // Sicilian Defense: Kan Variation, Wing Attack, Christiansen's Dream
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 b1c3 b7b5 f1d3 d8b6 c1e3 f8c5 d1g4");

    // Sicilian Defense: Kan Variation, Wing Attack, Spraggett Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 a7a6 b1c3 b7b5 f1d3 d8b6 d4f3");

    // Sicilian Defense: Taimanov Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6");

    // Sicilian Defense: Taimanov Variation, Gary Gambit
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 d4b5 d7d6 c2c4 g8f6 b1c3 a7a6 b5a3 d6d5");

    // Sicilian Defense: Taimanov Variation, Modern Line
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 d4b5 d7d6 c2c4 g8f6 b1c3 a7a6 b5a3 f8e7 f1e2 e8g8 e1g1 b7b6");

    // Sicilian Defense: Taimanov Variation, Szén Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 d4b5");

    // Sicilian Defense: Four Knights Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 g8f6");

    // Sicilian Defense: Four Knights Variation, American Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 g8f6 d4b5 f8b4 b5d6");

    // Sicilian Defense: Four Knights Variation, Cobra Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 g8f6 d4b5 f8c5");

    // Sicilian Defense: Four Knights Variation, Exchange Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 g8f6 d4c6");

    // Sicilian Defense: Four Knights Variation, Sveshnikov Transfer
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 g8f6 d4b5 d7d6");

    // Sicilian Defense: Taimanov Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3");

    // Sicilian Defense: Taimanov Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 a7a6");

    // Sicilian Defense: Taimanov Variation, Bastrikov Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d8c7");

    // Sicilian Defense: Taimanov Variation, Bastrikov Variation, Ponomariov Gambit
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d8c7 d4b5 c7b8 c1e3 a7a6 e3b6");

    // Sicilian Defense: Taimanov Variation, Bastrikov Variation, English Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d8c7 c1e3");

    // Sicilian Defense: Taimanov Variation, Bastrikov Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d8c7 c1e3 a7a6 f1e2");

    // Sicilian Defense
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4");

    // Sicilian Defense
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4");

    // Sicilian Defense: Delayed Alapin Variation, Basman-Palatnik Double Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 c2c3 g8f6 f1e2 b8c6 d2d4 c5d4 c3d4 f6e4 d4d5 d8a5 b1c3 e4c3 b2c3");

    // Sicilian Defense: Delayed Alapin Variation, Basman-Palatnik Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 c2c3 g8f6 f1e2 b8c6 d2d4 c5d4 c3d4 f6e4");

    // Sicilian Defense: Delayed Alapin Variation, with d6
    AddLine("e2e4 c7c5 g1f3 d7d6 c2c3");

    // Sicilian Defense: Kopec System
    AddLine("e2e4 c7c5 g1f3 d7d6 f1d3");

    // Sicilian Defense: Kotov Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 g2g3 b7b5");

    // Sicilian Defense: Modern Variations
    AddLine("e2e4 c7c5 g1f3 d7d6");

    // Sicilian Defense: Modern Variations, Anti-Qxd4 Move Order
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 g8f6");

    // Sicilian Defense: Modern Variations, Anti-Qxd4 Move Order Accepted
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 g8f6 d4c5 f6e4");

    // Sicilian Defense: Modern Variations, Tartakower
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 c2c3");

    // Sicilian Defense: Wing Gambit, Deferred Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 b2b4");

    // Sicilian Defense: Moscow Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 f1b5");

    // Sicilian Defense: Moscow Variation, Dorfman Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 f1b5 b8c6 e1g1 c8d7 d1e2 g7g6 e4e5");

    // Sicilian Defense: Moscow Variation, Moscow Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 f1b5 b8c6 e1g1 c8d7 c2c3 g8f6 f1e1 a7a6 b5c6 d7c6 d2d4 c6e4 c1g5");

    // Sicilian Defense: Moscow Variation, Haag Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 f1b5 c8d7 b5d7 d8d7 e1g1 b8c6 c2c3 g8f6 d2d4");

    // Sicilian Defense: Moscow Variation, Main Line
    AddLine("e2e4 c7c5 g1f3 d7d6 f1b5 c8d7");

    // Sicilian Defense: Moscow Variation, Sokolsky Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 f1b5 c8d7 b5d7 d8d7 c2c4");

    // Sicilian Defense: Chekhover Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 d1d4");

    // Sicilian Defense: Chekhover Variation, Zaitsev Defense
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 d1d4 b8c6 f1b5 d8d7");

    // Sicilian Defense: Dragon Variation, Accelerated Dragon
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g7g6");

    // Sicilian Defense: Modern Variations, Ginsberg Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 f1c4");

    // Sicilian Defense: Modern Variations, Main Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6");

    // Sicilian Defense: Prins Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 f2f3");

    // Sicilian Defense: Prins Variation, Venice Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 f2f3 e7e5 f1b5");

    // Sicilian Defense: Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6");

    // Sicilian Defense: Classical Variation, Fianchetto Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 g2g3");

    // Sicilian Defense: Kupreichik Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 c8d7");

    // Sicilian Defense: Spielmann Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 d4e2");

    // Sicilian Defense: Venice Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 e7e5 f1b5");

    // Sicilian Defense: Classical Variation, Anti-Sozin Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1c4 d8b6");

    // Sicilian Defense: Classical Variation, Sozin Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 f1c4");

    // Sicilian Defense: Magnus Smith Trap
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1c4 g7g6 d4c6 b7c6 e4e5");

    // Sicilian Defense: Boleslavsky Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 f1e2 e7e5");

    // Sicilian Defense: Boleslavsky Variation, Louma Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2 e7e5 d4c6");

    // Sicilian Defense: Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 f1e2");

    // Sicilian Defense: Classical Variation, Dragon Transfer
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 f1e2 c6d4 d1d4 g7g6");

    // Sicilian Defense: Boleslavsky Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2 e7e5 d4b3");

    // Sicilian Defense: Richter-Rauzer Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5");

    // Sicilian Defense: Richter-Rauzer Variation, Dragon Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 c1g5 g7g6");

    // Sicilian Defense: Richter-Rauzer Variation, Modern Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 c8d7");

    // Sicilian Defense: Richter-Rauzer Variation, Modern Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 c1g5 c8d7 d1d2");

    // Sicilian Defense: Richter-Rauzer Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6");

    // Sicilian Defense: Richter-Rauzer Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d3");

    // Sicilian Defense: Richter-Rauzer Variation, Exchange Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d4c6");

    // Sicilian Defense: Richter-Rauzer Variation, Podebrady Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 c1g5 e7e6 d4b3");

    // Sicilian Defense: Richter-Rauzer Variation, Vitolins Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 f1b5");

    // Sicilian Defense: Richter-Rauzer Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2 f8e7");

    // Sicilian Defense: Richter-Rauzer Variation, Classical Variation, Kantscher Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2 f8e7 e1c1 c6d4 d2d4 a7a6 f2f4 b7b5");

    // Sicilian Defense: Richter-Rauzer Variation, Ivanov Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2 d8b6");

    // Sicilian Defense: Richter-Rauzer Variation, Traditional Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2");

    // Sicilian Defense: Richter-Rauzer Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 c1g5 e7e6 d1d2 f8e7 e1c1 e8g8 f2f4 e6e5");

    // Sicilian Defense: Richter-Rauzer Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2 f8e7 e1c1 e8g8 f2f4");

    // Sicilian Defense: Richter-Rauzer Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2 f8e7 e1c1 e8g8 f2f4 c6d4 d2d4");

    // Sicilian Defense: Richter-Rauzer Variation, Rauzer Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2 f8e7 e1c1 e8g8 f2f4 c6d4");

    // Sicilian Defense: Richter-Rauzer Variation, Neo-Modern Variation, Early Deviations
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 c1g5 e7e6 d1d2 a7a6");

    // Sicilian Defense: Richter-Rauzer Variation, Neo-Modern Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 c1g5 e7e6 d1d2 a7a6 e1c1 c8d7");

    // Sicilian Defense: Richter-Rauzer Variation, Neo-Modern Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 c1g5 e7e6 d1d2 a7a6 e1c1 c8d7 f2f4 f8e7");

    // Sicilian Defense: Richter-Rauzer Variation, Neo-Modern Variation, Nyezhmetdinov Attack
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 c1g5 e7e6 d1d2 a7a6 e1c1 c8d7 f2f4 f8e7 d4f3 b7b5 g5f6");

    // Sicilian Defense: Dragon Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6");

    // Sicilian Defense: Dragon Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f1e2");

    // Sicilian Defense: Dragon Variation, Fianchetto Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 g2g3");

    // Sicilian Defense: Dragon Variation, Levenfish Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f2f4");

    // Sicilian Defense: Dragon Variation, Levenfish Variation, Main Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f2f4 b8d7");

    // Sicilian Defense: Dragon Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3");

    // Sicilian Defense: Dragon Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f1e2");

    // Sicilian Defense: Dragon Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f1e2 b8c6");

    // Sicilian Defense: Dragon Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f1e2 b8c6 d4b3");

    // Sicilian Defense: Dragon Variation, Classical Variation, Amsterdam Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2 g7g6 c1e3 f8g7 d1d2");

    // Sicilian Defense: Dragon Variation, Classical Variation, Grigoriev Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2 g7g6 c1e3 f8g7 d1d2 e8g8 e1c1");

    // Sicilian Defense: Dragon Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f1e2 f8g7 e1g1 b8c6 c1e3");

    // Sicilian Defense: Dragon Variation, Classical Variation, Battery Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f1e2 f8g7 e1g1 e8g8 c1e3 b8c6 d1d2");

    // Sicilian Defense: Dragon Variation, Classical Variation, Zollner Gambit
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 c1e3 f8g7 f1e2 g8f6 b1c3 e8g8 e1g1 d7d6 f2f4 d8b6 e4e5");

    // Sicilian Defense: Dragon Variation, Classical Variation, Alekhine Line
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 b1c3 f8g7 c1e3 g8f6 f1e2 e8g8 e1g1 d7d6 d4b3 a7a5");

    // Sicilian Defense: Dragon Variation, Classical Variation, Bernard Defense
    AddLine("e2e4 c7c5 g1f3 g7g6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2 f8g7 e1g1 e8g8 c1e3 b8c6 d4b3 c8e6 f2f4 c6a5 f4f5 e6c4 e2d3 c4d3 c2d3 d6d5");

    // Sicilian Defense: Dragon Variation, Classical Variation, Maróczy Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f1e2 f8g7 e1g1 e8g8 c1e3 b8c6 d4b3 c8e6 f2f4 c6a5");

    // Sicilian Defense: Dragon Variation, Classical Variation, Normal Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f1e2 f8g7 e1g1 e8g8 c1e3 b8c6 d4b3");

    // Sicilian Defense: Dragon Variation, Classical Variation, Spielmann Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g7g6 b1c3 f8g7 c1e3 g8f6 f1e2 e8g8 d4b3 d7d6 e1g1 c8e6 f2f4 c6a5 f4f5 e6c4 e2d3");

    // Sicilian Defense: Dragon Variation, Classical Variation, Stockholm Attack
    AddLine("e2e4 c7c5 b1c3 d7d6 f2f4 b8c6 g1f3 g7g6 d2d4 c5d4 f3d4 f8g7 c1e3 g8f6 f1e2 e8g8 d4b3 c8e6 e1g1 c6a5 f4f5 e6c4 b3a5 c4e2 d1e2 d8a5 g2g4");

    // Sicilian Defense: Dragon Variation, Classical Variation, Tartakower Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 f1e2 f8g7 e1g1 e8g8 c1e3 b8c6 d4b3 c8e6 f2f4 d8c8");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Belezky Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 b8c6");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Early Deviations
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Hungarian Dragon
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 b8c6 f2f3 h7h5");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Modern Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 b8c6 d1d2 e8g8 e1c1");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Panov Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 g2g4");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Byrne Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 a7a5");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Czerniak Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 b8c6 d1d2 e8g8 f1c4 c6d4 e3d4 c8e6");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Czerniak Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 b8c6 d1d2 e8g8 f1c4 c6d4 e3d4 c8e6 c4b3 d8a5");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Main Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Main Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Main Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7 c4b3");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Sosonko Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 b8c6 d1d2 e8g8 f1c4 f6d7");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7 e1c1");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Chinese Dragon
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7 e1c1 a8b8");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Old Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7 e1c1 a8c8");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Topalov Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7 e1c1 a8c8 c4b3 c6d4 e3d4");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7 h2h4 d8a5 e1c1 f8c8 c4b3");

    // Sicilian Defense: Dragon Variation, Yugoslav Attack, Soltis Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 g7g6 c1e3 f8g7 f2f3 e8g8 d1d2 b8c6 f1c4 c8d7 e1c1 d8a5 h2h4 f8c8 c4b3 h7h5");

    // Sicilian Defense: Scheveningen Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6");

    // Sicilian Defense: Scheveningen Variation, English Attack, with Qd2
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e6 d1d2");

    // Sicilian Defense: Scheveningen Variation, Fianchetto Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 g2g3");

    // Sicilian Defense: Scheveningen Variation, Vitolins Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1b5");

    // Sicilian Defense: Scheveningen Variation, Keres Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 g2g4");

    // Sicilian Defense: Scheveningen Variation, Matanovic Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f2f4");

    // Sicilian Defense: Scheveningen Variation, Tal Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f2f4 b8c6 c1e3 f8e7 d1f3");

    // Sicilian Defense: Scheveningen Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2");

    // Sicilian Defense: Scheveningen Variation, Modern Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d7d6 f1e2 g8f6");

    // Sicilian Defense: Scheveningen Variation, Modern Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2 f8e7 e1g1 e8g8 f2f4 b8c6 c1e3");

    // Sicilian Defense: Scheveningen Variation, Modern Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1e2 f8e7 e1g1 e8g8 f2f4 b8c6 c1e3 c8d7 d4b3");

    // Sicilian Defense: Najdorf Variation, Scheveningen Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2 e7e6 e1g1 b8d7");

    // Sicilian Defense: Scheveningen Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2 e7e6");

    // Sicilian Defense: Scheveningen Variation, Classical Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2 e7e6 e1g1 d8c7");

    // Sicilian Defense: Scheveningen Variation, Classical Main Line
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d8c7 f1e2 a7a6 e1g1 g8f6 c1e3 f8e7 f2f4 d7d6 d1e1 e8g8");

    // Sicilian Defense: Scheveningen Variation, Classical Variation, Paulsen Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f2f4 e7e6 f1e2 d8c7 e1g1 b8c6");

    // Sicilian Defense: Scheveningen Variation, Classical Variation, Paulsen Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d8c7 f1e2 a7a6 e1g1 g8f6 c1e3 d7d6 f2f4");

    // Sicilian Defense: Scheveningen Variation, Classical Variation, Paulsen Variation
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 b8c6 b1c3 d8c7 f1e2 a7a6 e1g1 g8f6 g1h1 f8e7 f2f4 d7d6 a2a4");

    // Sicilian Defense: Sozin Attack
    AddLine("e2e4 c7c5 g1f3 e7e6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1c4");

    // Sicilian Defense: Sozin Attack, Flank Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1c4 e7e6 c4b3 b7b5");

    // Sicilian Defense: Sozin Attack, Fischer Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1c4 e7e6 c4b3 f8e7 c1e3 e8g8 f2f4");

    // Sicilian Defense: Sozin Attack, Leonhardt Variation
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1c4 e7e6");

    // Sicilian Defense: Sozin Attack, Main Line
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1c4 e7e6 c1e3");

    // Sicilian Defense: Sozin Attack, Main Line, Sherbakov Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 b8c6 f1c4 e7e6 c1e3 f8e7 c4b3 e8g8 e1g1 c6a5 f2f4 b7b6");

    // Sicilian Defense: Velimirovic Attack
    AddLine("e2e4 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4 g8f6 b1c3 d7d6 f1c4 e7e6 c1e3 f8e7 d1e2");

    // Sicilian Defense: Najdorf Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6");

    // Sicilian Defense: Najdorf Variation, Adams Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 h2h3");

    // Sicilian Defense: Najdorf Variation, Dekker Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 g2g4");

    // Sicilian Defense: Najdorf Variation, English Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3");

    // Sicilian Defense: Najdorf Variation, English Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e5 d4b3 c8e6 f2f3");

    // Sicilian Defense: Najdorf Variation, English Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e5 d4b3 f8e7 f2f3");

    // Sicilian Defense: Najdorf Variation, English Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e5 d4b3 c8e6 h2h3");

    // Sicilian Defense: Najdorf Variation, English Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e5 d4b3 f8e7 h2h3");

    // Sicilian Defense: Najdorf Variation, English Attack, Anti-English
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 f6g4");

    // Sicilian Defense: Najdorf Variation, Lipnitsky Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1c4");

    // Sicilian Defense: Najdorf Variation, Petronić Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 h1g1");

    // Sicilian Defense: Najdorf Variation, Yates Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1d3");

    // Sicilian Defense: Scheveningen Variation, Delayed Keres Attack
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e6 g2g4");

    // Sicilian Defense: Scheveningen Variation, Delayed Keres Attack, Perenyi Gambit
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e6 g2g4 e6e5 d4f5 g7g6 g4g5");

    // Sicilian Defense: Scheveningen Variation, English Attack, with f3
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1e3 e7e6 f2f3");

    // Sicilian Defense: Najdorf Variation, Zagreb Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 g2g3");

    // Sicilian Defense: Najdorf Variation, Opocensky Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2");

    // Sicilian Defense: Najdorf Variation, Opocensky Variation
    AddLine("e2e4 c7c5 g1f3 g8f6 b1c3 d7d6 d2d4 c5d4 f3d4 a7a6 f1e2 e7e5 d4b3 c8e6 c1e3");

    // Sicilian Defense: Najdorf Variation, Opocensky Variation, Modern Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2 e7e5 d4b3 f8e7 e1g1 c8e6");

    // Sicilian Defense: Najdorf Variation, Opocensky Variation, Traditional Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f1e2 e7e5 d4b3 f8e7 e1g1 e8g8");

    // Sicilian Defense: Najdorf Variation, Amsterdam Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 f2f4");

    // Sicilian Defense: Najdorf Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5");

    // Sicilian Defense: Najdorf Variation, Ivkov Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 b8d7 f1c4 d8a5 d1d2 e7e6 e1c1 b7b5 c4b3 c8b7 h1e1 d7c5 e4e5");

    // Sicilian Defense: Najdorf Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6");

    // Sicilian Defense: Najdorf Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4");

    // Sicilian Defense: Najdorf Variation, Neo-Classical Defense
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 b8c6");

    // Sicilian Defense: Najdorf Variation, Polugaevsky Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 b7b5");

    // Sicilian Defense: Najdorf Variation, Polugaevsky Variation, Simagin Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 b7b5 e4e5 d6e5 f4e5 d8c7 d1e2");

    // Sicilian Defense: Najdorf Variation, Poisoned Pawn Accepted
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 d8b6 d1d2 b6b2 a1b1 b2a3");

    // Sicilian Defense: Najdorf Variation, Poisoned Pawn Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 d8b6");

    // Sicilian Defense: Najdorf Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 f8e7");

    // Sicilian Defense: Najdorf Variation, Browne Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 f8e7 d1f3 h7h6 g5h4 d8c7");

    // Sicilian Defense: Najdorf Variation, Goteborg Variation
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 f8e7 d1f3 h7h6 g5h4 g7g5");

    // Sicilian Defense: Najdorf Variation, Traditional Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 f8e7 d1f3 d8c7");

    // Sicilian Defense: Najdorf Variation, Main Line
    AddLine("e2e4 c7c5 g1f3 d7d6 d2d4 c5d4 f3d4 g8f6 b1c3 a7a6 c1g5 e7e6 f2f4 f8e7 d1f3 d8c7 e1c1 b8d7");

    // French Defense
    AddLine("e2e4 e7e6");

    // French Defense
    AddLine("e2e4 e7e6 d2d4 d7d5");

    // French Defense: Alapin Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 c1e3");

    // French Defense: Baeuerle Gambit
    AddLine("e2e4 e7e6 d2d4 b7b5");

    // French Defense: Banzai-Leong Gambit
    AddLine("e2e4 e7e6 b2b4");

    // French Defense: Banzai-Leong Gambit, Pinova Gambit
    AddLine("e2e4 e7e6 b2b4 f8b4 e4e5");

    // French Defense: Bird Invitation
    AddLine("e2e4 e7e6 f1b5");

    // French Defense: Carlson Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 g1f3 d5e4 f3e5");

    // French Defense: Chigorin Variation
    AddLine("e2e4 e7e6 d1e2");

    // French Defense: Diemer-Duhm Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 c2c4");

    // French Defense: Diemer-Duhm Gambit Accepted
    AddLine("e2e4 e7e6 d2d4 d7d5 c2c4 d5e4");

    // French Defense: Franco-Hiva Gambit
    AddLine("e2e4 e7e6 d2d4 f7f5");

    // French Defense: Franco-Hiva Gambit Accepted
    AddLine("e2e4 e7e6 d2d4 f7f5 e4f5");

    // French Defense: Franco-Sicilian Defense
    AddLine("e2e4 e7e6 d2d4 c7c5");

    // French Defense: Hoffmann Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 d1e2 e6e5 f2f4 e5f4");

    // French Defense: Horwitz Attack
    AddLine("e2e4 e7e6 b2b3");

    // French Defense: Horwitz Attack, Papa-Ticulat Gambit
    AddLine("e2e4 e7e6 b2b3 d7d5 c1b2");

    // French Defense: King's Indian Attack
    AddLine("e2e4 e7e6 d2d3");

    // French Defense: King's Indian Attack, Franco-Hiva Gambit
    AddLine("e2e4 e7e6 d2d3 f7f5");

    // French Defense: Knight Variation
    AddLine("e2e4 e7e6 g1f3");

    // French Defense: Knight Variation, Franco-Hiva Gambit
    AddLine("e2e4 e7e6 g1f3 f7f5");

    // French Defense: La Bourdonnais Variation
    AddLine("e2e4 e7e6 f2f4");

    // French Defense: La Bourdonnais Variation, Reuter Gambit
    AddLine("e2e4 e7e6 f2f4 d7d5 g1f3 d5e4");

    // French Defense: Mediterranean Defense
    AddLine("e2e4 e7e6 d2d4 g8f6");

    // French Defense: Morphy Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 g1h3");

    // French Defense: Normal Variation
    AddLine("e2e4 e7e6 d2d4");

    // French Defense: Orthoschnapp Gambit
    AddLine("e2e4 e7e6 c2c4 d7d5 c4d5 e6d5 d1b3");

    // French Defense: Pelikan Variation
    AddLine("e2e4 e7e6 b1c3 d7d5 f2f4");

    // French Defense: Perseus Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 g1f3");

    // French Defense: Queen's Knight
    AddLine("e2e4 e7e6 b1c3");

    // French Defense: Reversed Philidor Formation
    AddLine("e2e4 e7e6 d2d3 d7d5 b1d2 g8f6 g1f3 b8c6 f1e2");

    // French Defense: Réti-Spielmann Attack
    AddLine("e2e4 e7e6 g2g3");

    // French Defense: Schlechter Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 f1d3");

    // French Defense: St. George Defense
    AddLine("e2e4 e7e6 d2d4 a7a6");

    // French Defense: St. George Defense, Sanky-George Gambit
    AddLine("e2e4 e7e6 d2d4 a7a6 c2c4 b7b5");

    // French Defense: St. George Defense, St. George Gambit
    AddLine("e2e4 e7e6 d2d4 a7a6 c2c4 b7b5 c4b5 a6b5");

    // French Defense: St. George Defense, Three Pawn Attack
    AddLine("e2e4 e7e6 d2d4 a7a6 c2c4");

    // French Defense: St. George Defense, Traditional Line
    AddLine("e2e4 e7e6 d2d4 a7a6 g1f3 b7b5 f1d3 c7c5 c2c3 c8b7 e1g1 g8f6");

    // French Defense: Steiner Variation
    AddLine("e2e4 e7e6 c2c4");

    // French Defense: Steinitz Attack
    AddLine("e2e4 e7e6 e4e5");

    // French Defense: Two Knights Variation
    AddLine("e2e4 e7e6 g1f3 d7d5 b1c3");

    // French Defense: Wing Gambit
    AddLine("e2e4 e7e6 g1f3 d7d5 e4e5 c7c5 b2b4");

    // French Defense: Exchange Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4d5");

    // French Defense: Exchange Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4d5 e6d5 g1f3");

    // French Defense: Exchange Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4d5 e6d5 b1c3");

    // French Defense: Exchange Variation, Bogoljubow Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4d5 e6d5 b1c3 g8f6 c1g5 b8c6");

    // French Defense: Exchange Variation, Monte Carlo Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4d5 e6d5 c2c4");

    // French Defense: Exchange Variation, Svenonius Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4d5 e6d5 c1g5");

    // French Defense: Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5");

    // French Defense: Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5");

    // French Defense: Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3");

    // French Defense: Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6");

    // French Defense: Advance Variation, Euwe Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 c8d7");

    // French Defense: Advance Variation, Extended Bishop Swap
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c8d7");

    // French Defense: Advance Variation, Frenkel Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 b2b4");

    // French Defense: Advance Variation, Kupreichik Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 c1e3");

    // French Defense: Advance Variation, Lputian Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 a2a3 g8h6");

    // French Defense: Advance Variation, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 a2a3");

    // French Defense: Advance Variation, Milner-Barry Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 f1d3");

    // French Defense: Advance Variation, Milner-Barry Gambit, Hector Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 f1d3 c5d4 e1g1");

    // French Defense: Advance Variation, Milner-Barry Gambit, Hector Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 f1d3 c5d4 e1g1 c8d7 f1e1");

    // French Defense: Advance Variation, Milner-Barry Gambit, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 f1d3 c5d4 c3d4 c8d7 e1g1");

    // French Defense: Advance Variation, Milner-Barry Gambit, Sørensen Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3 d8b6 f1d3 c5d4 c3d4 c8d7 e1g1 c6d4 f3g5");

    // French Defense: Advance Variation, Nimzowitsch Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 d1g4");

    // French Defense: Advance Variation, Nimzowitsch Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 d1g4 c5d4 g1f3");

    // French Defense: Advance Variation, Nimzowitsch System
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 g1f3");

    // French Defense: Advance Variation, Paulsen Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 b8c6 g1f3");

    // French Defense: Advance Variation, Ruisdonk Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 g1f3 c5d4 f1d3");

    // French Defense: Advance Variation, Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 d4c5");

    // French Defense: Advance Variation, Wade Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 e4e5 c7c5 c2c3 d8b6 g1f3 c8d7");

    // French Defense: Tarrasch Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2");

    // French Defense: Tarrasch Variation, Guimard Defense
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 b8c6");

    // French Defense: Tarrasch Variation, Guimard Defense, Thunderbunny Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 b8c6 c2c3 d5e4 d2e4 e6e5");

    // French Defense: Tarrasch Variation, Haberditz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 f7f5");

    // French Defense: Tarrasch Variation, Modern System
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 a7a6");

    // French Defense: Tarrasch Variation, Morozevich Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 f8e7");

    // French Defense: Tarrasch Variation, Guimard Defense, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 b8c6 g1f3 g8f6");

    // French Defense: Tarrasch Variation, Botvinnik Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 g8f6 e4e5 f6d7 f1d3 c7c5 c2c3 b7b6");

    // French Defense: Tarrasch Variation, Closed Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 g8f6");

    // French Defense: Tarrasch Variation, Closed Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 g8f6 e4e5 f6d7 f1d3 c7c5 c2c3 b8c6");

    // French Defense: Tarrasch Variation, Pawn Center Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 g8f6 e4e5 f6d7 f2f4");

    // French Defense: Tarrasch Variation, Closed Variation, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 g8f6 e4e5 f6d7 f1d3 c7c5 c2c3 b8c6 g1e2 c5d4 c3d4");

    // French Defense: Tarrasch Variation, Leningrad Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 g8f6 e4e5 f6d7 f1d3 c7c5 c2c3 b8c6 g1e2 c5d4 c3d4 d7b6");

    // French Defense: Tarrasch Variation, Chistyakov Defense
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 d8d5");

    // French Defense: Tarrasch Variation, Chistyakov Defense, Modern Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 d8d5 g1f3 c5d4 f1c4 d5d6 e1g1 g8f6 d2b3 b8c6 b3d4 c6d4 f3d4 a7a6");

    // French Defense: Tarrasch Variation, Eliskases Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 d8d5 g1f3 c5d4 f1c4 d5d8");

    // French Defense: Tarrasch Variation, Open System
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5");

    // French Defense: Tarrasch Variation, Open System, Euwe-Keres Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 g1f3");

    // French Defense: Tarrasch Variation, Open System, Shaposhnikov Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 g8f6");

    // French Defense: Tarrasch Variation, Open System, Süchting Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 c2c3");

    // French Defense: Tarrasch Variation, Open System
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 e6d5");

    // French Defense: Tarrasch Variation, Open System, Advance Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 e6d5 g1f3 c5c4");

    // French Defense: Tarrasch Variation, Open System, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 e6d5 g1f3 b8c6");

    // French Defense: Tarrasch Variation, Open System, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 c7c5 e4d5 e6d5 g1f3 b8c6 f1b5 f8d6 d4c5 d6c5 e1g1 g8e7 c2c3");

    // French Defense: Hecht-Reefschläger Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 b8c6");

    // French Defense: Marshall Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 c7c5");

    // French Defense: Paulsen Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3");

    // French Defense: Rubinstein Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 d5e4");

    // French Defense: Rubinstein Variation, Blackburne Defense
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 d5e4 c3e4 b8d7");

    // French Defense: Rubinstein Variation, Capablanca Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 d5e4 c3e4 b8d7 g1f3 g8f6 e4f6 d7f6 f3e5");

    // French Defense: Rubinstein Variation, Ellis Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 d5e4 c3e4 e6e5");

    // French Defense: Rubinstein Variation, Fort Knox Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 d5e4 c3e4 c8d7 g1f3 d7c6");

    // French Defense: Rubinstein Variation, Kasparov Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 b1d2 d5e4 d2e4 b8d7 g1f3 g8f6 e4f6 d7f6 c2c3");

    // French Defense: Rubinstein Variation, Maric Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 d5e4 c3e4 d8d5");

    // French Defense: Classical Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6");

    // French Defense: Classical Variation, Delayed Exchange Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4d5");

    // French Defense: Classical Variation, Shirov-Anand Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5 f6d7 c3e2");

    // French Defense: Classical Variation, Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5");

    // French Defense: Classical Variation, Swiss Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 f1d3");

    // French Defense: Henneberger Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1e3");

    // French Defense: Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 a7a6 g1f3 g8f6 e4e5 f6d7");

    // French Defense: Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 a7a6 g1f3 g8f6 e4e5 f6d7 a2a3");

    // French Defense: Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 a7a6 g1f3 g8f6 e4e5 f6d7 c3e2");

    // French Defense: Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5 f6d7 f2f4 c7c5 d4c5 b8c6");

    // French Defense: Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5 f6d7 f2f4 c7c5 g1f3");

    // French Defense: Steinitz Variation, Boleslavsky Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5 f6d7 f2f4 c7c5 g1f3 b8c6 c1e3");

    // French Defense: Steinitz Variation, Bradford Attack Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5 f6d7 f2f4 c7c5 d4c5 f8c5 d1g4");

    // French Defense: Steinitz Variation, Brodsky-Jones Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5 f6d7 f2f4 c7c5 d4c5 b8c6 a2a3 f8c5 d1g4 e8g8 g1f3 f7f6");

    // French Defense: Steinitz Variation, Gledhill Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 e4e5 f6d7 d1g4");

    // French Defense: Classical, 4. Bg5
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5");

    // French Defense: McCutcheon Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4");

    // French Defense: McCutcheon Variation, Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5");

    // French Defense: McCutcheon Variation, Bernstein Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 g5h4");

    // French Defense: McCutcheon Variation, Bogoljubow Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4d5 d8d5 g5f6 g7f6 d1d2 d5a5");

    // French Defense: McCutcheon Variation, Chigorin Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 e5f6");

    // French Defense: McCutcheon Variation, Dr. Olland Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 g5c1");

    // French Defense: McCutcheon Variation, Duras Variation
    AddLine("e2e4 e7e6 b1c3 d7d5 d2d4 g8f6 c1g5 f8b4 e4e5 h7h6 g5d2 b4c3 b2c3 f6e4 d1g4 e8f8 d2c1");

    // French Defense: McCutcheon Variation, Exchange Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4d5");

    // French Defense: McCutcheon Variation, Grigoriev Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 e5f6 h6g5 f6g7 h8g8 h2h4 g5h4 d1g4");

    // French Defense: McCutcheon Variation, Janowski Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 g5e3");

    // French Defense: McCutcheon Variation, Lasker Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 g5d2 b4c3");

    // French Defense: McCutcheon Variation, Lasker Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 g5d2 b4c3 b2c3 f6e4 d1g4 g7g6");

    // French Defense: McCutcheon Variation, Tartakower Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8b4 e4e5 h7h6 g5d2 f6d7");

    // French Defense: Alekhine-Chatard Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 h2h4");

    // French Defense: Alekhine-Chatard Attack, Albin-Chatard Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 h2h4 e7g5 h4g5 d8g5");

    // French Defense: Alekhine-Chatard Attack, Breyer Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 h2h4 c7c5");

    // French Defense: Alekhine-Chatard Attack, Maróczy Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 h2h4 a7a6");

    // French Defense: Alekhine-Chatard Attack, Spielmann Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 h2h4 e8g8");

    // French Defense: Alekhine-Chatard Attack, Teichmann Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 h2h4 f7f6");

    // French Defense: Classical Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 d5e4 c3e4 f8e7");

    // French Defense: Classical Variation, Burn Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 d5e4");

    // French Defense: Classical Variation, Burn Variation, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 d5e4 c3e4 f8e7 g5f6 e7f6 g1f3 e8g8");

    // French Defense: Classical Variation, Burn Variation, Morozevich Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 d5e4 c3e4 f8e7 g5f6 g7f6");

    // French Defense: Classical Variation, Frankfurt Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6g8 g5e3 b7b6");

    // French Defense: Classical Variation, Normal Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7");

    // French Defense: Classical Variation, Richter Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 g5f6");

    // French Defense: Classical Variation, Richter Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 g5f6 e7f6 e4e5 f6e7 d1g4");

    // French Defense: Classical Variation, Tartakower Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6e4");

    // French Defense: Classical Variation, Vistaneckis Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6g8");

    // French Defense: Classical Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 a7a6 g1f3 g8f6 e4e5 f6d7 c1g5");

    // French Defense: Classical Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7");

    // French Defense: Classical Variation, Alapin Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7 c3b5");

    // French Defense: Classical Variation, Pollock Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7 d1g4");

    // French Defense: Classical Variation, Rubinstein Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7 d1d2");

    // French Defense: Classical Variation, Stahlberg Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7 f2f4 e8g8 g1f3 c7c5 d1d2 b8c6 e1c1 c5c4");

    // French Defense: Classical Variation, Steinitz Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7 f2f4");

    // French Defense: Classical Variation, Tarrasch Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 g8f6 c1g5 f8e7 e4e5 f6d7 g5e7 d8e7 f1d3");

    // French Defense: McCutcheon Variation, Wolf Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 g1e2 g8f6 c1g5");

    // French Defense: Winawer Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4");

    // French Defense: Winawer Variation, Alekhine Gambit Accepted
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 g1e2 d5e4 a2a3 b4c3");

    // French Defense: Winawer Variation, Alekhine Gambit, Alatortsev Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 g1e2 d5e4 a2a3 b4e7 c3e4 g8f6 e2g3 e8g8 f1e2 b8c6");

    // French Defense: Winawer Variation, Alekhine Gambit, Kan Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 g1e2 d5e4 a2a3 b4c3 e2c3 b8c6");

    // French Defense: Winawer Variation, Alekhine-Maróczy Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 g1e2");

    // French Defense: Winawer Variation, Delayed Exchange Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4d5");

    // French Defense: Winawer Variation, Exchange Variation, Canal Attack
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4d5 e6d5 f1d3 g8e7 d1h5");

    // French Defense: Winawer Variation, Fingerslip Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 c1d2");

    // French Defense: Winawer Variation, Fingerslip Variation, Kunin Double Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 c1d2 d5e4 d1g4 d8d4");

    // French Defense: Winawer Variation, Fingerslip Variation, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 c1d2 d5e4 d1g4 g8f6 g4g7 h8g8 g7h6");

    // French Defense: Winawer Variation, Fingerslip Variation, Schwarz's Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 c1d2 g8e7 c3b1");

    // French Defense: Winawer Variation, Kondratiyev Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 f1d3 c7c5 e4d5 d8d5 c1d2");

    // French Defense: Winawer Variation, Winckelmann-Reimer Gambit
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 a2a3 b4c3 b2c3 d5e4 f2f3");

    // French Defense: Winawer Variation, Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5");

    // French Defense: Winawer Variation, Petrosian Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 d8d7");

    // French Defense: Winawer Variation, Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5");

    // French Defense: Winawer Variation, Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3");

    // French Defense: Winawer Variation, Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 c5d4 a3b4 d4c3 g1f3");

    // French Defense: Winawer Variation, Advance Variation, Moscow Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 d1g4");

    // French Defense: Winawer Variation, Bogoljubow Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 c1d2");

    // French Defense: Winawer Variation, Bogoljubow Variation, Icelandic Defense
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 c1d2 g8e7 f2f4");

    // French Defense: Winawer Variation, Maróczy-Wallis Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 c5d4 a3b4 d4c3");

    // French Defense: Winawer Variation, Retreat Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4a5");

    // French Defense: Winawer Variation, Retreat Variation, Armenian Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4a5 b2b4 c5d4");

    // French Defense: Winawer Variation, Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3");

    // French Defense: Winawer Variation, Advance Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7");

    // French Defense: Winawer Variation, Advance Variation, with Bd3
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 f1d3");

    // French Defense: Winawer Variation, Advance Variation, with Bd3
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 f1d3 d8c7");

    // French Defense: Winawer Variation, Advance Variation, with h4
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 h2h4");

    // French Defense: Winawer Variation, Advance Variation, with h4
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 h2h4 d8c7");

    // French Defense: Winawer Variation, Classical Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 d8c7");

    // French Defense: Winawer Variation, Eingorn Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 e8f8");

    // French Defense: Winawer Variation, Poisoned Pawn Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 d8c7");

    // French Defense: Winawer Variation, Poisoned Pawn Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 c5d4 g4g7");

    // French Defense: Winawer Variation, Poisoned Pawn Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 c5d4 g4g7 h8g8 g7h7 b8c6");

    // French Defense: Winawer Variation, Poisoned Pawn Variation Declined
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 d8c7 f1d3");

    // French Defense: Winawer Variation, Poisoned Pawn Variation, Main Line
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 d8c7 g4g7 h8g8 g7h7 c5d4 g1e2");

    // French Defense: Winawer Variation, Poisoned Pawn Variation, Paoli Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 d8c7 g4g7 h8g8 g7h7 c5d4 e1d1");

    // French Defense: Winawer Variation, Portisch-Hook Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 d8a5");

    // French Defense: Winawer Variation, Warsaw Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 d1g4 e8g8");

    // French Defense: Winawer Variation, Advance Variation, Smyslov Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 g8e7 a2a3 b4c3 b2c3 c7c5 a3a4");

    // French Defense: Winawer Variation, Advance Variation, Smyslov Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 g8e7 a2a3 b4c3 b2c3 c7c5 a3a4 d8c7");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 a3a4 b8c6 g1f3");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 a3a4 b8c6 g1f3 d8a5 d1d2");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 a3a4 b8c6 g1f3 d8a5 d1d2 c8d7");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 a3a4 b8c6 g1f3 d8a5 c1d2");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 a3a4 b8c6 g1f3 d8a5 c1d2 c8d7");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 a3a4 b8c6 g1f3 d8a5 c1d2 c5c4");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 g1f3");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 b8c6 g1f3 g8e7");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 g1f3 d8c7");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 g1f3 d8c7 h2h4");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 g8e7 f1d3 b8c6 g1f3");

    // French Defense: Winawer Variation, Positional Variation
    AddLine("e2e4 e7e6 d2d4 d7d5 b1c3 f8b4 e4e5 c7c5 a2a3 b4c3 b2c3 b8c6 g1f3 d8a5 c1d2 g8e7");

    // Bongcloud Attack
    AddLine("e2e4 e7e5 e1e2");

    // Center Game
    AddLine("e2e4 e7e5 d2d4");

    // English Opening: The Whale
    AddLine("e2e4 e7e5 c2c4");

    // King's Pawn Game
    AddLine("e2e4 e7e5");

    // King's Pawn Game: Alapin Opening
    AddLine("e2e4 e7e5 g1e2");

    // King's Pawn Game: Bavarian Gambit
    AddLine("e2e4 e7e5 c2c4 d7d5");

    // King's Pawn Game: Beyer Gambit
    AddLine("e2e4 e7e5 d2d4 d7d5");

    // King's Pawn Game: Clam Variation, King's Gambit Reversed
    AddLine("e2e4 e7e5 d2d3 f7f5");

    // King's Pawn Game: Clam Variation, Radisch Gambit
    AddLine("e2e4 e7e5 d2d3 g8f6 f2f4 f8c5");

    // King's Pawn Game: King's Head Opening
    AddLine("e2e4 e7e5 f2f3");

    // King's Pawn Game: King's Head Opening
    AddLine("e2e4 e7e5 f2f3 g8f6 b1c3");

    // King's Pawn Game: Leonardis Variation
    AddLine("e2e4 e7e5 d2d3");

    // King's Pawn Game: MacLeod Attack
    AddLine("e2e4 e7e5 c2c3");

    // King's Pawn Game: MacLeod Attack, Lasa Gambit
    AddLine("e2e4 e7e5 c2c3 f7f5");

    // King's Pawn Game: MacLeod Attack, Norwalde Gambit
    AddLine("e2e4 e7e5 c2c3 d7d5 d1h5 f8d6");

    // King's Pawn Game: Mengarini's Opening
    AddLine("e2e4 e7e5 a2a3");

    // King's Pawn Game: Napoleon Attack
    AddLine("e2e4 e7e5 d1f3");

    // King's Pawn Game: Philidor Gambit
    AddLine("e2e4 e7e5 d2d4 d7d6 d4e5 c8d7");

    // King's Pawn Game: Tortoise Opening
    AddLine("e2e4 e7e5 f1d3");

    // King's Pawn Game: Wayward Queen Attack
    AddLine("e2e4 e7e5 d1h5");

    // King's Pawn Game: Wayward Queen Attack, Kiddie Countergambit
    AddLine("e2e4 e7e5 d1h5 g8f6");

    // King's Pawn Game: Wayward Queen Attack, Mellon Gambit
    AddLine("e2e4 e7e5 d1h5 b8c6 f1c4 g8h6 d2d3 g7g6 h5f3 f7f6 g1e2 d7d5");

    // King's Pawn Game: Weber Gambit
    AddLine("e2e4 e7e5 d2d3 d7d5 e4d5 c7c6 d5c6 b8c6");

    // King's Pawn Opening
    AddLine("e2e4 e7e5 b2b3");

    // King's Pawn Opening: Speers
    AddLine("e2e4 e7e5 d1g4 g8f6 g4f5");

    // King's Pawn Opening: Van Hooydoon Gambit
    AddLine("e2e4 e7e5 d1e2 b8c6 c2c3 g8f6 g1f3 f8c5 d2d4 e5d4 c3d4 c6d4");

    // Portuguese Opening
    AddLine("e2e4 e7e5 f1b5");

    // Portuguese Opening: Miguel Gambit
    AddLine("e2e4 e7e5 f1b5 f8c5 b2b4");

    // Portuguese Opening: Portuguese Gambit
    AddLine("e2e4 e7e5 f1b5 g8f6 d2d4");

    // Center Game
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4");

    // Center Game Accepted
    AddLine("e2e4 e7e5 d2d4 e5d4");

    // Center Game: Halasz-McDonnell Gambit
    AddLine("e2e4 e7e5 d2d4 e5d4 f2f4");

    // Center Game: Halasz-McDonnell Gambit, Crocodile Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 f2f4 f8c5 g1f3 b8c6 c2c3");

    // Center Game: Kieseritzky Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 g1f3");

    // Center Game: Kieseritzky Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 g1f3 c7c5");

    // Center Game: Kieseritzky Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 g1f3 c7c5 f1c4");

    // Center Game: Lanc-Arnold Gambit
    AddLine("e2e4 e7e5 d2d4 e5d4 g1f3 f8c5 c2c3");

    // Center Game: Lanc-Arnold Gambit, Schippler Gambit
    AddLine("e2e4 e7e5 d2d4 e5d4 g1f3 f8c5 c2c3 d4c3 f1c4");

    // Center Game: Ross Gambit
    AddLine("e2e4 e7e5 d2d4 e5d4 f1d3");

    // Center Game: von der Lasa Gambit
    AddLine("e2e4 e7e5 d2d4 e5d4 f1c4");

    // Danish Gambit
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3");

    // Danish Gambit Accepted
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3 d4c3");

    // Danish Gambit Accepted: Chigorin Defense
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3 d4c3 f1c4 c3b2 c1b2 d8e7");

    // Danish Gambit Accepted: Classical Defense
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3 d4c3 f1c4 c3b2 c1b2 g8f6");

    // Danish Gambit Accepted: Copenhagen Defense
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3 d4c3 f1c4 c3b2 c1b2 f8b4");

    // Danish Gambit Accepted: Schlechter Defense
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3 d4c3 f1c4 c3b2 c1b2 d7d5");

    // Danish Gambit Accepted: Svenonius Defense
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3 g8e7");

    // Danish Gambit Declined: Sörensen Defense
    AddLine("e2e4 e7e5 d2d4 e5d4 c2c3 d7d5");

    // Center Game: Berger Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4 b8c6 d4e3 g8f6");

    // Center Game: Charousek Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4 b8c6 d4e3 f8b4 c2c3 b4e7");

    // Center Game: Hall Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4 b8c6 d4c4");

    // Center Game: Kupreichik Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4 b8c6 d4e3 g8f6 b1c3 f8b4 c1d2 e8g8 e1c1 f8e8 f1c4 d7d6 g1h3");

    // Center Game: Normal Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4 b8c6");

    // Center Game: Paulsen Attack Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4 b8c6 d4e3");

    // Center Game: l'Hermet Variation
    AddLine("e2e4 e7e5 d2d4 e5d4 d1d4 b8c6 d4e3 f7f5");

    // Bishop's Opening
    AddLine("e2e4 e7e5 f1c4");

    // Bishop's Opening: Anderssen Gambit
    AddLine("e2e4 e7e5 f1c4 b7b5 c4b5 c7c6");

    // Bishop's Opening: Boi Variation
    AddLine("e2e4 e7e5 f1c4 f8c5");

    // Bishop's Opening: Calabrese Countergambit
    AddLine("e2e4 e7e5 f1c4 f7f5");

    // Bishop's Opening: Calabrese Countergambit, Jaenisch Variation
    AddLine("e2e4 e7e5 f1c4 f7f5 d2d3");

    // Bishop's Opening: Four Pawns Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 b2b4 c5b4 f2f4 e5f4 g1f3 b4e7 d2d4 e7h4 g2g3 f4g3 e1g1 g3h2 g1h1");

    // Bishop's Opening: Khan Gambit
    AddLine("e2e4 e7e5 f1c4 d7d5");

    // Bishop's Opening: Lewis Countergambit
    AddLine("e2e4 e7e5 f1c4 f8c5 c2c3 d7d5");

    // Bishop's Opening: Lewis Countergambit
    AddLine("e2e4 e7e5 f1c4 f8c5 c2c3 d7d5 c4d5 g8f6");

    // Bishop's Opening: Lewis Countergambit, Walker Variation
    AddLine("e2e4 e7e5 f1c4 f8c5 c2c3 d7d5 c4d5 g8f6 d2d4");

    // Bishop's Opening: Lewis Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 d2d4");

    // Bishop's Opening: Lisitsyn Variation
    AddLine("e2e4 e7e5 f1c4 c7c6 d2d4 d7d5 e4d5 c6d5 c4b5 c8d7 b5d7 b8d7 d4e5 d7e5 g1e2");

    // Bishop's Opening: Lopez Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 d1e2 b8c6 c2c3 g8f6 f2f4");

    // Bishop's Opening: Lopez Variation
    AddLine("e2e4 e7e5 f1c4 f8c5 d1e2");

    // Bishop's Opening: Lopez Variation, Lopez Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 d1e2 g8f6 f2f4");

    // Bishop's Opening: McDonnell Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 b2b4");

    // Bishop's Opening: McDonnell Gambit, La Bourdonnais-Denker Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 b2b4 c5b4 c2c3");

    // Bishop's Opening: McDonnell Gambit, McDonnell Double Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 b2b4 c5b4 f2f4");

    // Bishop's Opening: Philidor Counterattack
    AddLine("e2e4 e7e5 f1c4 c7c6");

    // Bishop's Opening: Philidor Variation
    AddLine("e2e4 e7e5 f1c4 f8c5 c2c3");

    // Bishop's Opening: Pratt Variation
    AddLine("e2e4 e7e5 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 e4e5 d7d5 e5f6 d5c4 d1h5 e8g8");

    // Bishop's Opening: Stein Gambit
    AddLine("e2e4 e7e5 f1c4 f8c5 f2f4");

    // Bishop's Opening: Thorold Gambit
    AddLine("e2e4 e7e5 f1c4 b7b5 c4b5 f7f5");

    // Bishop's Opening: del Rio Variation
    AddLine("e2e4 e7e5 f1c4 f8c5 c2c3 d8g5");

    // Bishop's Opening: Berlin Defense
    AddLine("e2e4 e7e5 f1c4 g8f6");

    // Bishop's Opening: Berlin Defense, Greco Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 f2f4");

    // Bishop's Opening: Kitchener Folly
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d3 f8e7 g1f3 e8g8");

    // Bishop's Opening: Krejcik Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 f2f3 f8c5 g1e2 b8c6 b2b4");

    // Bishop's Opening: Pachman Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 g1e2 f6e4 e2c3");

    // Bishop's Opening: Paulsen Defense
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d3 c7c6");

    // Bishop's Opening: Ponziani Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d4");

    // Bishop's Opening: Urusov Gambit, Panov Variation
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d4 e5d4 g1f3 d7d5 e4d5 f8b4 c2c3 d8e7");

    // Bishop's Opening: Vienna Hybrid
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d3 b8c6 b1c3");

    // Bishop's Opening: Warsaw Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d4 e5d4 c2c3");

    // Vienna Gambit, with Max Lange Defense
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4");

    // Vienna Gambit, with Max Lange Defense: Cunningham Defense
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 f8e7");

    // Vienna Gambit, with Max Lange Defense: Hamppe-Allgaier Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5");

    // Vienna Gambit, with Max Lange Defense: Hamppe-Allgaier Gambit, Alapin Variation
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 d7d6");

    // Vienna Gambit, with Max Lange Defense: Hamppe-Allgaier Gambit, Thorold Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 b8c6 b1c3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7 e8f7 d2d4");

    // Vienna Gambit, with Max Lange Defense: Hamppe-Muzio Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3");

    // Vienna Gambit, with Max Lange Defense: Knight Variation
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3");

    // Vienna Gambit, with Max Lange Defense: Pierce Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 g7g5 d2d4");

    // Vienna Gambit, with Max Lange Defense: Quelle Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 f8c5 f4e5 d7d6");

    // Vienna Gambit, with Max Lange Defense: Steinitz Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 d2d4");

    // Vienna Gambit, with Max Lange Defense: Steinitz Gambit, Fraser-Minckwitz Defense
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 d2d4 d8h4 e1e2 b7b6");

    // Vienna Gambit, with Max Lange Defense: Steinitz Gambit, Main Line
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 d2d4 d8h4 e1e2");

    // Vienna Gambit, with Max Lange Defense: Steinitz Gambit, Paulsen Defense
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 d2d4 d8h4 e1e2 d7d6");

    // Vienna Gambit, with Max Lange Defense: Steinitz Gambit, Sörensen Defense
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 d2d4 d8h4 e1e2 g7g5");

    // Vienna Gambit, with Max Lange Defense: Steinitz Gambit, Zukertort Defense
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 d2d4 d8h4 e1e2 d7d5");

    // Vienna Game
    AddLine("e2e4 e7e5 b1c3");

    // Vienna Game: Anderssen Defense
    AddLine("e2e4 e7e5 b1c3 f8c5");

    // Vienna Game: Fyfe Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 d2d4");

    // Vienna Game: Giraffe Attack
    AddLine("e2e4 e7e5 b1c3 f8c5 d1g4");

    // Vienna Game: Hamppe-Meitner Variation
    AddLine("e2e4 e7e5 b1c3 f8c5 c3a4");

    // Vienna Game: Hamppe-Muzio Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1");

    // Vienna Game: Hamppe-Muzio, Dubois Variation
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 c6e5 f3f4 d8f6");

    // Vienna Game: Max Lange Defense
    AddLine("e2e4 e7e5 b1c3 b8c6");

    // Vienna Game: Omaha Gambit
    AddLine("e2e4 e7e5 b1c3 d7d6 f2f4");

    // Vienna Game: Paulsen Variation
    AddLine("e2e4 e7e5 b1c3 b8c6 g2g3");

    // Vienna Game: Paulsen Variation
    AddLine("e2e4 e7e5 b1c3 b8c6 g2g3 g8f6 f1g2 f8c5 g1e2 d7d5");

    // Vienna Game: Paulsen Variation, Mariotti Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 g2g3 f8c5 f1g2 h7h5 g1f3 h5h4");

    // Vienna Game: Philidor Countergambit
    AddLine("e2e4 e7e5 b1c3 b8c6 d2d4 f7f5");

    // Vienna Game: Pierce Gambit, Rushmere Attack
    AddLine("e2e4 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3 g7g5 d2d4 g5g4 f1c4 g4f3 e1g1 d7d5 e4d5 c8g4 d5c6");

    // Vienna Game: Stanley Variation, Meitner-Mieses Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f1c4 f8c5 d1g4 d8f6 c3d5");

    // Vienna Game: Zhuravlev Countergambit
    AddLine("e2e4 e7e5 b1c3 f8b4 d1g4 g8f6");

    // Bishop's Opening: Horwitz Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 b1c3 b7b5");

    // Bishop's Opening: Vienna Hybrid, Spielmann Attack
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f8c5 d2d3");

    // Vienna Game: Falkbeer Variation
    AddLine("e2e4 e7e5 b1c3 g8f6");

    // Vienna Game: Mengarini Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 a2a3");

    // Vienna Game: Mieses Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 g2g3");

    // Vienna Game: Mieses Variation, Erben Gambit
    AddLine("e2e4 e7e5 b1c3 g8f6 g2g3 d7d5 e4d5 c7c6");

    // Vienna Game: Paulsen Variation, Pollock Gambit
    AddLine("e2e4 e7e5 b1c3 g8f6 g2g3 f8c5 f1g2 b8c6 g1e2 d7d5 e4d5");

    // Vienna Game: Stanley Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4");

    // Vienna Game: Stanley Variation, Eifel Gambit
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f8c5 g1e2 b7b5");

    // Vienna Game: Stanley Variation, Reversed Spanish
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f8b4");

    // Bishop's Opening: Boden-Kieseritzky Gambit
    AddLine("e2e4 e7e5 g1f3 g8f6 f1c4 f6e4 b1c3");

    // Bishop's Opening: Boden-Kieseritzky Gambit, Lichtenhein Defense
    AddLine("e2e4 e7e5 g1f3 g8f6 f1c4 f6e4 b1c3 d7d5");

    // Vienna Game: Adams' Gambit
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f6e4 d1h5 e4d6 c4b3 b8c6 d2d4");

    // Vienna Game: Frankenstein-Dracula Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f6e4");

    // Vienna Game: Stanley Variation, Alekhine Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f6e4 d1h5 e4d6 c4b3 f8e7 g1f3 b8c6 f3e5");

    // Vienna Game: Stanley Variation, Frankenstein-Dracula Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f6e4 d1h5 e4d6 c4b3 b8c6 c3b5 g7g6 h5f3 f7f5 f3d5 d8e7 b5c7 e8d8 c7a8 b7b6");

    // Vienna Game: Stanley Variation, Monster Declined
    AddLine("e2e4 e7e5 b1c3 g8f6 f1c4 f6e4 d1h5 e4d6 c4b3 f8e7");

    // Bishop's Opening: Vienna Hybrid, Hromádka Variation
    AddLine("e2e4 e7e5 b1c3 b8c6 f1c4 g8f6 d2d3 f8b4 g1e2");

    // Vienna Game: Stanley Variation, Bronstein Gambit
    AddLine("e2e4 e7e5 b1c3 b8c6 f1c4 g8f6 f2f4 f6e4 g1f3");

    // Vienna Game: Stanley Variation, Three Knights Variation
    AddLine("e2e4 e7e5 b1c3 b8c6 f1c4 g8f6");

    // Vienna Game: Heyde Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 d1f3 f7f5 d2d4");

    // Vienna Game: Vienna Gambit
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4");

    // Vienna Game: Vienna Gambit, Bardeleben Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 d1f3 f7f5");

    // Vienna Game: Vienna Gambit, Breyer Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 g1f3 f8e7");

    // Vienna Game: Vienna Gambit, Kaufmann Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 g1f3 c8g4 d1e2");

    // Vienna Game: Vienna Gambit, Main Line
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5");

    // Vienna Game: Vienna Gambit, Modern Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 d2d3");

    // Vienna Game: Vienna Gambit, Paulsen Attack
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 d1f3");

    // Vienna Game: Vienna Gambit, Steinitz Variation
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 d2d3");

    // Vienna Game: Vienna Gambit, Wurzburger Trap
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 f4e5 f6e4 d2d3 d8h4 g2g3 e4g3 g1f3 h4h5 c3d5");

    // King's Gambit
    AddLine("e2e4 e7e5 f2f4");

    // King's Gambit Declined: Classical Variation
    AddLine("e2e4 e7e5 f2f4 f8c5");

    // King's Gambit Declined: Classical Variation
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 c2c3");

    // King's Gambit Declined: Classical Variation, Euwe Attack
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 c2c3 c8g4 f4e5 d6e5 d1a4");

    // King's Gambit Declined: Classical Variation, Rotlewi Countergambit
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 b2b4");

    // King's Gambit Declined: Classical Variation, Rubinstein Countergambit
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 c2c3 f7f5");

    // King's Gambit Declined: Classical Variation, Walthoffen Attack
    AddLine("e2e4 e7e5 f2f4 f8c5 d1h5");

    // King's Gambit Declined: Classical, Hanham Variation
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 b1c3 b8d7");

    // King's Gambit Declined: Classical, Réti Variation
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 c2c3 f7f5 f4e5 d6e5 d2d4 e5d4 f1c4");

    // King's Gambit Declined: Classical, Soldatenkov Variation
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 d7d6 f4e5");

    // King's Gambit Declined: Classical, Svenonius Variation
    AddLine("e2e4 e7e5 f1c4 b8c6 b1c3 g8f6 d2d3 f8c5 f2f4 d7d6 g1f3 c8g4 h2h3 g4f3 d1f3 e5f4");

    // King's Gambit Declined: Hobbs-Zilbermints Gambit
    AddLine("e2e4 e7e5 f2f4 b8c6 g1f3 g7g5 f4g5 h7h6");

    // King's Gambit Declined: Keene Defense
    AddLine("e2e4 e7e5 f2f4 d8h4 g2g3 h4e7");

    // King's Gambit Declined: Keene's Defense
    AddLine("e2e4 e7e5 f2f4 d8h4");

    // King's Gambit Declined: Keene's Defense
    AddLine("e2e4 e7e5 f2f4 d8h4 g2g3");

    // King's Gambit Declined: Mafia Defense
    AddLine("e2e4 c7c5 f2f4 e7e5");

    // King's Gambit Declined: Miles Defense
    AddLine("e2e4 e7e5 f2f4 b8c6 g1f3 f7f5");

    // King's Gambit Declined: Norwalde Variation
    AddLine("e2e4 e7e5 f2f4 d8f6");

    // King's Gambit Declined: Norwalde Variation, Bücker Gambit
    AddLine("e2e4 e7e5 f2f4 d8f6 b1c3 f6f4 g1f3 f8b4 f1c4");

    // King's Gambit Declined: Norwalde Variation, Schubert Variation
    AddLine("e2e4 e7e5 f2f4 d8f6 b1c3 f6f4 d2d4");

    // King's Gambit Declined: Panteldakis Countergambit
    AddLine("e2e4 e7e5 f2f4 f7f5");

    // King's Gambit Declined: Panteldakis Countergambit, Greco Variation
    AddLine("e2e4 e7e5 f2f4 f7f5 e4f5 d8h4");

    // King's Gambit Declined: Panteldakis Countergambit, Pawn Sacrifice Line
    AddLine("e2e4 e7e5 f2f4 f7f5 e4f5 e5f4 d1h5 g7g6 f5g6 d8e7 e1d1");

    // King's Gambit Declined: Panteldakis Countergambit, Schiller's Defense
    AddLine("e2e4 e7e5 f2f4 f7f5 e4f5 f8c5");

    // King's Gambit Declined: Panteldakis Countergambit, Shirazi Line
    AddLine("e2e4 e7e5 f2f4 f7f5 e4f5 e5f4 d1h5 e8e7");

    // King's Gambit Declined: Panteldakis Countergambit, Symmetrical Variation
    AddLine("e2e4 e7e5 f2f4 f7f5 e4f5 e5f4 g1f3 d7d5 d2d4 f8d6 f1d3");

    // King's Gambit Declined: Petrov's Defense
    AddLine("e2e4 e7e5 f2f4 g8f6");

    // King's Gambit Declined: Queen's Knight Defense
    AddLine("e2e4 e7e5 f2f4 b8c6");

    // King's Gambit Declined: Senechaud Countergambit
    AddLine("e2e4 e7e5 f2f4 f8c5 g1f3 g7g5");

    // King's Gambit Declined: Soller-Zilbermints Gambit
    AddLine("e2e4 e7e5 f2f4 f7f6 f4e5 b8c6");

    // King's Gambit Declined: Zilbermints Double Countergambit
    AddLine("e2e4 e7e5 f2f4 g7g5");

    // King's Gambit Declined: Zilbermints Double Gambit
    AddLine("e2e4 e7e5 f2f4 b8c6 g1f3 g7g5");

    // King's Gambit Declined: Falkbeer Countergambit
    AddLine("e2e4 e7e5 f2f4 d7d5");

    // King's Gambit Declined: Falkbeer Countergambit Accepted
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5");

    // King's Gambit Declined: Falkbeer Countergambit, Anderssen Attack
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 f1b5");

    // King's Gambit Declined: Falkbeer Countergambit, Blackburne Attack
    AddLine("e2e4 e7e5 f2f4 d7d5 g1f3");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Gambit
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Gambit, Morphy Defense
    AddLine("e2e4 e7e5 b1c3 g8f6 f2f4 d7d5 e4d5 e5e4 d2d3 f8b4 c1d2 e4e3");

    // King's Gambit Declined: Falkbeer Countergambit, Hinrichsen Gambit
    AddLine("e2e4 e7e5 f2f4 d7d5 d2d4");

    // King's Gambit Declined: Falkbeer Countergambit, Miles Gambit
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 f8c5");

    // King's Gambit Declined: Falkbeer Countergambit, Milner-Barry Variation
    AddLine("e2e4 e7e5 f2f4 d7d5 b1c3");

    // King's Gambit Declined: Falkbeer Countergambit, Modern Transfer
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5f4");

    // King's Gambit Declined: Falkbeer Countergambit, Nimzowitsch-Marshall Countergambit
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 c7c6");

    // King's Gambit Declined: Falkbeer Countergambit, Pickler Gambit
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 c7c6 d5c6 f8c5");

    // King's Gambit Declined: Falkbeer Countergambit, Rubinstein Variation
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 b1c3 g8f6 d1e2");

    // King's Gambit Declined: Falkbeer Countergambit, Staunton Line
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4");

    // Van Geet Opening: Grünfeld Defense, Steiner Gambit
    AddLine("e2e4 e7e5 f2f4 d7d5 b1c3 d5e4 c3e4");

    // King's Gambit Declined: Falkbeer Countergambit, Alapin Variation
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 d3e4 f6e4 g1f3 f8c5 d1e2 c5f2 e1d1 d8d5 f3d2");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Gambit
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 d3e4 f6e4 d1e2");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Gambit Accepted
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 d3e4");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Gambit, Keres Variation
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 b1d2");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Gambit, Main Line
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 d3e4 f6e4 g1f3 f8c5 d1e2 c8f5");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Gambit, Old Line
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 d1e2");

    // King's Gambit Declined: Falkbeer Countergambit, Charousek Variation
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 d3e4 f6e4 d1e2 d8d5 b1d2 f7f5 g2g4");

    // King's Gambit Declined: Falkbeer Countergambit, Tarrasch Variation
    AddLine("e2e4 e7e5 f2f4 d7d5 e4d5 e5e4 d2d3 g8f6 d3e4 f6e4 g1f3 f8c5 d1e2 c8f5 g2g4 e8g8");

    // King's Gambit Accepted
    AddLine("e2e4 e7e5 f2f4 e5f4");

    // King's Gambit Accepted: Basman Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 d1e2");

    // King's Gambit Accepted: Bishop's Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4");

    // King's Gambit Accepted: Bishop's Gambit, Anderssen Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 g7g5");

    // King's Gambit Accepted: Bishop's Gambit, Anderssen Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d7d5 c4d5 c7c6");

    // King's Gambit Accepted: Bishop's Gambit, Bledow Countergambit
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d7d5 c4d5 g8f6");

    // King's Gambit Accepted: Bishop's Gambit, Bledow Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d7d5");

    // King's Gambit Accepted: Bishop's Gambit, Boden Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 b8c6");

    // King's Gambit Accepted: Bishop's Gambit, Bogoljubow Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 g8f6 b1c3 c7c6");

    // King's Gambit Accepted: Bishop's Gambit, Bogoljubow Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 g8f6 b1c3");

    // King's Gambit Accepted: Bishop's Gambit, Boren-Svenonius Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d7d5 c4d5 d8h4 e1f1 f8d6");

    // King's Gambit Accepted: Bishop's Gambit, Bryan Countergambit
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 b7b5");

    // King's Gambit Accepted: Bishop's Gambit, Chigorin's Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 d7d5 c4d5 g7g5 g2g3");

    // King's Gambit Accepted: Bishop's Gambit, Classical Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g8e7 b1c3 g7g5 d2d4 f8g7");

    // King's Gambit Accepted: Bishop's Gambit, Classical Defense, Cozio Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g7g5 d1f3");

    // King's Gambit Accepted: Bishop's Gambit, Cozio Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 g8f6");

    // King's Gambit Accepted: Bishop's Gambit, Cozio Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 d7d6");

    // King's Gambit Accepted: Bishop's Gambit, First Jaenisch Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g8f6");

    // King's Gambit Accepted: Bishop's Gambit, Fraser Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g7g5 b1c3 f8g7 g2g3 f4g3 d1f3");

    // King's Gambit Accepted: Bishop's Gambit, Gianutio Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 f7f5");

    // King's Gambit Accepted: Bishop's Gambit, Greco Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 f8c5");

    // King's Gambit Accepted: Bishop's Gambit, Grimm Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g7g5 b1c3 f8g7 d2d4 d7d6 e4e5");

    // King's Gambit Accepted: Bishop's Gambit, Kieseritzky Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 b7b5");

    // King's Gambit Accepted: Bishop's Gambit, Lopez Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 c7c6");

    // King's Gambit Accepted: Bishop's Gambit, Lopez Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g7g5");

    // King's Gambit Accepted: Bishop's Gambit, Maurian Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 b8c6");

    // King's Gambit Accepted: Bishop's Gambit, McDonnell Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g7g5 b1c3 f8g7 d2d4 g8e7 g2g3");

    // King's Gambit Accepted: Bishop's Gambit, McDonnell Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 d8h4 e1f1 g7g5 b1c3 f8g7 g2g3");

    // King's Gambit Accepted: Bishop's Gambit, Paulsen Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 g8f6 b1c3 f8b4 e4e5");

    // King's Gambit Accepted: Bishop's Gambit, Steinitz Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 g8e7");

    // King's Gambit Accepted: Breyer Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 d1f3");

    // King's Gambit Accepted: Carrera Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 d1h5");

    // King's Gambit Accepted: Dodo Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 d1g4");

    // King's Gambit Accepted: Eisenberg Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1h3");

    // King's Gambit Accepted: Gaga Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g2g3");

    // King's Gambit Accepted: Lopez-Gianutio Countergambit, Hein Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 f1c4 f7f5 d1e2 d8h4 e1d1 f5e4 b1c3 e8d8");

    // King's Gambit Accepted: Mason-Keres Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 b1c3");

    // King's Gambit Accepted: Orsini Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 b2b3");

    // King's Gambit Accepted: Paris Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1e2");

    // King's Gambit Accepted: Schurig Gambit, with Bb5
    AddLine("e2e4 e7e5 f2f4 e5f4 f1b5");

    // King's Gambit Accepted: Schurig Gambit, with Bd3
    AddLine("e2e4 e7e5 f2f4 e5f4 f1d3");

    // King's Gambit Accepted: Stamma Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 h2h4");

    // King's Gambit Accepted: Tartakower Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 f1e2");

    // King's Gambit Accepted: Tartakower Gambit, Weiss Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 f1e2 f7f5 e4f5 d7d6");

    // King's Gambit Accepted: Tumbleweed
    AddLine("e2e4 e7e5 f2f4 e5f4 e1f2");

    // King's Gambit Accepted: Villemson Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 d2d4");

    // King's Gambit Accepted: Becker Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 h7h6");

    // King's Gambit Accepted: Bonsch-Osmolovsky Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g8e7");

    // King's Gambit Accepted: Fischer Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d6");

    // King's Gambit Accepted: Fischer Defense, Schulder Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d6 b2b4");

    // King's Gambit Accepted: Fischer Defense, Spanish Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d6 d2d4 g8f6 f1d3");

    // King's Gambit Accepted: Gianutio Countergambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 f7f5");

    // King's Gambit Accepted: Greco Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d6 f1c4 h7h6 d2d4 g7g5 h2h4 f8g7");

    // King's Gambit Accepted: King's Knight's Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5");

    // King's Gambit Accepted: King's Knight's Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3");

    // King's Gambit Accepted: MacLeod Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 b8c6");

    // King's Gambit Accepted: Schallopp Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g8f6");

    // King's Gambit Accepted: Schallopp Defense, Tashkent Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g8f6 e4e5 f6h5 g2g4");

    // King's Gambit Accepted: Wagenbach Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 h7h5");

    // King's Gambit Accepted: Cunningham Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 f8e7");

    // King's Gambit Accepted: Cunningham Defense, Bertin Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 f8e7 f1c4 e7h4 g2g3");

    // King's Gambit Accepted: Cunningham Defense, Bertin Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 f8e7 f1c4 e7h4 g2g3 f4g3 e1g1 g3h2 g1h1");

    // King's Gambit Accepted: Cunningham Defense, McCormick Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 f8e7 f1c4 g8f6");

    // King's Gambit Accepted: Abbazia Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d5 e4d5 g8f6");

    // King's Gambit Accepted: Abbazia Defense, Main Line
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d5 e4d5 g8f6 f1b5 c7c6 d5c6 b7c6 b5c4 f6d5");

    // King's Gambit Accepted: Modern Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d5");

    // King's Gambit Accepted: Modern Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 d7d5 e4d5");

    // King's Gambit Accepted: Australian Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 h2h4");

    // King's Gambit Accepted: Blachly Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 b8c6 f1c4 g7g5");

    // King's Gambit Accepted: Double Muzio Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 d8f6 e4e5 f6e5 c4f7");

    // King's Gambit Accepted: Double Muzio Gambit, Baldwin Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 d8f6 b1c3 f6d4 g1h1 d4c4 c3d5");

    // King's Gambit Accepted: Double Muzio Gambit, Bello Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 d8f6 b1c3");

    // King's Gambit Accepted: Double Muzio Gambit, Paulsen Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 d8f6 e4e5 f6e5 d2d3 f8h6 b1c3 g8e7 c1d2 b8c6 a1e1");

    // King's Gambit Accepted: Double Muzio Gambit, Young Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 d8f6 c4f7 e8f7 d2d4 f6d4 c1e3 d4f6 b1c3 f4e3");

    // King's Gambit Accepted: Ghulam-Kassim Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 d2d4");

    // King's Gambit Accepted: Ghulam-Kassim Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 d2d4 g4f3 d1f3");

    // King's Gambit Accepted: King's Knight's Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4");

    // King's Gambit Accepted: Kotov Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 d2d4 g4f3 c1f4");

    // King's Gambit Accepted: Lolli Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 c4f7");

    // King's Gambit Accepted: Lolli Gambit, Young Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 c4f7 e8f7 e1g1 g4f3 d1f3 d8f6 d2d4 f6d4 c1e3 d4f6 b1c3");

    // King's Gambit Accepted: McDonnell Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 b1c3");

    // King's Gambit Accepted: Middleton Countergambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 d7d6 e1g1 c8g4 h2h3 h7h5 h3g4 h5g4");

    // King's Gambit Accepted: Muzio Gambit Accepted, From's Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 d8e7");

    // King's Gambit Accepted: Muzio Gambit, Brentano Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 d7d5");

    // King's Gambit Accepted: Muzio Gambit, Holloway Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 b8c6");

    // King's Gambit Accepted: Muzio Gambit, Kling and Horwitz Counterattack
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 d8e7");

    // King's Gambit Accepted: Muzio Gambit, Sarratt Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1 g4f3 d1f3 d8f6");

    // King's Gambit Accepted: Muzio Gambit, Wild Muzio Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 e1g1");

    // King's Gambit Accepted: Quaade Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 b1c3");

    // King's Gambit Accepted: Rosentreter Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 d2d4");

    // King's Gambit Accepted: Rosentreter Gambit, Bird Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 d2d4 g5g4 f3e5 d8h4 g2g3");

    // King's Gambit Accepted: Rosentreter Gambit, Sörensen Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 d2d4 g5g4 b1c3");

    // King's Gambit Accepted: Rosentreter Gambit, Testa Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 d2d4 g5g4 c1f4");

    // King's Gambit Accepted: Salvio Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 f3e5");

    // King's Gambit Accepted: Salvio Gambit, Anderssen Counterattack
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 f3e5 d8h4 e1f1 g8h6 d2d4 d7d6");

    // King's Gambit Accepted: Salvio Gambit, Cochrane Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 f3e5 d8h4 e1f1 f4f3");

    // King's Gambit Accepted: Salvio Gambit, Santa Maria Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 f3e5 d8h4 e1f1 g8f6");

    // King's Gambit Accepted: Salvio Gambit, Silberschmidt Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 f3e5 d8h4 e1f1 g8h6");

    // King's Gambit Accepted: Salvio Gambit, Viennese Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 f3e5 d8h4 e1f1 b8c6");

    // King's Gambit Accepted: Silberschmidt Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 g5g4 f3e5 d8h4 e1f1 g8h6 d2d4 f4f3");

    // King's Gambit Accepted: Sörensen Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 d2d4 g5g4 f3e5");

    // King's Gambit Accepted: Greco Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 f8g7 h2h4 h7h6 d2d4 d7d6 b1c3 c7c6 h4g5 h6g5 h1h8 g7h8 f3e5");

    // King's Gambit Accepted: Hanstein Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 f8g7 e1g1");

    // King's Gambit Accepted: Mayet Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 f8g7 d2d4 d7d6 c2c3");

    // King's Gambit Accepted: Philidor Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 f8g7 h2h4");

    // King's Gambit Accepted: Philidor Gambit, Schultz Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 h7h6 f1c4 d7d6 d2d4 g7g5 h2h4 f8g7 d1d3");

    // King's Gambit Accepted: Traditional Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 f1c4 f8g7");

    // King's Gambit Accepted: Allgaier Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5");

    // King's Gambit Accepted: Allgaier Gambit, Thorold Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7 e8f7 d2d4");

    // King's Gambit Accepted: Allgaier Gambit, Urusov Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7 e8f7 f1c4");

    // King's Gambit Accepted: Allgaier, Blackburne Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7 e8f7 b1c3");

    // King's Gambit Accepted: Allgaier, Cook Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7 e8f7 d2d4 d7d5 c1f4 d5e4 f1c4 f7g7 f4e5");

    // King's Gambit Accepted: Allgaier, Horny Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7 e8f7 d1g4 g8f6 g4f4 f8d6");

    // King's Gambit Accepted: Allgaier, Schlechter Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 g8f6");

    // King's Gambit Accepted: Allgaier, Urusov Attack
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7 e8f7 f1c4 d7d5 c4d5 f7g7 d2d4");

    // King's Gambit Accepted: Kieseritzky Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5");

    // King's Gambit Accepted: Kieseritzky Gambit, Anderssen Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6 f1c4 d7d5 e4d5 f8d6");

    // King's Gambit Accepted: Kieseritzky Gambit, Anderssen-Cordel Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6 f1c4 d7d5 e4d5 f8d6 d2d4 f6h5 c1f4 h5f4");

    // King's Gambit Accepted: Kieseritzky Gambit, Berlin Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6");

    // King's Gambit Accepted: Kieseritzky Gambit, Berlin Defense, Rubinstein Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6 d2d4");

    // King's Gambit Accepted: Kieseritzky Gambit, Berlin Defense, de Riviere Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6 e5g4 d7d5");

    // King's Gambit Accepted: Kieseritzky Gambit, Brentano Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 d7d5");

    // King's Gambit Accepted: Kieseritzky Gambit, Brentano Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 d7d5 d2d4 g8f6 c1f4");

    // King's Gambit Accepted: Kieseritzky Gambit, Brentano Defense, Caro Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 d7d5 d2d4 g8f6 c1f4 f6e4 b1d2");

    // King's Gambit Accepted: Kieseritzky Gambit, Cotter Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3g5 h7h6 g5f7");

    // King's Gambit Accepted: Kieseritzky Gambit, Kolisch Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 d7d6");

    // King's Gambit Accepted: Kieseritzky Gambit, Long Whip
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 h7h5");

    // King's Gambit Accepted: Kieseritzky Gambit, Neumann Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 b8c6");

    // King's Gambit Accepted: Kieseritzky Gambit, Paulsen Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 f8g7");

    // King's Gambit Accepted: Kieseritzky Gambit, Paulsen Defense Deferred
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6 f1c4 d7d5 e4d5 f8g7");

    // King's Gambit Accepted: Kieseritzky Gambit, Rice Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6 f1c4 d7d5 e4d5 f8d6 e1g1 d6e5");

    // King's Gambit Accepted: Kieseritzky Gambit, Rosenthal Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 d8e7");

    // King's Gambit Accepted: Kieseritzky, Long Whip Defense, Jaenisch Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 h7h5 f1c4 h8h7 d2d4 f8h6 b1c3");

    // King's Gambit Accepted: Kieseritzky, Polerio Defense
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 f8e7");

    // King's Gambit Accepted: Kieseritzky, Rice Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 g8f6 f1c4 d7d5 e4d5 f8d6 e1g1");

    // King's Gambit Accepted: Kieseritzky, Salvio Defense, Cozio Variation
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4 g5g4 f3e5 d8e7 d2d4 f7f5 f1c4");

    // King's Gambit Accepted: King's Knight's Gambit
    AddLine("e2e4 e7e5 f2f4 e5f4 g1f3 g7g5 h2h4");

    // Elephant Gambit
    AddLine("e2e4 e7e5 g1f3 d7d5");

    // Elephant Gambit: Maróczy Gambit
    AddLine("e2e4 e7e5 g1f3 d7d5 e4d5 f8d6");

    // Elephant Gambit: Paulsen Countergambit
    AddLine("e2e4 e7e5 g1f3 d7d5 e4d5 e5e4");

    // Elephant Gambit: Wasp Variation
    AddLine("e2e4 e7e5 g1f3 d7d5 f3e5 d5e4 f1c4 d8g5");

    // Gunderam Defense
    AddLine("e2e4 e7e5 g1f3 d8e7");

    // King's Knight Opening
    AddLine("e2e4 e7e5 g1f3");

    // King's Pawn Game: Busch-Gass Gambit
    AddLine("e2e4 e7e5 g1f3 f8c5");

    // King's Pawn Game: Busch-Gass Gambit, Chiodini Gambit
    AddLine("e2e4 e7e5 g1f3 f8c5 f3e5 b8c6");

    // King's Pawn Game: Damiano Defense
    AddLine("e2e4 e7e5 g1f3 f7f6");

    // King's Pawn Game: Damiano Defense, Damiano Gambit
    AddLine("e2e4 e7e5 g1f3 f7f6 f3e5 f6e5 d1h5 g7g6 h5e5 d8e7 e5h8");

    // King's Pawn Game: Damiano Defense, Damiano Gambit, Chigorin Gambit
    AddLine("e2e4 e7e5 g1f3 f7f6 f3e5 d8e7 e5f3 d7d5");

    // King's Pawn Game: Gunderam Defense, Gunderam Gambit
    AddLine("e2e4 e7e5 g1f3 d8e7 f1c4 f7f5");

    // King's Pawn Game: Gunderam Gambit
    AddLine("e2e4 e7e5 g1f3 c7c6");

    // King's Pawn Game: La Bourdonnais Gambit
    AddLine("e2e4 e7e5 g1f3 d8f6 f1c4 f6g6 e1g1");

    // King's Pawn Game: McConnell Defense
    AddLine("e2e4 e7e5 g1f3 d8f6");

    // Latvian Gambit
    AddLine("e2e4 e7e5 g1f3 f7f5");

    // Latvian Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 f7f5 e4f5");

    // Latvian Gambit Accepted: Bilguer Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 d2d4 d7d6 e5c4");

    // Latvian Gambit Accepted: Bronstein Attack
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 d2d4 d7d6 e5c4 f5e4 f1e2");

    // Latvian Gambit Accepted: Bronstein Gambit
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 d2d4 d7d6 e5c4 f5e4 d1h5 g7g6 h5e2");

    // Latvian Gambit Accepted: Foltys Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 e5c4 f5e4 d2d3");

    // Latvian Gambit Accepted: Foltys-Leonhardt Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 e5c4");

    // Latvian Gambit Accepted: Leonhardt Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 e5c4 f5e4 b1c3");

    // Latvian Gambit Accepted: Main Line
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 d2d4");

    // Latvian Gambit Accepted: Nimzowitsch Attack
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8f6 d2d4 d7d6 e5c4 f5e4 c4e3");

    // Latvian Gambit: Behting Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f1c4 f5e4 f3e5 d8g5 e5f7 g5g2 h1f1 d7d5 f7h8 g8f6");

    // Latvian Gambit: Corkscrew Countergambit
    AddLine("e2e4 e7e5 g1f3 f7f5 f1c4 f5e4 f3e5 g8f6");

    // Latvian Gambit: Corkscrew Gambit
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 g8f6 f1c4 f5e4 e5f7 d8e7 f7h8 d7d5");

    // Latvian Gambit: Diepstraten Countergambit
    AddLine("e2e4 e7e5 g1f3 f7f5 c2c4");

    // Latvian Gambit: Fraser Defense
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 b8c6");

    // Latvian Gambit: Greco Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f3e5 d8e7");

    // Latvian Gambit: Lobster Gambit
    AddLine("e2e4 e7e5 g1f3 f7f5 g2g4");

    // Latvian Gambit: Mason Countergambit
    AddLine("e2e4 e7e5 g1f3 f7f5 d2d4");

    // Latvian Gambit: Mayet Attack
    AddLine("e2e4 e7e5 g1f3 f7f5 f1c4");

    // Latvian Gambit: Mayet Attack, Morgado Defense
    AddLine("e2e4 e7e5 g1f3 f7f5 f1c4 g8f6");

    // Latvian Gambit: Mayet Attack, Poisoned Pawn Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f1c4 f5e4 f3e5 d8g5 d2d4 g5g2");

    // Latvian Gambit: Mayet Attack, Polerio-Svedenborg Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 f1c4 f5e4 f3e5 d7d5");

    // Latvian Gambit: Mayet Attack, Strautins Gambit
    AddLine("e2e4 e7e5 g1f3 f7f5 f1c4 b7b5");

    // Latvian Gambit: Mlotkowski Variation
    AddLine("e2e4 e7e5 g1f3 f7f5 b1c3");

    // Latvian Gambit: Senechaud Gambit
    AddLine("e2e4 e7e5 g1f3 f7f5 b2b4");

    // Philidor Defense
    AddLine("e2e4 e7e5 g1f3 d7d6");

    // Philidor Defense
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4");

    // Philidor Defense
    AddLine("e2e4 e7e5 g1f3 d7d6 f1c4");

    // Philidor Defense
    AddLine("e2e4 e7e5 g1f3 d7d6 f1c4 f8e7");

    // Philidor Defense: Albin-Blackburne Gambit
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 c8g4 d4e5 b8d7");

    // Philidor Defense: Berger Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 f3d4 g8f6 b1c3 f8e7 f1e2 e8g8 e1g1 c7c5 d4f3 b8c6 c1g5 c8e6 f1e1");

    // Philidor Defense: Bird Gambit
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 c2c3");

    // Philidor Defense: Boden Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 d1d4 c8d7");

    // Philidor Defense: Exchange Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4");

    // Philidor Defense: Exchange Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 f3d4");

    // Philidor Defense: Exchange Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 f3d4 g8f6");

    // Philidor Defense: Hanham Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7");

    // Philidor Defense: Hanham Variation, Delmar Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7 f1c4 c7c6 c2c3");

    // Philidor Defense: Hanham Variation, Krause Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7 f1c4 c7c6 e1g1");

    // Philidor Defense: Hanham Variation, Schlechter Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7 f1c4 c7c6 b1c3");

    // Philidor Defense: Hanham Variation, Sharp Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7 f1c4 d7b6");

    // Philidor Defense: Hanham Variation, Steiner Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7 f1c4 c7c6 e1g1 f8e7 d4e5");

    // Philidor Defense: Hanham, Kmoch Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7 f1c4 c7c6 f3g5");

    // Philidor Defense: Larsen Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 f3d4 g7g6");

    // Philidor Defense: Lion Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 b1c3 b8d7");

    // Philidor Defense: Lion Variation, Bishop Sacrifice
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 b1c3 b8d7 f1c4 f8e7 c4f7");

    // Philidor Defense: Lion Variation, Delayed Bishop Sacrifice
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 b8d7 g1f3 e7e5 f1c4 f8e7 d4e5 d6e5 c4f7");

    // Philidor Defense: Lion Variation, Forcing Line
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 b1c3 b8d7 f1c4 f8e7 f3g5 e8g8 c4f7 f8f7 g5e6");

    // Philidor Defense: Lion Variation, Lion's Claw, with Bc4 and h6
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 b1c3 b8d7 f1c4 f8e7 e1g1 h7h6");

    // Philidor Defense: Lion Variation, Lion's Claw, with Be2 and c6
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 b1c3 b8d7 f1e2 f8e7 e1g1 c7c6");

    // Philidor Defense: Lion Variation, Shirov Gambit
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 b8d7 b1c3 g8f6 g2g4");

    // Philidor Defense: Lion Variation, Sozin Variation
    AddLine("e2e4 d7d6 d2d4 g8f6 b1c3 e7e5 g1f3 b8d7 f1c4 f8e7 e1g1 e8g8 d1e2 c7c6 a2a4 e5d4");

    // Philidor Defense: Lopez Countergambit
    AddLine("e2e4 e7e5 g1f3 d7d6 f1c4 f7f5");

    // Philidor Defense: Lopez Countergambit, Jaenisch Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 f7f5 f1c4 e5d4 f3g5 g8h6 g5h7");

    // Philidor Defense: Morphy Gambit
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 f1c4");

    // Philidor Defense: Nimzowitsch Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6");

    // Philidor Defense: Nimzowitsch Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 d4e5");

    // Philidor Defense: Nimzowitsch Variation, Klein Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 f1c4");

    // Philidor Defense: Nimzowitsch Variation, Rellstab Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 d4e5 f6e4 d1d5");

    // Philidor Defense: Nimzowitsch Variation, Sokolsky Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 d4e5 f6e4 b1d2");

    // Philidor Defense: Nimzowitsch, Larobok Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 b1c3 b8d7 f1c4 f8e7 f3g5 e8g8 c4f7");

    // Philidor Defense: Nimzowitsch, Locock Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 g8f6 f3g5");

    // Philidor Defense: Paulsen Attack
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 e5d4 f3d4 d6d5 e4d5");

    // Philidor Defense: Philidor Countergambit
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 f7f5");

    // Philidor Defense: Philidor Countergambit, Berger Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 f7f5 d4e5 f5e4 f3g5 d6d5 e5e6 f8c5 b1c3");

    // Philidor Defense: Philidor Countergambit, Zukertort Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 f7f5 b1c3");

    // Philidor Defense: Philidor Countergambit, del Rio Attack
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 f7f5 d4e5 f5e4 f3g5 d6d5 e5e6");

    // Philidor Defense: Philidor Gambit
    AddLine("e2e4 e7e5 g1f3 d7d6 d2d4 c8d7");

    // Philidor Defense: Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 d7d6 f1c4 f8e7 c2c3");

    // Petrov's Defense
    AddLine("e2e4 e7e5 g1f3 g8f6");

    // Petrov's Defense
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5");

    // Petrov's Defense
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6");

    // Petrov's Defense
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3");

    // Petrov's Defense
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4");

    // Petrov's Defense: Classical Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4");

    // Petrov's Defense: Classical Attack, Berger Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8e7 e1g1 b8c6 f1e1 c8g4 c2c3 f7f5 b1d2");

    // Petrov's Defense: Classical Attack, Chigorin Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8e7 e1g1 b8c6 f1e1");

    // Petrov's Defense: Classical Attack, Chigorin Variation, Browne Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 b8c6 e1g1 f8e7 c2c4 c6b4 c4d5");

    // Petrov's Defense: Classical Attack, Chigorin Variation, Main Line
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 b8c6 e1g1 f8e7 c2c4 c6b4 d3e2");

    // Petrov's Defense: Classical Attack, Closed Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 e4f6");

    // Petrov's Defense: Classical Attack, Jaenisch Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 b8c6 e1g1 f8e7 c2c4");

    // Petrov's Defense: Classical Attack, Krause Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 b8c6 e1g1 f8e7 f1e1 c8g4 c2c3 f7f5 c3c4");

    // Petrov's Defense: Classical Attack, Marshall Trap
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8d6 e1g1 e8g8 c2c4 c8g4 c4d5 f7f5 f1e1 d6h2");

    // Petrov's Defense: Classical Attack, Marshall Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8d6");

    // Petrov's Defense: Classical Attack, Marshall Variation, Chinese Gambit
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8d6 e1g1 e8g8 c2c4 c7c6 f1e1 c8g4");

    // Petrov's Defense: Classical Attack, Maróczy Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8e7 e1g1 b8c6 f1e1 c8g4 c2c3 f7f5 c3c4 e7h4");

    // Petrov's Defense: Classical Attack, Mason Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8e7 e1g1 e8g8");

    // Petrov's Defense: Classical Attack, Mason-Showalter Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 b8c6");

    // Petrov's Defense: Classical Attack, Staunton Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8d6 e1g1 e8g8 c2c4 c7c6");

    // Petrov's Defense: Classical Attack, Tarrasch Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d4 d6d5 f1d3 f8d6 e1g1 e8g8 c2c4 c8g4");

    // Petrov's Defense: Cochrane Gambit
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f7");

    // Petrov's Defense: Cochrane Gambit, Bishop Check Line
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f7 e8f7 f1c4");

    // Petrov's Defense: Cochrane Gambit, Center Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f7 e8f7 d2d4");

    // Petrov's Defense: Cozio Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d1e2");

    // Petrov's Defense: Damiano Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 f6e4");

    // Petrov's Defense: Damiano Variation, Kholmov Gambit
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 f6e4 d1e2 d8e7");

    // Petrov's Defense: French Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 d2d3");

    // Petrov's Defense: Italian Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f1c4");

    // Petrov's Defense: Karklins-Martinovsky Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5d3");

    // Petrov's Defense: Kaufmann Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 c2c4");

    // Petrov's Defense: Millennium Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 f1d3");

    // Petrov's Defense: Moody Gambit
    AddLine("e2e4 e7e5 g1f3 g8f6 d1e2 b8c6 d2d4");

    // Petrov's Defense: Nimzowitsch Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5f3 f6e4 b1c3");

    // Petrov's Defense: Paulsen Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 d7d6 e5c4");

    // Petrov's Defense: Stafford Gambit
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 b8c6");

    // Petrov's Defense: Stafford Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 b8c6 e5c6 d7c6");

    // Petrov's Defense: Stafford Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 b8c6 e5c6 d7c6 b1c3 f8c5");

    // Petrov's Defense: Stafford Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 g8f6 f3e5 b8c6 e5c6 d7c6 d2d3 f8c5");

    // Petrov's Defense: Three Knights Game
    AddLine("e2e4 e7e5 g1f3 g8f6 b1c3");

    // Bishop's Opening: Urusov Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d4 e5d4 g1f3");

    // Bishop's Opening: Urusov Gambit, Keidansky Gambit
    AddLine("e2e4 e7e5 f1c4 g8f6 d2d4 e5d4 g1f3 f6e4 d1d4");

    // Petrov's Defense: Modern Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4");

    // Petrov's Defense: Modern Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 e5d4");

    // Petrov's Defense: Modern Attack, Bardeleben Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 e5d4 e4e5 f6e4 d1e2 e4c5 f3d4 b8c6");

    // Petrov's Defense: Modern Attack, Center Attack
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 e5d4 e4e5 f6e4 d1d4");

    // Petrov's Defense: Modern Attack, Center Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 f6e4 f1d3");

    // Petrov's Defense: Modern Attack, Murrey Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 f6e4 f1d3 b8c6");

    // Petrov's Defense: Modern Attack, Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 e5d4 e4e5 f6e4 d1e2");

    // Petrov's Defense: Modern Attack, Symmetrical Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 d7d5");

    // Petrov's Defense: Modern Attack, Tal Gambit
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 e5d4 e4e5 f6e4 f1b5");

    // Petrov's Defense: Modern Attack, Trifunovic Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 d2d4 f6e4 f1d3 d7d5 f3e5 f8d6 e1g1 e8g8 c2c4 d6e5");

    // Dresden Opening: The Goblin
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c4 g8f6 f3e5");

    // Irish Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f3e5");

    // King's Knight Opening: Konstantinopolsky
    AddLine("e2e4 e7e5 g1f3 b8c6 g2g3");

    // King's Knight Opening: Normal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6");

    // King's Pawn Game: Dresden Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c4");

    // King's Pawn Game: Pachman Wing Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 b2b4");

    // King's Pawn Game: Schulze-Müller Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f3e5 c6e5 d2d4");

    // King's Pawn Game: Tayler Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 f1e2");

    // King's Pawn Game: Tayler Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 f1e2 g8f6 d2d4");

    // King's Pawn Game: Tayler Opening, Basman Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1e2 g8f6 d2d4 e5d4 e4e5");

    // King's Pawn Game: Tayler Opening, Inverted Hanham
    AddLine("e2e4 e7e5 g1f3 b8c6 f1e2 g8f6 d2d3 d7d5 b1d2");

    // Latvian Gambit: Clam Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d3 f7f5 e4f5");

    // Ponziani Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3");

    // Ponziani Opening: Caro Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 d7d5 d1a4 c8d7");

    // Ponziani Opening: Jaenisch Counterattack
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 g8f6");

    // Ponziani Opening: Jaenisch Counterattack
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 g8f6 d2d3");

    // Ponziani Opening: Jaenisch Counterattack
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 g8f6 d2d3 d7d5");

    // Ponziani Opening: Jaenisch Counterattack
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 g8f6 d2d3 d7d5 b1d2");

    // Ponziani Opening: Leonhardt Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 d7d5 d1a4 g8f6");

    // Ponziani Opening: Neumann Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 g8f6 f1c4");

    // Ponziani Opening: Ponziani Countergambit
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 f7f5");

    // Ponziani Opening: Ponziani Countergambit, Schmidt Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 f7f5 d2d4 d7d6 d4d5");

    // Ponziani Opening: Romanishin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 f8e7");

    // Ponziani Opening: Réti Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 g8e7");

    // Ponziani Opening: Spanish Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 d7d5 f1b5");

    // Ponziani Opening: Spanish Variation, Harrwitz Attack, Nikitin Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 d7d5 f1b5 d5e4 f3e5 d8d5 d1a4");

    // Ponziani Opening: Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 d7d5 d1a4 f7f6");

    // Ponziani Opening: Vukovic Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 c2c3 g8f6 d2d4 f6e4 d4d5 f8c5");

    // Scotch Game
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4");

    // Scotch Game
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4");

    // Scotch Game: Benima Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8e7 d2d4 e5d4");

    // Scotch Game: Cochrane Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8b4 c2c3 d4c3 b2c3 b4a5 e4e5");

    // Scotch Game: Cochrane-Shumov Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8c5 f3g5 g8h6 g5f7 h6f7 c4f7 e8f7 d1h5 g7g6 h5c5 d7d5");

    // Scotch Game: Göring Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 c2c3");

    // Scotch Game: Göring Gambit, Bardeleben Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 c2c3 d4c3 f1c4 g8f6 b1c3 f8b4");

    // Scotch Game: Göring Gambit, Double Pawn Sacrifice
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 c2c3 d4c3 f1c4");

    // Scotch Game: Göring Gambit, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 c2c3 d4c3 b1c3 f8b4");

    // Scotch Game: Hanneken Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8b4 c2c3 d4c3 e1g1 c3b2 c1b2 g8f6 f3g5 e8g8 e4e5 c6e5");

    // Scotch Game: Haxo Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8c5");

    // Scotch Game: Lolli Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 c6d4");

    // Scotch Game: Lolli Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 c6d4 f3d4 e5d4 d1d4");

    // Scotch Game: Napoleon Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 c6d4 f3d4 e5d4 f1c4");

    // Scotch Game: Relfsson Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1b5");

    // Scotch Game: Scotch Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4");

    // Scotch Game: Scotch Gambit, Advance Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e4e5");

    // Scotch Game: Scotch Gambit, Cochrane-Anderssen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8c5 e1g1 d7d6 c2c3 c8g4");

    // Scotch Game: Scotch Gambit, Dubois Réti Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4");

    // Scotch Game: Scotch Gambit, Göring Gambit Declined
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 c2c3 d7d5");

    // Scotch Game: Scotch Gambit, Kingside Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e4e5 f6g4");

    // Scotch Game: Scotch Gambit, London Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8b4");

    // Scotch Game: Scotch Gambit, Sarratt Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8c5 f3g5");

    // Scotch Game: Sea-Cadet Mate
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 c2c3 d4c3 b1c3 d7d6 f1c4 c8g4 e1g1 c6e5 f3e5 g4d1 c4f7 e8e7 c3d5");

    // Scotch Game: Vitzthum Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8c5 f3g5 g8h6 d1h5");

    // Scotch Game
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4");

    // Scotch Game
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 d4b5 f8b4 c1d2");

    // Scotch Game: Alekhine Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6 e4e5");

    // Scotch Game: Blumenfeld Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 d4b5");

    // Scotch Game: Braune Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 c1e3");

    // Scotch Game: Classical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5");

    // Scotch Game: Classical Variation, Blackburne Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 c2c3 g8e7 d1d2");

    // Scotch Game: Classical Variation, Intermezzo Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 d4c6 d8f6");

    // Scotch Game: Classical Variation, Millennium Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 c2c3 f6g6");

    // Scotch Game: Fraser Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 d4f3");

    // Scotch Game: Ghulam-Kassim Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 c6d4 d1d4 d7d6 f1d3");

    // Scotch Game: Gottschall Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 c2c3 g8e7 d1d2 d7d5 d4b5 c5e3 d2e3 e8g8 b5c7 a8b8 c7d5 e7d5 e4d5 c6b4");

    // Scotch Game: Horwitz Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 d4b5");

    // Scotch Game: Horwitz Attack, Blackburne Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 d4b5 f8b4 c1d2 h4e4 f1e2 e8d8 e1g1 b4d2 d1d2");

    // Scotch Game: Malaniuk Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8b4");

    // Scotch Game: Meitner Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 c2c3 g8e7 d4c2");

    // Scotch Game: Mieses Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6 d4c6 b7c6 e4e5");

    // Scotch Game: Modern Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 b1c3 f8b4");

    // Scotch Game: Paulsen Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 c2c3 g8e7 f1b5");

    // Scotch Game: Paulsen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 d4f5");

    // Scotch Game: Paulsen, Gunsberg Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 c1e3 d8f6 c2c3 g8e7 f1b5 c6d8");

    // Scotch Game: Potter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 d4b3");

    // Scotch Game: Romanishin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 f8c5 d4b3 c5b4");

    // Scotch Game: Rosenthal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 d4b5 f8b4 c1d2 h4e4 f1e2 e8d8 e1g1 b4d2 b1d2 e4g6");

    // Scotch Game: Schmidt Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6");

    // Scotch Game: Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4");

    // Scotch Game: Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 d8h4 b1c3");

    // Scotch Game: Tartakower Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f3d4 g8f6 d4c6 b7c6 b1d2");

    // Three Knights Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3");

    // Three Knights Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 f8b4");

    // Three Knights Opening: Schlechter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 f8b4 c3d5 g8f6");

    // Three Knights Opening: Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g7g6");

    // Three Knights Opening: Steinitz-Rosenthal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g7g6 d2d4 e5d4 c3d5");

    // Three Knights Opening: Winawer Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 f7f5");

    // Four Knights Game
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6");

    // Four Knights Game: Glek System
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 g2g3");

    // Four Knights Game: Glek System
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 g2g3 d7d5 e4d5 f6d5 f1g2 d5c3 b2c3");

    // Four Knights Game: Gunsberg Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 a2a3");

    // Four Knights Game: Gunsberg Variation, Provincial Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 a2a3 d7d6 h2h3");

    // Four Knights Game: Halloween Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f3e5");

    // Four Knights Game: Halloween Gambit, Oldtimer Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f3e5 c6e5 d2d4 e5g6 e4e5 f6g8 f1c4 f8b4 d1f3 f7f5");

    // Four Knights Game: Halloween Gambit, Plasma Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f3e5 c6e5 d2d4 e5c6 d4d5 c6e5 f2f4 e5g6 e4e5 f6g8 d5d6 c7d6 e5d6 d8f6 c3b5 a8b8");

    // Four Knights Game: Italian Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 b1c3");

    // Four Knights Game: Italian Variation, Noa Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 b1c3 f6e4 c4f7");

    // Four Knights Game: Naroditsky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 c3d5");

    // Four Knights Game: Scotch Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4");

    // Four Knights Game: Scotch Variation Accepted
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 e5d4");

    // Four Knights Game: Scotch Variation Accepted, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 e5d4 f3d4 f8b4 d4c6 b7c6 f1d3 d7d5 e4d5 e8g8 e1g1");

    // Four Knights Game: Scotch Variation, Belgrade Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 e5d4 c3d5");

    // Four Knights Game: Scotch Variation, Belgrade Gambit, Modern Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 e5d4 c3d5 f6e4 d1e2 f7f5");

    // Four Knights Game: Scotch Variation, Krause Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 f8b4 f3e5");

    // Four Knights Game: Scotch Variation, Krause Gambit, Leonhardt Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 f8b4 f3e5 d8e7");

    // Four Knights Game: Scotch Variation, Oxford Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 f8b4 d4d5 c6d4");

    // Four Knights Game: Scotch Variation, Schmid Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 d2d4 e5d4 f3d4 f6e4");

    // Four Knights Game: Spanish Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5");

    // Four Knights Game: Spanish Variation, Bardeleben Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8c5 e1g1 e8g8 f3e5 c6e5 d2d4 c5d6 f2f4 e5c6 e4e5 d6b4");

    // Four Knights Game: Spanish Variation, Classical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8c5");

    // Four Knights Game: Spanish Variation, Ranken Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 a7a6 b5c6");

    // Four Knights Game: Spanish Variation, Rubinstein Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 c6d4");

    // Four Knights Game: Spanish Variation, Rubinstein Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 c6d4 b5e2");

    // Four Knights Game: Spanish Variation, Rubinstein Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 b1c3 b8c6 f1b5 c6d4 f3e5 d8e7 f2f4");

    // Four Knights Game: Spanish Variation, Rubinstein Variation Accepted
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 c6d4 f3d4");

    // Four Knights Game: Spanish Variation, Rubinstein Variation, Henneberger Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 b1c3 b8c6 f1b5 c6d4 e1g1");

    // Four Knights Game: Spanish Variation, Rubinstein Variation, Marshall Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 c6d4 b5a4 f8c5 f3e5 e8g8");

    // Four Knights Game: Spanish Variation, Rubinstein Variation, Marshall Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 c6d4 f3e5 f8c5 e1g1 e8g8");

    // Four Knights Game: Spanish Variation, Rubinstein Variation, Maróczy Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 c6d4 b5e2 d4f3 e2f3 f8c5 e1g1 e8g8 d2d3 d7d6 c3a4 c5b6");

    // Four Knights Game: Spanish Variation, Spielmann Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 a7a6 b5c6 d7c6 f3e5 f6e4 c3e4 d8d4 e1g1 d4e5 f1e1 c8e6 d2d4 e5d5");

    // Four Knights Game: Spanish Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 b4c3");

    // Four Knights Game: Spanish Variation, Alatortsev Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d8e7 c3e2 d7d5");

    // Four Knights Game: Spanish Variation, Double Spanish
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4");

    // Four Knights Game: Spanish Variation, Double Spanish
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3");

    // Four Knights Game: Spanish Variation, Gunsberg Counterattack
    AddLine("e2e4 e7e5 g1f3 g8f6 b1c3 b8c6 f1b5 f8b4 e1g1 e8g8 c3d5 f6d5 e4d5 e5e4");

    // Four Knights Game: Spanish Variation, Janowski Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 b4c3 b2c3 d7d6 f1e1");

    // Four Knights Game: Spanish Variation, Nimzowitsch Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 b5c6");

    // Four Knights Game: Spanish Variation, Svenonius Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 b4c3 b2c3 d7d5");

    // Four Knights Game: Spanish Variation, Symmetrical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6");

    // Four Knights Game: Spanish Variation, Symmetrical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6 c1g5 b4c3 b2c3 d8e7 f1e1 c6d8 d3d4 c8g4");

    // Four Knights Game: Spanish Variation, Symmetrical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6 c1g5 c6e7");

    // Four Knights Game: Spanish Variation, Symmetrical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6 c3e2");

    // Four Knights Game: Spanish Variation, Symmetrical Variation, Blake Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6 c1g5 c6e7 f3h4 c7c6 b5c4 d6d5 c4b3 d8d6");

    // Four Knights Game: Spanish Variation, Symmetrical Variation, Metger Unpin
    AddLine("e2e4 e7e5 g1f3 b8c6 b1c3 g8f6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6 c1g5 b4c3 b2c3 d8e7");

    // Four Knights Game: Spanish Variation, Symmetrical Variation, Tarrasch Variation
    AddLine("e2e4 e7e5 g1f3 g8f6 b1c3 b8c6 f1b5 f8b4 e1g1 e8g8 d2d3 d7d6 c1g5 c8e6");

    // Four Knights Game: Italian Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b1c3 g8f6");

    // Italian Game
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4");

    // Italian Game: Anti-Fried Liver Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 h7h6");

    // Italian Game: Blackburne-Kostić Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 c6d4");

    // Italian Game: Classical Variation, Albin Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 c2c3");

    // Italian Game: Deutz Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d4");

    // Italian Game: Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d3");

    // Italian Game: Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1 f8c5 b1c3 d7d6 d2d3");

    // Italian Game: Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b1c3 g8f6 e1g1 e8g8");

    // Italian Game: Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b1c3 g8f6 e1g1 e8g8 d2d3");

    // Italian Game: Giuoco Pianissimo, Canal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d3 g8f6 b1c3 d7d6 c1g5");

    // Italian Game: Giuoco Pianissimo, Dubois Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d3 f7f5 f3g5 f5f4");

    // Italian Game: Giuoco Pianissimo, Italian Four Knights Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d3 g8f6 b1c3");

    // Italian Game: Giuoco Pianissimo, Lucchini Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d3 f7f5");

    // Italian Game: Giuoco Pianissimo, Normal
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d3 f8c5");

    // Italian Game: Giuoco Piano
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5");

    // Italian Game: Hungarian Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8e7");

    // Italian Game: Hungarian Defense, Tartakower Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8e7 d2d4 e5d4 c2c3 g8f6 e4e5 f6e4");

    // Italian Game: Jerome Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c4f7");

    // Italian Game: Paris Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 d7d6");

    // Italian Game: Rosentreter Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 d2d4");

    // Italian Game: Rousseau Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f7f5");

    // Italian Game: Evans Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4");

    // Italian Game: Evans Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 b1c3 c8g4");

    // Italian Game: Evans Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4");

    // Italian Game: Evans Gambit Declined
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6");

    // Italian Game: Evans Gambit Declined
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 a2a4");

    // Italian Game: Evans Gambit Declined, Cordel Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 c1b2");

    // Italian Game: Evans Gambit Declined, Hicken Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 b4b5 c6a5 f3e5 d8g5 d1f3 g5e5 f3f7 e8d8 c1b2");

    // Italian Game: Evans Gambit Declined, Hirschbach Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 b4b5 c6a5 f3e5 d8g5");

    // Italian Game: Evans Gambit Declined, Lange Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 b4b5 c6a5 f3e5 g8h6");

    // Italian Game: Evans Gambit Declined, Pavlov Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 b4b5 c6a5 f3e5 g8h6 d2d4 d7d6 c1h6 d6e5 h6g7 h8g8 c4f7 e8f7 g7e5 d8g5 b1d2");

    // Italian Game: Evans Gambit Declined, Showalter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 a2a4 a7a6 b1c3");

    // Italian Game: Evans Gambit Declined, Vasquez Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b6 b4b5 c6a5 f3e5 d8g5 c4f7 e8e7 d1h5");

    // Italian Game: Evans Gambit, Anderssen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4e7");

    // Italian Game: Evans Gambit, Anderssen Variation, Cordel Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4e7 d2d4 c6a5");

    // Italian Game: Evans Gambit, Fontaine Countergambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 b7b5");

    // Italian Game: Evans Gambit, Fraser Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 b1c3 c8g4 d1a4");

    // Italian Game: Evans Gambit, Fraser-Mortimer Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 b1c3 c8g4 d1a4 g4d7 a4b3 c6a5 c4f7 e8f8 b3c2");

    // Italian Game: Evans Gambit, Göring Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 b1c3 c6a5 c1g5");

    // Italian Game: Evans Gambit, Harding Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 c3d4 c5b4 c1d2");

    // Italian Game: Evans Gambit, Hein Countergambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 d7d5");

    // Italian Game: Evans Gambit, Mayet Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4f8");

    // Italian Game: Evans Gambit, McDonnell Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5");

    // Italian Game: Evans Gambit, McDonnell Defense, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6");

    // Italian Game: Evans Gambit, Morphy Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 d7d6 c3d4 a5b6 b1c3");

    // Italian Game: Evans Gambit, Mortimer-Evans Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 b1c3 c8g4 d1a4 g4d7 a4b3 c6a5 c4f7 e8f8 b3c2 f8f7");

    // Italian Game: Evans Gambit, Paulsen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 d4d5 c6a5 c1b2 g8e7");

    // Italian Game: Evans Gambit, Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 b1c3 c6a5 c1g5 f7f6 g5e3");

    // Italian Game: Evans Gambit, Stone-Ware Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4d6");

    // Italian Game: Evans Gambit, Ulvestad Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4c5 d2d4 e5d4 e1g1 d7d6 c3d4 c5b6 d4d5 c6a5 c1b2");

    // Italian Game: Evans Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 e1g1 d7d6");

    // Italian Game: Evans Gambit, Alapin-Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 e1g1 d7d6 d2d4 c8g4");

    // Italian Game: Evans Gambit, Anderssen Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 e1g1 g8f6 d2d4 e5d4");

    // Italian Game: Evans Gambit, Bronstein Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 d7d6");

    // Italian Game: Evans Gambit, Compromised Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 d4c3");

    // Italian Game: Evans Gambit, Compromised Defense, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 d4c3 d1b3 d8f6 e4e5 f6g6 b1c3 g8e7 c1a3");

    // Italian Game: Evans Gambit, Compromised Defense, Potter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 d4c3 d1b3 d8f6 e4e5 f6g6 b1c3 g8e7 f1d1");

    // Italian Game: Evans Gambit, Dufresne Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 d4d3");

    // Italian Game: Evans Gambit, Johner Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 b7b5");

    // Italian Game: Evans Gambit, Laroche Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 g8f6");

    // Italian Game: Evans Gambit, Lasker Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 e1g1 d7d6 d2d4 a5b6");

    // Italian Game: Evans Gambit, Leonhardt Countergambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 b7b5");

    // Italian Game: Evans Gambit, Levenfish Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 d7d6 d1b3 d8d7 d4e5 d6e5 e1g1 a5b6 c1a3 c6a5 f3e5");

    // Italian Game: Evans Gambit, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5");

    // Italian Game: Evans Gambit, Mieses Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 g8e7");

    // Italian Game: Evans Gambit, Pierce Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4");

    // Italian Game: Evans Gambit, Richardson Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 e1g1 g8f6 d2d4 e8g8 f3e5");

    // Italian Game: Evans Gambit, Sanders-Alapin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 e1g1 d7d6 d2d4 c8d7");

    // Italian Game: Evans Gambit, Slow Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 e1g1");

    // Italian Game: Evans Gambit, Sokolsky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 d7d6 c1g5");

    // Italian Game: Evans Gambit, Tartakower Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 d7d6 d1b3");

    // Italian Game: Evans Gambit, Waller Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 b2b4 c5b4 c2c3 b4a5 d2d4 e5d4 e1g1 d7d6 d1b3");

    // Italian Game: Bird's Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 b2b4");

    // Italian Game: Classical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3");

    // Italian Game: Classical Variation, Center Holding Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 d8e7 d2d4 c5b6");

    // Italian Game: Classical Variation, Closed Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 d8e7");

    // Italian Game: Classical Variation, Eisinger Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 d8e7 d2d4 c5b6 d4d5 c6b8 d5d6");

    // Italian Game: Classical Variation, La Bourdonnais Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 d7d6 d2d4 e5d4 c3d4 c5b6");

    // Italian Game: Classical Variation, Mestel Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 d8e7 d2d4 c5b6 c1g5");

    // Italian Game: Classical Variation, Tarrasch Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 d8e7 d2d4 c5b6 e1g1 d7d6 a2a4 a7a6 h2h3 g8f6 f1e1");

    // Italian Game: Classical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6");

    // Italian Game: Classical Variation, Center Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4");

    // Italian Game: Classical Variation, Ghulam-Kassim Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 e4e5 f6e4 c4d5 e4f2 e1f2 d4c3 f2g3");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 b1d2 e8g8 e1g1");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 h7h6 c2c3");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 a7a5");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 a7a6");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 c5b6");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 e8g8");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 a7a6 a2a4");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 a7a6 a2a4 c5a7");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 a7a6 a2a4 e8g8");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 a7a6 f1e1");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 a7a6 f1e1 c5a7");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 h7h6 f1e1");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 h7h6 b1d2");

    // Italian Game: Classical Variation, Giuoco Pianissimo
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 e8g8 c2c3 d7d5");

    // Italian Game: Classical Variation, Giuoco Pianissimo, Albin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 b2b4");

    // Italian Game: Classical Variation, Giuoco Pianissimo, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 e1g1 e8g8 f1e1 a7a6 c4b3 c5a7 h2h3");

    // Italian Game: Classical Variation, Giuoco Pianissimo, with a4 a5
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 e1g1 e8g8 a2a4 a7a5");

    // Italian Game: Classical Variation, Giuoco Pianissimo, with a5
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 a7a5 c2c3");

    // Italian Game: Classical Variation, Giuoco Pianissimo, with a6
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 a7a6");

    // Italian Game: Classical Variation, Giuoco Pianissimo, with a6
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d6 b1d2 a7a6");

    // Italian Game: Classical Variation, Giuoco Pianissimo, with h6
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d3 d7d6 c2c3 h7h6");

    // Italian Game: Classical Variation, Greco Gambit, Anderssen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 e4e5 d7d5 c4b5 f6e4 c3d4 c5b4");

    // Italian Game: Classical Variation, Greco Gambit, Dubov Italian
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 b2b4");

    // Italian Game: Classical Variation, Greco Gambit, Greco Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 e4c3");

    // Italian Game: Classical Variation, Greco Gambit, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 b4c3");

    // Italian Game: Classical Variation, Greco Gambit, Modern Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 e4e5");

    // Italian Game: Classical Variation, Greco Gambit, Modern Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 e4e5 d7d5");

    // Italian Game: Classical Variation, Greco Gambit, Moeller-Bayonet Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 b4c3 d4d5 c3f6 f1e1 c6e7 e1e4 d7d6 g2g4");

    // Italian Game: Classical Variation, Greco Gambit, Moeller-Therkatz Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 b4c3 d4d5");

    // Italian Game: Classical Variation, Greco Gambit, Traditional Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4");

    // Italian Game: Classical Variation, with d5
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d3 d7d5");

    // Italian Game: Giuoco Piano, Aitken Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 e4c3 b2c3 b4c3 c1a3");

    // Italian Game: Giuoco Piano, Bernstein Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 e4c3 b2c3 b4c3 d1b3 d7d5");

    // Italian Game: Giuoco Piano, Cracow Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 e1f1");

    // Italian Game: Giuoco Piano, Greco's Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3");

    // Italian Game: Giuoco Piano, Holzhausen Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1 f8c5 d2d4 c5d4 f3d4 c6d4 c1g5 d7d6 f2f4 d8e7 f4e5 d6e5 b1c3");

    // Italian Game: Giuoco Piano, Krause Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 c1d2 f6e4 d2b4 c6b4 c4f7 e8f7 d1b3 d7d5 f3e5 f7f6 f2f3");

    // Italian Game: Giuoco Piano, Rosentreter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1 f8c5 d2d4 c5d4 f3d4 c6d4 c1g5 h7h6 g5h4 g7g5 f2f4");

    // Italian Game: Giuoco Piano, Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 b4c3 b2c3 d7d5 c1a3");

    // Italian Game: Giuoco Piano, Therkatz-Herzog Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 c3d4 c5b4 b1c3 f6e4 e1g1 b4c3 d4d5 c3f6 f1e1 c6e7 e1e4 d7d6 c1g5 f6g5 f3g5 e8g8 g5h7");

    // Italian Game: Two Knights Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6");

    // Italian Game: Two Knights Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 e1g1 f8c5 d2d4 c5d4 f3d4 c6d4 c1g5 d7d6");

    // Italian Game: Two Knights Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 b1c3 f6e4 c3e4 d7d5");

    // Italian Game: Two Knights Defense, Modern Bishop's Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d3");

    // Italian Game: Two Knights Defense, Modern Bishop's Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d3 f8e7");

    // Italian Game: Two Knights Defense, Modern Bishop's Opening
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d3 h7h6 e1g1 d7d6");

    // Italian Game: Scotch Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1");

    // Italian Game: Scotch Gambit, Anderssen Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f6e4 f1e1 d7d5 c4d5 d8d5 b1c3");

    // Italian Game: Scotch Gambit, Anderssen Attack, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f6e4 f1e1 d7d5 c4d5 d8d5 b1c3 d5a5 c3e4 c8e6 c1d2 a5d5 d2g5");

    // Italian Game: Scotch Gambit, Canal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f6e4 f1e1 d7d5 b1c3");

    // Italian Game: Scotch Gambit, Double Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f6e4");

    // Italian Game: Scotch Gambit, Janowski Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 d7d6");

    // Italian Game: Scotch Gambit, Max Lange Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f8c5");

    // Italian Game: Scotch Gambit, Max Lange Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e4e5 d7d5 c4b5 f6e4");

    // Italian Game: Scotch Gambit, Max Lange Attack Accepted
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 e1g1 g8f6 d2d4 e5d4 e4e5 d7d5 e5f6 d5c4 f1e1 c8e6 f6g7");

    // Italian Game: Scotch Gambit, Max Lange Attack, Long Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f8c5 e4e5 d7d5 e5f6 d5c4 f1e1 c8e6 f3g5 d8d5 b1c3 d5f5 c3e4");

    // Italian Game: Scotch Gambit, Max Lange Attack, Spielmann Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f8c5 e4e5 f6g4");

    // Italian Game: Scotch Gambit, Nakhmanson Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f6e4 b1c3");

    // Italian Game: Scotch Gambit, Walbrodt-Baird Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 f8c5 c2c3 g8f6 d2d4 e5d4 e1g1");

    // Italian Game: Scotch Gambit, de Riviere Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f8e7");

    // Italian Game: Scotch Invitation Declined
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 d7d6");

    // Italian Game: Two Knights Defense, Keidansky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e4e5 d7d5 c4b5 f6e4 f3d4 f8c5 d4c6 c5f2 e1f1 d8h4");

    // Italian Game: Two Knights Defense, Max Lange Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f8c5 e4e5");

    // Italian Game: Two Knights Defense, Max Lange Attack, Berger Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f8c5 e4e5 d7d5 e5f6 d5c4 f1e1 c8e6 f3g5 d8d5 b1c3 d5f5 g2g4 f5g6 c3e4 c5b6 f2f4 e8c8");

    // Italian Game: Two Knights Defense, Max Lange Attack, Krause Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f8c5 e4e5 f6g4 c2c3");

    // Italian Game: Two Knights Defense, Max Lange Attack, Loman Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 f8c5 e1g1 g8f6 e4e5 d7d5 e5f6 d5c4 f1e1 c8e6 f3g5 g7g6");

    // Italian Game: Two Knights Defense, Max Lange Attack, Rubinstein Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 e1g1 f8c5 e4e5 d7d5 e5f6 d5c4 f1e1 c8e6 f3g5 d8d5 b1c3 d5f5 c3e4 c5f8");

    // Italian Game: Two Knights Defense, Open Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4");

    // Italian Game: Two Knights Defense, Perreux Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 d2d4 e5d4 f3g5");

    // Italian Game: Two Knights Defense, Yurdansky Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 d2d4 e5d4 f1c4 g8f6 e1g1 f6e4 f1e1 d7d5 c4d5 d8d5 b1c3 d5a5 c3e4 c8e6 c1g5 h7h6 g5h4 g7g5 e4f6 e8e7 b2b4");

    // Italian Game: Two Knights Defense, Fegatello Attack, Leonhardt Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 f6d5 g5f7 e8f7 d1f3 f7e6 b1c3 c6b4 f3e4 c7c6 a2a3 b4a6 d2d4 a6c7");

    // Italian Game: Two Knights Defense, Fried Liver Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 f6d5 g5f7");

    // Italian Game: Two Knights Defense, Fritz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6d4");

    // Italian Game: Two Knights Defense, Fritz, Gruber Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6d4 c2c3 b7b5 c4f1 f6d5 g5e4");

    // Italian Game: Two Knights Defense, Kloss Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6b4");

    // Italian Game: Two Knights Defense, Knight Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5");

    // Italian Game: Two Knights Defense, Knight Attack, Normal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5");

    // Italian Game: Two Knights Defense, Lolli Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 f6d5 d2d4");

    // Italian Game: Two Knights Defense, Pincus Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 f6d5 d2d4 f8b4");

    // Italian Game: Two Knights Defense, Ponziani-Steinitz Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 f6e4");

    // Italian Game: Two Knights Defense, Traxler Counterattack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 f8c5");

    // Italian Game: Two Knights Defense, Traxler Counterattack, Bishop Sacrifice Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 f8c5 c4f7");

    // Italian Game: Two Knights Defense, Traxler Counterattack, King March Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 f8c5 g5f7 c5f2 e1f2 f6e4 f2e3");

    // Italian Game: Two Knights Defense, Traxler Counterattack, Knight Sacrifice Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 f8c5 g5f7");

    // Italian Game: Two Knights Defense, Traxler Variation, Trencianske-Teplice Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 f8c5 c4f7 e8e7 d2d4");

    // Italian Game: Two Knights Defense, Ulvestad Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 b7b5");

    // Italian Game: Two Knights Defense, Ulvestad Variation, Kurkin Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 b7b5 c4f1 h7h6 g5f7");

    // Italian Game: Two Knights Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 b5e2");

    // Italian Game: Two Knights Defense, Blackburne Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 d1f3 c6b5");

    // Italian Game: Two Knights Defense, Colman Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 d1f3 a8b8");

    // Italian Game: Two Knights Defense, Maróczy Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 d2d3 h7h6 g5f3 e5e4 d1e2 a5c4 d3c4 f8e7");

    // Italian Game: Two Knights Defense, Paoli Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 d1f3 d8c7 b5d3");

    // Italian Game: Two Knights Defense, Polerio Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5");

    // Italian Game: Two Knights Defense, Polerio Defense, Bishop Check Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5");

    // Italian Game: Two Knights Defense, Polerio Defense, Bogoljubow Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 d1f3");

    // Italian Game: Two Knights Defense, Polerio Defense, Kieseritzky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 d2d3");

    // Italian Game: Two Knights Defense, Polerio Defense, Yankovich Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 d2d3 h7h6 g5f3 e5e4 d1e2 a5c4 d3c4 f8c5 f3d2");

    // Italian Game: Two Knights Defense, Knorre Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 b5e2 h7h6 g5f3 e5e4 f3e5 f8d6 d2d4 d8c7 c1d2");

    // Italian Game: Two Knights Defense, Polerio Defense, Göring Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 b5e2 h7h6 g5f3 e5e4 f3e5 d8c7");

    // Italian Game: Two Knights Defense, Polerio Defense, Suhle Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 b5e2 h7h6");

    // Italian Game: Two Knights Defense, Steinitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1c4 g8f6 f3g5 d7d5 e4d5 c6a5 c4b5 c7c6 d5c6 b7c6 b5e2 h7h6 g5h3");

    // Ruy Lopez
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5");

    // Ruy Lopez: Alapin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8b4");

    // Ruy Lopez: Alapin Defense, Alapin Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8b4 c2c3 b4a5 b5c6 d7c6");

    // Ruy Lopez: Brentano Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g7g5");

    // Ruy Lopez: Bulgarian Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a5");

    // Ruy Lopez: Cozio Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8e7");

    // Ruy Lopez: Cozio Defense, Paulsen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8e7 b1c3 g7g6");

    // Ruy Lopez: Cozio Defense, Tartakower Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g7g6 d2d4 e5d4 f3d4 f8g7 c1e3 g8e7 b1c3 e8g8 d1d2 d7d5");

    // Ruy Lopez: Fianchetto Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g7g6");

    // Ruy Lopez: Fianchetto Defense, Kevitz Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g7g6 c2c3 f7f5");

    // Ruy Lopez: Lucena Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8e7");

    // Ruy Lopez: Nürnberg Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f6");

    // Ruy Lopez: Pollock Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 c6a5");

    // Ruy Lopez: Retreat Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 c6b8");

    // Ruy Lopez: Rotary-Albany Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 b7b6");

    // Ruy Lopez: Spanish Countergambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d5");

    // Ruy Lopez: Spanish Countergambit, Harding Countergambit, Fricke Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d5 f3e5 d8g5 e1g1");

    // Ruy Lopez: Spanish Countergambit, Harding Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d5 f3e5 d8g5 e5c6");

    // Ruy Lopez: Vinogradov Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d8e7");

    // Ruy Lopez: Bird Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 c6d4");

    // Ruy Lopez: Bird Variation, Paulsen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 c6d4 f3d4 e5d4 e1g1 g8e7");

    // Ruy Lopez: Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d6");

    // Ruy Lopez: Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d6 d2d4");

    // Ruy Lopez: Steinitz Defense, Center Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d6 d2d4 e5d4 e1g1");

    // Ruy Lopez: Steinitz Defense, Nimzowitsch Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d6 d2d4 c8d7 b1c3 g8f6 b5c6");

    // Ruy Lopez: Steinitz Defense, Semi-Duras Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d6 d2d4 c8d7 c2c4");

    // Ruy Lopez: Schliemann Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5");

    // Ruy Lopez: Schliemann Defense, Classical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 b1c3 f5e4 c3e4 d7d5 f3e5 d5e4 e5c6 d8g5");

    // Ruy Lopez: Schliemann Defense, Dyckhoff Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 b1c3");

    // Ruy Lopez: Schliemann Defense, Exchange Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 b5c6");

    // Ruy Lopez: Schliemann Defense, Jaenisch Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 e4f5");

    // Ruy Lopez: Schliemann Defense, Kostić Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 b1c3 f5e4 c3e4 f8e7");

    // Ruy Lopez: Schliemann Defense, Möhring Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 b1c3 f5e4 c3e4 d7d5 f3e5 d5e4 e5c6 d8d5");

    // Ruy Lopez: Schliemann Defense, Schönemann Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 d2d4");

    // Ruy Lopez: Schliemann Defense, Tartakower Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f7f5 b1c3 f5e4 c3e4 g8f6");

    // Ruy Lopez: Classical Defense, Benelux Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f8c5 c2c3 e8g8 d2d4 c5b6");

    // Ruy Lopez: Classical Defense, Boden Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5 c2c3 d8e7");

    // Ruy Lopez: Classical Defense, Zaitsev Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5 e1g1 c6d4 b2b4");

    // Ruy Lopez: Classical Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5");

    // Ruy Lopez: Classical Variation, Central Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5 c2c3");

    // Ruy Lopez: Classical Variation, Charousek Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5 c2c3 c5b6");

    // Ruy Lopez: Classical Variation, Cordel Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5 c2c3 f7f5");

    // Ruy Lopez: Classical Variation, Konikowski Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5 c2c3 d7d5");

    // Ruy Lopez: Classical Variation, Modern Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f8c5 c2c3 e8g8 d2d4 c5b6 c1g5");

    // Ruy Lopez: Classical Variation, Spanish Wing Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 f8c5 b2b4");

    // Ruy Lopez: Berlin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6");

    // Ruy Lopez: Berlin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1");

    // Ruy Lopez: Berlin Defense, Anti-Berlin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 d2d3");

    // Ruy Lopez: Berlin Defense, Anti-Berlin Variation, Anderssen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 d2d3 d7d6 b5c6");

    // Ruy Lopez: Berlin Defense, Anti-Berlin Variation, Duras Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 d2d3 d7d6 c2c4");

    // Ruy Lopez: Berlin Defense, Anti-Berlin Variation, Kaufmann Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 d2d3 f8c5 c1e3");

    // Ruy Lopez: Berlin Defense, Anti-Berlin Variation, Mortimer Trap
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 d2d3 c6e7 f3e5 c7c6");

    // Ruy Lopez: Berlin Defense, Anti-Berlin Variation, Mortimer Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 d2d3 c6e7");

    // Ruy Lopez: Berlin Defense, Beverwijk Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f8c5");

    // Ruy Lopez: Berlin Defense, Fishing Pole Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6g4");

    // Ruy Lopez: Berlin Defense, Nyholm Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 d2d4 e5d4 e1g1");

    // Ruy Lopez: Classical Variation, Zukertort Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f8c5 c2c3");

    // Ruy Lopez: Halloween Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 f3e5");

    // Ruy Lopez: Berlin Defense, Closed Bernstein Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 d7d6 d2d4 c8d7 b1c3 f8e7 c1g5");

    // Ruy Lopez: Berlin Defense, Closed Showalter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 d7d6 d2d4 c8d7 b1c3 f8e7 b5c6");

    // Ruy Lopez: Berlin Defense, Closed Wolf Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 d7d6 d2d4 c8d7 b1c3 e5d4");

    // Ruy Lopez: Berlin Defense, Hedgehog Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 d7d6 d2d4 c8d7 b1c3 f8e7");

    // Ruy Lopez: Berlin Defense, Improved Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 d7d6");

    // Ruy Lopez: Berlin Defense, Tarrasch Trap
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 d7d6 d2d4 c8d7 b1c3 g8f6 e1g1 f8e7 f1e1 e8g8");

    // Ruy Lopez: Closed Berlin Defense, Chigorin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 d7d6 d2d4 f6d7");

    // Ruy Lopez: Berlin Defense, Berlin Wall
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 e4d6 b5c6 d7c6 d4e5 d6f5 d1d8 e8d8 b1c3 c8d7");

    // Ruy Lopez: Berlin Defense, Cordel Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7 d1e2 e4d6 b5c6 b7c6 d4e5 d6f5");

    // Ruy Lopez: Berlin Defense, Minckwitz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7 d4e5");

    // Ruy Lopez: Berlin Defense, Pillsbury Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7 d1e2 e4d6 b5c6 b7c6 d4e5 d6b7 b2b3");

    // Ruy Lopez: Berlin Defense, Rio Gambit Accepted
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4");

    // Ruy Lopez: Berlin Defense, Rio de Janeiro Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7");

    // Ruy Lopez: Berlin Defense, Rio de Janeiro Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7 d1e2 e4d6 b5c6 b7c6 d4e5 d6b7 b1c3 e8g8 f1e1 b7c5 f3d4 c5e6 c1e3 e6d4 e3d4 c6c5");

    // Ruy Lopez: Berlin Defense, Rosenthal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 a7a6");

    // Ruy Lopez: Berlin Defense, Trifunovic Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7 d1e2 d7d5");

    // Ruy Lopez: Berlin Defense, Winawer Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7 d1e2 e4d6 b5c6 b7c6 d4e5 d6b7 f3d4");

    // Ruy Lopez: Berlin Defense, Zukertort Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 f8e7 d1e2 e4d6 b5c6 b7c6 d4e5 d6b7 c2c4");

    // Ruy Lopez: Berlin Defense, l'Hermet Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 e4d6");

    // Ruy Lopez: Berlin Defense, l'Hermet Variation, Berlin Wall Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 e4d6 b5c6 d7c6 d4e5 d6f5 d1d8 e8d8");

    // Ruy Lopez: Berlin Defense, l'Hermet Variation, Westerinen Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 e4d6 b5c6 d7c6 d4e5 d6e4");

    // Ruy Lopez: Open Berlin Defense, Showalter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 e4d6 b5a4");

    // Ruy Lopez: Open Berlin Defense, l'Hermet Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g8f6 e1g1 f6e4 d2d4 e4d6 d4e5");

    // Ruy Lopez: Exchange Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6");

    // Ruy Lopez: Exchange Variation, Alekhine Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 d2d4 e5d4 d1d4 d8d4 f3d4 f8d6");

    // Ruy Lopez: Exchange Variation, Keres Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 b1c3");

    // Ruy Lopez: Exchange Variation, Lutikov Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 b7c6");

    // Ruy Lopez: Exchange Variation, Romanovsky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 b1c3 f7f6 d2d3");

    // Ruy Lopez: Exchange, Alekhine Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 d2d4 e5d4 d1d4 d8d4 f3d4 c8d7");

    // Ruy Lopez: Exchange Variation, Alapin Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 e1g1 c8g4 h2h3 h7h5");

    // Ruy Lopez: Exchange Variation, Bronstein Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 e1g1 d8d6");

    // Ruy Lopez: Exchange Variation, Gligoric Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 e1g1 f7f6");

    // Ruy Lopez: Exchange Variation, King's Bishop Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 e1g1 f8d6");

    // Ruy Lopez: Exchange Variation, Normal Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5c6 d7c6 e1g1");

    // Ruy Lopez: Bird's Defense Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 c6d4");

    // Ruy Lopez: Morphy Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6");

    // Ruy Lopez: Morphy Defense, Alapin's Defense Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 f8b4");

    // Ruy Lopez: Morphy Defense, Caro Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 b7b5");

    // Ruy Lopez: Morphy Defense, Classical Defense Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 f8c5");

    // Ruy Lopez: Morphy Defense, Cozio Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8e7");

    // Ruy Lopez: Morphy Defense, Fianchetto Defense Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g7g6");

    // Ruy Lopez: Morphy Defense, Graz Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 b7b5 a4b3 f8c5");

    // Ruy Lopez: Morphy Defense, Norwegian Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 b7b5 a4b3 c6a5");

    // Ruy Lopez: Morphy Defense, Norwegian Variation, Nightingale Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 b7b5 a4b3 c6a5 b3f7");

    // Ruy Lopez: Morphy Defense, Schliemann Defense Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 f7f5");

    // Ruy Lopez: Morphy Defense, Schliemann Defense Deferred, Jaenisch Gambit Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 f7f5 e4f5");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 b1c3");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 c2c4");

    // Ruy Lopez: Noah's Ark Trap
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 b7b5 a4b3 d7d6 d2d4 c6d4 f3d4 e5d4 d1d4 c7c5");

    // Ruy Lopez: Closed, Kecskemet Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 e1g1 c8d7 c2c3 g8f6 d2d4 f8e7 b1d2 e8g8 f1e1 d7e8");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 e1g1");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 a4c6 b7c6 d2d4");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 a4c6 b7c6 d2d4 f7f6");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 c2c3");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 c2c3 f7f5 e4f5 c8f5 e1g1");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense, Siesta Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 c2c3 f7f5");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 c2c3 c8d7");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 d7d6 c2c3 c8d7 d2d4 g8e7");

    // Ruy Lopez: Morphy Defense, Modern Steinitz Defense, Fianchetto Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 g7g6 c2c3 a7a6 b5a4 d7d6 d2d4 c8d7");

    // Ruy Lopez: Morphy Defense, Anderssen Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 d2d3");

    // Ruy Lopez: Morphy Defense, Bayreuth Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 a4c6");

    // Ruy Lopez: Morphy Defense, Duras Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 d2d3 d7d6 c2c4");

    // Ruy Lopez: Morphy Defense, Jaffe Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 c2c3");

    // Ruy Lopez: Morphy Defense, Mackenzie Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 d2d4");

    // Ruy Lopez: Morphy Defense, Tarrasch Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 b1c3");

    // Ruy Lopez: Morphy Defense, Wormald Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 d1e2");

    // Ruy Lopez: Wormald Attack, Grünfeld Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 d1e2 b7b5 a4b3 f8e7 d2d4 d7d6 c2c3 c8g4");

    // Ruy Lopez: Brix Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 g7g6");

    // Ruy Lopez: Central Countergambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 d7d5");

    // Ruy Lopez: Morphy Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1");

    // Ruy Lopez: Morphy Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 b7b5 a4b3 d7d6");

    // Ruy Lopez: Morphy Defense, Arkhangelsk Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 b7b5 a4b3 c8b7");

    // Ruy Lopez: Morphy Defense, Møller Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8c5");

    // Ruy Lopez: Morphy Defense, Neo-Arkhangelsk Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 b7b5 a4b3 f8c5");

    // Ruy Lopez: Morphy Defense, Wing Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 b7b5 a4b3 f8e7 a2a4");

    // Ruy Lopez: Rabinovich Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 b7b5 a4b3 d7d6 f3g5 d6d5 e4d5 c6d4 f1e1 f8c5 e1e5 e8f8");

    // Ruy Lopez: Morphy Defense, Steinitz Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 d7d6");

    // Ruy Lopez: Morphy Defense, Steinitz Deferred
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 d7d6 a4c6 b7c6 d2d4 f6e4");

    // Ruy Lopez: Steinitz Defense Deferred, Boleslavsky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 d7d6 a4c6 b7c6 d2d4 f6e4 f1e1 f7f5 d4e5 d6d5 b1c3");

    // Ruy Lopez: Steinitz Defense Deferred, Lipnitsky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 d7d6 a4c6 b7c6 d2d4 c8g4");

    // Ruy Lopez: Morphy Defense, Tartakower Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d1e2");

    // Ruy Lopez: Open
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4");

    // Ruy Lopez: Open
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4");

    // Ruy Lopez: Open
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3");

    // Ruy Lopez: Open
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5");

    // Ruy Lopez: Open, Berger Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 a2a4 c6d4 f3d4 e5d4 b1c3");

    // Ruy Lopez: Open, Bernstein Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 b1d2");

    // Ruy Lopez: Open, Bernstein Variation, Luther Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 b1d2 f8c5 d1e1");

    // Ruy Lopez: Open, Friess Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 f3e5");

    // Ruy Lopez: Open, Harksen Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 c2c4");

    // Ruy Lopez: Open, Karpov Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 b1d2 e4c5 c2c3 d5d4 f3g5");

    // Ruy Lopez: Open, Knorre Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 b1c3");

    // Ruy Lopez: Open, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6");

    // Ruy Lopez: Open, Richter Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 d4d5");

    // Ruy Lopez: Open, Riga Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 e5d4");

    // Ruy Lopez: Open, Schlechter Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 a2a4 c6d4");

    // Ruy Lopez: Open, Skipworth Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 f1e1 d7d5");

    // Ruy Lopez: Open, Zukertort Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c6e7");

    // Ruy Lopez: Open, Howell Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 d1e2");

    // Ruy Lopez: Open, Howell Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 d1e2 f8e7 c2c4");

    // Ruy Lopez: Open, Howell Attack, Ekstrom Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 d1e2 f8e7 f1d1 e8g8 c2c4 b5c4 b3c4 d8d7");

    // Ruy Lopez: Open
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3");

    // Ruy Lopez: Open, Berlin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 e4c5");

    // Ruy Lopez: Open, Dilworth Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8c5 b1d2 e8g8 b3c2 e4f2");

    // Ruy Lopez: Open, Italian Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8c5");

    // Ruy Lopez: Open, Motzko Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8c5 d1d3");

    // Ruy Lopez: Open, Motzko Attack, Nenarokov Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8c5 d1d3 c6e7");

    // Ruy Lopez: Open, St. Petersburg Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8c5 b1d2");

    // Ruy Lopez: Open, Breslau Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8e7 f1e1 e8g8 f3d4 c6e5");

    // Ruy Lopez: Open, Classical Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8e7");

    // Ruy Lopez: Open, Classical Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 b1d2 e4c5 c2c3 f8e7");

    // Ruy Lopez: Open, Classical Defense, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 f8e7 f1e1 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3");

    // Ruy Lopez: Open, Malkin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8e7 b1d2 e8g8 d1e2");

    // Ruy Lopez: Open, Tarrasch Trap
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f6e4 d2d4 b7b5 a4b3 d7d5 d4e5 c8e6 c2c3 f8e7 f1e1 e8g8 f3d4 d8d7 d4e6 f7e6 e1e4");

    // Ruy Lopez: Closed
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7");

    // Ruy Lopez: Closed, Basque Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d2d4 e5d4 e4e5 f6e4 c2c3");

    // Ruy Lopez: Closed, Center Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d2d4");

    // Ruy Lopez: Closed, Center Attack, Basque Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d2d4 e5d4 e4e5 f6e4 c2c3 d4c3");

    // Ruy Lopez: Closed, Martinez Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d2d3");

    // Ruy Lopez: Closed, Morphy Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 b1c3");

    // Ruy Lopez: Closed, Delayed Exchange
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 a4c6");

    // Ruy Lopez: Closed, Worrall Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d1e2");

    // Ruy Lopez: Closed, Worrall Attack, Castling Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d1e2 b7b5 a4b3 e8g8");

    // Ruy Lopez: Closed, Worrall Attack, Castling Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 d1e2 f8e7 e1g1 b7b5 a4b3 e8g8 c2c3 d7d5 d2d3");

    // Ruy Lopez: Closed, Worrall Attack, Delayed Castling Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 d1e2 b7b5 a4b3 d7d6");

    // Ruy Lopez: Closed, Averbakh Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 d7d6");

    // Ruy Lopez: Closed
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3");

    // Ruy Lopez: Closed
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8");

    // Ruy Lopez: Closed, Alekhine Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 c6a5 b3c2 c7c5 d2d4 d8c7 b1d2 e8g8 d2f1 c8g4 f1e3 g4f3 d1f3");

    // Ruy Lopez: Closed, Anti-Marshall
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 a2a4");

    // Ruy Lopez: Closed, Balla Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 c6a5 b3c2 c7c5 d2d4 d8c7 a2a4");

    // Ruy Lopez: Closed, Leonhardt Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 c6a5 b3c2 c7c5 d2d4 d8c7 h2h3 a5c6 d4d5 c6b8 b1d2 g7g5");

    // Ruy Lopez: Closed, Rosen Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 d2d4");

    // Ruy Lopez: Closed, Trajkovic Counterattack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 c8b7");

    // Ruy Lopez: Noah's Ark Trap
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 d2d4 c6d4 f3d4 e5d4 d1d4 c7c5");

    // Ruy Lopez: Marshall Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5");

    // Ruy Lopez: Marshall Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 a2a4 c8b7");

    // Ruy Lopez: Marshall Attack, Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 f3e5 c6e5 e1e5 c7c6 d2d4");

    // Ruy Lopez: Marshall Attack, Main Line, Spassky Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 f3e5 c6e5 e1e5 c7c6 d2d4 e7d6 e5e1 d8h4 g2g3 h4h3 c1e3 c8g4 d1d3 a8e8 b1d2 e8e6 a2a4 h3h5");

    // Ruy Lopez: Marshall Attack, Modern Main Line
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 f3e5 c6e5 e1e5 c7c6 d2d4 e7d6 e5e1 d8h4 g2g3 h4h3");

    // Ruy Lopez: Marshall Attack, Modern Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 f3e5 c6e5 e1e5 c7c6");

    // Ruy Lopez: Marshall Attack, Original Marshall Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 f3e5 c6e5 e1e5 d5f6");

    // Ruy Lopez: Marshall Attack, Re3 Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 f6d5 f3e5 c6e5 e1e5 c7c6 b3d5 c6d5 d2d4 e7d6 e5e3");

    // Ruy Lopez: Marshall Attack, Steiner Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 c2c3 d7d5 e4d5 e5e4");

    // Ruy Lopez: Closed
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8");

    // Ruy Lopez: Closed, Lutikov Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 b3c2");

    // Ruy Lopez: Closed, Pilnik Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 e8g8 d2d3 d7d6 c2c3");

    // Ruy Lopez: Closed, Suetin Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 a2a3");

    // Ruy Lopez: Closed, Bogoljubow Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 d2d4 c8g4");

    // Ruy Lopez: Closed, Yates Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 d2d4");

    // Ruy Lopez: Closed, Yates Variation, Short Attack
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 d2d4 c8g4 a2a4");

    // Ruy Lopez: Closed
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3");

    // Ruy Lopez: Closed, Flohr System
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c8b7");

    // Ruy Lopez: Closed, Karpov Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 f6d7");

    // Ruy Lopez: Closed, Kholmov Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c8e6");

    // Ruy Lopez: Closed, Smyslov-Breyer-Zaitsev Hybrid
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c8b7 d2d4 f8e8 b1d2 e7f8 a2a3 h7h6");

    // Ruy Lopez: Closed, Zaitsev System
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 f8e8");

    // Ruy Lopez: Closed, Smyslov Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 h7h6");

    // Ruy Lopez: Closed, Breyer Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6b8");

    // Ruy Lopez: Closed, Breyer Defense, Quiet Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6b8 d2d3");

    // Ruy Lopez: Closed, Breyer
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6b8 d2d4");

    // Ruy Lopez: Closed, Breyer Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6b8 d2d4 b8d7 b1d2 c8b7 b3c2 c7c5");

    // Ruy Lopez: Closed, Breyer Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6b8 d2d4 b8d7 f3h4");

    // Ruy Lopez: Closed, Breyer Defense, Zaitsev Hybrid
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6b8 d2d4 b8d7");

    // Ruy Lopez: Closed, Borisenko Variation
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 a5c6");

    // Ruy Lopez: Closed, Chigorin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2");

    // Ruy Lopez: Closed, Chigorin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5");

    // Ruy Lopez: Closed, Chigorin Defense, Gajewski Gambit
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 d6d5");

    // Ruy Lopez: Closed, Keres Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 f6d7");

    // Ruy Lopez: Closed, Rossolimo Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c6 d2d4 d8c7");

    // Ruy Lopez: Closed, Chigorin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5");

    // Ruy Lopez: Closed, Chigorin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 d8c7");

    // Ruy Lopez: Closed, Chigorin, Yugoslav System
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 d8c7 b1d2 c8d7 d2f1 f8e8 f1e3 g7g6");

    // Ruy Lopez: Closed, Chigorin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 d8c7 b1d2 a5c6");

    // Ruy Lopez: Closed, Chigorin Defense
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 d8c7 b1d2 a5c6 d4c5");

    // Ruy Lopez: Closed, Chigorin Defense, Panov System
    AddLine("e2e4 e7e5 g1f3 b8c6 f1b5 a7a6 b5a4 g8f6 e1g1 f8e7 f1e1 b7b5 a4b3 d7d6 c2c3 e8g8 h2h3 c6a5 b3c2 c7c5 d2d4 d8c7 b1d2 c5d4 c3d4");

    // 1. d4

    // English Opening: Symmetrical Variation, Anti-Benoni Variation, Kasparov-Vaganian Gambit
    AddLine("d2d4 g8f6 c2c4 c7c5 g1f3 c5d4 f3d4 e7e5 d4b5 d7d5");

    // Australian Defense
    AddLine("d2d4 b8a6");

    // Benoni Defense: Franco-Sicilian Hybrid
    AddLine("d2d4 e7e6 c2c4 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 e2e4 f8g7 g1f3 g8e7");

    // Borg Defense: Borg Gambit
    AddLine("d2d4 g7g5");

    // Colle System: Pterodactyl Variation
    AddLine("d2d4 g7g6 g1f3 f8g7 e2e3 c7c5 f1d3 d8a5");

    // Colle System: Siroccopteryx Variation
    AddLine("d2d4 g7g6 g1f3 f8g7 e2e3 c7c5 f1d3 c5d4 f3d4 d8a5");

    // English Defense
    AddLine("d2d4 b7b6");

    // English Defense
    AddLine("d2d4 e7e6 c2c4 b7b6");

    // English Defense: Eastbourne Gambit
    AddLine("d2d4 b7b6 c2c4 c8b7 b1c3 e7e5");

    // English Defense: Perrin Variation
    AddLine("d2d4 e7e6 c2c4 b7b6 e2e4 c8b7 f1d3 b8c6");

    // English Defense: Poli Gambit
    AddLine("d2d4 e7e6 c2c4 b7b6 e2e4 c8b7 f2f3 f7f5 e4f5 g8h6");

    // Englund Gambit
    AddLine("d2d4 e7e5");

    // Englund Gambit Declined
    AddLine("d2d4 e7e5 d4d5");

    // Englund Gambit Declined: Diemer Counterattack
    AddLine("d2d4 e7e5 d4d5 f8c5 e2e4 d8h4");

    // Englund Gambit Declined: Reversed Alekhine
    AddLine("d2d4 e7e5 g1f3");

    // Englund Gambit Declined: Reversed Brooklyn
    AddLine("d2d4 e7e5 g1f3 e5e4 f3g1");

    // Englund Gambit Declined: Reversed French
    AddLine("d2d4 e7e5 e2e3");

    // Englund Gambit Declined: Reversed Krebs
    AddLine("d2d4 e7e5 g1f3 e5e4");

    // Englund Gambit Declined: Reversed Mokele Mbembe
    AddLine("d2d4 e7e5 g1f3 e5e4 f3e5");

    // Englund Gambit: Felbecker Gambit
    AddLine("d2d4 e7e5 d4e5 b8c6 g1f3 f8c5");

    // Englund Gambit: Hartlaub-Charlick Gambit
    AddLine("d2d4 e7e5 d4e5 d7d6");

    // Englund Gambit: Main Line
    AddLine("d2d4 e7e5 d4e5 b8c6 g1f3 d8e7");

    // Englund Gambit: Mosquito Gambit
    AddLine("d2d4 e7e5 d4e5 d8h4");

    // Englund Gambit: Soller Gambit
    AddLine("d2d4 e7e5 d4e5 f7f6");

    // Englund Gambit: Soller Gambit Deferred
    AddLine("d2d4 e7e5 d4e5 b8c6 g1f3 f7f6");

    // Englund Gambit: Stockholm Variation
    AddLine("d2d4 e7e5 d4e5 b8c6 g1f3 d8e7 d1d5");

    // Englund Gambit: Zilbermints Gambit
    AddLine("d2d4 e7e5 d4e5 b8c6 g1f3 g8e7");

    // Horwitz Defense
    AddLine("d2d4 e7e6");

    // Horwitz Defense: Zilbermints Gambit
    AddLine("d2d4 e7e6 c2c4 e6e5");

    // Kangaroo Defense
    AddLine("d2d4 e7e6 c2c4 f8b4");

    // Kangaroo Defense: Keres Defense, Transpositional Variation
    AddLine("d2d4 e7e6 c2c4 f8b4 b1c3");

    // Mikenas Defense
    AddLine("d2d4 b8c6");

    // Mikenas Defense: Cannstatter Variation
    AddLine("d2d4 b8c6 c2c4 e7e5 d4d5 c6d4");

    // Mikenas Defense: Lithuanian Variation
    AddLine("d2d4 b8c6 c2c4 e7e5 d4d5 c6e7");

    // Mikenas Defense: Pozarek Gambit
    AddLine("d2d4 b8c6 c2c4 e7e5 d4e5 c6e5 b1c3 e5c4");

    // Modern Defense: Beefeater Variation
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 c7c5 d4d5 g7c3 b2c3 f7f5");

    // Modern Defense: Lizard Defense, Pirc-Diemer Gambit
    AddLine("d2d4 g7g6 h2h4 g8f6 h4h5");

    // Montevideo Defense
    AddLine("d2d4 b8c6 d4d5 c6b8");

    // Polish Defense
    AddLine("d2d4 b7b5");

    // Polish Defense: Spassky Gambit Accepted
    AddLine("d2d4 b7b5 e2e4 c8b7 f1b5");

    // Pterodactyl Defense: Central, Benoni Beefeater Pterodactyl
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 c7c5 d4d5 d7d6 e2e4 g7c3 b2c3 d8a5");

    // Pterodactyl Defense: Central, Benoni Pterodactyl
    AddLine("d2d4 g7g6 c2c4 f8g7 e2e4 c7c5 d4d5 d8a5");

    // Pterodactyl Defense: Fianchetto, Queen Benoni Pterodactyl
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 c7c5 d4d5 d8a5");

    // Pterodactyl Defense: Fianchetto, Queen Pteranodon
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 c7c5 d4d5 g7c3 b2c3 d8a5");

    // Pterodactyl Defense: Fianchetto, Queen Pterodactyl
    AddLine("d2d4 g7g6 g1f3 f8g7 g2g3 c7c5 f1g2 d8a5");

    // Pterodactyl Defense: Queen Pterodactyl, Quiet Line
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 c7c5 e2e3");

    // Queen's Pawn Game
    AddLine("d2d4");

    // Queen's Pawn Game: Anglo-Slav Opening
    AddLine("d2d4 c7c6 c2c4 d7d6");

    // Queen's Pawn Game: Modern Defense
    AddLine("d2d4 g7g6");

    // Slav Indian: Kudischewitsch Gambit
    AddLine("d2d4 c7c6 g1f3 g8f6 c2c4 b7b5");

    // Zaire Defense
    AddLine("d2d4 b8c6 d4d5 c6b8 e2e4 g8f6 e4e5 f6g8");

    // Modern Defense
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 d7d6");

    // Modern Defense: Neo-Modern Defense
    AddLine("d2d4 g7g6 c2c4 f8g7 e2e4 e7e5");

    // Old Indian Defense
    AddLine("d2d4 d7d6 c2c4");

    // Queen's Pawn Game
    AddLine("d2d4 d7d6");

    // Queen's Pawn Game: Rossolimo Variation
    AddLine("d2d4 d7d6 g1f3 g7g6");

    // Rat Defense: English Rat
    AddLine("d2d4 d7d6 c2c4 e7e5");

    // Rat Defense: English Rat, Lisbon Gambit
    AddLine("d2d4 d7d6 c2c4 e7e5 d4e5 b8c6");

    // Rat Defense: English Rat, Pounds Gambit
    AddLine("d2d4 d7d6 c2c4 e7e5 d4e5 c8e6");

    // Robatsch Defense: Rossolimo Variation
    AddLine("d2d4 d7d6 g1f3 g7g6 c2c4 f8g7 e2e4 c8g4");

    // Wade Defense
    AddLine("d2d4 d7d6 g1f3 c8g4");

    // Zukertort Opening: Wade Defense, Chigorin Plan
    AddLine("d2d4 d7d6 g1f3 c8g4 c2c4 b8d7 d1b3 a8b8");

    // Modern Defense: Averbakh System
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 d7d6 e2e4");

    // Modern Defense: Averbakh Variation, Pseudo-Sämisch
    AddLine("d2d4 g7g6 c2c4 f8g7 e2e4 d7d6 c1e3 g8f6 f2f3");

    // Modern Defense: Kotov Variation
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 d7d6 e2e4 b8c6");

    // Modern Defense: Randspringer Variation
    AddLine("d2d4 g7g6 c2c4 f8g7 b1c3 d7d6 e2e4 f7f5");

    // Pterodactyl Defense: Central, Bogolubovia
    AddLine("d2d4 g7g6 c2c4 f8g7 e2e4 d7d6 b1c3 c7c5 g1e2 d8a5");

    // Benoni Defense: Benoni Gambit Accepted
    AddLine("d2d4 c7c5 d4c5");

    // Benoni Defense: Benoni Gambit, Schlenker Defense
    AddLine("d2d4 c7c5 d4c5 b8a6");

    // Benoni Defense: Benoni-Indian Defense
    AddLine("d2d4 c7c5 d4d5 g8f6");

    // Benoni Defense: Benoni-Indian Defense, Kingside Move Order
    AddLine("d2d4 c7c5 d4d5 g8f6 g1f3");

    // Benoni Defense: Benoni-Staunton Gambit
    AddLine("d2d4 c7c5 d4d5 f7f5 e2e4");

    // Benoni Defense: Cormorant Gambit
    AddLine("d2d4 c7c5 d4c5 b7b6");

    // Benoni Defense: Hawk Variation
    AddLine("d2d4 g8f6 g1f3 c7c5 d4d5 c5c4");

    // Benoni Defense: Old Benoni
    AddLine("d2d4 c7c5");

    // Benoni Defense: Old Benoni
    AddLine("d2d4 c7c5 d4d5");

    // Benoni Defense: Old Benoni
    AddLine("d2d4 c7c5 d4d5 d7d6");

    // Benoni Defense: Old Benoni, Mujannah Formation
    AddLine("d2d4 c7c5 d4d5 f7f5");

    // Benoni Defense: Old Benoni, Schmid Variation
    AddLine("d2d4 c7c5 d4d5 d7d6 b1c3 g7g6");

    // Benoni Defense: Snail Variation
    AddLine("d2d4 c7c5 d4d5 b8a6");

    // Benoni Defense: Woozle
    AddLine("d2d4 c7c5 d4d5 g8f6 b1c3 d8a5");

    // Benoni Defense: Zilbermints-Benoni Gambit
    AddLine("d2d4 c7c5 b2b4");

    // Benoni Defense: Zilbermints-Benoni Gambit
    AddLine("d2d4 c7c5 g1f3 c5d4 b2b4");

    // Benoni Defense: Zilbermints-Benoni Gambit, Tamarkin Countergambit
    AddLine("d2d4 c7c5 g1f3 c5d4 b2b4 e7e5");

    // Indian Defense: Pseudo-Benko
    AddLine("d2d4 g8f6 g1f3 c7c5 d4d5 b7b5");

    // Queen's Pawn Game: Liedmann Gambit
    AddLine("d2d4 c7c5 c2c4 c5d4 e2e3");

    // Benoni Defense: Old Benoni
    AddLine("d2d4 c7c5 d4d5 e7e5");

    // Benoni Defense: Semi-Benoni
    AddLine("d2d4 c7c5 d4d5 e7e5 e2e4 d7d6");

    // Amazon Attack: Siberian Attack
    AddLine("d2d4 g8f6 b1c3 d7d5 d1d3");

    // Basque Opening
    AddLine("d2d4 g8f6 b2b3");

    // Canard Opening
    AddLine("d2d4 g8f6 f2f4");

    // Indian Defense
    AddLine("d2d4 g8f6");

    // Indian Defense: Accelerated London System
    AddLine("d2d4 g8f6 c1f4");

    // Indian Defense: Gedult Attack
    AddLine("d2d4 g8f6 f2f3 d7d5 g2g4");

    // Indian Defense: Gibbins-Weidenhagen Gambit
    AddLine("d2d4 g8f6 g2g4");

    // Indian Defense: Gibbins-Weidenhagen Gambit Accepted
    AddLine("d2d4 g8f6 g2g4 f6g4");

    // Indian Defense: Gibbins-Weidenhagen Gambit, Maltese Falcon
    AddLine("d2d4 g8f6 g2g4 f6g4 f2f3 g4f6 e2e4");

    // Indian Defense: Gibbins-Weidenhagen Gambit, Oshima Defense
    AddLine("d2d4 g8f6 g2g4 e7e5");

    // Indian Defense: Gibbins-Weidenhagen Gambit, Stummer Gambit
    AddLine("d2d4 g8f6 g2g4 f6g4 e2e4 d7d6 f1e2 g4f6 b1c3");

    // Indian Defense: Lazard Gambit
    AddLine("d2d4 g8f6 b1d2 e7e5");

    // Indian Defense: Maddigan Gambit
    AddLine("d2d4 g8f6 b1c3 e7e5");

    // Indian Defense: Omega Gambit
    AddLine("d2d4 g8f6 e2e4");

    // Indian Defense: Omega Gambit, Arafat Gambit
    AddLine("d2d4 g8f6 e2e4 f6e4 f1d3 e4f6 c1g5");

    // Indian Defense: Paleface Attack, Blackmar-Diemer Gambit Deferred
    AddLine("d2d4 g8f6 f2f3 d7d5 e2e4");

    // Indian Defense: Pawn Push Variation
    AddLine("d2d4 g8f6 d4d5");

    // Indian Defense: Reversed Chigorin Defense
    AddLine("d2d4 g8f6 b1c3 c7c5");

    // Indian Defense: Tartakower Attack
    AddLine("d2d4 g8f6 g2g3");

    // Paleface Attack
    AddLine("d2d4 g8f6 f2f3");

    // Queen's Pawn Game: Chigorin Variation
    AddLine("d2d4 g8f6 b1c3 d7d5");

    // Queen's Pawn Game: Veresov, Richter Attack
    AddLine("d2d4 g8f6 f2f3 d7d5 b1c3");

    // Trompowsky Attack
    AddLine("d2d4 g8f6 c1g5");

    // Trompowsky Attack: Borg Variation
    AddLine("d2d4 g8f6 c1g5 f6e4 g5f4 g7g5");

    // Trompowsky Attack: Classical Defense
    AddLine("d2d4 g8f6 c1g5 e7e6");

    // Trompowsky Attack: Classical Defense, Big Center Variation
    AddLine("d2d4 g8f6 c1g5 e7e6 e2e4");

    // Trompowsky Attack: Edge Variation
    AddLine("d2d4 g8f6 c1g5 f6e4 g5h4");

    // Trompowsky Attack: Edge Variation, Hergert Gambit
    AddLine("d2d4 g8f6 c1g5 f6e4 g5h4 c7c6 b1d2 d8a5 c2c3 e4d2 d1d2 d7d5 e2e4");

    // Trompowsky Attack: Edge Variation, Hergert Gambit
    AddLine("d2d4 g8f6 c1g5 f6e4 g5h4 d7d5 f2f3 e4f6 b1c3 c8f5 e2e4");

    // Trompowsky Attack: Poisoned Pawn Variation
    AddLine("d2d4 g8f6 c1g5 c7c5 d4d5 d8b6 b1c3");

    // Trompowsky Attack: Raptor Variation
    AddLine("d2d4 g8f6 c1g5 f6e4 h2h4");

    // Trompowsky Attack: Raptor Variation, Hergert Gambit
    AddLine("d2d4 g8f6 c1g5 f6e4 h2h4 e4g5 h4g5 e7e5");

    // Döry Defense
    AddLine("d2d4 g8f6 g1f3 f6e4");

    // Indian Defense: Czech-Indian
    AddLine("d2d4 g8f6 g1f3 c7c6");

    // Indian Defense: Knights Variation
    AddLine("d2d4 g8f6 g1f3");

    // Indian Defense: Knights Variation, Alburt-Miles Variation
    AddLine("d2d4 g8f6 g1f3 a7a6");

    // Indian Defense: London System
    AddLine("d2d4 g8f6 g1f3 e7e6 c1f4");

    // Indian Defense: Polish Variation
    AddLine("d2d4 g8f6 g1f3 b7b5");

    // Indian Defense: Spielmann-Indian
    AddLine("d2d4 g8f6 g1f3 c7c5");

    // Indian Defense: Wade-Tartakower Defense
    AddLine("d2d4 g8f6 g1f3 d7d6");

    // Queen's Pawn Game: Torre Attack, Breyer Variation
    AddLine("d2d4 g8f6 g1f3 e7e6 c1g5 d7d5 e2e3 c7c5 c2c3 d8b6");

    // Queen's Pawn Game: Veresov Attack, Classical Defense
    AddLine("d2d4 g8f6 g1f3 e7e6 b1c3 d7d5 c1g5");

    // Torre Attack: Classical Defense
    AddLine("d2d4 g8f6 g1f3 e7e6 c1g5");

    // Torre Attack: Classical Defense, Nimzowitsch Variation
    AddLine("d2d4 g8f6 g1f3 e7e6 c1g5 h7h6");

    // Torre Attack: Classical Defense, Petrosian Gambit
    AddLine("d2d4 g8f6 g1f3 e7e6 c1g5 c7c5 e2e3 b7b6 d4d5");

    // Torre Attack: Wagner Gambit
    AddLine("d2d4 g8f6 g1f3 e7e6 c1g5 c7c5 e2e4");

    // Yusupov-Rubinstein System
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3");

    // Indian Defense: Schnepper Gambit
    AddLine("d2d4 g8f6 g1f3 b7b6 c2c3 e7e5");

    // Marienbad System
    AddLine("d2d4 g8f6 g1f3 b7b6 g2g3 c8b7 f1g2 c7c5");

    // Marienbad System: Berg Variation
    AddLine("d2d4 g8f6 g1f3 b7b6 g2g3 c8b7 f1g2 c7c5 c2c4 c5d4 d1d4");

    // Pseudo Queen's Indian Defense
    AddLine("d2d4 g8f6 g1f3 b7b6");

    // Pseudo Queen's Indian Defense
    AddLine("d2d4 g8f6 g1f3 b7b6 e2e3 c8b7 f1d3 e7e6 b1d2 c7c5 b2b3 f8e7");

    // East Indian Defense
    AddLine("d2d4 g8f6 g1f3 g7g6");

    // Indian Defense: Colle System, King's Indian Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 e2e3 f8g7 f1d3 d7d6");

    // London System
    AddLine("d2d4 g8f6 g1f3 g7g6 c1f4");

    // London System
    AddLine("d2d4 g8f6 g1f3 g7g6 c1f4 f8g7 e2e3");

    // London System
    AddLine("d2d4 g8f6 g1f3 g7g6 c1f4 f8g7 e2e3 d7d6");

    // London System, with Bd3
    AddLine("d2d4 g8f6 g1f3 g7g6 c1f4 f8g7 e2e3 d7d6 f1d3");

    // London System, with Be2
    AddLine("d2d4 g8f6 g1f3 g7g6 c1f4 f8g7 e2e3 d7d6 f1e2");

    // London System, with Be2
    AddLine("d2d4 g8f6 g1f3 g7g6 c1f4 f8g7 e2e3 d7d6 f1e2 e8g8");

    // London System, with Be2
    AddLine("d2d4 g8f6 g1f3 g7g6 c1f4 f8g7 e2e3 d7d6 h2h3 c7c5 f1e2");

    // Queen's Pawn Game: Barry Attack
    AddLine("d2d4 g8f6 g1f3 g7g6 b1c3 d7d5 c1f4");

    // Queen's Pawn Game: Barry Attack
    AddLine("d2d4 g8f6 g1f3 g7g6 b1c3 d7d5 c1f4 f8g7");

    // Queen's Pawn Game: Barry Attack, Grünfeld Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 b1c3 d7d5 c1f4 f8g7 e2e3 e8g8 f1e2");

    // Queen's Pawn Game: Barry Attack, Tarzan Attack
    AddLine("d2d4 g8f6 g1f3 g7g6 b1c3 d7d5 c1f4 f8g7 d1d2");

    // Queen's Pawn Game: Torre Attack, Grünfeld Variation, Main Line
    AddLine("d2d4 g8f6 g1f3 g7g6 c1g5 f8g7 b1d2 d7d5 e2e3 e8g8");

    // Torre Attack: Fianchetto Defense
    AddLine("d2d4 g8f6 g1f3 g7g6 c1g5");

    // Torre Attack: Fianchetto Defense, Euwe Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 c1g5 f8g7 b1d2 c7c5");

    // Indian Defense: Przepiorka Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 g2g3");

    // Indian Defense: Medusa Gambit
    AddLine("d2d4 g8f6 c2c4 g7g5");

    // Indian Defense: Normal Variation
    AddLine("d2d4 g8f6 c2c4");

    // Indian Defense: Pyrenees Gambit
    AddLine("d2d4 g8f6 c2c4 b7b5");

    // Mexican Defense
    AddLine("d2d4 g8f6 c2c4 b8c6");

    // Mexican Defense: Horsefly Gambit
    AddLine("d2d4 g8f6 c2c4 b8c6 d4d5 c6e5 f2f4");

    // Queen's Indian Accelerated
    AddLine("d2d4 g8f6 c2c4 b7b6");

    // Slav Indian
    AddLine("d2d4 g8f6 c2c4 c7c6");

    // Indian Defense: Budapest Gambit
    AddLine("d2d4 g8f6 c2c4 e7e5");

    // Indian Defense: Budapest Gambit Accepted
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5");

    // Indian Defense: Budapest Gambit Accepted, Fajarowicz Defense
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6e4");

    // Indian Defense: Budapest Gambit Accepted, Fajarowicz Defense, Bonsdorf Variation
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6e4 a2a3");

    // Indian Defense: Budapest Gambit Accepted, Fajarowicz Defense, Steiner Variation
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6e4 d1c2");

    // Indian Defense: Budapest Gambit Accepted, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6g4");

    // Indian Defense: Budapest Gambit Accepted, Main Line, Adler Variation
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6g4 g1f3");

    // Indian Defense: Budapest Gambit Accepted, Main Line, Alekhine Variation
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6g4 e2e4");

    // Indian Defense: Budapest Gambit Accepted, Main Line, Alekhine Variation, Abonyi Variation
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6g4 e2e4 g4e5");

    // Indian Defense: Budapest Gambit Accepted, Main Line, Alekhine Variation, Tartakower Defense
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6g4 e2e4 d7d6");

    // Indian Defense: Budapest Gambit Accepted, Main Line, Rubinstein Variation
    AddLine("d2d4 g8f6 c2c4 e7e5 d4e5 f6g4 c1f4");

    // Old Indian Defense
    AddLine("d2d4 g8f6 c2c4 d7d6");

    // Old Indian Defense: Aged Gibbon Gambit
    AddLine("d2d4 g8f6 c2c4 d7d6 g2g4");

    // Old Indian Defense: Czech Variation, with Nc3
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 c7c6");

    // Old Indian Defense: Czech Variation, with Nf3
    AddLine("d2d4 g8f6 c2c4 d7d6 g1f3 c7c6");

    // Old Indian Defense: Janowski Variation
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 c8f5");

    // Old Indian Defense: Janowski Variation, Fianchetto Variation
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 c8f5 g2g3");

    // Old Indian Defense: Janowski Variation, Grinberg Gambit
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 c8f5 e2e4");

    // Old Indian Defense: Janowski Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 c8f5 f2f3");

    // Old Indian Defense: Duz-Khotimirsky Variation
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 e7e5 e2e3 b8d7 f1d3");

    // Old Indian Defense: Tartakower-Indian
    AddLine("d2d4 g8f6 c2c4 d7d6 g1f3 c8g4");

    // Old Indian Defense: Two Knights Variation
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 e7e5 g1f3");

    // Old Indian Defense: Ukrainian Variation
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 e7e5");

    // Old Indian Defense: Normal Variation
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 b8d7 e2e4 e7e5 g1f3");

    // Benoni Defense
    AddLine("d2d4 g8f6 c2c4 c7c5");

    // Benoni Defense: Czech Benoni Defense
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e5");

    // Benoni Defense: Hromádka System
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 d7d6");

    // Benoni Defense: King's Indian System
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e5 b1c3 d7d6 e2e4 g7g6");

    // Benoni Defense: Weenink Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4c5 e7e6");

    // Grünfeld Defense: Three Knights Variation, Burille Variation, Reversed Tarrasch
    AddLine("d2d4 g8f6 c2c4 c7c5 e2e3 g7g6 b1c3 f8g7 g1f3 e8g8 f1e2 c5d4 e3d4 d7d5 e1g1 b8c6");

    // Vulture Defense
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 f6e4");

    // Benko Gambit
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5");

    // Benko Gambit Accepted
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6");

    // Benko Gambit Accepted: Dlugy Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 f2f3");

    // Benko Gambit Accepted: Modern Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 e2e3");

    // Benko Gambit Accepted: Pawn Return Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5b6");

    // Benko Gambit Declined: Bishop Attack
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c1g5");

    // Benko Gambit Declined: Hjørring Countergambit
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 e2e4");

    // Benko Gambit Declined: Main Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 g1f3");

    // Benko Gambit Declined: Pseudo-Sämisch
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 f2f3");

    // Benko Gambit Declined: Quiet Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 b1d2");

    // Benko Gambit Declined: Sosonko Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 a2a4");

    // Benko Gambit: Mutkin Countergambit
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 g2g4");

    // Benko Gambit: Nescafe Frappe Attack
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b1c3 a6b5 e2e4 b5b4 c3b5 d7d6 f1c4");

    // Benko Gambit: Zaitsev System
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b1c3");

    // Benko Gambit: Zaitsev Variation, Nescafe Frappe Attack
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b1c3 a6b5 e2e4 b5b4 c3b5");

    // Benko Gambit Accepted: Central Storming Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 g7g6 b1c3 c8a6 f2f4");

    // Benko Gambit Accepted: Fianchetto Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 g7g6 b1c3 c8a6 g2g3 d7d6 f1g2 f8g7 g1f3");

    // Benko Gambit Accepted: Fully Accepted Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6");

    // Benko Gambit: Fianchetto Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 c8a6 b1c3 d7d6 g1f3 g7g6 g2g3");

    // Benko Gambit: Nd2 Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 c8a6 b1c3 d7d6 g1f3 g7g6 f3d2");

    // Benko Gambit
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 g7g6 b1c3 c8a6 e2e4 a6f1 e1f1 d7d6 g2g3");

    // Benko Gambit Accepted: King Walk Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 g7g6 b1c3 c8a6 g1f3 d7d6 e2e4 a6f1 e1f1 f8g7 g2g3 e8g8 f1g2");

    // Benko Gambit Accepted: Yugoslav
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 c8a6 b1c3 d7d6 e2e4");

    // Benko Gambit Accepted: Yugoslav
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 b7b5 c4b5 a7a6 b5a6 g7g6 b1c3 c8a6 e2e4 a6f1 e1f1 d7d6 g1e2");

    // Benoni Defense: Modern Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6");

    // Benoni Defense: Modern Variation, Snake Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 f8d6");

    // Benoni Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6");

    // Benoni Defense: Fianchetto Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 g2g3");

    // Benoni Defense: Knight's Tour Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 f3d2");

    // Benoni Defense: Uhlmann Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 c1g5");

    // Benoni Defense: Fianchetto Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 f1g2 f8g7 g1f3 e8g8");

    // Benoni Defense: Fianchetto Variation, Hastings Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 f1g2 f8g7 g1f3 e8g8 e1g1 b8d7");

    // Benoni Defense: Fianchetto Variation, Hastings Defense, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 f1g2 f8g7 g1f3 e8g8 e1g1 a7a6 a2a4 b8d7 f3d2 f8e8");

    // Benoni Defense: King's Pawn Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4");

    // Benoni Defense: King's Pawn Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f3 f8g7");

    // Benoni Defense: King's Pawn Line
    AddLine("d2d4 g8f6 c2c4 g7g6 f2f3 c7c5 d4d5 d7d6 e2e4 f8g7 b1c3 e7e6 c1e3 e8g8 d1d2 e6d5 c4d5");

    // Benoni Defense: King's Pawn Line, with Be3
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f3 f8g7 c1e3");

    // Benoni Defense: King's Pawn Line, with Bg5
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1g5 c7c5 d4d5");

    // Benoni Defense: King's Pawn Line, with Bg5
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f3 f8g7 c1g5");

    // Benoni Defense: King's Pawn Line, with Bg5
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1g5 c7c5 d4d5 e7e6 d1d2 e6d5 e4d5");

    // Benoni Defense: King's Pawn Line, with Nge2
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f3 f8g7 g1e2");

    // Benoni Defense: King's Pawn Line, with Nge2
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 g1e2 c7c5 d4d5 e7e6 e2g3 e6d5 c4d5");

    // Benoni Defense: Mikenas Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 e4e5");

    // Benoni Defense: Pawn Storm Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4");

    // Benoni Defense: Taimanov Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 f1b5");

    // Benoni Defense: Four Pawns Attack
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 g1f3 e8g8");

    // Benoni Defense: Four Pawns Attack
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 g1f3 e8g8 f1e2");

    // Benoni Defense: Four Pawns Attack, Main Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 g1f3 e8g8 f1e2 f8e8");

    // Benoni Defense: Four Pawns Attack, Main Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 g1f3 e8g8 f1e2 b8d7 e1g1 f8e8");

    // Benoni Defense: Four Pawns Attack, Main Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 g1f3 e8g8 f1e2 b8d7 e1g1 f8e8 f3d2");

    // Benoni Defense: Four Pawns Attack, Main Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 f2f4 f8g7 g1f3 e8g8 f1e2 a7a6 a2a4 f8e8 f3d2");

    // Benoni Defense: Classical Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 e2e4");

    // Benoni Defense: Classical Variation, New York Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 e2e4 f8g7 h2h3");

    // Benoni Defense: Classical Variation, Traditional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 e2e4 f8g7 f1e2");

    // Benoni Defense: Classical Variation, Averbakh-Grivas Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 e2e4 f8g7 c1g5");

    // Benoni Defense: Classical Variation
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 g1f3 f8g7 f1e2 e8g8");

    // Benoni Defense: Classical Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1");

    // Benoni Defense: Classical Variation, Full Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 a7a6 a2a4");

    // Benoni Defense: Classical Variation, Argentine Counterattack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 e2e4 f8g7 f1e2 e8g8 e1g1 a7a6 a2a4 c8g4");

    // Benoni Defense: Classical Variation, Czerniak Defense
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 f8e8");

    // Benoni Defense: Classical Variation, Czerniak Defense, Tal Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 f8e8 f3d2");

    // Benoni Defense: Classical Variation, Czerniak Defense, Tal Line
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 f8e8 f3d2 b8d7");

    // Benoni Defense: Classical Variation, Czerniak Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 e6d5 c4d5 d7d6 b1c3 g7g6 e2e4 f8g7 f1e2 e8g8 e1g1 f8e8 f3d2 b8a6");

    // Benoni Defense: Classical Variation, Czerniak Defense
    AddLine("d2d4 g8f6 c2c4 c7c5 d4d5 e7e6 b1c3 e6d5 c4d5 d7d6 e2e4 g7g6 g1f3 f8g7 f1e2 e8g8 e1g1 f8e8 f3d2 b8a6 f2f3");

    // Dutch Defense
    AddLine("d2d4 f7f5");

    // Dutch Defense: Alapin Variation
    AddLine("d2d4 f7f5 d1d3");

    // Dutch Defense: Barcza Variation
    AddLine("d2d4 f7f5 g1f3 g8f6 c2c3");

    // Dutch Defense: Hevendehl Gambit
    AddLine("d2d4 f7f5 g2g4 e7e5");

    // Dutch Defense: Hopton Attack
    AddLine("d2d4 f7f5 c1g5");

    // Dutch Defense: Janzen-Korchnoi Gambit
    AddLine("d2d4 f7f5 h2h3 g8f6 g2g4");

    // Dutch Defense: Kingfisher Gambit
    AddLine("d2d4 f7f5 b1c3 d7d5 e2e4");

    // Dutch Defense: Korchnoi Attack
    AddLine("d2d4 f7f5 h2h3");

    // Dutch Defense: Krejcik Gambit
    AddLine("d2d4 f7f5 g2g4");

    // Dutch Defense: Krejcik Gambit, Tate Gambit
    AddLine("d2d4 f7f5 g2g4 f5g4 e2e4 d7d5 b1c3");

    // Dutch Defense: Manhattan Gambit, Anti-Classical Line
    AddLine("d2d4 f7f5 d1d3 e7e6 g2g4");

    // Dutch Defense: Manhattan Gambit, Anti-Leningrad
    AddLine("d2d4 f7f5 d1d3 g7g6 g2g4");

    // Dutch Defense: Manhattan Gambit, Anti-Modern
    AddLine("d2d4 f7f5 d1d3 d7d6 g2g4");

    // Dutch Defense: Manhattan Gambit, Anti-Stonewall
    AddLine("d2d4 f7f5 d1d3 d7d5 g2g4");

    // Dutch Defense: Omega-Isis Gambit
    AddLine("d2d4 f7f5 g1f3 e7e5");

    // Dutch Defense: Raphael Variation
    AddLine("d2d4 f7f5 b1c3");

    // Dutch Defense: Senechaud Gambit
    AddLine("d2d4 f7f5 c1f4 e7e6 g2g4");

    // Dutch Defense: Spielmann Gambit
    AddLine("d2d4 f7f5 b1c3 g8f6 g2g4");

    // Queen's Pawn Game: Veresov Attack, Dutch System
    AddLine("d2d4 f7f5 b1c3 d7d5");

    // Dutch Defense: Blackburne Variation
    AddLine("d2d4 f7f5 g2g3 g8f6 f1g2 e7e6 g1h3");

    // Dutch Defense: Fianchetto Attack
    AddLine("d2d4 f7f5 g2g3");

    // Dutch Defense: Leningrad Variation, Carlsbad Variation
    AddLine("d2d4 f7f5 g2g3 g7g6 f1g2 f8g7 g1h3");

    // Dutch Defense: Leningrad, Basman System
    AddLine("d2d4 f7f5 g2g3 c7c6 f1g2 g7g6 g1f3 f8g7 e1g1 g8h6");

    // Dutch Defense: Semi-Leningrad Variation
    AddLine("d2d4 f7f5 g2g3 g8f6 f1g2 g7g6");

    // Dutch Defense: Blackmar's Second Gambit
    AddLine("d2d4 f7f5 e2e4 f5e4 b1c3 g8f6 f2f3");

    // Dutch Defense: Staunton Gambit
    AddLine("d2d4 f7f5 e2e4");

    // Dutch Defense: Staunton Gambit Accepted
    AddLine("d2d4 f7f5 e2e4 f5e4");

    // Dutch Defense: Staunton Gambit, American Attack
    AddLine("d2d4 f7f5 e2e4 f5e4 b1d2");

    // Dutch Defense: Staunton Gambit, Tartakower Variation
    AddLine("d2d4 f7f5 e2e4 f5e4 b1c3 g8f6 g2g4");

    // Dutch Defense: Staunton Gambit
    AddLine("d2d4 f7f5 e2e4 f5e4 b1c3 g8f6 c1g5");

    // Dutch Defense: Staunton Gambit, Alekhine Variation
    AddLine("d2d4 f7f5 e2e4 f5e4 b1c3 g8f6 c1g5 g7g6 h2h4");

    // Dutch Defense: Staunton Gambit, Chigorin Variation
    AddLine("d2d4 f7f5 e2e4 f5e4 b1c3 g8f6 c1g5 c7c6");

    // Dutch Defense: Staunton Gambit, Lasker Variation
    AddLine("d2d4 f7f5 e2e4 f5e4 b1c3 g8f6 c1g5 g7g6 f2f3");

    // Dutch Defense: Staunton Gambit, Nimzowitsch Variation
    AddLine("d2d4 f7f5 e2e4 f5e4 b1c3 g8f6 c1g5 b7b6");

    // Dutch Defense
    AddLine("d2d4 f7f5 c2c4");

    // Dutch Defense: Bellon Gambit
    AddLine("d2d4 f7f5 c2c4 e7e6 e2e4");

    // Dutch Defense: Bladel Variation
    AddLine("d2d4 f7f5 c2c4 g7g6 b1c3 g8h6");

    // Dutch Defense: Classical Variation
    AddLine("d2d4 f7f5 c2c4 e7e6");

    // Dutch Defense: Krause Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 b1c3 d7d6 g1f3 b8c6");

    // Dutch Defense: Normal Variation
    AddLine("d2d4 f7f5 c2c4 g8f6");

    // Dutch Defense: Rubinstein Variation
    AddLine("d2d4 f7f5 c2c4 e7e6 b1c3");

    // Dutch Defense: Queen's Knight Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 b1c3");

    // Dutch Defense: Fianchetto Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3");

    // Dutch Defense: Hort-Antoshin System
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 d7d6 f1g2 c7c6 b1c3 d8c7");

    // Dutch Defense: Leningrad Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 g7g6");

    // Dutch Defense: Leningrad Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 g7g6 f1g2 f8g7 g1f3");

    // Dutch Defense: Leningrad Variation, Warsaw Variation
    AddLine("d2d4 f7f5 g2g3 g8f6 f1g2 g7g6 g1f3 f8g7 e1g1 e8g8 c2c4 d7d6 b1c3 c7c6");

    // Dutch Defense: Leningrad Variation, Matulovic Variation
    AddLine("d2d4 f7f5 g2g3 g8f6 f1g2 g7g6 g1f3 f8g7 e1g1 e8g8 c2c4 d7d6 b1c3 b8c6");

    // Dutch Defense: Classical Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2");

    // Dutch Defense: Classical Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 d7d5 g1f3");

    // Dutch Defense: Nimzo-Dutch Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8b4");

    // Dutch Defense: Nimzo-Dutch Variation, Alekhine Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8b4 c1d2 b4e7");

    // Dutch Defense: Stonewall Variation, Modern Variation
    AddLine("d2d4 f7f5 c2c4 e7e6 g1f3 g8f6 g2g3 c7c6 f1g2 d7d5 e1g1 f8d6");

    // Dutch Defense: Classical Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7");

    // Dutch Defense: Classical Variation, Blackburne Attack
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1h3");

    // Dutch Defense: Alekhine Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 f6e4");

    // Dutch Defense: Classical Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8");

    // Dutch Defense: Stonewall Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d5 b1c3");

    // Dutch Defense: Stonewall Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d5");

    // Dutch Defense: Stonewall Variation, Botvinnik Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d5 b2b3");

    // Dutch Defense: Stonewall Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d5 b2b3 c7c6 c1a3");

    // Dutch Defense: Stonewall Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d5 b1c3 c7c6");

    // Dutch Defense: Stonewall Variation, Chekhover Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d5 b1c3 c7c6 d1c2 d8e8 c1g5");

    // Dutch Defense: Classical Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6");

    // Dutch Defense: Classical Variation, Buenos Aires Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6 b1c3 a7a5");

    // Dutch Defense: Classical Variation, Huisl Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6 b1c3 f6e4");

    // Dutch Defense: Classical Variation, Ilyin-Zhenevsky Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6 b1c3 d8e8");

    // Dutch Defense: Classical Variation, Ilyin-Zhenevsky Variation, Winter Variation
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6 b1c3 d8e8 f1e1");

    // Dutch Defense: Classical Variation, Ilyin-Zhenevsky Variation, Alatortsev-Lisitsyn Line
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6 b1c3 d8e8 d1c2");

    // Dutch Defense: Classical Variation, Ilyin-Zhenevsky Variation, Modern Main Line
    AddLine("d2d4 f7f5 c2c4 g8f6 g2g3 e7e6 f1g2 f8e7 g1f3 e8g8 e1g1 d7d6 b1c3 d8e8 b2b3");

    // Pterodactyl Defense: Eastern, Benoni
    AddLine("d2d4 g7g6 e2e4 f8g7 b1c3 c7c5 d4d5");

    // Pterodactyl Defense: Eastern, Benoni Pterodactyl
    AddLine("d2d4 g7g6 b1c3 f8g7 e2e4 c7c5 d4d5 d8a5");

    // Rat Defense: Small Center Defense
    AddLine("d2d4 e7e6 e2e4 d7d6");

    // Amazon Attack
    AddLine("d2d4 d7d5 d1d3");

    // Blackmar-Diemer Gambit
    AddLine("d2d4 d7d5 e2e4");

    // Blackmar-Diemer Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6");

    // Blackmar-Diemer Gambit Accepted
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3");

    // Blackmar-Diemer Gambit Accepted: Bogoljubow Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 g7g6");

    // Blackmar-Diemer Gambit Accepted: Bogoljubow Defense, Kloss Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 g7g6 f1c4 f8g7 e1g1 e8g8 g1h1");

    // Blackmar-Diemer Gambit Accepted: Bogoljubow Defense, Mad Dog Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 g7g6 f1c4 f8g7 h2h4");

    // Blackmar-Diemer Gambit Accepted: Bogoljubow Defense, Nimzowitsch Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 g7g6 f1c4 f8g7 f3e5");

    // Blackmar-Diemer Gambit Accepted: Bogoljubow Defense, Studier Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 g7g6 f1c4 f8g7 e1g1 e8g8 d1e1");

    // Blackmar-Diemer Gambit Accepted: Euwe Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 e7e6");

    // Blackmar-Diemer Gambit Accepted: Euwe Defense, Duthilleul Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 e7e6 f1d3");

    // Blackmar-Diemer Gambit Accepted: Euwe Defense, Zilbermints Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 e7e6 c1g5 f8e7 f1d3 b8c6 e1g1 c6d4 g1h1");

    // Blackmar-Diemer Gambit Accepted: Gunderam Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c8f5");

    // Blackmar-Diemer Gambit Accepted: Gunderam Defense, Stader Variation
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c8f5 f3e5 e7e6 g2g4 f5e4");

    // Blackmar-Diemer Gambit Accepted: Holwell Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 d8d6");

    // Blackmar-Diemer Gambit Accepted: Kaulich Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c7c5");

    // Blackmar-Diemer Gambit Accepted: Pietrowsky Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 b8c6");

    // Blackmar-Diemer Gambit Accepted: Ritter Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 b7b6");

    // Blackmar-Diemer Gambit Accepted: Ryder Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 d1f3");

    // Blackmar-Diemer Gambit Accepted: Schlutter Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 b8d7");

    // Blackmar-Diemer Gambit Accepted: Teichmann Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c8g4");

    // Blackmar-Diemer Gambit Accepted: Teichmann Defense, Ciesielski Variation
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c8g4 h2h3 g4f3 d1f3 c7c6 f3f2");

    // Blackmar-Diemer Gambit Accepted: Teichmann Defense, Classical Variation
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c8g4 h2h3 g4f3 d1f3 c7c6 c1e3");

    // Blackmar-Diemer Gambit Accepted: Teichmann Defense, Seidel-Hall Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c8g4 h2h3 g4f3 d1f3 c7c6 g2g4");

    // Blackmar-Diemer Gambit Accepted: Ziegler Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4f3 g1f3 c7c6");

    // Blackmar-Diemer Gambit Declined: Brombacher Countergambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 c7c5");

    // Blackmar-Diemer Gambit Declined: Elbert Countergambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e7e5");

    // Blackmar-Diemer Gambit Declined: Gedult Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 a7a6");

    // Blackmar-Diemer Gambit Declined: Lamb Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 b8c6");

    // Blackmar-Diemer Gambit Declined: Langeheinicke Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e4e3");

    // Blackmar-Diemer Gambit Declined: O'Kelly Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 c7c6");

    // Blackmar-Diemer Gambit Declined: Vienna Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 c8f5");

    // Blackmar-Diemer Gambit Declined: Weinsbach Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e7e6");

    // Blackmar-Diemer Gambit Declined: Weinsbach Defense, Pfrang Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 f2f3 e7e6 f3e4");

    // Blackmar-Diemer Gambit: Blackmar Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 f2f3");

    // Blackmar-Diemer Gambit: Diemer-Rosenberg Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 c1e3");

    // Blackmar-Diemer Gambit: Fritz Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 f1c4");

    // Blackmar-Diemer Gambit: Lemberger Countergambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 e7e5");

    // Blackmar-Diemer Gambit: Lemberger Countergambit, Endgame Variation
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 e7e5 d4e5");

    // Blackmar-Diemer Gambit: Lemberger Countergambit, Lange Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 e7e5 c3e4");

    // Blackmar-Diemer Gambit: Lemberger Countergambit, Rasmussen Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 e7e5 g1e2");

    // Blackmar-Diemer Gambit: Lemberger Countergambit, Sneiders Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 e7e5 d1h5");

    // Blackmar-Diemer Gambit: Lemberger Countergambit, Soller Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 e7e5 c1e3");

    // Blackmar-Diemer Gambit: Netherlands Variation
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 f7f5");

    // Blackmar-Diemer Gambit: Rasa-Studier Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 c1e3");

    // Blackmar-Diemer Gambit: Reversed Albin Countergambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 c7c5");

    // Blackmar-Diemer Gambit: Zeller Defense
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 c8f5");

    // Blackmar-Diemer Gambit: Zeller Defense, Soller Attack
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 c8f5 f2f3 g8f6 f1c4");

    // Blackmar-Diemer Gambit: von Popiel Gambit
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 c1g5");

    // Blackmar-Diemer Gambit: von Popiel Gambit, Zilbermints Variation
    AddLine("d2d4 d7d5 e2e4 d5e4 b1c3 g8f6 c1g5 c8f5 g5f6 e7f6 g2g4 f5g6 d1e2 f8b4 e2b5");

    // Queen's Pawn Game
    AddLine("d2d4 d7d5");

    // Queen's Pawn Game
    AddLine("d2d4 d7d5 e2e3");

    // Queen's Pawn Game
    AddLine("d2d4 d7d5 e2e3 g8f6");

    // Queen's Pawn Game: Accelerated London System
    AddLine("d2d4 d7d5 c1f4");

    // Queen's Pawn Game: Accelerated London System, Steinitz Countergambit
    AddLine("d2d4 d7d5 c1f4 c7c5");

    // Queen's Pawn Game: Accelerated London System, Steinitz Countergambit Accepted
    AddLine("d2d4 d7d5 c1f4 c7c5 d4c5");

    // Queen's Pawn Game: Accelerated London System, Steinitz Countergambit, Morris Countergambit
    AddLine("d2d4 d7d5 c1f4 c7c5 e2e4");

    // Queen's Pawn Game: Accelerated London System, Steinitz Countergambit, Morris Countergambit Accepted
    AddLine("d2d4 d7d5 c1f4 c7c5 e2e4 d5e4");

    // Queen's Pawn Game: Chigorin Variation
    AddLine("d2d4 d7d5 b1c3");

    // Queen's Pawn Game: Chigorin Variation
    AddLine("d2d4 d7d5 b1c3 e7e6");

    // Queen's Pawn Game: Chigorin Variation, Alburt Defense
    AddLine("d2d4 d7d5 b1c3 c8f5");

    // Queen's Pawn Game: Chigorin Variation, Anti-Veresov
    AddLine("d2d4 d7d5 b1c3 c8g4");

    // Queen's Pawn Game: Chigorin Variation, Fianchetto Defense
    AddLine("d2d4 g7g6 g1f3 f8g7 b1c3 d7d5");

    // Queen's Pawn Game: Chigorin Variation, Irish Gambit
    AddLine("d2d4 d7d5 b1c3 c7c5");

    // Queen's Pawn Game: Chigorin Variation, Shaviliuk Gambit
    AddLine("d2d4 d7d5 b1c3 e7e5");

    // Queen's Pawn Game: Chigorin Variation, Shropshire Defense
    AddLine("d2d4 d7d5 b1c3 h7h5");

    // Queen's Pawn Game: Hübsch Gambit
    AddLine("d2d4 g8f6 b1c3 d7d5 e2e4");

    // Queen's Pawn Game: Levitsky Attack
    AddLine("d2d4 d7d5 c1g5");

    // Queen's Pawn Game: Levitsky Attack, Welling Variation
    AddLine("d2d4 d7d5 c1g5 c8g4");

    // Queen's Pawn Game: Mason Attack
    AddLine("d2d4 d7d5 f2f4");

    // Queen's Pawn Game: Stonewall Attack
    AddLine("d2d4 d7d5 e2e3 g8f6 f1d3");

    // Queen's Pawn Game: Zurich Gambit
    AddLine("d2d4 d7d5 g2g4");

    // Rapport-Jobava System
    AddLine("d2d4 d7d5 b1c3 g8f6 c1f4");

    // Rapport-Jobava System
    AddLine("d2d4 d7d5 b1c3 g8f6 c1f4 e7e6");

    // Rapport-Jobava System
    AddLine("d2d4 d7d5 b1c3 g8f6 c1f4 g7g6");

    // Rapport-Jobava System, with e6
    AddLine("d2d4 d7d5 b1c3 e7e6 c1f4");

    // Richter-Veresov Attack
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5");

    // Richter-Veresov Attack
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5 c8f5");

    // Richter-Veresov Attack: Boyce Defense
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5 f6e4");

    // Richter-Veresov Attack: Malich Gambit
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5 c7c5 g5f6 g7f6 e2e4 d5e4 d4d5");

    // Richter-Veresov Attack: Richter Variation
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5 c8f5 f2f3");

    // Richter-Veresov Attack: Two Knights System
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5 b8d7 g1f3");

    // Richter-Veresov Attack: Two Knights System, Grünfeld Defense
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5 b8d7 g1f3 g7g6");

    // Richter-Veresov Attack: Veresov Variation
    AddLine("d2d4 g8f6 b1c3 d7d5 c1g5 c8f5 g5f6");

    // London System: Poisoned Pawn Variation
    AddLine("d2d4 g8f6 g1f3 d7d5 c1f4 c7c5 e2e3 d8b6 b1c3");

    // Queen's Gambit Declined: Baltic Defense, Pseudo-Slav
    AddLine("d2d4 d7d5 g1f3 c8f5 c2c4 e7e6 b1c3 c7c6");

    // Queen's Pawn Game: Chandler Gambit
    AddLine("d2d4 d7d5 g1f3 c7c5 g2g3 c5d4 f1g2");

    // Queen's Pawn Game: Chigorin Variation
    AddLine("d2d4 d7d5 g1f3 b8c6");

    // Queen's Pawn Game: Krause Variation
    AddLine("d2d4 d7d5 g1f3 c7c5");

    // Queen's Pawn Game: Levitsky Attack, Euwe Variation, Modern Line
    AddLine("d2d4 d7d5 g1f3 c7c6 c1g5 h7h6 g5h4 d8b6");

    // Queen's Pawn Game: London System
    AddLine("d2d4 d7d5 g1f3 g8f6 c1f4");

    // Queen's Pawn Game: London System
    AddLine("d2d4 d7d5 g1f3 g8f6 c1f4 c7c5 e2e3");

    // Queen's Pawn Game: London System
    AddLine("d2d4 d7d5 g1f3 g8f6 c1f4 c7c5 e2e3 b8c6 b1d2");

    // Queen's Pawn Game: London System
    AddLine("d2d4 d7d5 g1f3 g8f6 c1f4 c7c5 e2e3 b8c6 b1d2 e7e6 c2c3");

    // Queen's Pawn Game: London System, Pterodactyl Variation
    AddLine("d2d4 g7g6 g1f3 f8g7 c1f4 c7c5 c2c3 c5d4 c3d4 d8a5");

    // Queen's Pawn Game: London System, with e6
    AddLine("d2d4 d7d5 g1f3 e7e6 c1f4");

    // Queen's Pawn Game: London System, with e6
    AddLine("d2d4 d7d5 g1f3 e7e6 c1f4 g8f6");

    // Queen's Pawn Game: Symmetrical Variation
    AddLine("d2d4 d7d5 g1f3 g8f6");

    // Queen's Pawn Game: Symmetrical Variation, Pseudo-Catalan
    AddLine("d2d4 d7d5 g1f3 g8f6 g2g3");

    // Queen's Pawn Game: Symmetrical Variation, Pseudo-Catalan
    AddLine("d2d4 d7d5 g1f3 g8f6 g2g3 c7c6 f1g2 c8g4");

    // Queen's Pawn Game: Zilbermints Countergambit
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 b7b5");

    // Queen's Pawn Game: Zukertort Variation
    AddLine("d2d4 d7d5 g1f3");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 b1d2");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 b1d2 b8c6 c2c3");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 c2c3 b8d7");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 c2c3 b8d7 b1d2");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 c2c3 b8d7 b1d2 f8d6");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 c2c3 b8d7 b1d2 f8e7");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 c2c3 b8c6");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 c7c5 c2c3 b8c6 f1d3");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 e2e3 b8d7 f1d3");

    // Queen's Pawn Game: Torre Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 e7e6 b1d2 f8e7 c2c3 b8d7 e2e3");

    // Queen's Pawn Game: Torre Attack, Gossip Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 f6e4");

    // Queen's Pawn Game: Torre Attack, Grünfeld Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 g7g6");

    // Queen's Pawn Game: Torre Attack, Grünfeld Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c1g5 g7g6 e2e3");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3");

    // Queen's Pawn Game: Colle System, Anti-Colle
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 c8f5");

    // Queen's Pawn Game: Colle System, Grünfeld Formation
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 g7g6 f1d3 f8g7");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 f1d3");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 b2b3");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 b2b3 c7c5 c1b2 b8c6");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 b2b3 c7c5 c1b2 b8c6 f1d3");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 b2b3 c7c5 c1b2 b8c6 b1d2");

    // Queen's Pawn Game: Colle System
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 b7b6 f1d3 c8b7 e1g1 c7c5 b2b3 f8e7 c1b2 e8g8 b1d2 d7d5");

    // Queen's Pawn Game: Colle System, Traditional Colle
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 c7c5 f1d3 d7d5 c2c3");

    // Queen's Pawn Game: Zukertort Variation
    AddLine("d2d4 d7d5 g1f3 c7c5 e2e3 g8f6 b1d2 e7e6 b2b3");

    // Rubinstein Opening
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 c7c5 f1d3 d7d5 b2b3");

    // Rubinstein Opening: Bogoljubow Defense
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 c7c5 f1d3 d7d5 b2b3 b8c6 e1g1 f8d6 c1b2 e8g8");

    // Rubinstein Opening: Classical Defense
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 c7c5 f1d3 d7d5 b2b3 b8c6 e1g1 f8e7 c1b2 e8g8");

    // Rubinstein Opening: Semi-Slav Defense
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 f1d3 f8d6 e1g1 e8g8 b2b3 b8d7 c1b2");

    // Rubinstein Opening: Semi-Slav Defense
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 f1d3 f8d6 e1g1 e8g8 b2b3 b8d7 c1b2 c7c6");

    // Rubinstein Opening: Semi-Slav Defense
    AddLine("d2d4 d7d5 g1f3 g8f6 e2e3 e7e6 f1d3 f8d6 e1g1 e8g8 b2b3 b8d7 c1b2 c7c6 b1d2");

    // Queen's Gambit
    AddLine("d2d4 d7d5 c2c4");

    // Queen's Gambit Declined: Austrian Attack, Salvio Countergambit
    AddLine("d2d4 d7d5 c2c4 c7c5 d4c5 d5d4");

    // Queen's Gambit Declined: Austrian Defense
    AddLine("d2d4 d7d5 c2c4 c7c5");

    // Queen's Gambit Declined: Austrian Defense, Gusev Countergambit
    AddLine("d2d4 d7d5 c2c4 c7c5 c4d5 g8f6");

    // Queen's Gambit Declined: Austrian Defense, Haberditz Variation
    AddLine("d2d4 d7d5 c2c4 c7c5 c4d5 g8f6 e2e4 f6e4 d4c5 d8a5");

    // Queen's Gambit Declined: Baltic Defense
    AddLine("d2d4 d7d5 c2c4 c8f5");

    // Queen's Gambit Declined: Baltic Defense, Argentinian Gambit
    AddLine("d2d4 d7d5 c2c4 c8f5 c4d5 f5b1 d1a4 c7c6 d5c6 b8c6");

    // Queen's Gambit Declined: Baltic Defense, Pseudo-Chigorin
    AddLine("d2d4 d7d5 c2c4 c8f5 b1c3 e7e6 g1f3 b8c6");

    // Queen's Gambit Declined: Baltic Defense, Queen Attack
    AddLine("d2d4 d7d5 c2c4 c8f5 d1b3");

    // Queen's Gambit Declined: Baltic Defense, Queen Attack Deferred
    AddLine("d2d4 d7d5 c2c4 c8f5 b1c3 e7e6 d1b3");

    // Queen's Gambit Declined: Marshall Defense
    AddLine("d2d4 d7d5 c2c4 g8f6");

    // Queen's Gambit Declined: Marshall Defense, Tan Gambit
    AddLine("d2d4 d7d5 c2c4 g8f6 c4d5 c7c6");

    // Queen's Gambit Declined: Zilbermints Gambit
    AddLine("d2d4 d7d5 c2c4 b7b5");

    // Queen's Gambit Declined: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 b8c6");

    // Queen's Gambit Declined: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 b8c6 b1c3");

    // Queen's Gambit Declined: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 b8c6 b1c3 d5c4");

    // Queen's Gambit Declined: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 b8c6 b1c3 e7e6 g1f3 g8f6");

    // Queen's Gambit Declined: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 b8c6 b1c3 e7e6 g1f3 g8f6 a2a3");

    // Queen's Gambit Declined: Chigorin Defense, Exchange Variation
    AddLine("d2d4 d7d5 c2c4 b8c6 c4d5 d8d5");

    // Queen's Gambit Declined: Chigorin Defense, Exchange Variation, Costa's Line
    AddLine("d2d4 d7d5 c2c4 b8c6 c4d5 d8d5 e2e3 e7e5 b1c3 f8b4 c1d2 b4c3 d2c3 e5d4 g1e2");

    // Queen's Gambit Declined: Chigorin Defense, Janowski Variation
    AddLine("d2d4 d7d5 c2c4 b8c6 b1c3 d5c4 g1f3");

    // Queen's Gambit Declined: Chigorin Defense, Lazard Gambit
    AddLine("d2d4 d7d5 c2c4 b8c6 g1f3 e7e5");

    // Queen's Gambit Declined: Chigorin Defense, Main Line
    AddLine("d2d4 d7d5 c2c4 b8c6 g1f3 c8g4");

    // Queen's Gambit Declined: Chigorin Defense, Main Line, Alekhine Variation
    AddLine("d2d4 d7d5 c2c4 b8c6 g1f3 c8g4 d1a4");

    // Queen's Gambit Declined: Chigorin Defense, Modern Gambit
    AddLine("d2d4 d7d5 c2c4 b8c6 b1c3 d5c4 g1f3 g8f6");

    // Queen's Gambit Declined: Chigorin Defense, Tartakower Gambit
    AddLine("d2d4 d7d5 c2c4 b8c6 b1c3 e7e5");

    // Queen's Gambit Declined: Albin Countergambit
    AddLine("d2d4 d7d5 c2c4 e7e5");

    // Queen's Gambit Declined: Albin Countergambit, Balogh Variation
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 b1d2 d8e7");

    // Queen's Gambit Declined: Albin Countergambit, Janowski Variation
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 b1d2 f7f6");

    // Queen's Gambit Declined: Albin Countergambit, Krenosz Variation
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 b1d2 c8g4 h2h3 g4f3 d2f3 f8b4 c1d2 d8e7");

    // Queen's Gambit Declined: Albin Countergambit, Lasker Trap
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 e2e3 f8b4 c1d2 d4e3");

    // Queen's Gambit Declined: Albin Countergambit, Modern Line
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 b1d2");

    // Queen's Gambit Declined: Albin Countergambit, Normal Line
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3");

    // Queen's Gambit Declined: Albin Countergambit, Spassky Variation
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 e2e4");

    // Queen's Gambit Declined: Albin Countergambit, Tartakower Defense
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 c7c5");

    // Queen's Gambit Declined: Albin Countergambit, Fianchetto Variation
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 g2g3");

    // Queen's Gambit Declined: Albin Countergambit, Fianchetto Variation, Be6 Line
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 g2g3 c8e6");

    // Queen's Gambit Declined: Albin Countergambit, Fianchetto Variation, Bf5 Line
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 g2g3 c8f5");

    // Queen's Gambit Declined: Albin Countergambit, Fianchetto Variation, Bg4 Line
    AddLine("d2d4 d7d5 c2c4 e7e5 d4e5 d5d4 g1f3 b8c6 g2g3 c8g4");

    // Slav Defense
    AddLine("d2d4 d7d5 c2c4 c7c6");

    // Slav Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3");

    // Slav Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 d5c4");

    // Slav Defense: Diemer Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 e2e4");

    // Slav Defense: Exchange Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 c4d5");

    // Slav Defense: Exchange Variation, Boor Attack
    AddLine("d2d4 d7d5 c2c4 c7c6 c4d5 c6d5 b1c3 g8f6 f2f3");

    // Slav Defense: Slav Gambit, Alekhine Attack
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 d5c4 e2e4");

    // Slav Defense: Winawer Countergambit
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 e7e5");

    // Slav Defense: Winawer Countergambit, Anti-Winawer Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 e7e5 e2e4");

    // Slav Defense: Bonet Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 c1g5");

    // Slav Defense: Breyer Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1d2");

    // Slav Defense: Modern Line
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3");

    // Slav Defense: Modern Line
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 g2g3 d5c4 f1g2 g7g6");

    // Slav Defense: Modern Line
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 g2g3 c8g4 f1g2 e7e6 e1g1");

    // Slav Defense: Modern Line
    AddLine("d2d4 d7d5 g1f3 g8f6 g2g3 c7c6 f1g2 c8g4 e1g1 b8d7 c2c4");

    // Slav Defense: Quiet Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3");

    // Slav Defense: Quiet Variation, Pin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 c8g4");

    // Slav Defense: Quiet Variation, Amsterdam Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 c8f5 c4d5 c6d5 b1c3 e7e6 f3e5 f6d7");

    // Slav Defense: Quiet Variation, Landau Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 c8f5 c4d5 c6d5 d1b3 d8c8 c1d2 e7e6 b1a3");

    // Slav Defense: Quiet Variation, Schallopp Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 c8f5");

    // Slav Defense: Quiet Variation, Schallopp Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 c8f5 b1c3 e7e6");

    // Slav Defense: Exchange Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 c4d5 c6d5");

    // Slav Defense: Exchange Variation, Schallopp Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 c8f5 c4d5 c6d5 b1c3");

    // Slav Defense: Exchange Variation, Symmetrical Line
    AddLine("d2d4 d7d5 c2c4 c7c6 c4d5 c6d5 b1c3 g8f6 g1f3 b8c6 c1f4 c8f5");

    // Slav Defense: Exchange Variation, Trifunovic Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 c4d5 c6d5 b1c3 b8c6 c1f4 c8f5 e2e3 e7e6 d1b3 f8b4");

    // Slav Defense: Alekhine Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 e2e3");

    // Slav Defense: Chebanenko Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 a7a6");

    // Slav Defense: Chebanenko Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 a7a6 e2e3 c8f5");

    // Slav Defense: Chebanenko Variation, Advance System
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 a7a6 c4c5");

    // Slav Defense: Geller Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 e2e4");

    // Slav Defense: Geller Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 e2e4 b7b5 e4e5");

    // Slav Defense: Schlechter Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 g7g6");

    // Slav Defense: Süchting Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d8b6");

    // Slav Defense: Three Knights Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3");

    // Slav Defense: Two Knights Attack
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4");

    // Slav Defense: Alapin Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4");

    // Slav Defense: Smyslov Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 b8a6");

    // Slav Defense: Soultanbeieff Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 e7e6");

    // Slav Defense: Steiner Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8g4");

    // Slav Defense: Czech Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5");

    // Slav Defense: Czech Variation, Bled Attack
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 f3h4");

    // Slav Defense: Czech Variation, Carlsbad Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 f3e5 b8d7 e5c4 d8c7 g2g3 e7e5");

    // Slav Defense: Czech Variation, Carlsbad Variation, Morozevich Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 f3e5 b8d7 e5c4 d8c7 g2g3 e7e5 d4e5 d7e5 c1f4 f6d7 f1g2 g7g5");

    // Slav Defense: Czech Variation, Krause Attack
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 f3e5");

    // Slav Defense: Czech Variation, Krause Attack, Fazekas Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 f3e5 b8a6 e2e4");

    // Slav Defense: Czech Variation, Wiesbaden Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 f3e5 e7e6");

    // Slav Defense: Czech Variation, Wiesbaden Variation, Sharp Line
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 f3e5 e7e6 f2f3 f8b4 e2e4");

    // Slav Defense: Czech Variation, Classical System
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3");

    // Slav Defense: Czech Variation, Lasker Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3 b8a6");

    // Slav Defense: Czech Variation, Classical System, Main Line
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3 e7e6 f1c4 f8b4 e1g1 e8g8 d1e2");

    // Slav Defense: Czech Variation, Dutch Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3 e7e6 f1c4 f8b4 e1g1");

    // Slav Defense: Czech Variation, Dutch Variation, Sämisch Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 d5c4 a2a4 c8f5 e2e3 e7e6 f1c4 f8b4 e1g1 e8g8 d1e2 f6e4 g2g4");

    // Queen's Gambit Accepted
    AddLine("d2d4 d7d5 c2c4 d5c4");

    // Queen's Gambit Accepted: Accelerated Mannheim Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 d1a4");

    // Queen's Gambit Accepted: Central Variation, Alekhine System
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 g8f6");

    // Queen's Gambit Accepted: Central Variation, Greco Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 b7b5");

    // Queen's Gambit Accepted: Central Variation, McDonnell Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 e7e5");

    // Queen's Gambit Accepted: Central Variation, McDonnell Defense, Somov Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 e7e5 f1c4");

    // Queen's Gambit Accepted: Central Variation, Modern Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 b8c6");

    // Queen's Gambit Accepted: Central Variation, Rubinstein Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 c7c5");

    // Queen's Gambit Accepted: Central Variation, Rubinstein Defense, Yefimov Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 c7c5 d4d5 b7b5");

    // Queen's Gambit Accepted: Linares Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 c7c5 d4d5 g8f6 b1c3 b7b5");

    // Queen's Gambit Accepted: Old Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e3");

    // Queen's Gambit Accepted: Old Variation, Billinger Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e3 e7e5 f1c4 e5d4 d1b3 d8e7 a2a3");

    // Queen's Gambit Accepted: Old Variation, Christensen Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e3 e7e5 f1c4 e5d4 d1b3 d8e7 g1f3");

    // Queen's Gambit Accepted: Old Variation, Korchnoi Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e3 e7e5 f1c4 e5d4 d1b3 d8e7 e1f1");

    // Queen's Gambit Accepted: Old Variation, Novikov Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e3 e7e5 f1c4 e5d4 d1b3 d8e7 b1d2");

    // Queen's Gambit Accepted: Saduleto Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4");

    // Queen's Gambit Accepted: Schwartz Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e4 f7f5");

    // Queen's Gambit Accepted: Alekhine Defense, Borisenko-Furman Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 a7a6 e2e4");

    // Queen's Gambit Accepted: Godes Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 b8d7");

    // Queen's Gambit Accepted: Gunsberg Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 c7c5");

    // Queen's Gambit Accepted: Normal Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3");

    // Queen's Gambit Accepted: Rosenthal Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 e7e6");

    // Queen's Gambit Accepted: Slav Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 b7b5");

    // Queen's Gambit Accepted: Alekhine Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 a7a6");

    // Queen's Gambit Accepted: Alekhine Defense, Alatortsev Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 a7a6 e2e3 c8g4 f1c4 e7e6 d4d5");

    // Queen's Gambit Accepted: Alekhine Defense, Haberditz Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 a7a6 e2e3 b7b5");

    // Queen's Gambit Accepted
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6");

    // Queen's Gambit Accepted: Mannheim Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 d1a4");

    // Queen's Gambit Accepted: Mannheim Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 d1a4 c7c6 a4c4");

    // Queen's Gambit Accepted: Mannheim Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 d1a4 c7c6 a4c4 e7e6 c4c2");

    // Queen's Gambit Accepted
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 d5c4 e2e4");

    // Queen's Gambit Accepted
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 d5c4 c1g5");

    // Queen's Gambit Accepted: Bogoljubow Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 b1c3 a7a6 e2e4");

    // Queen's Gambit Accepted: Gunsberg Defense, Prianishenmo Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 b1c3 c7c5 d4d5 e7e6 e2e4 e6d5 e4e5");

    // Queen's Gambit Accepted: Showalter Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 b1c3");

    // Queen's Gambit Accepted: Janowski-Larsen Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 c8g4");

    // Queen's Gambit Accepted: Normal Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3");

    // Queen's Gambit Accepted: Smyslov Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 g7g6");

    // Queen's Gambit Accepted: Winawer Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 c8e6");

    // Queen's Gambit Accepted: Classical Defense
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5");

    // Queen's Gambit Accepted: Classical Defense, Normal Line
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1");

    // Queen's Gambit Accepted: Classical Defense, Steinitz Variation, Development Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 b8c6");

    // Queen's Gambit Accepted: Classical Defense, Steinitz Variation, Exchange Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 c5d4");

    // Queen's Gambit Accepted: Classical, Furman Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 d1e2 a7a6 d4c5 f8c5 e1g1 b8c6 e3e4 b7b5 e4e5");

    // Queen's Gambit Accepted: Normal Variation, .. a6 Sideline
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 a7a6 b1c3 b7b5");

    // Queen's Gambit Accepted: Normal Variation, .. a6 Sideline
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 a7a6 b1c3 b7b5 c4b3 c8b7 e1g1");

    // Queen's Gambit Accepted: Normal Variation, Traditional System
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6");

    // Queen's Gambit Accepted: Normal Variation, Traditional System
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 f8e7 e1g1 a7a6");

    // Queen's Gambit Accepted: Normal Variation, Traditional System
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 f8e7 e1g1 e8g8");

    // Queen's Gambit Accepted: Normal Variation, Traditional System
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 f8e7 e1g1 e8g8 b1c3");

    // Queen's Gambit Accepted: Classical Defense, Main Line
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6");

    // Queen's Gambit Accepted: Classical Defense, Main Line
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 b1c3");

    // Queen's Gambit Accepted: Classical Defense, Main Line
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 a7a6 b1c3 b7b5 c4b3 c8b7 e1g1 c7c5");

    // Queen's Gambit Accepted: Classical Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 a2a4");

    // Queen's Gambit Accepted: Classical Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 e7e6 e2e3 g8f6 f1c4 f8e7 e1g1 e8g8 b1c3 a7a6 a2a4 c7c5");

    // Queen's Gambit Accepted: Classical Defense, Russian Gambit
    AddLine("d2d4 d7d5 c2c4 d5c4 e2e3 g8f6 f1c4 e7e6 g1f3 c7c5 e1g1 a7a6 e3e4");

    // Queen's Gambit Accepted: Furman Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d4c5 f8c5");

    // Queen's Gambit Accepted: Classical Defense, Alekhine System
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d1e2");

    // Queen's Gambit Accepted: Classical Defense, Alekhine System
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d1e2 b7b5");

    // Queen's Gambit Accepted: Classical, Flohr Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d1e2 b7b5 c4b3 b8c6 f1d1 c5c4 b3c2 c6b4 b1c3 b4c2 e2c2 c8b7 d4d5 d8c7");

    // Queen's Gambit Accepted: Classical Defense, Alekhine System, Main Line
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d1e2 b7b5 c4b3 c8b7");

    // Queen's Gambit Accepted: Classical Defense, Alekhine System, Main Line
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d1e2 b7b5 c4b3 c8b7 b1c3");

    // Queen's Gambit Accepted: Classical Defense, Alekhine System, Smyslov Variation
    AddLine("d2d4 d7d5 c2c4 d5c4 g1f3 g8f6 e2e3 e7e6 f1c4 c7c5 e1g1 a7a6 d1e2 b7b5 c4b3 c8b7 f1d1 b8d7 b1c3 f8d6");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 c7c6 d1c2 d5c4 c2c4 g8f6 g2g3");

    // Queen's Gambit Declined: Capablanca Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 c1g5 h7h6");

    // Queen's Gambit Declined: Capablanca Variation
    AddLine("d2d4 g8f6 g1f3 e7e6 c2c4 d7d5 c1g5 c7c6 b1d2 b8d7 e2e3");

    // Queen's Gambit Declined: Semmering Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 e7e6 b1d2 b8d7 f1d3 c6c5");

    // Queen's Gambit Declined: Spielmann Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 e2e3 c7c6 b1d2 g7g6");

    // Queen's Gambit Declined: Stonewall Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 e7e6 b1d2 f6e4 f1d3 f7f5");

    // Queen's Gambit Declined: Tarrasch Defense, Pseudo-Tarrasch
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 c7c5");

    // Queen's Gambit Declined: Tarrasch Defense, Pseudo-Tarrasch Bishop Attack
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 c7c5 c4d5 e6d5 c1g5");

    // Queen's Gambit Declined: Traditional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 c1g5");

    // Queen's Gambit Declined: Traditional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 c1g5 d5c4 d1a4 c7c6 a4c4");

    // Queen's Gambit Declined: Vienna Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 c1g5 f8b4");

    // Semi-Slav Defense: Quiet Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 e7e6 b1d2");

    // Semi-Slav Defense: Quiet Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 e2e3 e7e6 b1d2 b8d7");

    // Queen's Gambit Declined: Alapin Variation
    AddLine("d2d4 e7e6 c2c4 b7b6 b1c3 d7d5");

    // Queen's Gambit Declined: Charousek Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7");

    // Queen's Gambit Declined: Charousek Variation, Miladinovic Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 e2e4 d5e4 f2f3");

    // Queen's Gambit Declined: Janowski Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 a7a6");

    // Queen's Gambit Declined: Queen's Knight Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3");

    // Queen's Gambit Declined: Semi-Slav, Abrahams Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 d5c4 a2a4 f8b4 e2e3 b7b5 c1d2 a7a5");

    // Queen's Gambit Declined: Semi-Slav, Junge Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 c7c6 b1c3 d5c4 a2a4 f8b4 e2e3 b7b5 c1d2 d8b6");

    // Queen's Gambit Declined: Semi-Slav, Koomen Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 d5c4 e2e3 b7b5 a2a4 f8b4 c1d2 d8e7");

    // Semi-Slav Defense: Accelerated Move Order
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6");

    // Semi-Slav Defense: Anti-Noteboom, Stonewall Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e3 f7f5");

    // Semi-Slav Defense: Anti-Noteboom, Stonewall Variation, Portisch Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e3 f7f5 g2g4");

    // Semi-Slav Defense: Gunderam Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e4 d5e4 f2f3");

    // Semi-Slav Defense: Marshall Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e4");

    // Semi-Slav Defense: Marshall Gambit, Forgotten Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e4 d5e4 c3e4 f8b4 e4c3");

    // Semi-Slav Defense: Marshall Gambit, Main Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e4 d5e4 c3e4 f8b4 c1d2");

    // Semi-Slav Defense: Marshall Gambit, Tolush Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e4 d5e4 c3e4 f8b4 c1d2 d8d4 d2b4 d4e4 f1e2 c6c5 b4c5 e4g2");

    // Semi-Slav Defense: Noteboom Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 d5c4");

    // Semi-Slav Defense: Noteboom Variation, Abrahams Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 d5c4 a2a4 f8b4 e2e3 b4c3 b2c3 b7b5 a4b5 c6b5");

    // Semi-Slav Defense: Noteboom Variation, Anti-Noteboom Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 d5c4 g2g3");

    // Semi-Slav Defense: Noteboom Variation, Anti-Noteboom Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 d5c4 c1g5");

    // Semi-Slav Defense: Noteboom Variation, Anti-Noteboom Variation, Belyavsky Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 d5c4 c1g5 f7f6");

    // Queen's Gambit Declined: Tarrasch Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5");

    // Queen's Gambit Declined: Tarrasch Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 c1g5 f8e7");

    // Queen's Gambit Declined: Tarrasch Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 c1g5 f8e7 g5e7 g8e7");

    // Queen's Gambit Declined: Tarrasch Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 c7c5 c4d5 e6d5 b1c3 a7a6 f1e2 b8c6");

    // Tarrasch Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5");

    // Tarrasch Defense: Grünfeld Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 d4c5 d5d4 c3a4 b7b5");

    // Tarrasch Defense: Marshall Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 e2e4");

    // Tarrasch Defense: Schara Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 c5d4");

    // Tarrasch Defense: Symmetrical Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 e2e3 g8f6 g1f3 b8c6");

    // Tarrasch Defense: Tarrasch Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 d4c5 d5d4 c3a4 b7b5");

    // Tarrasch Defense: Two Knights Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3");

    // Tarrasch Defense: von Hennig Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 c5d4 d1d4 b8c6 d4d1 e6d5 d1d5 c8e6");

    // Tarrasch Defense: Dubov Tarrasch
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 c5d4 f3d4 f8c5");

    // Tarrasch Defense: Prague Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6");

    // Tarrasch Defense: Rubinstein System
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3");

    // Tarrasch Defense: Swedish Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 c5c4");

    // Tarrasch Defense: Swedish Variation, Central Break
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 c5c4 e2e4");

    // Tarrasch Defense: Wagner Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 c8g4");

    // Queen's Gambit Declined: Tarrasch Defense, Stoltz Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 c7c5 c4d5 e6d5 g2g3 b8c6 f1g2 g8f6 e1g1 f8e7 b1c3 e8g8 c1g5 c8e6 a1c1 b7b6");

    // Tarrasch Defense: Classical Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8");

    // Tarrasch Defense: Classical Variation, Advance Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 c1g5 c5c4");

    // Tarrasch Defense: Classical Variation, Bogoljubow Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 c7c5 g1f3 d7d5 c4d5 e6d5 g2g3 b8c6 f1g2 f8e7 e1g1 e8g8 c1g5 c8e6 a1c1 c5c4");

    // Tarrasch Defense: Classical Variation, Carlsbad Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 c1g5");

    // Tarrasch Defense: Classical Variation, Chandler Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 c1g5 c5d4 f3d4 h7h6 g5e3 f8e8 a1c1 c8e6");

    // Tarrasch Defense: Classical Variation, Classical Tarrasch Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 d4c5 d5d4");

    // Tarrasch Defense: Classical Variation, Endgame Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 c1g5 c8e6");

    // Tarrasch Defense: Classical Variation, Main Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 c1g5 c5d4 f3d4 h7h6 g5e3 f8e8");

    // Tarrasch Defense: Classical Variation, Petursson Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 c1g5 c5d4 f3d4 f8e8");

    // Tarrasch Defense: Classical Variation, Réti Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 d4c5 e7c5 c3a4");

    // Tarrasch Defense: Classical Variation, Spassky Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 c1g5 c5d4 f3d4 h7h6 g5e3 c8g4");

    // Tarrasch Defense: Prague Variation, Main Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c5 c4d5 e6d5 g1f3 b8c6 g2g3 g8f6 f1g2 f8e7");

    // Queen's Gambit Declined: Exchange Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5");

    // Queen's Gambit Declined: Exchange Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 b7b6 b1c3 f8d6 c4d5 e6d5");

    // Queen's Gambit Declined: Exchange Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 e2e3 f8e7 c4d5 e6d5 f1d3 e8g8 g1f3 c7c6");

    // Queen's Gambit Declined: Exchange Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 b8c6 c4d5 e6d5 c1g5 f8e7 e2e3");

    // Queen's Gambit Declined: Exchange Variation, Carlsen Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 f8e7 e2e3 h7h6 g5h4 c8g4");

    // Queen's Gambit Declined: Exchange Variation, Chameleon Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 f8e7 e2e3 e8g8 f1d3 b8d7 d1c2 f8e8 g1e2 d7f8 e1c1");

    // Queen's Gambit Declined: Exchange Variation, Positional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5");

    // Queen's Gambit Declined: Exchange Variation, Positional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 c7c6");

    // Queen's Gambit Declined: Exchange Variation, Positional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7");

    // Queen's Gambit Declined: Exchange Variation, Positional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 b8d7 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7");

    // Queen's Gambit Declined: Exchange Variation, Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 b8d7 c4d5 e6d5 c1f4");

    // Queen's Gambit Declined: Harrwitz Attack
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1f4");

    // Queen's Gambit Declined: Normal Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 c7c6 d1c2");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 c7c6 d1c2 f8e7 e2e3 b8d7 f1d3");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 c7c6 d1c2 f8e7 e2e3 e8g8 f1d3");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 c7c6 d1c2 f8e7 e2e3 e8g8 f1d3 h7h6 g5h4");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 b8d7 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7 d1c2");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 b8d7 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7 f1d3 e8g8 d1c2");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 b8d7 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7 f1d3 d7f8 d1c2");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7 f1d3 b8d7 g1e2 e8g8 e1g1 f8e8 d1c2");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7 f1d3 b8d7 g1e2 e8g8 e1g1 f8e8 d1c2 d7f8");

    // Queen's Gambit Declined: Exchange Variation, Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c4d5 e6d5 c1g5 c7c6 e2e3 f8e7 f1d3 b8d7 g1e2 e8g8 e1g1 h7h6 g5h4 f8e8 d1c2");

    // Queen's Gambit Declined: Barmen Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 b8d7");

    // Queen's Gambit Declined: Harrwitz Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1f4");

    // Queen's Gambit Declined: Harrwitz Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1f4 e8g8 e2e3 c7c5 d4c5 e7c5 d1c2 b8c6 a1d1 d8a5 a2a3");

    // Queen's Gambit Declined: Harrwitz Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1f4 e8g8 e2e3 c7c5 d4c5 e7c5 d1c2 b8c6 a2a3 d8a5 e1c1");

    // Queen's Gambit Declined: Harrwitz Attack, Fianchetto Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 g1f3 g8f6 c1f4 e8g8 e2e3 b7b6");

    // Queen's Gambit Declined: Harrwitz Attack, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1f4 e8g8 e2e3 c7c5 d4c5 e7c5");

    // Queen's Gambit Declined: Harrwitz Attack, Orthodox Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 f8e7 c1f4 e8g8 e2e3 c7c6");

    // Queen's Gambit Declined: Harrwitz Attack, Two Knights Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1f4 e8g8 e2e3 b8d7");

    // Queen's Gambit Declined: Harrwitz Attack, Two Knights Defense, Blockade Line
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 g1f3 f8e7 c1f4 e8g8 e2e3 b8d7 c4c5");

    // Queen's Gambit Declined: Knight Defense, Alekhine Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 b8d7 c1g5 h7h6 g5h4 d5c4");

    // Queen's Gambit Declined: Miles Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 d1c2");

    // Queen's Gambit Declined: Three Knights Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3");

    // Queen's Gambit Declined: Three Knights Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 f8e7 e2e3 e8g8");

    // Queen's Gambit Declined: Three Knights, Vienna Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 d5c4");

    // Queen's Gambit Declined: Vienna Variation, Quiet Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 d5c4 e2e3");

    // Queen's Gambit Declined: Ragozin Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8b4");

    // Queen's Gambit Declined: Ragozin Defense, Alekhine Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8b4 d1a4");

    // Queen's Gambit Declined: Westphalian Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8b4 c1g5 b8d7 e2e3 c7c5");

    // Queen's Gambit Declined: Ragozin Defense, Vienna Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8b4 c1g5 d5c4");

    // Queen's Gambit Declined: Semi-Tarrasch Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5");

    // Queen's Gambit Declined: Semi-Tarrasch Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 c7c5 e2e3 b8c6 a2a3 c5d4 e3d4 f8d6");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Levenfish Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 c7c5 e2e3 b8c6 f1d3 f8d6 e1g1 e8g8 d1e2 d8e7 d4c5 d6c5 e3e4");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Pillsbury Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 c7c5 c1g5");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Symmetrical Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 c7c5 e2e3 b8c6 f1d3 f8d6 e1g1 e8g8");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, with e3
    AddLine("d2d4 d7d5 c2c4 c7c5 g1f3 g8f6 b1c3 e7e6 e2e3 b8c6 f1d3");

    // Queen's Gambit Declined: Semi-Tarrasch Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5");

    // Queen's Gambit Declined: Semi-Tarrasch Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5 f6d5 g2g3");

    // Queen's Gambit Declined: Semi-Tarrasch Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5 f6d5 g2g3 b8c6 f1g2");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Endgame Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5 c5d4 d1d4 e6d5 e2e4 d5e4 d4d8");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Exchange Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5 f6d5 e2e4");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Exchange Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5 f6d5 e2e4 d5c3 b2c3");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Kmoch Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 g1f3 c7c5 c4d5 f6d5 e2e4 d5c3 b2c3 c5d4 c3d4 f8b4 c1d2 b4d2 d1d2 e8g8 f1b5");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Pillsbury Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5 f6d5 e2e3");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, San Sebastian Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c4d5 f6d5 e2e4 d5c3 b2c3 c7c5 g1f3 c5d4 c3d4 f8b4 c1d2 d8a5");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c5 c4d5 f6d5 e2e3 b8c6 f1d3");

    // Semi-Slav Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6");

    // Semi-Slav Defense: Anti-Moscow Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 h7h6 g5h4");

    // Semi-Slav Defense: Hastings Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 h7h6 g5f6 d8f6 d1b3");

    // Semi-Slav Defense: Moscow Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 h7h6 g5f6 d8f6");

    // Semi-Slav Defense Accepted
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 d5c4");

    // Semi-Slav Defense: Botvinnik Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 d5c4 e2e4");

    // Semi-Slav Defense: Botvinnik Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 d5c4 e2e4 b7b5 e4e5 h7h6 g5h4 g7g5 f3g5");

    // Semi-Slav Defense: Botvinnik Variation, Alatortsev System
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c6 c1g5 d5c4 e2e4 b7b5 e4e5 h7h6 g5h4 g7g5 f3g5 f6d5");

    // Semi-Slav Defense: Botvinnik Variation, Ekstrom Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 d5c4 e2e4 b7b5 e4e5 h7h6 g5h4 g7g5 e5f6 g5h4 f3e5");

    // Semi-Slav Defense: Botvinnik Variation, Lilienthal Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 d5c4 e2e4 b7b5 e4e5 h7h6 g5h4 g7g5 f3g5 h6g5 h4g5 b8d7 g2g3");

    // Semi-Slav Defense: Botvinnik Variation, Szabo Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 c7c6 c1g5 d5c4 e2e4 b7b5 e4e5 h7h6 g5h4 g7g5 f3g5 h6g5 h4g5 b8d7 d1f3");

    // Semi-Slav Defense: Accelerated Meran Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 a7a6");

    // Semi-Slav Defense: Main Line
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3");

    // Semi-Slav Defense: Normal Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7");

    // Semi-Slav Defense: Normal Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 g8f6 e2e3 b8d7 b2b3 f8d6 c1b2 e8g8 f1e2");

    // Semi-Slav Defense: Rubinstein System
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 g1f3 g8f6 e2e3 b8d7 f3e5");

    // Semi-Slav Defense: Stoltz Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 d1c2");

    // Semi-Slav Defense: Stoltz Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 d1c2 b7b6 b2b3");

    // Semi-Slav Defense: Stoltz Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 d1c2 b7b6 b2b3 c8b7");

    // Semi-Slav Defense: Stoltz Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 c7c6 e2e3 e7e6 b1c3 b8d7 d1c2 f8d6 b2b3");

    // Semi-Slav Defense: Stoltz Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 c7c6 e2e3 e7e6 b1c3 b8d7 d1c2 f8d6 b2b3 e8g8 c1b2");

    // Semi-Slav Defense: Stoltz Variation, Center Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 e2e3 b8d7 d1c2 f8d6 e3e4");

    // Semi-Slav Defense: Stoltz Variation, Center Variation, Mikhalchishin Line
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 e2e3 b8d7 d1c2 f8d6 e3e4 d5e4 c3e4 f6e4 c2e4 e6e5 d4e5");

    // Semi-Slav Defense: Stoltz Variation, Shabalov Attack
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 e2e3 b8d7 d1c2 f8d6 g2g4");

    // Semi-Slav Defense: Stonewall Defense
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 c7c6 b1c3 e7e6 e2e3 f6e4 f1d3 f7f5");

    // Semi-Slav Defense: Bogoljubow Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 f8e7");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 f8d6");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 f8d6 d1c2");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 b2b3 f8d6 c1b2 e8g8 f1d3");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 d1c2 b7b6 b2b3 c8b7 f1d3");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 d1c2 f8d6 b2b3 e8g8 c1b2 f8e8 f1d3");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 d1c2 f8d6 b2b3 e8g8 c1b2 d8e7 f1d3");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 e7e6 e2e3 g8f6 b1c3 f8d6 f1d3 d5c4 d3c4 b7b5 c4d3 b8d7 e1g1 e8g8 d1c2");

    // Semi-Slav Defense: Chigorin Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 f8d6 e1g1 c8b7 a2a3 e8g8 d1c2");

    // Semi-Slav Defense: Main Line
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3");

    // Semi-Slav Defense: Main Line
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 d1c2 b7b6 b2b3 c8b7 f1d3 f8e7 e1g1 e8g8 c1b2");

    // Semi-Slav Defense: Romih Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 f8b4");

    // Semi-Slav Defense: Meran Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5");

    // Semi-Slav Defense: Meran Variation, Lundin Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 e2e3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 b5b4");

    // Semi-Slav Defense: Meran Variation, Wade Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 c8b7");

    // Semi-Slav Defense: Meran Variation, Wade Variation, Kaidanov Gambit
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 c8b7 e3e4 b5b4 c3a4 c6c5 e4e5 f6d5 e1g1 c5d4 f3d4");

    // Semi-Slav Defense: Meran Variation, Wade Variation, Larsen Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 c8b7 e3e4 b5b4 c3a4 c6c5 e4e5 f6d5");

    // Semi-Slav Defense: Semi-Meran Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4");

    // Semi-Slav Defense: Meran Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6");

    // Semi-Slav Defense: Meran Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5");

    // Semi-Slav Defense: Meran Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e3 g8f6 g1f3 a7a6 f1d3 d5c4 d3c4 b7b5 c4d3 c6c5 e1g1 c8b7 d1e2");

    // Semi-Slav Defense: Meran Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e3 g8f6 g1f3 a7a6 f1d3 d5c4 d3c4 b7b5 c4d3 c6c5 e1g1 c8b7 d1e2 b8d7");

    // Semi-Slav Defense: Meran Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e3 g8f6 g1f3 a7a6 f1d3 d5c4 d3c4 b7b5 c4d3 c6c5 a2a4");

    // Semi-Slav Defense: Meran Variation, Old Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 e4e5");

    // Semi-Slav Defense: Meran Variation, Pirc Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 c7c6 e2e3 g8f6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 b5b4");

    // Semi-Slav Defense: Meran Variation, Reynolds' Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 e2e3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 d4d5");

    // Semi-Slav Defense: Meran Variation, Blumenfeld Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 e4e5 c5d4 c3b5");

    // Semi-Slav Defense: Meran Variation, Rabinovich Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 e4e5 c5d4 c3b5 f6g4");

    // Semi-Slav Defense: Meran Variation, Rellstab Attack
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 g1f3 e7e6 e2e3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 e4e5 c5d4 c3b5 d7e5 f3e5 a6b5 e1g1 d8d5 d1e2 c8a6 c1g5");

    // Semi-Slav Defense: Meran Variation, Sozin Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 e2e3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 e4e5 c5d4 c3b5 d7e5");

    // Semi-Slav Defense: Meran Variation, Sozin Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 c7c6 b1c3 e7e6 e2e3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 e4e5 c5d4 c3b5 d7e5 f3e5 a6b5 e1g1");

    // Semi-Slav Defense: Meran Variation, Stahlberg Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 e7e6 g1f3 b8d7 f1d3 d5c4 d3c4 b7b5 c4d3 a7a6 e3e4 c6c5 e4e5 c5d4 c3b5 d7e5 f3e5 a6b5 d1f3");

    // Queen's Gambit Declined: Been-Koomen Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 c7c5");

    // Queen's Gambit Declined: Modern Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5");

    // Queen's Gambit Declined: Pseudo-Tarrasch Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 c7c5 c4d5");

    // Queen's Gambit Declined: Pseudo-Tarrasch Variation, Canal Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 c7c5 c4d5 d8b6");

    // Queen's Gambit Declined: Pseudo-Tarrasch Variation, Primitive Pillsbury Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 c7c5 g1f3 c5d4 d1d4");

    // Queen's Gambit Declined: Semi-Tarrasch Defense, Krause Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 c7c5 g1f3 c5d4 f3d4 e6e5 d4b5 a7a6 d1a4");

    // Queen's Gambit Declined: Alekhine Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 g1f3 c7c6 e2e4");

    // Queen's Gambit Declined: Capablanca Variation, Anti-Cambridge Springs Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 e2e3 c7c6 a2a3");

    // Queen's Gambit Declined: Manhattan Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 e2e3 f8b4");

    // Queen's Gambit Declined: Modern Variation, Knight Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7");

    // Queen's Gambit Declined: Modern Variation, Knight Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 e2e3");

    // Queen's Gambit Declined: Modern Variation, Knight Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 e2e3 c7c6");

    // Queen's Gambit Declined: Rochlin Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 g1f3 c7c6 a1c1 d8a5 g5d2");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 b8d7 e2e3");

    // Queen's Gambit Declined: Cambridge Springs Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 b8d7 e2e3 d8a5");

    // Queen's Gambit Declined: Cambridge Springs Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 b8d7 e2e3 d8a5 c4d5");

    // Queen's Gambit Declined: Cambridge Springs Defense, Argentine Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 e2e3 c7c6 g1f3 d8a5 f3d2 f8b4 d1c2 e8g8 g5h4");

    // Queen's Gambit Declined: Cambridge Springs Defense, Bogoljubow Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 b8d7 e2e3 d8a5 f3d2 f8b4 d1c2");

    // Queen's Gambit Declined: Cambridge Springs Defense, Capablanca Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 b8d7 e2e3 c7c6 g1f3 d8a5 g5f6");

    // Queen's Gambit Declined: Cambridge Springs Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 b8d7 e2e3 d8a5 f3d2 d5c4");

    // Queen's Gambit Declined: Cambridge Springs Defense, Yugoslav Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 b1c3 e7e6 c1g5 b8d7 e2e3 d8a5 c4d5 f6d5");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 g1f3");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 g1f3 c7c6 e2e3 d5c4 f1c4");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 d5c4 c1g5 f8e7");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 d5c4 c1g5 f8e7 e2e4");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 b8c6 c1g5 f8e7 e2e3 e8g8");

    // Queen's Gambit Declined: Lasker Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c1g5 f8e7 e2e3 f6e4");

    // Queen's Gambit Declined: Modern Variation, Heral Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 g5f6");

    // Queen's Gambit Declined: Uhlmann Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 g1f3 g8f6 c1g5 h7h6 g5h4 e8g8 a1c1 d5c4");

    // Queen's Gambit Declined: Neo-Orthodox Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c1g5 f8e7 e2e3 e8g8 a1c1");

    // Queen's Gambit Declined: Anti-Tartakower Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 h7h6 g5f6");

    // Queen's Gambit Declined: Anti-Tartakower Variation, Petrosian Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 h7h6 g5f6 e7f6 e2e3 e8g8 a1c1 c7c6 f1d3 b8d7 e1g1 d5c4 d3c4");

    // Queen's Gambit Declined: Modern Variation, Normal Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3");

    // Queen's Gambit Declined: Neo-Orthodox Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 h7h6");

    // Queen's Gambit Declined: Neo-Orthodox Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 h7h6 g5h4 e8g8 e2e3");

    // Queen's Gambit Declined: Pillsbury Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 b1c3 d7d5 c4d5 e6d5 c1g5 f8e7 e2e3 e8g8 f1d3 c8b7 f3e5");

    // Queen's Gambit Declined
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 b8c6 c1g5 f8e7 e2e3 e8g8 a1c1 h7h6 g5h4");

    // Queen's Gambit Declined: Lasker Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 g1f3 g8f6 c1g5 h7h6 g5h4 e8g8 e2e3 f6e4");

    // Queen's Gambit Declined: Lasker Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 b8c6 c1g5 f8e7 e2e3 e8g8 a1c1 h7h6 g5h4 f6e4");

    // Queen's Gambit Declined: Lasker Defense, Russian Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 h7h6 g5h4 f6e4 h4e7 d8e7 d1c2 e4f6 f1d3 d5c4 d3c4 c7c5 e1g1 b8c6 f1d1 c8d7");

    // Queen's Gambit Declined: Lasker Defense, Teichmann Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 h7h6 g5h4 e8g8 e2e3 f6e4 h4e7 d8e7 d1c2");

    // Queen's Gambit Declined: Lasker Defense, Bernstein Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c1g5 f8e7 e2e3 h7h6 g5h4 e8g8 g1f3 f6e4 h4e7 d8e7 c4d5 e4c3 b2c3 e6d5 d1b3 e7d6");

    // Queen's Gambit Declined: Lasker Defense, Bernstein Variation, Mar del Plata Gambit
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 h7h6 g5h4 f6e4 h4e7 d8e7 c4d5 e4c3 b2c3 e6d5 d1b3 f8d8 c3c4 c8e6");

    // Queen's Gambit Declined: Lasker Defense, Main Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 g1f3 g8f6 c1g5 h7h6 g5h4 e8g8 e2e3 f6e4 h4e7 d8e7 c4d5 e4c3 b2c3");

    // Queen's Gambit Declined: Tartakower Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 h7h6 g5h4 e8g8 e2e3 b7b6");

    // Queen's Gambit Declined: Tartakower Defense, Exchange Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 g1f3 g8f6 c1g5 h7h6 g5h4 e8g8 e2e3 b7b6 c4d5 e6d5");

    // Queen's Gambit Declined: Tartakower Defense
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 g1f3 g8f6 c1g5 h7h6 g5h4 e8g8 e2e3 b7b6 c4d5 f6d5 h4e7 d8e7 c3d5 e6d5 a1c1 c8e6");

    // Queen's Gambit Declined: Tartakower Defense, Makogonov Exchange Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 f8e7 g1f3 g8f6 c1g5 h7h6 g5h4 e8g8 e2e3 b7b6 c4d5 f6d5");

    // Queen's Gambit Declined: Orthodox Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7");

    // Queen's Gambit Declined: Orthodox Defense, Botvinnik Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 f1d3");

    // Queen's Gambit Declined: Orthodox Defense, Botvinnik Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 f1d3 c7c6");

    // Queen's Gambit Declined: Orthodox Defense, Rauzer Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 e7e6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 d1b3");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 d1c2");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 d1c2 c7c5");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 d1c2 c7c6");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 d1c2 c7c6 a2a3");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 d1c2 a7a6 c4d5 e6d5 f1d3 f8e8");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 d1c2 c7c6 a1d1 a7a6");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Variation, Flohr Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 d1c2 c7c5 c4d5");

    // Queen's Gambit Declined: Orthodox Defense, Henneberger Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 a7a6");

    // Queen's Gambit Declined: Orthodox Defense, Henneberger Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 a7a6 c4c5");

    // Queen's Gambit Declined: Orthodox Defense, Henneberger Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 a7a6 c4c5 c7c6");

    // Queen's Gambit Declined: Orthodox Defense, Henneberger Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 a7a6 c4c5 c7c6 f1d3");

    // Queen's Gambit Declined: Orthodox Defense, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1");

    // Queen's Gambit Declined: Orthodox Defense, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6");

    // Queen's Gambit Declined: Orthodox Defense, Main Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 b8d7 g1f3 e8g8 a1c1 h7h6 g5h4 c7c5");

    // Queen's Gambit Declined: Orthodox Defense, Pillsbury Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 b7b6 c4d5 e6d5 f1d3");

    // Queen's Gambit Declined: Orthodox Defense, Swiss, Carlsbad Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 a7a6 c4d5");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 d7d5 g1f3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 a2a3 a7a6 d1c2");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 d1c2");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 d1c2 a7a6");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 e7e6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 d1c2 a7a6 c4d5");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Attack
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 e7e6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 d1c2 a7a6 c4d5 e6d5 f1d3");

    // Queen's Gambit Declined: Orthodox Defense, Bd3 Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3");

    // Queen's Gambit Declined: Orthodox Defense, Bd3 Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 h7h6 g5h4");

    // Queen's Gambit Declined: Orthodox Defense, Fianchetto Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 c7c6 g1f3 f8e7 e2e3 b8d7 a1c1 e8g8 f1d3 d5c4 d3c4 b7b5");

    // Queen's Gambit Declined: Orthodox Defense, Alekhine Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 c3e4");

    // Queen's Gambit Declined: Orthodox Defense, Bd3 Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7");

    // Queen's Gambit Declined: Orthodox Defense, Capablanca System
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5");

    // Queen's Gambit Declined: Orthodox Defense, Janowski Variation
    AddLine("d2d4 d7d5 g1f3 g8f6 c2c4 e7e6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 h2h4");

    // Queen's Gambit Declined: Orthodox Defense, Main Line
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 e1g1");

    // Queen's Gambit Declined: Orthodox Defense, Classical Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 e1g1 d5c3 c1c3 e6e5");

    // Queen's Gambit Declined: Orthodox Defense, Classical Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 g1f3 g8f6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 e1g1 d5c3 c1c3 e6e5 d1b1");

    // Queen's Gambit Declined: Orthodox Defense, Classical Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 e1g1 d5c3 c1c3 e6e5 d1c2");

    // Queen's Gambit Declined: Orthodox Defense, Classical Variation
    AddLine("d2d4 d7d5 c2c4 e7e6 b1c3 g8f6 c1g5 f8e7 e2e3 e8g8 g1f3 b8d7 a1c1 c7c6 f1d3 d5c4 d3c4 f6d5 g5e7 d8e7 e1g1 d5c3 c1c3 e6e5 d4e5 d7e5 f3e5 e7e5");

    // Neo-Grünfeld Defense: Goglidze Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 f2f3 d7d5");

    // Neo-Grünfeld Defense: with Nf3
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 d7d5");

    // Neo-Grünfeld Defense: with g3
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5");

    // Neo-Grünfeld Defense: Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 f8g7 f1g2 d7d5 c4d5 f6d5");

    // Neo-Grünfeld Defense: with g3
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5 f1g2 f8g7 c4d5 f6d5 e2e4 d5b6 g1e2");

    // Neo-Grünfeld Defense: with g3
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5 f1g2 f8g7 g1f3");

    // Neo-Grünfeld Defense: Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d5 c4d5 f6d5 e1g1");

    // Neo-Grünfeld Defense: Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 e8g8 g2g3 d7d5 c4d5 f6d5 f1g2 c7c5 e1g1");

    // Neo-Grünfeld Defense: Delayed Exchange Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 c2c4 f8g7 g2g3 e8g8 f1g2 d7d5 c4d5 f6d5 e1g1 c7c5 d4c5");

    // Neo-Grünfeld Defense: Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d5 c4d5 f6d5 e1g1 d5b6");

    // Neo-Grünfeld Defense: Classical Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 g2g3 f8g7 f1g2 e8g8 e1g1 d7d5 c2c4");

    // Neo-Grünfeld Defense: Classical Variation, Modern Defense
    AddLine("d2d4 g8f6 g1f3 g7g6 g2g3 f8g7 f1g2 e8g8 e1g1 d7d5 c2c4 d5c4");

    // Neo-Grünfeld Defense: Classical Variation, Polgar Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 g2g3 f8g7 f1g2 e8g8 e1g1 d7d5 c2c4 b8c6");

    // Neo-Grünfeld Defense: Classical Variation, Original Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 c7c6 e1g1 d7d5");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 c7c6 e1g1 d7d5 c4d5 c6d5");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 c7c6 e1g1 d7d5 c4d5 c6d5 b1c3 b8c6");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 c7c6 e1g1 d7d5 c4d5 c6d5 b1c3 b8c6 c1f4");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 c7c6 e1g1 d7d5 c4d5 c6d5 b1c3 f6e4");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 c7c6 e1g1 d7d5 c4d5 c6d5 f3e5 b8c6 b1c3");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5 f1g2 f8g7 g1f3 e8g8 e1g1 c7c6 c4d5 c6d5 f3e5 e7e6");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5 f1g2 f8g7 g1f3 e8g8 e1g1 c7c6 c4d5 c6d5 f3e5 e7e6 b1c3");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5 f1g2 f8g7 g1f3 e8g8 e1g1 c7c6 c4d5 c6d5 f3e5 c8f5");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5 f1g2 f8g7 g1f3 e8g8 e1g1 c7c6 c4d5 c6d5 f3e5 c8f5 b1c3");

    // Neo-Grünfeld Defense: Ultra-Delayed Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 d7d5 f1g2 f8g7 g1f3 e8g8 e1g1 c7c6 c4d5 c6d5 f3e5 f6g4");

    // Grünfeld Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5");

    // Grünfeld Defense: Gibbon Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g2g4");

    // Grünfeld Defense: Lundin Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1g5 f6e4 c3e4 d5e4 d1d2 c7c5");

    // Grünfeld Defense: Lutikov Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 f2f3");

    // Grünfeld Defense: Lutikov Variation, Murrey Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 f2f3 c7c5 c4d5 f6d5 c3a4");

    // Grünfeld Defense: Stockholm Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1g5");

    // Grünfeld Defense: Zaitsev Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 h2h4");

    // Grünfeld Defense: Russian Variation, Accelerated Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 d1b3");

    // Grünfeld Defense: Brinckmann Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1f4");

    // Grünfeld Defense: Brinckmann Attack, Grünfeld Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1f4 f8g7 e2e3 e8g8");

    // Grünfeld Defense: Brinckmann Attack, Grünfeld Gambit, Botvinnik Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1f4 f8g7 e2e3 e8g8 a1c1 c7c5 d4c5 c8e6");

    // Grünfeld Defense: Brinckmann Attack, Grünfeld Gambit, Capablanca Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1f4 f8g7 e2e3 e8g8 a1c1");

    // Grünfeld Defense: Brinckmann Attack, Reshevsky Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1f4 f8g7 a1c1 e8g8 e2e3 c7c5 d4c5 d8a5");

    // Grünfeld Defense: Brinckmann Attack, Grünfeld Gambit Accepted
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c1f4 f8g7 e2e3 e8g8 c4d5 f6d5 c3d5 d8d5 f4c7");

    // Grünfeld Defense: Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5");

    // Grünfeld Defense: Exchange Variation, Modern Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 g1f3");

    // Grünfeld Defense: Exchange Variation, Modern Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 g1f3 c7c5");

    // Grünfeld Defense: Exchange Variation, Modern Exchange Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 c2c4 f8g7 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 c7c5 a1b1");

    // Grünfeld Defense: Exchange Variation, Modern Exchange Variation, Kramnik's Line
    AddLine("d2d4 g8f6 g1f3 g7g6 c2c4 f8g7 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 c7c5 h2h3");

    // Grünfeld Defense: Exchange Variation, Modern Exchange Variation, Pawn Grab Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 g1f3 c7c5 a1b1 e8g8 f1e2 b8c6 d4d5 g7c3");

    // Grünfeld Defense: Exchange Variation, Nadanian Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 c3a4");

    // Grünfeld Defense: Exchange Variation, Classical Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4");

    // Grünfeld Defense: Exchange Variation, Larsen Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 e8g8 g1e2 d8d7");

    // Grünfeld Defense: Exchange Variation, Larsen Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 e8g8 g1e2 d8d7 e1g1 b7b6");

    // Grünfeld Defense: Exchange Variation, Simagin's Improved Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 e8g8 g1e2 b8c6");

    // Grünfeld Defense: Exchange Variation, Simagin's Lesser Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 e8g8 g1e2 b7b6");

    // Grünfeld Defense: Exchange Variation, Seville Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 c7c5 g1e2 b8c6 c1e3 e8g8 e1g1 c8g4 f2f3 c6a5 c4f7");

    // Grünfeld Defense: Exchange Variation, Spassky Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 c7c5 g1e2 e8g8");

    // Grünfeld Defense: Exchange Variation, Spassky Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 c7c5 g1e2 b8c6 c1e3 e8g8 e1g1 c5d4 c3d4");

    // Grünfeld Defense: Exchange Variation, Sokolsky Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 c7c5 g1e2 e8g8 e1g1 b8c6 c1e3 c8g4 f2f3 c6a5 c4d3 c5d4 c3d4 g4e6 d4d5");

    // Grünfeld Defense: Exchange Variation, Spassky Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 c4d5 f6d5 e2e4 d5c3 b2c3 f8g7 f1c4 c7c5 g1e2 b8c6 c1e3 e8g8 e1g1 c8g4 f2f3 c6a5 c4d3 c5d4 c3d4 g4e6");

    // Grünfeld Defense: Flohr Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1a4");

    // Grünfeld Defense: Three Knights Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3");

    // Grünfeld Defense: Three Knights Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7");

    // Grünfeld Defense: Three Knights Variation, Petrosian System
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 c1g5");

    // Grünfeld Defense: Three Knights Variation, Hungarian Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 c1f4");

    // Grünfeld Defense: Three Knights Variation, Hungarian Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 c1f4 e8g8 e2e3");

    // Grünfeld Defense: Flohr Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 g7g6 g1f3 f8g7 f1d3 e8g8 e1g1 c8f5");

    // Grünfeld Defense: Makogonov Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 e2e3 e8g8 b2b4");

    // Grünfeld Defense: Opocensky Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 e2e3 e8g8 c1d2");

    // Grünfeld Defense: Smyslov Defense
    AddLine("d2d4 d7d5 c2c4 c7c6 b1c3 g8f6 e2e3 g7g6 g1f3 f8g7 f1d3 e8g8 e1g1 c8g4");

    // Grünfeld Defense: Three Knights Variation, Burille Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 e2e3");

    // Grünfeld Defense: Three Knights Variation, Paris Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 e2e3 e8g8 f1d3");

    // Grünfeld Defense: Botvinnik Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 e2e3 e8g8 d1b3 e7e6");

    // Grünfeld Defense: Pachman Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 e2e3 f8g7 d1b3 d5c4 f1c4 e8g8 g1f3 b8d7 f3g5");

    // Grünfeld Defense: Three Knights Variation, Vienna Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 e2e3 e8g8 d1b3");

    // Grünfeld Defense: Russian Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3");

    // Grünfeld Defense: Russian Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4");

    // Grünfeld Defense: Russian Variation, Byrne Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 b8c6");

    // Grünfeld Defense: Russian Variation, Hungarian Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 a7a6");

    // Grünfeld Defense: Russian Variation, Levenfish Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 b7b6");

    // Grünfeld Defense: Russian Variation, Prins Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 b8a6");

    // Grünfeld Defense: Russian Variation, Szabo Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 c7c6");

    // Grünfeld Defense: Russian Variation, Keres Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 c8g4 c1e3 f6d7 f1e2 d7b6 c4d3 b8c6 e1c1");

    // Grünfeld Defense: Russian Variation, Smyslov Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 c8g4");

    // Grünfeld Defense: Russian Variation, Smyslov Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 c8g4 c1e3 f6d7 c4b3");

    // Grünfeld Defense: Russian Variation, Yugoslav Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 d7d5 g1f3 f8g7 d1b3 d5c4 b3c4 e8g8 e2e4 c8g4 c1e3 f6d7 c4b3 c7c5");

    // Catalan Opening
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3");

    // Catalan Opening
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5");

    // Catalan Opening: Hungarian Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 e6e5");

    // Indian Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 d1b3");

    // Indian Defense: Devin Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g4");

    // Indian Defense: Seirawan Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 c1g5");

    // Catalan Opening: Open Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2");

    // Catalan Opening: Tarrasch Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 c7c5 g1f3 b8c6");

    // Catalan Opening: Open Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 d5c4");

    // Catalan Opening: Open Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 d5c4 d1a4 b8d7 a4c4");

    // Catalan Opening: Open Defense, Alekhine Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 d5c4 d1a4 b8d7 a4c4 a7a6 c4c2");

    // Catalan Opening: Open Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 d5c4 g1f3");

    // Catalan Opening: Open Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 c7c6 f1g2 d5c4");

    // Catalan Opening: Open Defense, Modern Sharp Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 d5c4 g1f3 b8c6 d1a4 f8b4");

    // Catalan Opening: Open Defense, Classical Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 d5c4 g1f3 f8e7");

    // Catalan Opening: Open Defense, Classical Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8e7 f1g2 e8g8 e1g1 d5c4");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8b4 c1d2 b4e7 f1g2 e8g8 e1g1 c7c6 d2f4 b7b6");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 c7c6 d1c2 b7b6 b1d2 c8b7 e2e4 b8a6");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 b8d7");

    // Catalan Opening: Closed, Botvinnik Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 b8d7 b1c3 c7c6 d1d3");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 b8d7 d1c2");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 b8d7 d1c2 c7c6 b2b3");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 b8d7 d1c2 c7c6 b2b3 b7b6");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 c7c6 d1c2 b7b6 f1d1 b8d7 c1f4");

    // Catalan Opening: Closed
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 b8d7 d1c2 c7c6 c1f4 b7b6 b1d2 c8b7 e2e4");

    // Catalan Opening: Closed, Spassky Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8e7 f1g2 d7d5 g1f3 e8g8 e1g1 b8d7 d1c2 c7c6 b2b3 b7b6 f1d1 c8b7 b1c3 b6b5");

    // Catalan Opening: Closed, Zagoryansky Variation
    AddLine("d2d4 e7e6 c2c4 g8f6 g1f3 d7d5 g2g3 f8e7 f1g2 e8g8 e1g1 b8d7 d1c2 c7c6 f1d1 b7b6 a2a4");

    // Catalan Opening: Closed Variation, Rabinovich Variation
    AddLine("d2d4 d7d5 c2c4 c7c6 g1f3 g8f6 d1c2 e7e6 b1d2 f8e7 g2g3 b8d7 f1g2 e8g8 e1g1 b7b5");

    // Catalan Opening: Closed Variation, Traditional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8e7 f1g2 e8g8 e1g1 b8d7 d1c2 c7c6 b1d2 b7b6");

    // Catalan Opening: Closed, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8e7 f1g2 e8g8 e1g1 b8d7 d1c2 c7c6 b1d2");

    // Catalan Opening: Closed, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8e7 f1g2 e8g8 e1g1 c7c6 d1c2 b7b6 b1d2 c8b7 e2e4 b8d7");

    // Catalan Opening: Closed, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8e7 f1g2 e8g8 e1g1 b8d7 d1c2 c7c6 c1f4 b7b6 b1d2 c8b7 e2e4 d5e4 d2e4 f6e4 c2e4");

    // Catalan Opening: Closed, Sokolsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 d7d5 f1g2 f8e7 g1f3 e8g8 e1g1 b8d7 d1c2 c7c6 b1d2 b7b6 b2b3 a7a5 c1b2 c8a6");

    // Blumenfeld Countergambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 b7b5");

    // Blumenfeld Countergambit Accepted
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 b7b5 d5e6 f7e6 c4b5 d7d5");

    // Blumenfeld Countergambit: Duz-Khotimirsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 b7b5 c1g5");

    // Blumenfeld Countergambit: Spielmann Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 c7c5 d4d5 b7b5 c1g5 e6d5 c4d5 h7h6");

    // Indian Defense: Anti-Nimzo-Indian
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3");

    // Indian Defense: Dzindzi-Indian Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 a7a6");

    // Indian Defense: Döry Indian
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f6e4");

    // Bogo-Indian Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4");

    // Bogo-Indian Defense: Exchange Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 c1d2 b4d2");

    // Bogo-Indian Defense: Grünfeld Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 b1d2");

    // Bogo-Indian Defense: Haiti Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 c1d2 b8c6");

    // Bogo-Indian Defense: Monticelli Trap
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4 c1d2 b4d2 d1d2 e8g8 b1c3 f6e4 d2c2 e4c3 f3g5");

    // Bogo-Indian Defense: New England Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 f3d2");

    // Bogo-Indian Defense: Nimzowitsch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 c1d2 d8e7");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 c1d2 b4e7");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 e8g8");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 e8g8 e1g1");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 e8g8 d1c2 c7c6 e1g1");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 b8d7 e1g1 e8g8 d1c2 c7c6");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 b8d7 e1g1 e8g8 d1c2 c7c6 b2b3");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 b8d7 e1g1 e8g8 d1c2 c7c6 f1c1");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 b8d7 e1g1 e8g8 d1c2 c7c6 f1d1");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g2g3 f8b4 c1d2 b4e7 f1g2 d7d5 g1f3 b8d7 e1g1 e8g8 d1c2 c7c6 f1d1 h7h6");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8b4 c1d2 b4e7 f1g2 e8g8 e1g1 c7c6 d1c2 b8d7 d2f4 b7b6 b1d2");

    // Bogo-Indian Defense: Retreat Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 g2g3 f8b4 c1d2 b4e7 f1g2 e8g8 e1g1 c7c6 d1c2 b8d7 d2f4 b7b6 b1d2 c8a6");

    // Bogo-Indian Defense: Vitolins Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 c1d2 c7c5");

    // Bogo-Indian Defense: Wade-Smyslov Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 c1d2 a7a5");

    // Queen's Indian Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6");

    // Queen's Indian Defense: Kasparov Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 b1c3");

    // Queen's Indian Defense: Kasparov Variation, Botvinnik Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 b1c3 c8b7 c1g5 h7h6 g5h4 g7g5 h4g3 f6h5");

    // Queen's Indian Defense: Kasparov-Petrosian Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Andersson Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 f6e4");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Classical Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 d7d5 c4d5 e6d5");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Hedgehog Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 g7g6");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Kasparov Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 d7d5 c4d5 f6d5 d1c2");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 d7d5");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Marco Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 f8e7");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Modern Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 d7d5 c4d5 f6d5");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Petrosian Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 d7d5 c4d5 f6d5 e2e3");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Polovodin Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 b1c3 c8b7 a2a3 d7d5 c4d5 f6d5 e2e4");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Rashkovsky Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 d7d5 c4d5 f6d5 d1a4");

    // Queen's Indian Defense: Kasparov-Petrosian Variation, Romanishin Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8b7 b1c3 d7d5 c4d5 f6d5 c1d2");

    // Queen's Indian Defense: Miles Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 c1f4");

    // Queen's Indian Defense: Petrosian Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3");

    // Queen's Indian Defense: Petrosian Variation, Farago Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 a2a3 c8a6 d1c2 a6b7");

    // Queen's Indian Defense: Kasparov Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 b1c3 f8b4 c1g5 h7h6 g5h4 c8b7");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 b7b6 f1d3 c8b7 e1g1 c7c5 c2c4");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 b7b6 f1d3 c8b7 e1g1 c7c5 c2c4 f8e7");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 b7b6 f1d3 c8b7 e1g1 c7c5 c2c4 g7g6");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 b7b6 f1d3 c8b7 e1g1 f8e7 c2c4 e8g8 b1c3");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 g1f3 e7e6 e2e3 b7b6 f1d3 c8b7 b1d2 c7c5 b2b3 f8e7 c1b2 d7d6 e1g1 e8g8 c2c4");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 b7b6 b1c3 c8b7");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 b7b6 b1c3 f8d6 f1d3");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 b7b6 b1c3 f8d6 f1d3 e8g8 e1g1 c8b7");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 f8e7 b1c3 e8g8 b2b3 b7b6");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 f8e7 b2b3 e8g8 f1d3 b7b6");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 d7d5 e2e3 f8e7 b2b3 e8g8 c1b2 b7b6 b1d2 c8b7 f1d3");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 b1d2 b7b6 a2a3 b4d2 d1d2 c8b7 e2e3");

    // Queen's Indian Defense, with e3
    AddLine("d2d4 g8f6 g1f3 d7d5 c2c4 e7e6 e2e3 b7b6 b2b3 c8b7 f1d3 b8d7 e1g1 f8d6 c1b2 e8g8 b1d2");

    // Queen's Indian Defense, with e3, Bb4+ Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 b1d2 b7b6 e2e3 c8b7");

    // Queen's Indian Defense: Averbakh Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 e2e3 c8b7 f1d3 c7c5 e1g1 f8e7 b2b3 e8g8 c1b2 c5d4 f3d4");

    // Queen's Indian Defense: Spassky System
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 e2e3");

    // Queen's Indian Defense: Spassky System
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 e2e3 c8b7");

    // Queen's Indian Defense: Spassky System
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 e2e3 c8b7 f1d3");

    // Queen's Indian Defense: Spassky System
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 e2e3 c8b7 f1d3 d7d5");

    // Queen's Indian Defense: Spassky System3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 e2e3 c8b7 f1d3 c7c5");

    // Queen's Indian Defense: Spassky System3
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 e2e3 c8b7 f1d3 c7c5 b1c3 c5d4 e3d4 f8e7 e1g1 d7d5 c4d5 f6d5");

    // Queen's Indian Defense: Buerger Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 c7c5 d4d5 e6d5 f3g5");

    // Queen's Indian Defense: Fianchetto Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3");

    // Queen's Indian Defense: Fianchetto Variation, Check Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8a6 b2b3 f8b4");

    // Queen's Indian Defense: Fianchetto Variation, Check Variation, Intermezzo Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8a6 b2b3 f8b4 c1d2 b4e7");

    // Queen's Indian Defense: Fianchetto Variation, Check Variation, Modern Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8a6 b2b3 f8b4 c1d2 d8e7");

    // Queen's Indian Defense: Fianchetto Variation, Nimzowitsch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8a6");

    // Queen's Indian Defense: Fianchetto Variation, Nimzowitsch Variation, Nimzowitsch Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8a6 d1a4");

    // Queen's Indian Defense: Fianchetto Variation, Nimzowitsch Variation, Quiet Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8a6 b2b3");

    // Queen's Indian Defense: Fianchetto Variation, Nimzowitsch Variation, Timman's Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8a6 d1b3");

    // Queen's Indian Defense: Fianchetto Variation, Rubinstein Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 c7c5 d4d5 e6d5 f3h4");

    // Queen's Indian Defense: Fianchetto Variation, Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 c7c5");

    // Queen's Indian Defense: Fianchetto Variation, Traditional Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7");

    // Queen's Indian Defense: Capablanca Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4");

    // Queen's Indian Defense: Capablanca Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4 b1d2 e8g8 e1g1");

    // Queen's Indian Defense: Capablanca Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4 b1d2 e8g8 e1g1 d7d5");

    // Queen's Indian Defense: Capablanca Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4 b1d2 e8g8 e1g1 a7a5");

    // Queen's Indian Defense: Riumin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4 c1d2 b4e7");

    // Queen's Indian Defense: Riumin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4 c1d2 b4e7 e1g1 e8g8 b1c3");

    // Queen's Indian Defense: Riumin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8b4 c1d2 b4e7 e1g1 e8g8 b1c3 d7d5");

    // Queen's Indian Defense: Yates Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 c1d2 a7a5 g2g3 b7b6 f1g2 c8b7");

    // Queen's Indian Defense: Anti-Queen's Indian System
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 b1c3");

    // Queen's Indian Defense: Classical Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1");

    // Queen's Indian Defense: Classical Variation, Polugaevsky Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 d4d5 e6d5 f3h4");

    // Queen's Indian Defense: Classical Variation, Taimanov Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 d4d5 e6d5 f3d4");

    // Queen's Indian Defense: Euwe Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 b2b3");

    // Queen's Indian Defense: Fianchetto Variation, Kramnik Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 f1e1");

    // Queen's Indian Defense: Opocensky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 b1c3 f6e4 c1d2");

    // Queen's Indian Defense: Traditional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7");

    // Queen's Indian Defense: Classical Variation, Tiviakov Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 b1c3 b8a6");

    // Queen's Indian Defense: Classical Variation, Traditional Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 b1c3");

    // Queen's Indian Defense: Classical Variation, Traditional Variation, Nimzowitsch Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 b1c3 d7d5");

    // Queen's Indian Defense: Classical Variation, Traditional Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 b7b6 g2g3 c8b7 f1g2 f8e7 e1g1 e8g8 b1c3 f6e4 d1c2 e4c3 c2c3");

    // Nimzo-Indian Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4");

    // Nimzo-Indian Defense: Dilworth Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e4");

    // Nimzo-Indian Defense: Kmoch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 f2f3");

    // Nimzo-Indian Defense: Mikenas Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1d3");

    // Nimzo-Indian Defense: Romanishin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g2g3");

    // Nimzo-Indian Defense: Romanishin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3 c7c5 g2g3 e8g8 f1g2");

    // Nimzo-Indian Defense: Romanishin Variation, English Hybrid
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3 c7c5 g2g3 c5d4 f3d4 e8g8 f1g2 d7d5 c4d5 f6d5");

    // Nimzo-Indian Defense: Three Knights Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3");

    // Nimzo-Indian Defense: Three Knights Variation, Euwe Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3 c7c5 d4d5 f6e4");

    // Nimzo-Indian Defense: Three Knights Variation, Korchnoi Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3 c7c5 d4d5");

    // Nimzo-Indian Defense: Three Knights Variation, Shocron Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 g1f3 f8b4 b1c3 c7c5 d4d5 b7b5");

    // Nimzo-Indian Defense: Spielmann Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1b3");

    // Nimzo-Indian Defense: Spielmann Variation, Carlsbad Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1b3 c7c5 d4c5 b8c6 g1f3 f6e4 c1d2 e4d2");

    // Nimzo-Indian Defense: Spielmann Variation, Romanovsky Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1b3 c7c5 d4c5 b8c6");

    // Nimzo-Indian Defense: Spielmann Variation, Stahlberg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1b3 c7c5 d4c5 b8c6 g1f3 f6e4 c1d2 e4c5");

    // Nimzo-Indian Defense: Spielmann Variation, Stahlberg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1b3 c7c5 d4c5 b8c6 g1f3 f6e4 c1d2 e4c5 b3c2 f7f5 g2g3");

    // Nimzo-Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 a2a3");

    // Nimzo-Indian Defense: Sämisch Variation, Botvinnik Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 f2f3 d7d5 a2a3 b4c3 b2c3 c7c5 e2e3 e8g8 c4d5 f6d5");

    // Nimzo-Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 f2f3 d7d5 a2a3 b4c3 b2c3 c7c5 c4d5");

    // Nimzo-Indian Defense: Sämisch Variation, Keres Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 f2f3 d7d5 a2a3 b4c3 b2c3 c7c5 c4d5 f6d5 d4c5");

    // Nimzo-Indian Defense: Sämisch Variation, Romanovsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 f2f3 d7d5 a2a3 b4c3 b2c3 c7c5 c4d5 f6d5 d4c5 f7f5");

    // Nimzo-Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 a2a3 b4c3 b2c3 c7c5 e2e3");

    // Nimzo-Indian Defense: Sämisch Variation, O'Kelly Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 a2a3 b4c3 b2c3 c7c5 e2e3 b7b6");

    // Nimzo-Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 a2a3 b4c3 b2c3 e8g8");

    // Nimzo-Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 a2a3 b4c3 b2c3");

    // Nimzo-Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5 f1d3 b8c6 a2a3 b4c3 b2c3 e8g8");

    // Nimzo-Indian Defense: Sämisch Variation, Capablanca Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5 f1d3 b8c6 a2a3 b4c3 b2c3 e8g8 g1e2 b7b6 e3e4 f6e8");

    // Nimzo-Indian Defense: Leningrad Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 c1g5");

    // Nimzo-Indian Defense: Leningrad Variation, Averbakh Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 c1g5 h7h6 g5h4 c7c5 d4d5 b7b5");

    // Nimzo-Indian Defense: Leningrad Variation, Benoni Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 c1g5 h7h6 g5h4 c7c5 d4d5 d7d6");

    // Nimzo-Indian Defense: Classical Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2");

    // Nimzo-Indian Defense: Classical Variation, Keres Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 e8g8 a2a3 b4c3 c2c3 b7b6");

    // Nimzo-Indian Defense: Classical Variation, Vitolins-Adorjan Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 e8g8 a2a3 b4c3 c2c3 b7b5");

    // Nimzo-Indian Defense: Classical Variation, Milner-Barry Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 b8c6 g1f3 d7d6");

    // Nimzo-Indian Defense: Classical Variation, Zurich Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 b8c6");

    // Nimzo-Indian Defense: Classical Variation, Zurich Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 b8c6 g1f3");

    // Nimzo-Indian Defense: Classical Variation, Zurich Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 b8c6 g1f3 e8g8 e2e3");

    // Nimzo-Indian Defense: Classical Variation, Zurich Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 b8c6 g1f3 d7d6 c1d2");

    // Nimzo-Indian Defense: Classical Variation, Belyavsky Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 c4d5 d8d5 g1f3 d5f5 c2d1 e6e5");

    // Nimzo-Indian Defense: Classical Variation, Noa Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5");

    // Nimzo-Indian Defense: Classical Variation, Noa Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 c4d5 e6d5");

    // Nimzo-Indian Defense: Classical Variation, Noa Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 a2a3");

    // Nimzo-Indian Defense: Classical Variation, Noa Variation, Botvinnik Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 a2a3 b4c3 c2c3 b8c6");

    // Nimzo-Indian Defense: Classical Variation, Noa Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 a2a3 b4c3 c2c3 f6e4");

    // Nimzo-Indian Defense: Classical Variation, Romanishin Gambit
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 a2a3 b4c3 c2c3 c7c5");

    // Nimzo-Indian Defense: Classical Variation, Modern Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 a2a3 b4c3 c2c3 f6e4 c3c2 c7c5");

    // Nimzo-Indian Defense: Classical Variation, Noa Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 a2a3 b4c3 c2c3 f6e4 c3c2");

    // Nimzo-Indian Defense: Classical Variation, Noa Variation, San Remo Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 d7d5 a2a3 b4c3 c2c3 f6e4 c3c2 b8c6 e2e3 e6e5");

    // Nimzo-Indian Defense: Classical Variation, Berlin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 c7c5");

    // Nimzo-Indian Defense: Classical Variation, Berlin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 e8g8 e2e3 d7d5 g1f3 c7c5");

    // Nimzo-Indian Defense: Classical Variation, Berlin Variation, Steiner Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 c7c5 d4c5 b4c3");

    // Nimzo-Indian Defense: Classical Variation, Berlin Variation, Macieja System
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 c7c5 d4c5 e8g8 a2a3 b4c5 g1f3 b7b6");

    // Nimzo-Indian Defense: Classical Variation, Berlin Variation, Pirc Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 d1c2 c7c5 d4c5 e8g8");

    // Nimzo-Indian Defense: Rubinstein System
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3");

    // Nimzo-Indian Defense: Rubinstein System, Taimanov Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b8c6");

    // Nimzo-Indian Defense: Rubinstein System
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5");

    // Nimzo-Indian Defense: Rubinstein System, Hübner Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5 f1d3 b8c6 g1f3 b4c3 b2c3 d7d6");

    // Nimzo-Indian Defense: Rubinstein System, Hübner Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5 f1d3 b8c6 g1f3 b4c3 b2c3 d7d6 e1g1 e8g8");

    // Nimzo-Indian Defense: Rubinstein System, Rubinstein Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5 g1e2");

    // Nimzo-Indian Defense: Rubinstein System, Rubinstein Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5 g1e2 c5d4 e3d4 e8g8 a2a3");

    // Nimzo-Indian Defense: Rubinstein System, Rubinstein Variation, Sherbakov Attack
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 c7c5 g1e2 c5d4 e3d4 e8g8 c4c5");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 f1d3 c8b7 g1f3");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 f1d3 c8b7 g1f3 e8g8");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 f1d3 c8b7 g1f3 e8g8 e1g1");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 f1d3 c8b7 g1f3 e8g8 e1g1 c7c5");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 f1d3 c8b7 g1f3 e8g8 e1g1 c7c5 c3a4 c5d4 a2a3 b4e7");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 f6e4 d1c2 f7f5 g1f3 b7b6 f1d3 c8b7");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 c7c5 g1f3 b7b6 e1g1 c8b7 c3a4 d8e7");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3 b4c3 b2c3 b7b6 e2e3 c8b7 f1d3 e8g8 e1g1");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3 b7b6 e2e3 f6e4 d1c2");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 g1f3 b7b6 e2e3 f6e4 d1c2 c8b7 f1d3 b4c3 b2c3 f7f5 e1g1");

    // Nimzo-Indian Defense: St. Petersburg Variation, with Ne4
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 f1d3 c8b7 g1f3 f6e4");

    // Nimzo-Indian Defense: St. Petersburg Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 g1e2");

    // Nimzo-Indian Defense: St. Petersburg Variation, American Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 g1e2 f6e4");

    // Nimzo-Indian Defense: St. Petersburg Variation, Romanishin-Psakhis Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 g1e2 c7c5 a2a3 b4a5");

    // Nimzo-Indian Defense: St. Petersburg Variation, Fischer Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 g1e2 c8a6");

    // Nimzo-Indian Defense: Normal Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8");

    // Nimzo-Indian Defense: Reshevsky Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1e2");

    // Nimzo-Indian Defense: Simagin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1e2 d7d5 a2a3 b4d6");

    // Nimzo-Indian Defense: Normal Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3");

    // Nimzo-Indian Defense: Normal Variation, Classical Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5");

    // Nimzo-Indian Defense: Ragozin Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 b8c6 e1g1");

    // Nimzo-Indian Defense: Normal Variation, Botvinnik System
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 a2a3 b4c3 b2c3");

    // Nimzo-Indian Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1f3");

    // Nimzo-Indian Defense: Normal Variation, Ragozin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1f3 d7d5");

    // Nimzo-Indian Defense: Normal Variation, Ragozin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1f3 d7d5 c1d2 b8c6");

    // Nimzo-Indian Defense: Normal Variation, Ragozin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1f3 d7d5 c1d2 b8c6 a2a3");

    // Nimzo-Indian Defense: Normal Variation, Sämisch Deferred
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 g1f3 d7d5 a2a3");

    // Nimzo-Indian Defense: Ragozin Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 b8c6 e1g1 d5c4");

    // Nimzo-Indian Defense: Normal Variation, Schlechter Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 b7b6");

    // Nimzo-Indian Defense: Normal Variation, Schlechter Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 b7b6 f1d3 c8b7 g1f3 e8g8 e1g1 d7d5");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 b8d7");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System, Keres Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 b7b6");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System, Exchange Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 d5c4 d3c4");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System, Exchange Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 d5c4 d3c4 c5d4 e3d4");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System, Smyslov Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 d5c4 d3c4 d8e7");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System, Bronstein Variation
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 d5c4 d3c4 b8d7");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System, Bernstein Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 b8c6");

    // Nimzo-Indian Defense: Normal Variation, Gligoric System, Bernstein Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 b8c6 a2a3 d5c4 d3c4 c5d4");

    // Nimzo-Indian Defense: Normal Variation, Bernstein Defense, Exchange Line
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 b8c6 a2a3 b4c3 b2c3");

    // Nimzo-Indian Defense: Normal Variation, Bernstein Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 g1f3 c7c5 e1g1 b8c6 a2a3 b4c3 b2c3 d5c4 d3c4");

    // Nimzo-Indian Defense: Normal Variation, Bernstein Defense
    AddLine("d2d4 g8f6 c2c4 e7e6 b1c3 f8b4 e2e3 e8g8 f1d3 d7d5 a2a3 b4c3 b2c3 d5c4 d3c4 c7c5 g1f3 b8c6 e1g1 d8c7 d1c2");

    // Grünfeld Defense: Counterthrust Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 f8g7 f1g2 d7d5");

    // Indian Defense: Anti-Grünfeld, Adorjan Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 d4d5 b7b5");

    // Indian Defense: Anti-Grünfeld, Advance Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 d4d5");

    // Indian Defense: Anti-Grünfeld, Alekhine Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 f2f3");

    // Indian Defense: Anti-Grünfeld, Alekhine Variation, Leko Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 f2f3 e7e5");

    // Indian Defense: Anti-Grünfeld, Basman-Williams Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 h2h4");

    // Indian Defense: West Indian Defense
    AddLine("d2d4 g8f6 c2c4 g7g6");

    // King's Indian Defense: Fianchetto Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3");

    // King's Indian Defense: Fianchetto Variation, Immediate Fianchetto
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3");

    // King's Indian Defense: Normal Variation, King's Knight Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 c2c4");

    // King's Indian Defense: Santasiere Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 b2b4");

    // King's Indian Defense: Semi-Classical Variation, Benoni Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 e8g8 e2e3 d7d6 f1e2 c7c6");

    // King's Indian Defense: Semi-Classical Variation, Hollywood Variation
    AddLine("d2d4 g8f6 g1f3 g7g6 c2c4 f8g7 b1c3 e8g8 e2e3 d7d6 f1e2 b8c6");

    // Queen's Pawn, Mengarini Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 d1c2");

    // King's Indian Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3");

    // King's Indian Defense: Fianchetto Variation, Benjamin Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 d7d6 g2g3 e8g8 f1g2 c7c6 e1g1 d8b6");

    // King's Indian Defense: Semi-Classical Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 e8g8 e2e3 d7d6 f1e2");

    // King's Indian Defense: Semi-Classical Variation, Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 e8g8 e2e3 d7d6 f1e2 b8d7 e1g1 e7e5 d4e5 d6e5");

    // King's Indian Defense: Semi-Classical Variation, Queenside Storm Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 e8g8 e2e3 d7d6 f1e2 b8d7 e1g1 e7e5 b2b4");

    // King's Indian Defense: Smyslov Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 d7d6 c1g5");

    // King's Indian Defense: Fianchetto Variation, Carlsbad Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 f8g7 f1g2 e8g8 b1c3 d7d6 g1f3 b8c6");

    // King's Indian Defense: Fianchetto Variation, Delayed Fianchetto
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 d7d6 g2g3");

    // King's Indian Defense: Fianchetto Variation, Kavalek Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 c7c6 b1c3 d8a5");

    // King's Indian Defense: Fianchetto Variation, Larsen Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 d7d6 g2g3 e8g8 f1g2 c7c6 e1g1 c8f5");

    // King's Indian Defense: Fianchetto Variation, Lesser Simagin (Spassky)
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 f8g7 f1g2 e8g8 b1c3 d7d6 g1f3 b8c6 e1g1 c8f5");

    // King's Indian Defense: Fianchetto Variation, Simagin Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 d7d6 g2g3 e8g8 f1g2 b8c6 e1g1 c8g4");

    // King's Indian Defense: Fianchetto Variation, Uhlmann-Szabo System
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8c6 b1c3 e7e5");

    // King's Indian Defense: Fianchetto Variation, Panno Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8c6 b1c3 a7a6");

    // King's Indian Defense: Fianchetto Variation, Panno Variation, Blockade Line
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8c6 b1c3 a7a6 d4d5 c6a5 f3d2 c7c5 d1c2 e7e5");

    // King's Indian Defense: Fianchetto Variation, Panno Variation, Donner Line
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8c6 b1c3 a7a6 d4d5 c6a5 f3d2 c7c5 d1c2 a8b8 b2b3 b7b5 c1b2 b5c4 b3c4 g7h6");

    // King's Indian Defense: Fianchetto Variation, Panno Variation, Korchnoi Line
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8c6 b1c3 a7a6 h2h3 a8b8 c1e3 b7b5 f3d2");

    // King's Indian Defense: Fianchetto Variation, Double Fianchetto Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 d7d6 f1g2 e8g8 e1g1 b8d7 b1c3 e7e5 b2b3");

    // King's Indian Defense: Fianchetto Variation, Hungarian Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 d7d6 f1g2 e8g8 e1g1 b8d7 b1c3 a7a6");

    // King's Indian Defense: Fianchetto Variation, Pterodactyl Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 c7c5 f1g2 d8a5");

    // King's Indian Defense: Fianchetto Variation, Yugoslav System
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 d7d6 f1g2 e8g8 e1g1 c7c5");

    // King's Indian Defense: Fianchetto Variation, Yugoslav Variation, Rare Line
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 f8g7 f1g2 e8g8 b1c3 d7d6 g1f3 c7c5");

    // King's Indian Defense: Fianchetto Variation, Yugoslav Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 c7c5 b1c3");

    // King's Indian Defense: Fianchetto Variation, Yugoslav Variation, Exchange Line
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 c7c5 b1c3 b8c6 d4c5 d6c5");

    // King's Indian Defense: Fianchetto Variation, Yugoslav Variation, Advance Line
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 c7c5 b1c3 b8c6 d4d5");

    // King's Indian Defense: Fianchetto Variation, Classical Fianchetto
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8d7 b1c3 e7e5");

    // King's Indian Defense: Fianchetto Variation, Debrecen Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 g2g3 f8g7 f1g2 e8g8 b1c3 d7d6 g1f3 b8d7");

    // King's Indian Defense: Fianchetto Variation, Classical Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8d7 b1c3 e7e5 e2e4");

    // King's Indian Defense: Fianchetto Variation, Long Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 g1f3 d7d6 g2g3 e8g8 f1g2 b8d7 e1g1 e7e5 e2e4 f8e8 h2h3 e5d4 f3d4 d7c5 f1e1 a7a5");

    // King's Indian Defense: Fianchetto Variation, Classical Main Line
    AddLine("d2d4 g8f6 c2c4 g7g6 g1f3 f8g7 g2g3 e8g8 f1g2 d7d6 e1g1 b8d7 b1c3 e7e5 e2e4 c7c6 h2h3");

    // King's Indian Defense: Accelerated Averbakh Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 c1g5");

    // King's Indian Defense: Kramer Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1e2");

    // King's Indian Defense: Normal Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4");

    // King's Indian Defense: Normal Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6");

    // King's Indian Defense: Karpov System
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 h2h3 e8g8 c1e3");

    // King's Indian Defense: Makogonov Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 h2h3");

    // King's Indian Defense: Normal Variation, Deferred Fianchetto
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g2g3");

    // King's Indian Defense: Pomar System
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g2g3 e8g8 f1g2 e7e5 g1e2");

    // King's Indian Defense: Averbakh Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5");

    // King's Indian Defense: Averbakh Variation, Flexible Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 h7h6");

    // King's Indian Defense: Averbakh Variation, Geller Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 b8d7");

    // King's Indian Defense: Averbakh Variation, Modern Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 b8a6");

    // King's Indian Defense: Averbakh Variation, Modern Defense, Burgess Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 b8a6 d1d2 c7c6");

    // King's Indian Defense: Averbakh Variation, Nc6 Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 b8c6");

    // King's Indian Defense: Averbakh Variation, Spanish Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 a7a6");

    // King's Indian Defense: Normal Variation, Standard Development
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2");

    // King's Indian Defense: Semi-Averbakh System
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1e3");

    // King's Indian Defense: Averbakh Variation, Benoni Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 c7c5");

    // King's Indian Defense: Averbakh Variation, Benoni Defense, Advance Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 c7c5 d4d5");

    // King's Indian Defense: Averbakh Variation, Benoni Defense, Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 c7c5 d4c5");

    // King's Indian Defense: Averbakh Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 c1g5 c7c5 d4d5 e7e6");

    // King's Indian Defense: Four Pawns Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4");

    // King's Indian Defense: Four Pawns Attack, Dynamic Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 e8g8 g1f3 c7c5 d4d5");

    // King's Indian Defense: Four Pawns Attack, Modern Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 b8a6");

    // King's Indian Defense: Four Pawns Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f1e2 e8g8 f2f4");

    // King's Indian Defense: Four Pawns Attack, Florentine Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 e8g8 g1f3 c7c5 d4d5 e7e6 f1e2 e6d5 e4e5");

    // King's Indian Defense: Four Pawns Attack, Normal Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 e8g8 g1f3 c7c5 d4d5 e7e6 f1e2");

    // King's Indian Defense: Six Pawns Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 e8g8 f1e2 c7c5 d4d5 e7e6 d5e6 f7e6 g2g4 b8c6 h2h4");

    // King's Indian Defense: Four Pawns Attack, Fluid Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 e8g8 g1f3 c7c5 f1e2");

    // King's Indian Defense: Four Pawns Attack, Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f4 e8g8 g1f3 c7c5 f1e2 c5d4 f3d4 b8c6 c1e3");

    // King's Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3");

    // King's Indian Defense: Steiner Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1g5");

    // King's Indian Defense: Steiner Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1g5 c7c5 d4d5 h7h6 g5f4");

    // King's Indian Defense: Steiner Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1g5 c7c5 d4d5 e7e6 d1d2 e6d5 c3d5");

    // King's Indian Defense: Steiner Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1g5 c7c5 d4d5 e7e6 d1d2 h7h6 g5h6");

    // King's Indian Defense: Sämisch Variation, Bobotsov-Korchnoi-Petrosian Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 g1e2");

    // King's Indian Defense: Sämisch Variation, Byrne Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 c7c6 f1d3 a7a6");

    // King's Indian Defense: Sämisch Variation, Normal Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8");

    // King's Indian Defense: Sämisch Variation, Sämisch Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 c7c5");

    // King's Indian Defense: Sämisch Variation, Sämisch Gambit Accepted
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 c7c5 d4c5 d6c5 d1d8 f8d8 e3c5");

    // King's Indian Defense: Sämisch Variation, Double Fianchetto
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 b7b6");

    // King's Indian Defense: Sämisch Variation, Panno Formation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 b8c6 g1e2 a7a6");

    // King's Indian Defense: Sämisch Variation, Ruban Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 b8c6 g1e2 a8b8");

    // King's Indian Defense: Sämisch Variation, Yates Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 b8c6");

    // King's Indian Defense: Sämisch Variation, Panno Main Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 b8c6 g1e2 a7a6 d1d2 a8b8");

    // King's Indian Defense: Sämisch Variation, Orthodox Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5");

    // King's Indian Defense: Sämisch Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5 g1e2 c7c6");

    // King's Indian Defense: Sämisch Variation, Bronstein Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5 d4d5 f6h5 d1d2 d8h4 g2g3 h5g3 d2f2 g3f1 f2h4 f1e3 e1e2");

    // King's Indian Defense: Sämisch Variation, Closed Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5 d4d5");

    // King's Indian Defense: Sämisch Variation, Orthodox Variation, Bronstein Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5 d4d5 f6h5 d1d2 d8h4 g2g3 h5g3 d2f2 g3f1 f2h4 f1e3 e1e2 e3c4");

    // King's Indian Defense: Sämisch Variation, Closed Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5 d4d5 c7c6");

    // King's Indian Defense: Sämisch Variation, Closed Variation, Main Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 f2f3 e8g8 c1e3 e7e5 g1e2 c7c6 d4d5 c6d5");

    // King's Indian Defense: Larsen Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 c1e3");

    // King's Indian Defense: Normal Variation, Rare Defenses
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3");

    // King's Indian Defense: Zinnowitz Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 c1g5");

    // King's Indian Defense: Kazakh Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 b8a6");

    // King's Indian Defense: Orthodox Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2");

    // King's Indian Defense: Exchange Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 d4e5");

    // King's Indian Defense: Orthodox Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5");

    // King's Indian Defense: Orthodox Variation, Gligoric-Taimanov System
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 c1e3");

    // King's Indian Defense: Petrosian Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 d4d5");

    // King's Indian Defense: Petrosian Variation, Stein Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 d4d5 a7a5");

    // King's Indian Defense: Petrosian Variation, Keres Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 d4d5 b8d7 c1g5 h7h6 g5h4 g6g5 h4g3 f6h5 h2h4");

    // King's Indian Defense: Petrosian Variation, Normal Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 d4d5 b8d7");

    // King's Indian Defense: Orthodox Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1");

    // King's Indian Defense: Orthodox Variation, Donner Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 c7c6");

    // King's Indian Defense: Orthodox Variation, Glek Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8a6");

    // King's Indian Defense: Orthodox Variation, Positional Defense
    AddLine("d2d4 g8f6 c2c4 d7d6 b1c3 b8d7 e2e4 e7e5 g1f3 g7g6 f1e2 f8g7 e1g1 e8g8");

    // King's Indian Defense: Orthodox Variation, Positional Defense, Closed Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 b8d7 e1g1 e7e5 d4d5");

    // King's Indian Defense: Orthodox Variation, Ukrainian Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 a7a5");

    // King's Indian Defense: Orthodox Variation
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8d7 f1e1");

    // King's Indian Defense: Orthodox Variation, Positional Defense, Main Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8d7 f1e1 c7c6 e2f1 a7a5");

    // King's Indian Defense: Orthodox Variation, Aronin-Taimanov Defense
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6");

    // King's Indian Defense: Orthodox Variation, Bayonet Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 b2b4");

    // King's Indian Defense: Orthodox Variation, Bayonet Attack, Sokolov's Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 b2b4 f6h5 f1e1");

    // King's Indian Defense: Orthodox Variation, Bayonet Attack, Yepishin's Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 b2b4 f6h5 d1c2");

    // King's Indian Defense: Orthodox Variation, Korchnoi Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 c1d2");

    // King's Indian Defense: Orthodox Variation, Modern System
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 f3d2");

    // King's Indian Defense: Orthodox Variation, Classical System
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 f3e1");

    // King's Indian Defense: Orthodox Variation, Classical System, Kozul Gambit
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 f3e1 f6d7 c1e3 f7f5 f2f3 f5f4 e3f2 g6g5 a1c1 e7g6 c4c5");

    // King's Indian Defense: Orthodox Variation, Classical System, Neo-Classical Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 f3e1 f6d7 c1e3");

    // King's Indian Defense: Orthodox Variation, Classical System, Benko Attack
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 f3e1 f6d7 f2f3 f7f5 g2g4");

    // King's Indian Defense: Orthodox Variation, Classical System, Traditional Line
    AddLine("d2d4 g8f6 c2c4 g7g6 b1c3 f8g7 e2e4 d7d6 g1f3 e8g8 f1e2 e7e5 e1g1 b8c6 d4d5 c6e7 f3e1 f6d7 f2f3 f7f5");

    // 1. c4

    // King's Indian Attack: Yugoslav Variation
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 b7b6 e1g1");

    // English Opening
    AddLine("c2c4");

    // English Opening: Achilles-Omega Gambit
    AddLine("c2c4 g8f6 e2e4");

    // English Opening: Adorjan Defense
    AddLine("c2c4 g7g6 e2e4 e7e5");

    // English Opening: Anglo-Dutch Defense
    AddLine("c2c4 f7f5");

    // English Opening: Anglo-Dutch Defense, Hickmann Gambit
    AddLine("c2c4 f7f5 e2e4");

    // English Opening: Anglo-Dutch Variation, Chabanon Gambit
    AddLine("c2c4 f7f5 g1f3 d7d6 e2e4");

    // English Opening: Anglo-Dutch Variation, Ferenc Gambit
    AddLine("c2c4 f7f5 b1c3 g8f6 e2e4");

    // English Opening: Anglo-Lithuanian Variation
    AddLine("c2c4 b8c6");

    // English Opening: Anglo-Scandinavian Defense
    AddLine("c2c4 d7d5");

    // English Opening: Anglo-Scandinavian Defense, Löhn Gambit
    AddLine("c2c4 d7d5 c4d5 e7e6");

    // English Opening: Anglo-Scandinavian Defense, Malvinas Variation
    AddLine("c2c4 d7d5 c4d5 d8d5 b1c3 d5a5");

    // English Opening: Anglo-Scandinavian Defense, Schulz Gambit
    AddLine("c2c4 d7d5 c4d5 g8f6");

    // English Opening: Great Snake Variation
    AddLine("c2c4 g7g6");

    // English Opening: Jaenisch Gambit
    AddLine("c2c4 b7b5");

    // English Opening: King's English Variation, Botvinnik System, Prickly Pawn Pass System
    AddLine("c2c4 g7g6 b1c3 f8g7 g2g3 g8f6 f1g2 e8g8 e2e4 d7d6 g1e2 e7e5 e1g1 c7c6 d2d3 a7a6");

    // English Opening: Myers Defense
    AddLine("c2c4 g7g5");

    // English Opening: Myers Gambit
    AddLine("c2c4 g7g5 d2d4 f8g7");

    // English Opening: Porcupine Variation
    AddLine("c2c4 f7f5 b1c3 g8f6 e2e4 f5e4 g2g4");

    // English Opening: Wade Gambit
    AddLine("c2c4 f7f5 g2g4");

    // English Opening: Zilbermints Gambit
    AddLine("c2c4 g7g5 d2d4 e7e5");

    // English Opening: Caro-Kann Defensive System
    AddLine("c2c4 c7c6");

    // Réti Opening: Anglo-Slav Variation, Gurevich System
    AddLine("c2c4 c7c6 g1f3 d7d5 e2e3");

    // Réti Opening: Anglo-Slav Variation, Gurevich System
    AddLine("c2c4 c7c6 g1f3 d7d5 e2e3 g8f6 d1c2");

    // Réti Opening: Anglo-Slav Variation, Gurevich System
    AddLine("c2c4 c7c6 g1f3 d7d5 e2e3 g8f6 b1c3 b8d7 d1c2");

    // Réti Opening: Anglo-Slav Variation, Gurevich System
    AddLine("c2c4 c7c6 g1f3 d7d5 e2e3 g8f6 b1c3 b8d7 b2b3 e7e5");

    // Réti Opening: Anglo-Slav Variation, Gurevich System
    AddLine("c2c4 c7c6 g1f3 d7d5 e2e3 g8f6 b1c3 e7e6 b2b3 f8d6");

    // Réti Opening: Anglo-Slav Variation, with g3
    AddLine("c2c4 c7c6 g1f3 d7d5 g2g3 g8f6 b2b3 g7g6");

    // Réti Opening: Anglo-Slav Variation, with g3
    AddLine("c2c4 c7c6 g1f3 d7d5 g2g3 g8f6 f1g2");

    // Réti Opening: Anglo-Slav Variation, with g3
    AddLine("c2c4 c7c6 g1f3 d7d5 g2g3 g8f6 f1g2 d5c4");

    // Réti Opening: Anglo-Slav Variation, with g3
    AddLine("c2c4 c7c6 g1f3 d7d5 g2g3 g8f6 f1g2 c8f5");

    // Réti Opening: Anglo-Slav Variation, with g3
    AddLine("c2c4 c7c6 g1f3 d7d5 g2g3 g8f6 f1g2 c8f5 e1g1 e7e6 d2d3");

    // Réti Opening: Anglo-Slav Variation
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3");

    // Réti Opening: Anglo-Slav Variation, Capablanca Variation
    AddLine("c2c4 g8f6 g1f3 c7c6 b2b3 d7d5 c1b2 c8g4");

    // Réti Opening: Anglo-Slav Variation, Capablanca Variation
    AddLine("c2c4 g8f6 g1f3 c7c6 b2b3 d7d5 c1b2 c8g4 e2e3");

    // Réti Opening: Anglo-Slav Variation, Capablanca Variation
    AddLine("c2c4 g8f6 g1f3 c7c6 b2b3 d7d5 c1b2 c8g4 d2d3");

    // Réti Opening: Anglo-Slav Variation, London Defensive System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8f5");

    // Réti Opening: Anglo-Slav Variation, London Defensive System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8f5 f1g2");

    // Réti Opening: Anglo-Slav Variation, London Defensive System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8f5 f1g2 e7e6 c1b2");

    // Réti Opening: Anglo-Slav Variation, London Defensive System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8f5 c1b2");

    // Réti Opening: Anglo-Slav Variation, Torre System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8g4");

    // Réti Opening: Anglo-Slav Variation, Torre System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8g4 f1g2");

    // Réti Opening: Anglo-Slav Variation, Torre System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8g4 f1g2 e7e6 c1b2");

    // Réti Opening: Anglo-Slav Variation, Torre System
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 c8g4 c1b2");

    // Réti Opening: Anglo-Slav Variation, with dxc4
    AddLine("c2c4 g8f6 g2g3 c7c6 g1f3 d7d5 b2b3 d5c4");

    // English Opening: Agincourt Defense
    AddLine("c2c4 e7e6");

    // English Opening: Agincourt Defense
    AddLine("c2c4 e7e6 g1f3");

    // English Opening: Agincourt Defense
    AddLine("c2c4 e7e6 g1f3 d7d5");

    // English Opening: Agincourt Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 b2b3 g8f6 c1b2 f8e7 e2e3 e8g8");

    // English Opening: Agincourt Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 b2b3 g8f6 c1b2 f8e7 e2e3 e8g8 d2d4");

    // English Opening: Agincourt Defense, Bogoljubow Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8d6");

    // English Opening: Agincourt Defense, Catalan Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 b7b6 f1g2 c8b7 e1g1");

    // English Opening: Agincourt Defense, Catalan Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 c7c5");

    // English Opening: Agincourt Defense, Catalan Defense Accepted
    AddLine("c2c4 e7e6 g1f3 g8f6 g2g3 d7d5 f1g2 d5c4");

    // English Opening: Agincourt Defense, Catalan Defense, Semi-Slav Defense
    AddLine("c2c4 e7e6 g1f3 g8f6 g2g3 d7d5 f1g2 c7c6");

    // English Opening: Agincourt Defense, Kurajica Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 c7c6");

    // English Opening: Agincourt Defense, Tarrasch Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 c7c5 b2b3 b8c6 e1g1 f8e7");

    // English Opening: Agincourt Defense, Wimpy System
    AddLine("c2c4 e7e6 g1f3 g8f6 b2b3 d7d5 c1b2 c7c5 e2e3");

    // English Opening: Neo-Catalan
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6");

    // English Opening: Neo-Catalan Declined
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7");

    // English Opening: Romanishin Gambit
    AddLine("c2c4 g8f6 g1f3 e7e6 g2g3 a7a6 f1g2 b7b5");

    // English Opening: Agincourt Defense, Keres Defense
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7 e1g1 c7c5 c4d5 f6d5 b1c3 b8c6");

    // English Opening: Agincourt Defense, Neo-Catalan Declined
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7 e1g1");

    // English Opening: Agincourt Defense, Neo-Catalan Declined
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 b2b3");

    // English Opening: Agincourt Defense, Neo-Catalan Declined, Early b3
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7 b2b3");

    // English Opening: Agincourt Defense, Neo-Catalan Declined, Early b3
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7 b2b3 b7b6");

    // English Opening: Agincourt Defense, Neo-Catalan Declined, Early b3
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7 b2b3 c7c5");

    // English Opening: Anglo-Indian Defense
    AddLine("c2c4 g8f6");

    // English Opening: Anglo-Indian Defense, Anti-Anti-Grünfeld
    AddLine("c2c4 g8f6 b1c3 g7g6 g1f3 f8g7 e2e4");

    // English Opening: Anglo-Indian Defense, Grünfeld Formation
    AddLine("c2c4 g8f6 g1f3 g7g6 g2g3 d7d5");

    // English Opening: Anglo-Indian Defense, King's Indian Formation
    AddLine("c2c4 g8f6 g1f3 g7g6");

    // English Opening: Anglo-Indian Defense, King's Indian Formation, Double Fianchetto
    AddLine("c2c4 g8f6 g1f3 g7g6 g2g3 b7b6 f1g2 c8b7");

    // English Opening: Anglo-Indian Defense, King's Knight Variation
    AddLine("c2c4 g8f6 g1f3");

    // English Opening: Anglo-Indian Defense, Old Indian Formation
    AddLine("c2c4 g8f6 g1f3 d7d6");

    // English Opening: Anglo-Indian Defense, Queen's Indian Formation
    AddLine("c2c4 g8f6 g1f3 b7b6");

    // English Opening: Anglo-Indian Defense, Queen's Indian Formation
    AddLine("c2c4 e7e6 g1f3 g8f6 g2g3 b7b6 f1g2 c8b7");

    // English Opening: Anglo-Indian Defense, Romanishin Variation
    AddLine("c2c4 e7e6 g1f3 g8f6 g2g3 a7a6");

    // English Opening: Anglo-Indian Defense, Scandinavian Defense
    AddLine("c2c4 g8f6 g1f3 d7d5");

    // English Opening: Anglo-Indian Defense, Scandinavian Defense, Exchange Variation
    AddLine("c2c4 g8f6 g1f3 d7d5 c4d5 f6d5");

    // English Opening: Anglo-Indian Defense, Slav Formation
    AddLine("c2c4 g8f6 g1f3 g7g6 g2g3 c7c6");

    // English Orangutan
    AddLine("c2c4 g8f6 b2b4");

    // English Orangutan
    AddLine("c2c4 g8f6 g1f3 g7g6 b2b4");

    // English Opening: Anglo-Grünfeld Defense
    AddLine("c2c4 g8f6 b1c3 d7d5");

    // English Opening: Anglo-Grünfeld Defense, Korchnoi Variation
    AddLine("c2c4 g8f6 b1c3 d7d5 c4d5 f6d5 g1f3 g7g6 g2g3 f8g7 f1g2 e7e5");

    // English Opening: Anglo-Indian Defense, Anglo-Grünfeld Variation
    AddLine("c2c4 g8f6 b1c3 d7d5 c4d5 f6d5 g1f3");

    // English Opening: Anglo-Indian Defense, Anglo-Grünfeld Variation
    AddLine("c2c4 g8f6 b1c3 d7d5 c4d5 f6d5 g1f3 g7g6");

    // English Opening: Anglo-Indian Defense, Anglo-Grünfeld Variation
    AddLine("c2c4 g8f6 b1c3 d7d5 c4d5 f6d5 g2g3 g7g6 f1g2 d5b6");

    // English Opening: Anglo-Indian Defense, Anglo-Grünfeld Variation
    AddLine("c2c4 g8f6 b1c3 d7d5 c4d5 f6d5 g2g3 g7g6 f1g2 d5c3");

    // English Opening: Anglo-Indian Defense, Queen's Knight Variation
    AddLine("c2c4 g8f6 b1c3");

    // English Opening: Anglo-Indian Defense
    AddLine("c2c4 g8f6 b1c3 d7d5 c4d5 f6d5 g1f3 c7c5 e2e3 e7e6");

    // English Opening: Anglo-Indian Defense, Hedgehog System
    AddLine("c2c4 g8f6 b1c3 e7e6");

    // English Opening: Anglo-Indian Defense, Nimzo-English
    AddLine("c2c4 g8f6 b1c3 e7e6 g1f3 f8b4");

    // English Opening: Anglo-Indian Defense, Queen's Indian Formation
    AddLine("c2c4 e7e6 b1c3 g8f6 g1f3 b7b6");

    // English Opening: Anglo-Indian Defense, Queen's Indian Variation
    AddLine("c2c4 e7e6 b1c3 g8f6 g1f3 b7b6 e2e4 c8b7 f1d3");

    // English Opening: Anglo-Indian Defense, Zvjaginsev-Krasenkow Attack
    AddLine("c2c4 e7e6 b1c3 g8f6 g1f3 f8b4 g2g4");

    // English Opening: Mikenas-Carls Variation
    AddLine("c2c4 e7e6 b1c3 g8f6 e2e4");

    // English Opening: Mikenas-Carls Variation
    AddLine("c2c4 e7e6 b1c3 g8f6 e2e4 b8c6");

    // English Opening: Mikenas-Carls Variation
    AddLine("c2c4 e7e6 b1c3 g8f6 e2e4 d7d5 e4e5");

    // English Opening: Anglo-Indian Defense, Flohr-Mikenas-Carls Variation, Nei Gambit
    AddLine("c2c4 e7e6 b1c3 g8f6 e2e4 c7c5 e4e5 f6g8");

    // English Opening: Mikenas-Carls, Sicilian
    AddLine("c2c4 e7e6 b1c3 g8f6 e2e4 c7c5");

    // English Opening: Drill Variation
    AddLine("c2c4 e7e5 g2g3 h7h5");

    // English Opening: King's English Variation
    AddLine("c2c4 e7e5");

    // English Opening: King's English Variation, Kahiko-Hula Gambit
    AddLine("c2c4 e7e5 e2e3 g8f6 f2f4 e5f4 g1f3");

    // English Opening: King's English Variation, Nimzowitsch Variation
    AddLine("c2c4 e7e5 g1f3");

    // English Opening: King's English Variation, Nimzowitsch-Flohr Variation
    AddLine("c2c4 e7e5 g1f3 e5e4");

    // English Opening: King's English Variation
    AddLine("c2c4 e7e5 b1c3 d7d6 g1f3");

    // English Opening: King's English Variation, Keres Defense
    AddLine("c2c4 e7e5 b1c3 d7d6 g2g3 c7c6");

    // English Opening: King's English Variation, Kramnik-Shirov Counterattack
    AddLine("c2c4 e7e5 b1c3 f8b4");

    // English Opening: King's English Variation, Reversed Sicilian
    AddLine("c2c4 e7e5 b1c3");

    // English Opening: King's English Variation, Smyslov Defense
    AddLine("c2c4 e7e5 b1c3 d7d6 g1f3 c8g4");

    // English Opening: King's English Variation, Troger Defense
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 d7d6 f1g2 c8e6");

    // English Opening: Carls-Bremen System
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3");

    // English Opening: King's English Variation, Adhiban Gambit
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 e5e4 f3g5 c7c6");

    // English Opening: King's English Variation, Bellon Gambit
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 e5e4 f3g5 b7b5");

    // English Opening: King's English Variation, Two Knights Variation
    AddLine("c2c4 e7e5 b1c3 g8f6");

    // English Opening: King's English Variation, Two Knights Variation, Reversed Dragon
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 d7d5");

    // English Opening: King's English Variation, Two Knights Variation, Smyslov System
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 f8b4");

    // English Opening: King's English, Erbenheimer Gambit
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 e5e4 f3g5 f6g4");

    // English Opening: King's English, Mazedonisch
    AddLine("c2c4 e7e5 b1c3 g8f6 f2f4");

    // English Opening: King's English Variation, Two Knights Variation, Keres Variation
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 c7c6");

    // English Opening: King's English Variation, Two Knights Variation, Keres Variation
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 f8c5 f1g2 c7c6");

    // English Opening: King's English Variation, Two Knights Variation, Fianchetto Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 g7g6");

    // English Opening: Closed, Taimanov Variation
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 a1b1 g8h6 f1g2 f8g7");

    // English Opening: Closed, Taimanov Variation
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 e2e3 d7d6 g1e2 g8h6");

    // English Opening: King's English Variation, Bremen-Hort Variation
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 e2e3 d7d6 g1e2 c8e6");

    // English Opening: King's English Variation, Closed System
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3");

    // English Opening: King's English Variation, Hungarian Attack
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 a1b1");

    // English Opening: King's English Variation, Reversed Closed Sicilian
    AddLine("c2c4 e7e5 b1c3 b8c6");

    // English Opening: King's English Variation, Reversed Closed Sicilian
    AddLine("c2c4 e7e5 g2g3 g8f6 f1g2 b8c6 b1c3 f8b4 c3d5");

    // English Opening: King's English Variation, Reversed Closed Sicilian
    AddLine("c2c4 e7e5 g2g3 g8f6 f1g2 b8c6 b1c3 f8b4 e2e4 d7d6 g1e2");

    // English Opening: King's English Variation, Reversed Closed Sicilian
    AddLine("c2c4 e7e5 g2g3 g8f6 f1g2 b8c6 b1c3 f8b4 e2e4 d7d6 g1e2 c8g4");

    // English Opening: King's English Variation, Reversed Closed Sicilian
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 f8b4 e2e4 e8g8 g1e2 b8c6 f1g2");

    // English Opening: King's English Variation, Taimanov Variation
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7");

    // English Opening: King's English Variation, Botvinnik System
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6 e2e4");

    // English Opening: King's English Variation, Closed System, Full Symmetry
    AddLine("c2c4 e7e5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 d2d3 d7d6");

    // English Opening: King's English Variation, Three Knights System
    AddLine("c2c4 e7e5 b1c3 b8c6 g1f3");

    // English Opening: Four Knights System, Nimzowitsch Variation
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 e2e4");

    // English Opening: King's English Variation, Four Knights Variation
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6");

    // English Opening: King's English Variation, Four Knights Variation
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 d2d4 e5d4 f3d4 f8b4 c1g5 h7h6 g5h4 b4c3 b2c3 c6e5");

    // English Opening: King's English Variation, Four Knights Variation, Bradley Beach Variation
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 d2d4 e5e4");

    // English Opening: King's English Variation, Four Knights Variation, Flexible Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 d2d3");

    // English Opening: King's English Variation, Four Knights Variation, Korchnoi Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 a2a3");

    // English Opening: King's English Variation, Four Knights Variation, Quiet Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 e2e3");

    // English Opening: King's English Variation, Four Knights Variation, Quiet Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 e2e3 f8b4 d1c2 b4c3");

    // English Opening: King's English Variation, Four Knights Variation, Quiet Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 e2e3 f8b4 d1c2 e8g8 c3d5 f8e8 c2f5");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 f8b4");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 f8b4 f1g2 b4c3 d2c3 d7d6 e1g1 e8g8");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line
    AddLine("c2c4 e7e5 g2g3 g8f6 f1g2 d7d5 c4d5 f6d5 g1f3 b8c6");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line
    AddLine("c2c4 e7e5 g2g3 g8f6 f1g2 d7d5 c4d5 f6d5 g1f3 b8c6 d2d3");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line
    AddLine("c2c4 e7e5 g2g3 g8f6 f1g2 d7d5 c4d5 f6d5 g1f3 b8c6 d2d3 f8e7 e1g1 e8g8");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, Delayed .. Nc6
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 f8b4 f1g2 e8g8 g1f3 f8e8 e1g1 e5e4 f3d4 b8c6");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, with .. d6
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 f8c5 d2d3 d7d6 f1g2");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, with .. d6
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 f8c5 d2d3 d7d6 f1g2 e8g8 e1g1");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, with .. d6, Be7
    AddLine("c2c4 e7e5 b1c3 g8f6 g2g3 b8c6 f1g2 d7d6 d2d3 f8e7 g1f3 e8g8");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, with .. d6, a6
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 f8c5 d2d3 d7d6 f1g2 a7a6");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, with .. d6, h6
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 f8c5 d2d3 d7d6 f1g2 h7h6");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, with Bc5
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 d7d5 c4d5 f6d5 f1g2 f8c5");

    // English Opening: King's English Variation, Four Knights Variation, Fianchetto Line, with Nb6
    AddLine("c2c4 e7e5 b1c3 g8f6 g1f3 b8c6 g2g3 d7d5 c4d5 f6d5 f1g2 d5b6");

    // English Opening: Symmetrical Variation
    AddLine("c2c4 c7c5");

    // English Opening: Symmetrical Variation
    AddLine("c2c4 c7c5 g1f3");

    // English Opening: Symmetrical Variation, Hedgehog Defense
    AddLine("c2c4 e7e6 g1f3 g8f6 b1c3 c7c5 g2g3 b7b6 f1g2 c8b7 e1g1 f8e7");

    // English Opening: Symmetrical Variation, Napolitano Gambit
    AddLine("c2c4 c7c5 g1f3 g8f6 b2b4");

    // English Opening: Symmetrical, Hedgehog, Flexible Formation
    AddLine("c2c4 e7e6 g1f3 c7c5 b1c3 g8f6 g2g3 b7b6 f1g2 c8b7 e1g1 f8e7 d2d4 c5d4 d1d4 d7d6 f1d1 a7a6 b2b3 b8d7");

    // English Opening: Wing Gambit
    AddLine("c2c4 c7c5 b2b4");

    // English Opening: Symmetrical Variation, Anti-Benoni Variation
    AddLine("c2c4 g8f6 d2d4 c7c5 g1f3");

    // English Opening: Symmetrical Variation, Anti-Benoni Variation, Spielmann Defense
    AddLine("c2c4 e7e6 d2d4 c7c5 g1f3 c5d4 f3d4 g8f6");

    // English Opening: Symmetrical Variation, Anti-Benoni Variation, Geller Variation
    AddLine("c2c4 e7e6 g1f3 g8f6 b1c3 c7c5 d2d4 b8c6 g2g3 c5d4 f3d4 d8b6");

    // English Opening: Symmetrical Variation, Anti-Benoni Variation, Spielmann Defense
    AddLine("c2c4 e7e6 g1f3 g8f6 b1c3 c7c5 d2d4 c5d4 f3d4 b8c6");

    // English Opening: Symmetrical Variation
    AddLine("c2c4 c7c5 g1f3 g8f6 b1c3 b8c6 g2g3 d7d5 d2d4 c5d4");

    // English Opening: Symmetrical Variation, Fianchetto Variation
    AddLine("c2c4 g8f6 b1c3 c7c5 g2g3");

    // English Opening: Symmetrical Variation, Normal Variation
    AddLine("c2c4 c7c5 b1c3");

    // English Opening: Symmetrical Variation, Rubinstein Variation
    AddLine("c2c4 g8f6 b1c3 c7c5 g2g3 d7d5 c4d5 f6d5 f1g2 d5c7");

    // English Opening: Symmetrical Variation, Rubinstein Variation
    AddLine("c2c4 c7c5 g1f3 g8f6 b1c3 d7d5 c4d5 f6d5 g2g3 b8c6 f1g2 d5c7");

    // English Opening: Symmetrical Variation, Three Knights Variation
    AddLine("c2c4 c7c5 b1c3 g8f6 g1f3");

    // English Opening: Symmetrical Variation
    AddLine("c2c4 c7c5 b1c3 g8f6 g1f3 e7e5");

    // English Opening: Symmetrical Variation, Four Knights Variation
    AddLine("c2c4 c7c5 g1f3 g8f6 b1c3 b8c6");

    // English Opening: Symmetrical Variation, Four Knights Variation, Keres-Parma System
    AddLine("c2c4 c7c5 g1f3 g8f6 b1c3 b8c6 g2g3 e7e6");

    // English Opening: Symmetrical Variation, Two Knights Variation
    AddLine("c2c4 c7c5 b1c3 b8c6");

    // English Opening: Symmetrical Variation, Botvinnik System
    AddLine("c2c4 c7c5 e2e4 b8c6 b1c3 g7g6 g2g3 f8g7 f1g2");

    // English Opening: Symmetrical Variation, Botvinnik System Reversed, with e3
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 e2e3 e7e5");

    // English Opening: Symmetrical Variation, Two Knights, Fianchetto Variation
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3");

    // English Opening: Symmetrical Variation, Ultra-Symmetrical Variation
    AddLine("c2c4 c7c5 g2g3 g7g6 f1g2 f8g7 b1c3 b8c6");

    // English Opening: Symmetrical Variation, Botvinnik System Reversed, with Nf3
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3 e7e5");

    // English Opening: Symmetrical Variation, Botvinnik System Reversed, with Nf3
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3 e7e5 e1g1 d7d6");

    // English Opening: Symmetrical Variation, Botvinnik System Reversed, with Nf3
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3 e7e5 e1g1 g8e7");

    // English Opening: Symmetrical Variation, Botvinnik System Reversed, with Nf3
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3 e7e5 e1g1 g8e7 a2a3");

    // English Opening: Symmetrical Variation, Botvinnik System Reversed, with Nf3
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3 e7e5 e1g1 g8e7 d2d3");

    // English Opening: Symmetrical Variation, Botvinnik System Reversed, with Nf3
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3 e7e5 e1g1 g8e7 d2d3 d7d6");

    // English Opening: Symmetrical Variation, Three Knights, Fianchetto Variation
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3");

    // English Opening: Symmetrical Variation, Three Knights, Fianchetto Variation
    AddLine("c2c4 c7c5 g1f3 b8c6 g2g3 g7g6 f1g2 f8g7 e1g1 d7d6 b1c3");

    // English Opening: Symmetrical Variation, Three Knights, Fianchetto Variation
    AddLine("c2c4 c7c5 g1f3 b8c6 g2g3 g7g6 f1g2 f8g7 e1g1 e7e6 b1c3");

    // English Opening: Symmetrical Variation, Double Fianchetto
    AddLine("c2c4 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 g1f3 g8f6 e1g1 e8g8 b2b3");

    // English Opening: Symmetrical Variation, Duchamp Variation
    AddLine("c2c4 g8f6 g1f3 g7g6 g2g3 f8g7 f1g2 e8g8 e1g1 c7c5 b1c3 b8c6 d2d3");

    // English Opening: Symmetrical Variation, Full Symmetry Line
    AddLine("c2c4 g8f6 g1f3 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7");

    // English Opening: Symmetrical Variation, Mecking Variation
    AddLine("c2c4 g8f6 g1f3 c7c5 b1c3 b8c6 g2g3 g7g6 f1g2 f8g7 e1g1 e8g8 d2d4");

    // English Defense: Hartlaub Gambit Accepted
    AddLine("c2c4 e7e6 d2d4 b7b6 b1c3 c8b7 e2e4 f7f5 e4f5 g8f6");

    // English Defense: Hartlaub Gambit Declined
    AddLine("c2c4 e7e6 d2d4 b7b6 b1c3 c8b7 e2e4 f7f5 d4d5");

    // Tarrasch Defense: Symmetrical Variation
    AddLine("c2c4 c7c5 g1f3 b8c6 b1c3 g8f6 e2e3 e7e6 d2d4 d7d5 c4d5 e6d5");

    // Queen's Gambit Declined: Semi-Tarrasch Defense
    AddLine("c2c4 c7c5 g1f3 g8f6 b1c3 b8c6 g2g3 d7d5 d2d4 e7e6");

    // Neo-Grünfeld Defense: Exchange Variation
    AddLine("c2c4 g8f6 g2g3 g7g6 f1g2 f8g7 d2d4 d7d5 c4d5 f6d5 g1f3");

    // Catalan Opening: Closed
    AddLine("c2c4 e7e6 g1f3 d7d5 g2g3 g8f6 f1g2 f8e7 d2d4 e8g8 e1g1 c7c6");

    // 1. Nf3

    // Colle System: Rhamphorhynchus Variation
    AddLine("g1f3 c7c5 e2e3 g7g6 d2d4 f8g7 d4c5 d8a5");

    // Modern Defense: Semi-Averbakh Variation, Polish Variation
    AddLine("g1f3 c7c5 c2c4 g7g6 d2d4 f8g7 e2e4 d8b6");

    // Modern Defense: Semi-Averbakh Variation, Pterodactyl Variation
    AddLine("g1f3 c7c5 c2c4 g7g6 d2d4 f8g7 e2e4 d8a5");

    // Modern Defense: Semi-Averbakh Variation, Pterodactyl Variation Accepted
    AddLine("g1f3 g7g6 d2d4 f8g7 e2e4 d7d6 c2c4 c7c5 d4c5 d8a5");

    // Zukertort Defense: Kingside Variation
    AddLine("g1f3 g8h6 d2d4 g7g6");

    // Zukertort Defense: Sicilian Knight Variation
    AddLine("g1f3 b8a6 e2e4 c7c5");

    // Zukertort Opening
    AddLine("g1f3");

    // Zukertort Opening: Arctic Defense
    AddLine("g1f3 f7f6");

    // Zukertort Opening: Arctic Defense, Drunken Knight Variation
    AddLine("g1f3 f7f6 e2e4 g8h6 d2d4 h6f7");

    // Zukertort Opening: Basman Defense
    AddLine("g1f3 h7h6");

    // Zukertort Opening: Black Mustang Defense
    AddLine("g1f3 b8c6");

    // Zukertort Opening: Drunken Cavalry Variation
    AddLine("g1f3 b8a6 e2e4 g8h6");

    // Zukertort Opening: Dutch Variation
    AddLine("g1f3 f7f5");

    // Zukertort Opening: Herrstrom Gambit
    AddLine("g1f3 g7g5");

    // Zukertort Opening: Kingside Fianchetto
    AddLine("g1f3 g7g6");

    // Zukertort Opening: Lisitsyn Gambit
    AddLine("g1f3 f7f5 e2e4");

    // Zukertort Opening: Lisitsyn Gambit Deferred
    AddLine("g1f3 f7f5 d2d3 g8f6 e2e4");

    // Zukertort Opening: Pirc Invitation
    AddLine("g1f3 d7d6");

    // Zukertort Opening: Polish Defense
    AddLine("g1f3 b7b5");

    // Zukertort Opening: Queen's Gambit Invitation
    AddLine("g1f3 e7e6");

    // Zukertort Opening: Queenside Fianchetto Variation
    AddLine("g1f3 b7b6");

    // Zukertort Opening: Ross Gambit
    AddLine("g1f3 e7e5");

    // Zukertort Opening: Shabalov Gambit
    AddLine("g1f3 e7e6 c2c4 a7a6 b1c3 c7c5 g2g3 b7b5");

    // Zukertort Opening: Sicilian Invitation
    AddLine("g1f3 c7c5");

    // Zukertort Opening: Slav Invitation
    AddLine("g1f3 c7c6");

    // Zukertort Opening: Speelsmet Gambit
    AddLine("g1f3 c7c5 d2d4 c5d4 e2e3");

    // Zukertort Opening: St. George Defense
    AddLine("g1f3 a7a6");

    // Zukertort Opening: The Walrus
    AddLine("g1f3 e7e5 f3e5 b8c6 e5c6 d7c6");

    // Zukertort Opening: Vos Gambit
    AddLine("g1f3 d7d6 d2d4 e7e5");

    // Zukertort Opening: Wade Defense
    AddLine("g1f3 d7d6 e2e4 c8g4");

    // Zukertort Opening: Ware Defense
    AddLine("g1f3 a7a5");

    // King's Indian Attack
    AddLine("g1f3 g8f6 g2g3 d7d5");

    // King's Indian Attack: Smyslov Variation
    AddLine("g1f3 g8f6 g2g3 g7g6 b2b4");

    // King's Indian Attack: Spassky Variation
    AddLine("g1f3 g8f6 g2g3 b7b5");

    // King's Indian Attack: Symmetrical Defense
    AddLine("g1f3 g8f6 g2g3 g7g6");

    // King's Indian Attack: Wahls Defense
    AddLine("g1f3 g8f6 g2g3 g7g6 f1g2 f8g7 e1g1 e8g8 d2d3 d7d5");

    // Polish Opening: Zukertort System
    AddLine("g1f3 g8f6 b2b4 g7g6 c1b2");

    // Zukertort Opening
    AddLine("g1f3 g8f6");

    // Zukertort Opening
    AddLine("g1f3 g8f6 b1c3 b8c6");

    // Zukertort Opening: Double Fianchetto Attack
    AddLine("g1f3 g8f6 g2g3 g7g6 b2b3 f8g7 c1b2 e8g8 f1g2 d7d6 e1g1");

    // Zukertort Opening: Lemberger Gambit
    AddLine("g1f3 g8f6 e2e4");

    // Zukertort Opening: Myers Polish Attack
    AddLine("g1f3 g8f6 a2a4 g7g6 b2b4");

    // Zukertort Opening: Nimzo-Larsen Variation
    AddLine("g1f3 g8f6 b2b3");

    // Zukertort Opening: Quiet System
    AddLine("g1f3 g8f6 e2e3");

    // Nimzo-Larsen Attack: Classical Variation
    AddLine("g1f3 d7d5 b2b3");

    // Nimzo-Larsen Attack: Norfolk Gambit
    AddLine("g1f3 d7d5 b2b3 c7c5 e2e4");

    // Nimzo-Larsen Attack: Norfolk Gambit
    AddLine("g1f3 d7d5 b2b3 g8f6 c1b2 c7c5 e2e4");

    // Zukertort Opening
    AddLine("g1f3 d7d5");

    // Zukertort Opening: Ampel Variation
    AddLine("g1f3 d7d5 h1g1");

    // Zukertort Opening: Old Indian Attack
    AddLine("g1f3 d7d5 d2d3");

    // Zukertort Opening: Pachman Gambit
    AddLine("g1f3 d7d5 e2e3 c7c5 c2c4 d5c4 b2b3");

    // Zukertort Opening: Regina-Nu Gambit
    AddLine("g1f3 d7d5 b2b3 c7c5 c2c4 d5c4 b1c3");

    // Zukertort Opening: Reversed Mexican Defense
    AddLine("g1f3 d7d5 b1c3");

    // Zukertort Opening: The Potato
    AddLine("g1f3 d7d5 a2a4");

    // King's Indian Attack
    AddLine("g1f3 d7d5 g2g3");

    // King's Indian Attack, with Bf5
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 c7c6 e1g1 c8f5");

    // King's Indian Attack, with Bf5
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 c7c6 e1g1 c8f5 d2d3 h7h6");

    // King's Indian Attack, with Bf5
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 c7c6 e1g1 c8f5 d2d3 h7h6 c2c4 d5c4");

    // King's Indian Attack, with Bf5
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 c7c6 e1g1 c8f5 d2d3 e7e6 b1d2");

    // King's Indian Attack, with Bf5
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 c7c6 e1g1 c8f5 d2d3 e7e6 f3h4");

    // King's Indian Attack, with e6
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 e7e6");

    // King's Indian Attack, with e6
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 e7e6 e1g1 f8e7");

    // King's Indian Attack: Double Fianchetto
    AddLine("g1f3 d7d5 g2g3 g7g6");

    // King's Indian Attack: Keres Variation
    AddLine("g1f3 d7d5 g2g3 c8g4");

    // King's Indian Attack: Keres Variation
    AddLine("g1f3 d7d5 g2g3 c8g4 f1g2 b8d7");

    // King's Indian Attack: Keres Variation
    AddLine("g1f3 d7d5 g2g3 c7c6 f1g2 c8g4 e1g1 b8d7");

    // King's Indian Attack: Keres Variation
    AddLine("g1f3 d7d5 g2g3 c7c6 f1g2 c8g4 e1g1 b8d7 d2d4 g8f6 c2c4 e7e6 c4d5 e6d5 b1c3 f8d6");

    // King's Indian Attack: Omega-Delta Gambit
    AddLine("g1f3 d7d5 g2g3 e7e5");

    // King's Indian Attack: Pachman System
    AddLine("g1f3 d7d5 g2g3 g7g6 f1g2 f8g7 e1g1 e7e5 d2d3 g8e7");

    // King's Indian Attack: Sicilian Variation
    AddLine("g1f3 d7d5 g2g3 c7c5");

    // King's Indian Attack: Yugoslav Variation
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 c7c6 e1g1 c8g4");

    // King's Indian Attack: French Variation
    AddLine("g1f3 d7d5 g2g3 c7c5 f1g2 b8c6");

    // King's Indian Attack: Sicilian Variation
    AddLine("g1f3 d7d5 g2g3 c7c5 f1g2");

    // King's Indian Attack: Sicilian Variation
    AddLine("g1f3 d7d5 g2g3 c7c5 f1g2 g8f6 e1g1 e7e6 d2d3");

    // Zukertort Opening: Reversed Grünfeld
    AddLine("g1f3 d7d5 g2g3 c7c5 f1g2 b8c6 d2d4");

    // Zukertort Opening: Reversed Grünfeld
    AddLine("g1f3 d7d5 g2g3 c7c5 f1g2 b8c6 d2d4 g8f6");

    // Zukertort Opening: Reversed Grünfeld
    AddLine("g1f3 d7d5 g2g3 c7c5 f1g2 b8c6 d2d4 g8f6 e1g1");

    // Zukertort Opening: Reversed Grünfeld
    AddLine("g1f3 d7d5 g2g3 c7c5 f1g2 b8c6 d2d4 e7e6 e1g1");

    // Réti Opening
    AddLine("g1f3 d7d5 c2c4");

    // Réti Opening: Advance Variation
    AddLine("g1f3 d7d5 c2c4 d5d4");

    // Réti Opening: Advance Variation, Michel Gambit
    AddLine("g1f3 d7d5 c2c4 d5d4 b2b4 c7c5");

    // Réti Opening: Advance Variation, Navara Gambit
    AddLine("g1f3 d7d5 c2c4 d5d4 b2b4 g7g5");

    // Réti Opening: Penguin Variation
    AddLine("g1f3 d7d5 c2c4 d5d4 h1g1");

    // Réti Opening: Reversed Blumenfeld Gambit
    AddLine("g1f3 d7d5 c2c4 d5d4 e2e3 c7c5 b2b4");

    // Réti Opening: Réti Accepted
    AddLine("g1f3 d7d5 c2c4 d5c4");

    // Réti Opening: Réti Gambit, Keres Variation
    AddLine("g1f3 d7d5 c2c4 d5c4 e2e3 c8e6");

    // Réti Opening: Zilbermints Gambit
    AddLine("g1f3 d7d5 c2c4 b7b5");

    // Réti Opening: Anglo-Slav Variation, with g3
    AddLine("g1f3 g8f6 g2g3 d7d5 f1g2 c7c6 e1g1 c8f5 d2d3 h7h6 c2c4 e7e6");

    // Réti Opening: Anglo-Slav Variation, Bled Variation
    AddLine("g1f3 d7d5 b2b3 g8f6 c1b2 g7g6 c2c4 c7c6");

    // Réti Opening: Anglo-Slav Variation, Bogoljubow Variation
    AddLine("g1f3 d7d5 c2c4 c7c6 b2b3");

    // Réti Opening: Anglo-Slav Variation, Bogoljubow Variation
    AddLine("g1f3 d7d5 c2c4 c7c6 b2b3 c8g4");

    // Réti Opening: Anglo-Slav Variation, Bogoljubow Variation
    AddLine("g1f3 d7d5 c2c4 c7c6 b2b3 c8f5");

    // Réti Opening: Anglo-Slav Variation, Bogoljubow Variation
    AddLine("g1f3 d7d5 c2c4 c7c6 b2b3 c8f5 c1b2");

    // Réti Opening: Anglo-Slav Variation, New York System
    AddLine("g1f3 g8f6 c2c4 c7c6 b2b3 d7d5 c1b2 c8f5");

    // Réti Opening: Anglo-Slav Variation, New York System
    AddLine("g1f3 g8f6 c2c4 c7c6 b2b3 d7d5 c1b2 c8f5 e2e3");

    // Réti Opening: Anglo-Slav Variation, New York System
    AddLine("g1f3 g8f6 c2c4 c7c6 b2b3 d7d5 c1b2 c8f5 d2d3");

    // English Opening: Agincourt Defense, Neo-Catalan Declined
    AddLine("g1f3 d7d5 g2g3 g8f6 f1g2 e7e6 e1g1 f8e7 c2c4 e8g8 b2b3 c7c5");

    // English Opening: Agincourt Defense, Neo-Catalan Declined
    AddLine("g1f3 d7d5 g2g3 g8f6 f1g2 e7e6 e1g1 f8e7 c2c4 e8g8 b2b3 c7c5 e2e3");

    // English Opening: Agincourt Defense, Neo-Catalan Declined
    AddLine("g1f3 d7d5 g2g3 g8f6 f1g2 e7e6 e1g1 f8e7 c2c4 e8g8 b2b3 c7c5 e2e3 d5d4");

    // English Opening: Agincourt Defense, Neo-Catalan Declined
    AddLine("g1f3 d7d5 g2g3 g8f6 f1g2 e7e6 e1g1 f8e7 c2c4 e8g8 b2b3 c7c5 e2e3 b8c6");

    // Réti Opening: Anglo-Slav Variation
    AddLine("g1f3 d7d5 c2c4 c7c6 g2g3 g8f6 f1g2 e7e6 b2b3 f8e7 c1b2");

    // Réti Opening: Anglo-Slav Variation, Bogoljubow Variation, Stonewall Line
    AddLine("g1f3 d7d5 c2c4 e7e6 g2g3 g8f6 f1g2 f8e7 e1g1 e8g8 b2b3 c7c6 c1b2");

    // Pterodactyl Defense
    AddLine("g1f3 c7c5 c2c4 g7g6 d2d4 f8g7 e2e4 d8a5 b1c3 d7d6");

    // Queen's Pawn Game: Anti-Torre
    AddLine("g1f3 d7d5 d2d4 c8g4");

    // Queen's Pawn Game: Symmetrical Variation, Pseudo-Catalan
    AddLine("g1f3 d7d5 g2g3 c7c6 f1g2 g8f6 e1g1 c8g4 d2d4 e7e6");

    // Semi-Slav Defense: Normal Variation
    AddLine("g1f3 d7d5 e2e3 g8f6 c2c4 c7c6 b1c3 e7e6 b2b3 f8d6 c1b2 e8g8 d2d4 b8d7");

    // Queen's Gambit Declined: Orthodox Defense, Capablanca Variation
    AddLine("g1f3 d7d5 d2d4 g8f6 c2c4 e7e6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 b7b6 c4d5 e6d5 f1b5");

    // Queen's Gambit Declined: Orthodox Defense, Rubinstein Attack
    AddLine("g1f3 d7d5 d2d4 g8f6 c2c4 e7e6 b1c3 f8e7 c1g5 e8g8 e2e3 b8d7 a1c1 c7c6 d1c2 f6e4");

    // Queen's Indian Defense, with e3
    AddLine("g1f3 d7d5 e2e3 g8f6 c2c4 e7e6 b1c3 f8e7 d2d4 e8g8 b2b3 b7b6 c4d5 e6d5 c1b2 c8b7 f1d3");

    // 1. Nc3

    // Van Geet Opening
    AddLine("b1c3");

    // Van Geet Opening: Billockus-Johansen Gambit
    AddLine("b1c3 e7e5 g1f3 f8c5");

    // Van Geet Opening: Damhaug Gambit
    AddLine("b1c3 d7d5 f2f4 e7e5");

    // Van Geet Opening: Dougherty Gambit
    AddLine("b1c3 d7d5 e2e4 d5e4 f2f3");

    // Van Geet Opening: Dunst-Perrenet Gambit
    AddLine("b1c3 d7d5 e2e4 d5e4 d2d3");

    // Van Geet Opening: Düsseldorf Gambit
    AddLine("b1c3 c7c5 b2b4");

    // Van Geet Opening: Gladbacher Gambit
    AddLine("b1c3 e7e5 b2b3 d7d5 e2e4 d5e4 d2d3");

    // Van Geet Opening: Hector Gambit
    AddLine("b1c3 d7d5 e2e4 d5e4 f1c4");

    // Van Geet Opening: Hergert Gambit
    AddLine("b1c3 d7d6 f2f4 e7e5 f4e5 b8c6");

    // Van Geet Opening: Hulsemann Gambit
    AddLine("b1c3 e7e5 e2e3 d7d5 d1h5 c8e6");

    // Van Geet Opening: Jendrossek Gambit
    AddLine("b1c3 d7d5 f2f4 d5d4 c3e4 f7f5 e4f2 g8f6 g1f3 c7c5 b2b4");

    // Van Geet Opening: Kluever Gambit
    AddLine("b1c3 f7f5 e2e4 f5e4 d2d3");

    // Van Geet Opening: Laroche Gambit
    AddLine("b1c3 b7b5");

    // Van Geet Opening: Liebig Gambit
    AddLine("b1c3 e7e5 e2e3 d7d5 d1h5 g8f6");

    // Van Geet Opening: Melleby Gambit
    AddLine("b1c3 d7d5 f2f4 d5d4 c3e4 c7c5");

    // Van Geet Opening: Myers Attack
    AddLine("b1c3 g7g6 h2h4");

    // Van Geet Opening: Napoleon Attack
    AddLine("b1c3 e7e5 g1f3 b8c6 d2d4");

    // Van Geet Opening: Novosibirsk Variation
    AddLine("b1c3 c7c5 d2d4 c5d4 d1d4 b8c6 d4h4");

    // Van Geet Opening: Nowokunski Gambit
    AddLine("b1c3 e7e5 f2f4 e5f4 e2e4");

    // Van Geet Opening: Pfeiffer Gambit
    AddLine("b1c3 d7d5 f2f4 d5d4 c3e4 e7e5");

    // Van Geet Opening: Pfeiffer Gambit, Sleipnir Countergambit
    AddLine("b1c3 d7d5 f2f4 d5d4 c3e4 e7e5 g1f3");

    // Van Geet Opening: Reversed Nimzowitsch
    AddLine("b1c3 e7e5");

    // Van Geet Opening: Reversed Scandinavian
    AddLine("b1c3 e7e5 d2d4 e5d4 d1d4 b8c6 d4a4");

    // Van Geet Opening: Sicilian Two Knights
    AddLine("b1c3 c7c5 g1f3 b8c6 d2d4 c5d4 f3d4");

    // Van Geet Opening: Sleipnir Gambit
    AddLine("b1c3 d7d5 e2e3 e7e5 d2d4 f8b4");

    // Van Geet Opening: Twyble Attack
    AddLine("b1c3 c7c5 a1b1");

    // Van Geet Opening: Tübingen Gambit
    AddLine("b1c3 g8f6 g2g4");

    // Van Geet Opening: Venezolana Variation
    AddLine("b1c3 d7d5 d2d3 g8f6 g2g3");

    // Van Geet Opening: Warsteiner Gambit
    AddLine("b1c3 d7d5 f2f4 g7g5");

    // 1. b4

    // Polish Opening
    AddLine("b2b4");

    // Polish Opening, with d5
    AddLine("b2b4 d7d5");

    // Polish Opening, with d5
    AddLine("b2b4 d7d5 c1b2 g8f6 g1f3");

    // Polish Opening: Baltic Defense
    AddLine("b2b4 d7d5 c1b2 c8f5");

    // Polish Opening: Birmingham Gambit
    AddLine("b2b4 c7c5");

    // Polish Opening: Bugayev Advance Variation
    AddLine("b2b4 e7e5 c1b2 f7f6 b4b5");

    // Polish Opening: Bugayev Attack
    AddLine("b2b4 e7e5 a2a3");

    // Polish Opening: Czech Defense
    AddLine("b2b4 e7e5 c1b2 d7d6");

    // Polish Opening: Dutch Defense
    AddLine("b2b4 f7f5");

    // Polish Opening: German Defense
    AddLine("b2b4 d7d5 c1b2 d8d6");

    // Polish Opening: Grigorian Variation
    AddLine("b2b4 b8c6");

    // Polish Opening: Karniewski Variation
    AddLine("b2b4 g8h6");

    // Polish Opening: King's Indian Variation
    AddLine("b2b4 g8f6 c1b2 g7g6");

    // Polish Opening: King's Indian Variation, Schiffler Attack
    AddLine("b2b4 g8f6 c1b2 g7g6 e2e4");

    // Polish Opening: King's Indian Variation, Sokolsky Attack
    AddLine("b2b4 g8f6 c1b2 g7g6 c2c4 f8g7 e2e3 d7d6 g1f3 e8g8 d2d4");

    // Polish Opening: Myers Variation
    AddLine("b2b4 d7d5 c1b2 c7c6 a2a4");

    // Polish Opening: Outflank Variation
    AddLine("b2b4 c7c6");

    // Polish Opening: Outflank Variation, Schuehler Gambit
    AddLine("b2b4 c7c6 c1b2 a7a5 b4b5");

    // Polish Opening: Queen's Indian Variation
    AddLine("b2b4 e7e6 c1b2 g8f6 b4b5 b7b6");

    // Polish Opening: Queenside Defense
    AddLine("b2b4 e7e6 c1b2 g8f6 b4b5 a7a6");

    // Polish Opening: Rooks Swap Line
    AddLine("b2b4 e7e6 c1b2 g8f6 b4b5 a7a6 a2a4 a6b5 a4b5 a8a1 b2a1");

    // Polish Opening: Schiffler-Sokolsky Variation
    AddLine("b2b4 e7e6 c1b2 g8f6 b4b5 d7d5 e2e3");

    // Polish Opening: Schuehler Gambit
    AddLine("b2b4 c7c6 c1b2 a7a5 b4b5 c6b5 e2e4");

    // Polish Opening: Symmetrical Variation
    AddLine("b2b4 b7b5");

    // Polish Opening: Tartakower Gambit
    AddLine("b2b4 e7e5 c1b2 f7f6 e2e4");

    // Polish Opening: Wolferts Gambit
    AddLine("b2b4 e7e5 c1b2 c7c5");

    // Zukertort Opening: Santasiere's Folly
    AddLine("b2b4 d7d5 g1f3");

    // 1. f4

    // Bird Opening
    AddLine("f2f4");

    // Bird Opening: Batavo-Polish Attack
    AddLine("f2f4 g8f6 g1f3 g7g6 b2b4");

    // Bird Opening: Double Duck Formation
    AddLine("f2f4 f7f5 d2d4 d7d5");

    // Bird Opening: From's Gambit
    AddLine("f2f4 e7e5");

    // Bird Opening: From's Gambit, Bahr Gambit
    AddLine("f2f4 e7e5 b1c3");

    // Bird Opening: From's Gambit, Langheld Gambit
    AddLine("f2f4 e7e5 f4e5 d7d6 e5d6 g8f6");

    // Bird Opening: From's Gambit, Lasker Variation
    AddLine("f2f4 e7e5 f4e5 d7d6 e5d6 f8d6 g1f3 g7g5");

    // Bird Opening: From's Gambit, Lipke Variation
    AddLine("f2f4 e7e5 f4e5 d7d6 e5d6 f8d6 g1f3 g8h6 d2d4");

    // Bird Opening: Hobbs Gambit
    AddLine("f2f4 g7g5");

    // Bird Opening: Hobbs-Zilbermints Gambit
    AddLine("f2f4 h7h6 g1f3 g7g5");

    // Bird Opening: Horsefly Defense
    AddLine("f2f4 g8h6");

    // Bird Opening: Lasker Gambit
    AddLine("f2f4 e7e5 f4e5 f7f6");

    // Bird Opening: Mujannah
    AddLine("f2f4 g8f6 c2c4");

    // Bird Opening: Myers Defense
    AddLine("f2f4 b7b5");

    // Bird Opening: Platz Gambit
    AddLine("f2f4 e7e5 f4e5 g8e7");

    // Bird Opening: Schlechter Gambit
    AddLine("f2f4 e7e5 f4e5 b8c6");

    // Bird Opening: Siegener Gambit
    AddLine("f2f4 e7e5 d2d4 e5d4 g1f3 c7c5 c2c3");

    // Bird Opening: Swiss Gambit
    AddLine("f2f4 f7f5 e2e4 f5e4 b1c3 g8f6 g2g4");

    // Bird Opening: Wagner-Zwitersch Gambit
    AddLine("f2f4 f7f5 e2e4");

    // Bird Opening: Dutch Variation
    AddLine("f2f4 d7d5");

    // Bird Opening: Dutch Variation, Dudweiler Gambit
    AddLine("f2f4 d7d5 g2g4");

    // Bird Opening: Lasker Variation
    AddLine("f2f4 d7d5 g1f3 g8f6 e2e3 c7c5");

    // Bird Opening: Sturm Gambit
    AddLine("f2f4 d7d5 c2c4");

    // Bird Opening: Thomas Gambit
    AddLine("f2f4 d7d5 b2b3 g8f6 c1b2 d5d4 g1f3 c7c5 e2e3");

    // Bird Opening: Williams Gambit
    AddLine("f2f4 d7d5 e2e4");

    // Bird Opening: Williams Gambit
    AddLine("f2f4 d7d5 e2e4 d5e4 b1c3 g8f6 d1e2");

    // Bird Opening: Williams-Zilbermints Gambit
    AddLine("f2f4 d7d5 e2e4 d5e4 b1c3 g8f6 g1e2");

    // 1. g3

    // Hungarian Opening
    AddLine("g2g3");

    // Hungarian Opening: Asten Gambit
    AddLine("g2g3 b8c6 b1c3 d7d5 d2d4 e7e5 d4e5 d5d4 c3e4 f7f5");

    // Hungarian Opening: Burk Gambit
    AddLine("g2g3 e7e5 a2a3 d7d5 g1f3 e5e4 f3h4 f8e7 d2d3");

    // Hungarian Opening: Bücker Gambit
    AddLine("g2g3 d7d5 f1g2 e7e5 b2b4");

    // Hungarian Opening: Catalan Formation
    AddLine("g2g3 d7d5 f1g2 e7e6");

    // Hungarian Opening: Dutch Defense
    AddLine("g2g3 f7f5");

    // Hungarian Opening: Indian Defense
    AddLine("g2g3 g8f6");

    // Hungarian Opening: Myers Defense
    AddLine("g2g3 g7g5");

    // Hungarian Opening: Pachman Gambit
    AddLine("g2g3 f7f5 e2e4 f5e4 d1h5 g7g6");

    // Hungarian Opening: Paris Gambit
    AddLine("g2g3 e7e5 g1h3 d7d5 f2f4 c8h3 f1h3 e5f4 e1g1");

    // Hungarian Opening: Reversed Alekhine
    AddLine("g2g3 e7e5 g1f3");

    // Hungarian Opening: Reversed Brooklyn Defense, Brooklyn Benko Gambit
    AddLine("g2g3 e7e5 g1f3 e5e4 f3g1 g8f6 b2b4");

    // Hungarian Opening: Reversed Modern Defense
    AddLine("g2g3 d7d5 f1g2 c7c5");

    // Hungarian Opening: Reversed Norwegian Defense
    AddLine("g2g3 e7e5 g1f3 e5e4 f3h4");

    // Hungarian Opening: Sicilian Invitation
    AddLine("g2g3 c7c5");

    // Hungarian Opening: Slav Formation
    AddLine("g2g3 d7d5 f1g2 c7c6");

    // Hungarian Opening: Symmetrical Variation
    AddLine("g2g3 g7g6");

    // Hungarian Opening: Van Kuijk Gambit
    AddLine("g2g3 h7h5 g1f3 h5h4");

    // Hungarian Opening: Winterberg Gambit
    AddLine("g2g3 d7d5 f1g2 e7e5 c2c4 d5c4 b2b3");

    // Lasker Simul Special
    AddLine("g2g3 h7h5");

    // Hungarian Opening: Wiedenhagen-Beta Gambit
    AddLine("g2g3 d7d5 g1f3 g7g5");

    // 1. g4

    // Grob Opening
    AddLine("g2g4");

    // Grob Opening: Alessi Gambit
    AddLine("g2g4 f7f5");

    // Grob Opening: Double Grob
    AddLine("g2g4 g7g5");

    // Grob Opening: Double Grob, Coca-Cola Gambit
    AddLine("g2g4 g7g5 f2f4");

    // Grob Opening: Grob Gambit
    AddLine("g2g4 d7d5 f1g2");

    // Grob Opening: Grob Gambit Declined
    AddLine("g2g4 d7d5 f1g2 c7c6");

    // Grob Opening: Grob Gambit, Basman Gambit
    AddLine("g2g4 d7d5 f1g2 h7h5 g4h5");

    // Grob Opening: Grob Gambit, Fritz Gambit
    AddLine("g2g4 d7d5 f1g2 c8g4 c2c4");

    // Grob Opening: Grob Gambit, Fritz Gambit, Romford Countergambit
    AddLine("g2g4 d7d5 f1g2 c8g4 c2c4 d5d4 g2b7 b8d7 b7a8 d8a8");

    // Grob Opening: Grob Gambit, Keres Gambit
    AddLine("g2g4 d7d5 f1g2 e7e5 d2d4 e5d4 c2c3");

    // Grob Opening: Grob Gambit, Richter-Grob Gambit
    AddLine("g2g4 d7d5 f1g2 c7c6 c2c4 d5c4 b2b3");

    // Grob Opening: Keene Defense
    AddLine("g2g4 d7d5 h2h3 e7e5 f1g2 c7c6");

    // Grob Opening: Keene Defense, Main Line
    AddLine("g2g4 d7d5 h2h3 e7e5 f1g2 c7c6 d2d4 e5e4 c2c4 f8d6 b1c3 g8e7");

    // Grob Opening: London Defense
    AddLine("g2g4 e7e5 h2h3 b8c6");

    // Grob Opening: Romford Countergambit
    AddLine("g2g4 d7d5 f1g2 c8g4 c2c4 d5d4");

    // Grob Opening: Spike Attack
    AddLine("g2g4 d7d5 f1g2 c7c6 g4g5");

    // Grob Opening: Spike, Hurst Attack
    AddLine("g2g4 e7e5 f1g2 d7d5 c2c4");

    // Grob Opening: Zilbermints Gambit
    AddLine("g2g4 d7d5 e2e4 d5e4 b1c3");

    // Grob Opening: Zilbermints Gambit, Schiller Defense
    AddLine("g2g4 d7d5 e2e4 d5e4 b1c3 h7h5");

    // Grob Opening: Zilbermints Gambit, Zilbermints-Hartlaub Gambit
    AddLine("g2g4 d7d5 e2e4 d5e4 b1c3 e7e5 d2d3");

    // 1. b3

    // Nimzo-Larsen Attack
    AddLine("b2b3");

    // Nimzo-Larsen Attack: Classical Variation
    AddLine("b2b3 d7d5");

    // Nimzo-Larsen Attack: Dutch Variation
    AddLine("b2b3 f7f5");

    // Nimzo-Larsen Attack: English Variation
    AddLine("b2b3 c7c5");

    // Nimzo-Larsen Attack: Graz Attack
    AddLine("b2b3 d7d5 c1a3");

    // Nimzo-Larsen Attack: Indian Variation
    AddLine("b2b3 g8f6");

    // Nimzo-Larsen Attack: Modern Variation
    AddLine("b2b3 e7e5");

    // Nimzo-Larsen Attack: Modern Variation
    AddLine("b2b3 e7e5 c1b2 b8c6");

    // Nimzo-Larsen Attack: Modern Variation
    AddLine("b2b3 e7e5 c1b2 b8c6 e2e3");

    // Nimzo-Larsen Attack: Modern Variation
    AddLine("b2b3 e7e5 c1b2 b8c6 c2c4 g8f6");

    // Nimzo-Larsen Attack: Pachman Gambit
    AddLine("b2b3 e7e5 c1b2 b8c6 f2f4");

    // Nimzo-Larsen Attack: Polish Variation
    AddLine("b2b3 b7b5");

    // Nimzo-Larsen Attack: Ringelbach Gambit
    AddLine("b2b3 f7f5 c1b2 e7e6 e2e4");

    // Nimzo-Larsen Attack: Spike Variation
    AddLine("b2b3 g8f6 c1b2 g7g6 g2g4");

    // Nimzo-Larsen Attack: Symmetrical Variation
    AddLine("b2b3 b7b6");

    // 1. h4

    // Kádas Opening
    AddLine("h2h4");

    // Kádas Opening: Beginner's Trap
    AddLine("h2h4 d7d5 h1h3");

    // Kádas Opening: Koola-Koola Variation
    AddLine("h2h4 a7a5");

    // Kádas Opening: Kádas Gambit
    AddLine("h2h4 c7c5 b2b4");

    // Kádas Opening: Kádas Gambit
    AddLine("h2h4 d7d5 d2d4 c7c5 g1f3 c5d4 c2c3");

    // Kádas Opening: Kádas Gambit
    AddLine("h2h4 e7e5 d2d4 e5d4 c2c3");

    // Kádas Opening: Myers Variation
    AddLine("h2h4 d7d5 d2d4 c7c5 e2e4");

    // Kádas Opening: Schneider Gambit
    AddLine("h2h4 g7g5");

    // Kádas Opening: Steinbok Gambit
    AddLine("h2h4 f7f5 e2e4 f5e4 d2d3");

    // 1. a4

    // Ware Opening
    AddLine("a2a4");

    // Ware Opening: Cologne Gambit
    AddLine("a2a4 b7b6 d2d4 d7d5 b1c3 b8d7");

    // Ware Opening: Crab Variation
    AddLine("a2a4 e7e5 h2h4");

    // Ware Opening: Meadow Hay Trap
    AddLine("a2a4 e7e5 a1a3");

    // Ware Opening: Symmetric Variation
    AddLine("a2a4 a7a5");

    // Ware Opening: Ware Gambit
    AddLine("a2a4 e7e5 a4a5 d7d5 e2e3 f7f5 a5a6");

    // Ware Opening: Wing Gambit
    AddLine("a2a4 b7b5 a4b5 c8b7");

    // 1. e3

    // Amsterdam Attack
    AddLine("e2e3 e7e5 c2c4 d7d6 b1c3 b8c6 b2b3 g8f6");

    // Van't Kruijs Opening
    AddLine("e2e3");

    // Van't Kruijs Opening: Bouncing Bishop Variation
    AddLine("e2e3 e7e5 f1c4 b7b5 c4b3");

    // Van't Kruijs Opening: Keoni-Hiva Gambit, Akahi Variation
    AddLine("e2e3 e7e5 b1c3 g8f6 f2f4 e5f4 g1f3");

    // Van't Kruijs Opening: Keoni-Hiva Gambit, Alua Variation
    AddLine("e2e3 e7e5 b1c3 b8c6 f2f4 e5f4 g1f3");

    // Van't Kruijs Opening: Keoni-Hiva Gambit, Ekolu Variation
    AddLine("e2e3 e7e5 b1c3 d7d5 f2f4 e5f4 g1f3");

    // 1. f3

    // Barnes Opening
    AddLine("f2f3");

    // Barnes Opening: Fool's Mate
    AddLine("f2f3 e7e5 g2g4 d8h4");

    // Barnes Opening: Gedult Gambit
    AddLine("f2f3 d7d5 e2e4 g7g6 d2d4 d5e4 c2c3");

    // Barnes Opening: Gedult Gambit
    AddLine("f2f3 f7f5 e2e4 f5e4 b1c3");

    // Barnes Opening: Hammerschlag
    AddLine("f2f3 e7e5 e1f2");

    // Barnes Opening: Walkerling
    AddLine("f2f3 e7e5 e2e4 g8f6 f1c4");

    // 1. a3

    // Anderssen's Opening
    AddLine("a2a3");

    // Anderssen's Opening: Polish Gambit
    AddLine("a2a3 a7a5 b2b4");

    // Formation: Hippopotamus Attack
    AddLine("a2a3 e7e5 b2b3 d7d5 c2c3 g8f6 d2d3 b8c6 e2e3 f8d6 f2f3 e8g8 g2g3");

    // Formation: Shy Attack
    AddLine("a2a3 e7e5 g2g3 d7d5 f1g2 g8f6 d2d3 b8c6 b1d2 f8d6 e2e3 e8g8 h2h3");

    // Van Geet Opening: Battambang Variation
    AddLine("a2a3 e7e5 b1c3");

    // 1. d3

    // Mieses Opening
    AddLine("d2d3");

    // Mieses Opening: Myers Spike Attack
    AddLine("d2d3 g7g6 g2g4");

    // Mieses Opening: Reversed Rat
    AddLine("d2d3 e7e5");

    // Mieses Opening: Venezolana Variation
    AddLine("d2d3 c7c5 b1c3 b8c6 g2g3");

    // Valencia Opening
    AddLine("d2d3 e7e5 b1d2");

    // 1. Na3

    // Sodium Attack
    AddLine("b1a3");

    // Sodium Attack: Celadon Variation
    AddLine("b1a3 e7e5 d2d3 f8a3 b2a3 d7d5 e2e3 c7c5 a1b1");

    // Sodium Attack: Chenoboskion Variation
    AddLine("b1a3 g7g6 g2g4");

    // Sodium Attack: Durkin Gambit
    AddLine("b1a3 e7e5 a3c4 b8c6 e2e4 f7f5");

    // 1. h3

    // Clemenz Opening
    AddLine("h2h3");

    // Clemenz Opening: Spike Lee Gambit
    AddLine("h2h3 h7h5 g2g4");

    // Creepy Crawly Formation: Classical Defense
    AddLine("h2h3 d7d5 a2a3 e7e5");

    // Global Opening
    AddLine("h2h3 e7e5 a2a3");

    // 1. Nh3

    // Amar Opening
    AddLine("g1h3");

    // Amar Opening: Paris Gambit
    AddLine("g1h3 d7d5 g2g3 e7e5 f2f4");

    // Amar Opening: Paris Gambit, Gent Gambit
    AddLine("g1h3 d7d5 g2g3 e7e5 f2f4 c8h3 f1h3 e5f4 e1g1 f4g3 h2g3");

    // 1. c3

    // Saragossa Opening
    AddLine("c2c3");
}

int main() {
    Chess::Init();

    AddAllOpenings();

    std::sort(s_BookEntries.begin(), s_BookEntries.end(),
        [](const BookEntry& a, const BookEntry& b) {
            if (a.Hash != b.Hash) return a.Hash < b.Hash;
            if (a.StartSquare != b.StartSquare) return a.StartSquare < b.StartSquare;
            else return a.TargetSquare < b.TargetSquare;
        }
    );

    auto last = std::unique(s_BookEntries.begin(), s_BookEntries.end(),
        [](const BookEntry& a, const BookEntry& b) {
            return (
                a.Hash == b.Hash &&
                a.StartSquare == b.StartSquare &&
                a.TargetSquare == b.TargetSquare
            );
        }
    );

    s_BookEntries.erase(last, s_BookEntries.end());

    const std::size_t numEntries = s_BookEntries.size();

    // entry 0 is metadata, not a move: Flag holds the longest line in plies.
    std::cout << "{0x0, 0, 0, " << s_MaxPly << "},\n";

    for (std::size_t i = 0; i < numEntries; ++i) {
        const auto& e = s_BookEntries[i];

        std::cout << "{0x" << std::hex << e.Hash << std::dec
            << ", " << +e.StartSquare
            << ", " << +e.TargetSquare
            << ", " << e.Flag << "},\n";
    }

    std::cerr << "Opening book generated successfully!" << std::endl;
    std::cerr << "Total entries: " << numEntries << std::endl;
    std::cerr << "Longest line: " << s_MaxPly << " plies" << std::endl;

    return 0;
}
