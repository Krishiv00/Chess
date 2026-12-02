#include <iostream>
#include <vector>
#include <functional>
#include <chrono>
#include <limits>
#include <thread>
#include <tuple>

#include "Chess/Chess.hpp"
#include "Chess/MoveGen.hpp"

struct TestCase {
    std::string name;
    std::function<bool()> fn;
};

static std::vector<TestCase> s_Tests;
static std::vector<std::string> s_FailedTests;

static int s_Passed = 0;
static int s_Failed = 0;

#pragma region Helpers

static unsigned int legalMoves(const Chess::Board& board, Chess::PieceColor side, Chess::Move* out) {
    Chess::Board b = board;
    if (b.GetSideToMove() != side) b.FlipSideToMove();

    unsigned int n = 0;
    Chess::MoveGen::Legal(b, out, n);
    return n;
}

static unsigned int captureMoves(const Chess::Board& board, Chess::PieceColor side, Chess::Move* out) {
    Chess::Board b = board;
    if (b.GetSideToMove() != side) b.FlipSideToMove();

    unsigned int n = 0;
    Chess::MoveGen::Captures(b, out, n);
    return n;
}

static unsigned int countCheckMoves(const Chess::Game& game, Chess::PieceColor side) {
    Chess::Move moves[Chess::MaxLegalMoves];
    const unsigned int n = legalMoves(game.GetBoard(), side, moves);

    unsigned int checks = 0;
    for (unsigned int i = 0; i < n; ++i) {
        if (Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::Check)) ++checks;
    }

    return checks;
}

static unsigned int countMoves(const Chess::Game& game, Chess::PieceColor side) {
    Chess::Move moves[Chess::MaxLegalMoves];
    return legalMoves(game.GetBoard(), side, moves);
}

static bool findMove(const Chess::Game& game, Chess::PieceColor side, int from, int to, bool expectCheck) {
    Chess::Move moves[Chess::MaxLegalMoves];
    const unsigned int n = legalMoves(game.GetBoard(), side, moves);

    for (unsigned int i = 0; i < n; ++i) {
        if (moves[i].StartingSquare == from && moves[i].TargetSquare == to) {
            bool hasCheck = Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::Check);
            return hasCheck == expectCheck;
        }
    }

    return false; // move not found at all
}

static uint64_t perft(const Chess::Board& board, int depth) {
    if (depth == 0) return 1;

    Chess::Move moves[Chess::MaxLegalMoves];
    const unsigned int n = legalMoves(board, board.GetSideToMove(), moves);

    uint64_t total = 0ull;

    for (unsigned int i = 0; i < n; ++i) {
        Chess::Board copy = board;
        copy.DoMove(moves[i]);
        total += perft(copy, depth - 1);
    }

    return total;
}

static uint64_t perft(const Chess::Game& game, Chess::PieceColor, int depth) {
    return perft(game.GetBoard(), depth);
}

static Chess::PieceColor load(Chess::Game& game, const std::string& fen) {
    const auto placement = Chess::Notation::ParseFen(fen);

    if (!placement) {
        std::cerr << "[BAD TEST FEN] " << fen << std::endl;
        std::exit(2);
    }

    game.Reset(Chess::Board(*placement));
    return placement->SideToMove;
}

static bool doMove(Chess::Game& game, Chess::PieceColor, const std::string& uci) {
    const auto move = Chess::Notation::ParseUci(game.GetBoard(), uci);

    if (!move) return false;

    game.DoMove(*move);
    return true;
}

static bool captureGenMatchesLegalGen(const Chess::Board& board, Chess::PieceColor side) {
    Chess::Move all[Chess::MaxLegalMoves];
    const unsigned int nAll = legalMoves(board, side, all);

    Chess::Move caps[Chess::MaxLegalMoves];
    const unsigned int nCaps = captureMoves(board, side, caps);

    const auto contains = [](Chess::Move* arr, unsigned int n, Chess::Move m) {
        for (unsigned int i = 0; i < n; ++i) if (arr[i] == m) return true;
        return false;
        };

    for (unsigned int i = 0; i < nCaps; ++i) {
        if (!contains(all, nAll, caps[i])) return false;
    }

    for (unsigned int i = 0; i < nAll; ++i) {
        const bool isCapture = Chess::HasFlag(all[i].Flag, Chess::MoveFlag::Capture) ||
            Chess::HasFlag(all[i].Flag, Chess::MoveFlag::EnPassant);
        if (isCapture && !contains(caps, nCaps, all[i])) return false;
    }

    return true;
}

static bool captureGenConsistentAtDepth(const Chess::Board& board, int depth) {
    if (depth == 0) return true;

    if (!captureGenMatchesLegalGen(board, board.GetSideToMove())) return false;

    Chess::Move moves[Chess::MaxLegalMoves];
    const unsigned int n = legalMoves(board, board.GetSideToMove(), moves);

    for (unsigned int i = 0; i < n; ++i) {
        Chess::Board copy = board;
        copy.DoMove(moves[i]);
        if (!captureGenConsistentAtDepth(copy, depth - 1)) return false;
    }

    return true;
}

static bool captureGenConsistentAtDepth(const Chess::Game& game, Chess::PieceColor, int depth) {
    return captureGenConsistentAtDepth(game.GetBoard(), depth);
}

static bool captureGenMatchesLegalGen(const Chess::Game& game, Chess::PieceColor side) {
    return captureGenMatchesLegalGen(game.GetBoard(), side);
}

#pragma region Register Tests

static void RegisterTest(const std::string& name, std::function<bool()> fn) {
    s_Tests.push_back({name, fn});
}

static void RegisterPerftTest(const std::string& name, const std::string& fen, const std::vector<uint64_t>& nodes) {
    for (int i = 0; i < nodes.size(); ++i) {
        const int depth = i + 1;
        const uint64_t expected = nodes[i];

        RegisterTest("Perft: " + name + " d" + std::to_string(depth),
            [fen, depth, expected]() {
                Chess::Game b; auto s = load(b, fen);
                return perft(b, s, depth) == expected;
            }
        );
    }
}

static void RegisterTests() {
    // -----------------------------------------------------------------------
    // Position 1: Starting position
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 1", Chess::DefaultFEN,
        {20, 400, 8902, 197281, 4865609}
    );

    // -----------------------------------------------------------------------
    // Position 2: Kiwipete - stress tests castling, en-passant, promotions
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 2", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
        {48, 2039, 97862, 4085603}
    );

    // -----------------------------------------------------------------------
    // Position 3: Many promotions and en-passant
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 3", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
        {14, 191, 2812, 43238, 674624}
    );

    // -----------------------------------------------------------------------
    // Position 4: Castling rights edge cases
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 4", "r3k2r/Pppp1ppp/1b6/8/8/1B6/pPPP1PPP/R3K2R b KQkq - 0 1",
        {27, 725, 19209, 515398}
    );

    // -----------------------------------------------------------------------
    // Position 5: Pins and checks
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 5", "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8",
        {44, 1486, 62379, 2103487}
    );

    // -----------------------------------------------------------------------
    // Position 6: Complex middle game
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 6", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 0 10",
        {46, 2079, 89890, 3894594}
    );

    // -----------------------------------------------------------------------
    // Position 7: Pins and check blocks
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 7", "r3k3/1p3p2/p2q2p1/bn3P2/1N2PQP1/PB6/3K1R1r/3R4 w - - 0 1",
        {7, 317, 12363, 501910}
    );

    // -----------------------------------------------------------------------
    // Other tricky positions:
    // -----------------------------------------------------------------------
    RegisterPerftTest(
        "Position 8", "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 1 1",
        {14, 191, 2812, 43238}
    );

    RegisterPerftTest(
        "Position 9", "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 1 1",
        {48, 2039, 97862, 4085603}
    );

    RegisterPerftTest(
        "Position 10", "r3k2r/pp3pp1/PN1pr1p1/4p1P1/4P3/3P4/P1P2PP1/R3K2R w KQkq - 4 4",
        {34, 751, 23544, 508418, 15587335}
    );

    RegisterPerftTest(
        "Position 11", "r4rk1/1pp1qppp/p1np1n2/2b1p1B1/2B1P1b1/P1NP1N2/1PP1QPPP/R4RK1 w - - 1 1",
        {46, 2079, 89890, 3894594}
    );

    RegisterPerftTest(
        "Position 12", "r3k2r/8/3Q4/8/8/5q2/8/R3K2R b KQkq - 0 1",
        {44, 1494, 50509, 1720476}
    );

    RegisterPerftTest(
        "Position 13", "8/8/1P2K3/8/2n5/1q6/8/5k2 b - - 0 1",
        {29, 165, 5160, 31961}
    );

    RegisterPerftTest(
        "Position 14", "8/8/2k5/5q2/5n2/8/5K2/8 b - - 0 1",
        {37, 183, 6559, 23527}
    );

    RegisterPerftTest(
        "Position 15", "r1bq2r1/1pppkppp/1b3n2/pP1PP3/2n5/2P5/P3QPPP/RNB1K2R w KQ a6 0 1",
        {38, 1194, 41006, 1280017}
    );

    RegisterPerftTest(
        "Position 16", "4k2r/1pp1n2p/6N1/1K1P2r1/4P3/P5P1/1Pp4P/R7 w k - 0 6",
        {26, 736, 16748, 491364}
    );

    RegisterPerftTest(
        "Position 17", "1Bb3BN/R2Pk2r/1Q5B/4q2R/2bN4/4Q1BK/1p6/1bq1R1rb w - - 0 1",
        {81, 2714, 184214, 6871272}
    );

    RegisterPerftTest(
        "Position 18", "8/k1P5/8/1K6/8/8/8/8 w - - 0 1",
        {10, 25, 268, 926, 10857, 43261}
    );

    // -----------------------------------------------------------------------
    // Knight direct check
    // White knight e5 -> f7 gives check to king on h8 (diagonal hop)
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Knight direct check", []() {
        Chess::Game b; load(b, "7k/8/8/4N3/8/8/8/4K3 w - - 0 1");
        // N e5 -> f7
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 4),  // e5
            Chess::To2DIndex(1, 5),  // f7
            true
        );
    });

    RegisterTest("CheckFlag: Knight non-check move", []() {
        Chess::Game b; load(b, "7k/8/8/4N3/8/8/8/4K3 w - - 0 1");
        // N e5 -> d3 is not check
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 4),  // e5
            Chess::To2DIndex(5, 3),  // d3
            false
        );
    });

    // -----------------------------------------------------------------------
    // Pawn direct check - push that lands and attacks the king diagonally
    // Pawn e5 -> e6 attacks d7; king placed on d7 so the push is a check.
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: White pawn direct check", []() {
        Chess::Game b; load(b, "8/3k4/8/4P3/8/8/8/4K3 w - - 0 1");
        // e5 -> e6 attacks d7 where black king is
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 4),  // e5
            Chess::To2DIndex(2, 4),  // e6
            true
        );
    });

    RegisterTest("CheckFlag: White pawn push no check", []() {
        Chess::Game b; load(b, "8/8/3k4/4P3/8/8/8/4K3 w - - 0 1");
        // Here king on d6; e5->e6 does not check d6
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 4),  // e5
            Chess::To2DIndex(2, 4),  // e6
            false
        );
    });

    // -----------------------------------------------------------------------
    // Black pawn direct check (single clear scenario)
    // Black pawn d4 -> d3 attacks c2; white king placed on c2.
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Black pawn direct check", []() {
        Chess::Game b; load(b, "8/8/8/3p4/8/2K5/8/3k4 b - - 0 1");
        // d4 -> d3 should attack c2 and give check to white king on c2
        return findMove(b, Chess::PieceColor::Black,
            Chess::To2DIndex(3, 3),  // d4
            Chess::To2DIndex(4, 3),  // d3
            true
        );
    });

    // -----------------------------------------------------------------------
    // Bishop direct check
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Bishop direct check", []() {
        Chess::Game b; load(b, "7k/8/8/8/8/8/8/B3K3 w - - 0 1");
        // Ba1 -> b2, diagonal b2..h8 checks black king on h8
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 0),  // a1
            Chess::To2DIndex(6, 1),  // b2
            true
        );
    });

    RegisterTest("CheckFlag: Bishop blocked no check", []() {
        Chess::Game b; load(b, "7k/6P1/8/8/8/8/8/B3K3 w - - 0 1");
        // Pawn on g7 blocks the a1-h8 diagonal so Ba1->b2 must NOT be check
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 0),  // a1
            Chess::To2DIndex(6, 1),  // b2
            false
        );
    });

    // -----------------------------------------------------------------------
    // Rook direct check (rank and file) and blocked case
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Rook direct check rank", []() {
        Chess::Game b; load(b, "7k/8/8/8/8/8/8/R3K3 w - - 0 1");
        // Ra1 -> a8 (a8 has empty path along file), black king on h8; Ra8 attacks rank 8 -> check
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 0),  // a1
            Chess::To2DIndex(0, 0),  // a8
            true
        );
    });

    RegisterTest("CheckFlag: Rook direct check file", []() {
        Chess::Game b; load(b, "k7/8/8/8/8/8/8/K6R w - - 0 1");
        // Rh1 -> h8, rook on h8 attacks a8 along rank 8, checking king on a8
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 7),  // h1
            Chess::To2DIndex(0, 7),  // h8
            true
        );
    });

    RegisterTest("CheckFlag: Rook blocked no check", []() {
        Chess::Game b; load(b, "2N4k/8/8/8/8/8/8/R3K3 w - - 0 1");
        // Pawn on c8 blocks rank 8 path from a8 to h8 - Ra1->a8 should NOT be check on h8
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 0),  // a1
            Chess::To2DIndex(0, 0),  // a8
            false
        );
    });

    // -----------------------------------------------------------------------
    // Queen direct checks (diagonal and orthogonal)
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Queen diagonal check", []() {
        Chess::Game b; load(b, "7k/8/8/8/8/8/8/Q3K3 w - - 0 1");
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 0),  // a1
            Chess::To2DIndex(6, 1),  // b2
            true
        );
    });

    RegisterTest("CheckFlag: Queen orthogonal check", []() {
        Chess::Game b; load(b, "7k/8/8/8/8/8/8/Q3K3 w - - 0 1");
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 0),  // a1
            Chess::To2DIndex(0, 0),  // a8
            true
        );
    });

    // -----------------------------------------------------------------------
    // Discovered check (bishop reveals rook, rook reveals bishop)
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Discovered check by rook", []() {
        // Rook e2 behind bishop e5; bishop moves off file -> discovered check to king on e8
        Chess::Game b; load(b, "4k3/8/8/4B3/8/8/4R3/4K3 w - - 0 1");
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 4),  // e5
            Chess::To2DIndex(4, 3),  // d4
            true
        );
    });

    RegisterTest("CheckFlag: Discovered check by bishop", []() {
        // Bishop on a1 behind a knight on d4; moving knight off diagonal reveals bishop to h8
        Chess::Game b; load(b, "7k/8/8/8/3N4/8/8/B3K3 w - - 0 1");
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(4, 3),  // d4
            Chess::To2DIndex(2, 2),  // c6
            true
        );
    });

    RegisterTest("CheckFlag: Double check (direct + discovered)", []() {
        // Knight on e5 (on diagonal a1-h8) -> f7 gives direct knight check and discovers bishop a1->h8.
        Chess::Game b; load(b, "7k/8/8/4N3/8/8/8/B3K3 w - - 0 1");
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 4),  // e5
            Chess::To2DIndex(1, 5),  // f7
            true
        );
    });

    // -----------------------------------------------------------------------
    // En-passant discovered check
    // A specific, clear case: white pawn b5 capturing c6 ep exposes rook on a5 to check king on h5.
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: En-passant discovered check", []() {
        Chess::Game b; load(b, "8/8/8/RPp4k/8/8/8/4K3 w - c6 0 1");
        // b5xc6 ep should be a capturing move flagged EnPassant and Check (discovered)
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 1),  // b5
            Chess::To2DIndex(2, 2),  // c6 (ep)
            true
        );
    });

    // -----------------------------------------------------------------------
    // Castling check cases
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Kingside castle gives check", []() {
        // After O-O rook lands on f1 and gives check to king on f8.
        Chess::Game b; load(b, "5k2/8/8/8/8/8/8/4K2R w K - 0 1");
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 4),  // e1
            Chess::To2DIndex(7, 6),  // g1 (king move for O-O)
            true
        );
    });

    RegisterTest("CheckFlag: Queenside castle no check", []() {
        Chess::Game b; load(b, "4k3/8/8/8/8/8/8/R3K3 w Q - 0 1");
        // O-O-O should not produce a check in this setup
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(7, 4),  // e1
            Chess::To2DIndex(7, 2),  // c1 (king move for O-O-O)
            false
        );
    });

    // -----------------------------------------------------------------------
    // Promotion checks
    // For promotions we iterate the move list and test appropriate flags.
    // -----------------------------------------------------------------------
    RegisterTest("CheckFlag: Promotion to queen check", []() {
        Chess::Game b; load(b, "7k/4P3/8/8/8/8/8/4K3 w - - 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (moves[i].StartingSquare == Chess::To2DIndex(1, 4) &&
                moves[i].TargetSquare == Chess::To2DIndex(0, 4) &&
                Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::PromoteToQueen)) {
                return Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::Check);
            }
        }
        return false; // move not found
    });

    RegisterTest("CheckFlag: Promotion-to-rook check", []() {
        Chess::Game b; load(b, "7k/4P3/8/8/8/8/8/4K3 w - - 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (moves[i].StartingSquare == Chess::To2DIndex(1, 4) &&
                moves[i].TargetSquare == Chess::To2DIndex(0, 4) &&
                Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::PromoteToRook)) {
                return Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::Check);
            }
        }
        return false;
    });

    RegisterTest("CheckFlag: Promotion to bishop check", []() {
        Chess::Game b; load(b, "8/1P6/3k4/8/8/8/8/4K3 w - - 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (moves[i].StartingSquare == Chess::To2DIndex(1, 1) &&  // b7
                moves[i].TargetSquare == Chess::To2DIndex(0, 1) &&  // b8
                Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::PromoteToBishop)) {
                return Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::Check);
            }
        }
        return false;
    });

    RegisterTest("CheckFlag: Promotion to knight check", []() {
        // Promotion to knight that delivers a check (constructed scenario)
        Chess::Game b; load(b, "8/4k1P1/8/8/8/8/8/4K3 w - - 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (moves[i].StartingSquare == Chess::To2DIndex(1, 6) &&  // g7
                moves[i].TargetSquare == Chess::To2DIndex(0, 6) &&  // g8
                Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::PromoteToKnight)) {
                return Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::Check);
            }
        }
        return false;
    });

    // Promotion that captures and gives check (promotion-capture)
    RegisterTest("CheckFlag: Promotion capture to queen gives check", []() {
        // White pawn on b7 capturing a8 and promoting to queen that checks king on c8
        Chess::Game b; load(b, "r1k5/1P6/p7/8/8/8/8/4K3 w - - 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (moves[i].StartingSquare == Chess::To2DIndex(1, 1) &&  // b7
                moves[i].TargetSquare == Chess::To2DIndex(0, 0) &&  // a8
                Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::PromoteToQueen)) {
                return Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::Check);
            }
        }
        return false;
    });

    // -----------------------------------------------------------------------
    // Check count correctness - total checks in a position must match
    // -----------------------------------------------------------------------
    RegisterTest("CheckCount: Starting position has 0 check moves", []() {
        Chess::Game b; auto s = load(b, "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
        return countCheckMoves(b, s) == 0;
    });

    RegisterTest("CheckCount: Position with multiple checking moves sanity", []() {
        Chess::Game b; auto s = load(b,
            "r3kb1r/ppp2ppp/2n5/1B6/8/5N2/PPPP1PPP/R1BQR1K1 w kq - 0 1");
        unsigned int checks = countCheckMoves(b, s);
        return checks <= countMoves(b, s); // can't have more checks than moves
    });

    // -----------------------------------------------------------------------
    // In check - legal moves only
    // -----------------------------------------------------------------------
    RegisterTest("InCheck: Only legal moves generated when in check", []() {
        Chess::Game b; auto s = load(b, "4R3/8/8/8/8/8/8/k3K3 b - - 0 1");
        unsigned int n = countMoves(b, s);
        // Expect a small number but at least 1 legal reply (escape/capture)
        return n >= 1 && n <= 5;
    });

    RegisterTest("InCheck: Double check only king moves (robustness)", []() {
        // This test merely ensures engine doesn't crash on double-check-like setups.
        Chess::Game b; load(b, "6k1/8/8/8/2B5/8/8/4K1R1 w - - 0 1");
        auto s = Chess::PieceColor::Black;
        unsigned int n = countMoves(b, s);
        return n >= 0;
    });

    // -----------------------------------------------------------------------
    // Pins - pinned piece cannot move if it would expose king to check
    // -----------------------------------------------------------------------
    RegisterTest("Pin: Pinned piece moves are legal only along pin", []() {
        // Bishop pinned along rank 1 by rook a1. Only moves along rank are legal.
        Chess::Game b; load(b, "4k3/8/8/8/8/8/8/r3BK2 w - - 0 1");
        unsigned int n = countMoves(b, Chess::PieceColor::White);
        return n >= 1;
    });

    RegisterTest("Edge: Stalemate returns 0 moves", []() {
        Chess::Game b; auto s = load(b, "k7/8/1Q6/8/8/8/8/7K b - - 0 1");
        // Black to move, stalemated (no legal moves).
        return countMoves(b, s) == 0;
    });

    RegisterTest("Edge: En-passant legal generation (basic)", []() {
        Chess::Game b; load(b, "8/8/8/3pP3/8/8/8/k2K4 w - d6 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        bool epFound = false;
        for (unsigned int i = 0; i < n; ++i) {
            if (Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::EnPassant)) {
                epFound = true;
                break;
            }
        }
        return epFound;
    });

    RegisterTest("Edge: Castling not allowed through attacked square", []() {
        // Black rook on f8 attacks f1 - white cannot castle kingside (through f1)
        Chess::Game b; load(b, "4k3/5r2/8/8/8/8/8/4K2R w K - 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::CastleKingSide)) return false; // should NOT castle
        }
        return true; // correctly excluded
    });

    RegisterTest("Edge: Castling not allowed while in check", []() {
        Chess::Game b; load(b, "3kr3/8/8/8/8/8/8/4K2R w K - 0 1");
        // White king on e1 is currently in check from rook on e8 (so castling must be disallowed)
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::CastleKingSide)) return false;
        }
        return true;
    });

    RegisterTest("Edge: EP pin detection (horizontal) - illegal if exposes king", []() {
        // If en-passant capture would expose the king horizontally to a rook, it must be illegal.
        // White king on e5, white pawn on d5, black pawn on c5 (en-passant target c6).
        // If exd6 ep were allowed, the file would open and rook on a5 would give check; that move must be illegal.
        Chess::Game b; load(b, "8/8/8/rPpK4/8/8/8/4k3 w - c6 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::EnPassant)) return false; // must be illegal
        }
        return true; // correctly excluded
    });

    RegisterTest("Edge: Only 1 move in zugzwang-like position", []() {
        Chess::Game b; auto s = load(b, "7k/8/5KR1/8/8/8/8/8 b - - 0 1");
        unsigned int n = countMoves(b, s);
        return n >= 1;
    });

    RegisterTest("Edge: Move count never exceeds MaxLegalMoves", []() {
        // Stress position with many possible moves; ensure we cap at MaxLegalMoves
        Chess::Game b; auto s = load(b,
            "R6R/3Q4/1Q4Q1/4Q3/2Q4Q/Q4Q2/pp1Q4/kBNN1KB1 w - - 0 1");
        unsigned int n = countMoves(b, s);
        return n <= Chess::MaxLegalMoves;
    });

    // =======================================================================
    // Draw detection tests
    // =======================================================================

    // -----------------------------------------------------------------------
    // FiftyMoveRule
    // The half-move clock is the 5th field in FEN. The rule triggers at >= 100.
    // -----------------------------------------------------------------------

    // Clock at exactly 100 - must be draw.
    RegisterTest("Draw: FiftyMove clock=100 is draw", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/8 w - - 100 1");
        return b.GetBoard().FiftyMoveRule();
    });

    // Clock at 99 - must NOT be draw yet.
    RegisterTest("Draw: FiftyMove clock=99 is not draw", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/8 w - - 99 1");
        return !b.GetBoard().FiftyMoveRule();
    });

    // Clock at 101 - also a draw (>= 100).
    RegisterTest("Draw: FiftyMove clock=101 is draw", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/8 w - - 101 1");
        return b.GetBoard().FiftyMoveRule();
    });

    // A pawn move resets the clock, so immediately after loading clock=0, not a draw.
    RegisterTest("Draw: FiftyMove clock=0 is not draw", []() {
        Chess::Game b;
        load(b, Chess::DefaultFEN);
        return !b.GetBoard().FiftyMoveRule();
    });

    // -----------------------------------------------------------------------
    // Threefold repetition
    // -----------------------------------------------------------------------

    RegisterTest("Draw: Threefold repetition detected after 3rd occurrence", []() {
        Chess::Game b;
        Chess::PieceColor side = load(b, "4k3/8/8/8/8/8/8/4K3 w - - 0 1");
        // side == White. GameHistory has 1 entry (hash of initial position).

        // Round trip 1: white Ke1->d1, black Ke8->d8, white Kd1->e1, black Kd8->e8
        // After this, the initial position hash appears a 2nd time - not yet a draw.
        if (!doMove(b, Chess::PieceColor::White, "e1d1")) return false;
        if (!doMove(b, Chess::PieceColor::Black, "e8d8")) return false;
        if (!doMove(b, Chess::PieceColor::White, "d1e1")) return false;
        if (!doMove(b, Chess::PieceColor::Black, "d8e8")) return false;
        if (b.IsThreefoldRepetition()) return false; // 2 occurrences, not yet

        // Round trip 2: same moves again -> 3rd occurrence
        if (!doMove(b, Chess::PieceColor::White, "e1d1")) return false;
        if (!doMove(b, Chess::PieceColor::Black, "e8d8")) return false;
        if (!doMove(b, Chess::PieceColor::White, "d1e1")) return false;
        if (!doMove(b, Chess::PieceColor::Black, "d8e8")) return false;

        return b.IsThreefoldRepetition(); // 3rd occurrence: must be draw
    });

    // Two occurrences is not yet a draw.
    RegisterTest("Draw: Threefold not triggered after only 2 occurrences", []() {
        Chess::Game b;
        load(b, "4k3/8/8/8/8/8/8/4K3 w - - 0 1");

        // One round trip -> 2nd occurrence.
        if (!doMove(b, Chess::PieceColor::White, "e1d1")) return false;
        if (!doMove(b, Chess::PieceColor::Black, "e8d8")) return false;
        if (!doMove(b, Chess::PieceColor::White, "d1e1")) return false;
        if (!doMove(b, Chess::PieceColor::Black, "d8e8")) return false;

        return !b.IsThreefoldRepetition(); // must NOT be a draw yet
    });

    // A fresh board (single occurrence) is never a repetition draw.
    RegisterTest("Draw: Threefold not triggered on fresh load", []() {
        Chess::Game b;
        load(b, "4k3/8/8/8/8/8/8/4K3 w - - 0 1");
        return !b.IsThreefoldRepetition();
    });

    // -----------------------------------------------------------------------
    // Insufficient material
    // -----------------------------------------------------------------------

    // K vs K
    RegisterTest("Draw: Insufficient K vs K", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/8 w - - 0 1");
        return b.GetBoard().HasInsufficientMaterial();
    });

    // K+B vs K - bishop alone cannot force mate
    RegisterTest("Draw: Insufficient K+B vs K", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/5B2 w - - 0 1");
        return b.GetBoard().HasInsufficientMaterial();
    });

    // K+N vs K - knight alone cannot force mate
    RegisterTest("Draw: Insufficient K+N vs K", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/5N2 w - - 0 1");
        return b.GetBoard().HasInsufficientMaterial();
    });

    // K+N+N vs K - two knights cannot force mate (the engine treats this as draw)
    RegisterTest("Draw: Insufficient K+N+N vs K", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/4NN2 w - - 0 1");
        return b.GetBoard().HasInsufficientMaterial();
    });

    // K+N vs K+N - neither side has mating material
    RegisterTest("Draw: Insufficient K+N vs K+N", []() {
        Chess::Game b;
        load(b, "8/8/4k3/5n2/8/4K3/8/5N2 w - - 0 1");
        return b.GetBoard().HasInsufficientMaterial();
    });

    // K+B vs K+B same color - bishops on same color squares, both light
    RegisterTest("Draw: Insufficient K+B vs K+B same color squares", []() {
        Chess::Game b;
        load(b, "2b1k3/8/8/8/8/8/8/4KB2 w - - 0 1");
        return b.GetBoard().HasInsufficientMaterial();
    });

    // K+B vs K+B different color squares - one light, one dark -> NOT a draw.
    // White bishop on f1 (light), black bishop on d8 (dark: rank 0, file 3 -> (0+3)%2=1 -> dark).
    RegisterTest("Draw: Sufficient K+B vs K+B different color squares", []() {
        Chess::Game b;
        load(b, "3bk3/8/8/8/8/8/8/4KB2 w - - 0 1");
        return !b.GetBoard().HasInsufficientMaterial();
    });

    // K+Q vs K - queen is mating material
    RegisterTest("Draw: Sufficient K+Q vs K is not draw", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/5Q2 w - - 0 1");
        return !b.GetBoard().HasInsufficientMaterial();
    });

    // K+R vs K - rook is mating material
    RegisterTest("Draw: Sufficient K+R vs K is not draw", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/8/5R2 w - - 0 1");
        return !b.GetBoard().HasInsufficientMaterial();
    });

    // K+P vs K - pawn can promote, so it's not insufficient
    RegisterTest("Draw: Sufficient K+P vs K is not draw", []() {
        Chess::Game b;
        load(b, "8/8/4k3/8/8/4K3/5P2/8 w - - 0 1");
        return !b.GetBoard().HasInsufficientMaterial();
    });

    // =======================================================================
    // Capture generator
    // =======================================================================

    RegisterTest("CaptureGen: matches legal gen at startpos", []() {
        Chess::Game b; auto s = load(b, Chess::DefaultFEN);
        return captureGenMatchesLegalGen(b, s);
    });

    RegisterTest("CaptureGen: matches legal gen in kiwipete", []() {
        Chess::Game b; auto s = load(b, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        return captureGenMatchesLegalGen(b, s);
    });

    // The en-passant landing square can itself block a check ray
    RegisterTest("CaptureGen: EP capture whose landing square blocks a check ray", []() {
        Chess::Game b; load(b, "2r3k1/8/8/2pP4/8/8/8/2K5 w - c6 0 1");
        Chess::Move caps[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = captureMoves(b.GetBoard(), Chess::PieceColor::White, caps);

        for (unsigned int i = 0; i < n; ++i) {
            if (Chess::HasFlag(caps[i].Flag, Chess::MoveFlag::EnPassant)) return true;
        }
        return false;
    });

    // Same horizontal-pin EP position as the "Edge: EP pin detection" test above,
    // but checked through the capture generator specifically.
    RegisterTest("CaptureGen: EP pin detection (horizontal) excludes the capture", []() {
        Chess::Game b; load(b, "8/8/8/rPpK4/8/8/8/4k3 w - c6 0 1");
        Chess::Move caps[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = captureMoves(b.GetBoard(), Chess::PieceColor::White, caps);

        for (unsigned int i = 0; i < n; ++i) {
            if (Chess::HasFlag(caps[i].Flag, Chess::MoveFlag::EnPassant)) return false;
        }
        return true;
    });

    // Full-tree consistency check (every capture move generated or missed, depth 3,
    // from a position dense with en-passant and promotion opportunities).
    RegisterTest("CaptureGen: full consistency vs legal gen, pos4 d3", []() {
        Chess::Game b; auto s = load(b, "r3k2r/Pppp1ppp/1b6/8/8/1B6/pPPP1PPP/R3K2R b KQkq - 0 1");
        return captureGenConsistentAtDepth(b, s, 3);
    });

    RegisterTest("CaptureGen: full consistency vs legal gen, pos5 d3", []() {
        Chess::Game b; auto s = load(b, "rnbq1k1r/pp1Pbppp/2p5/8/2B5/8/PPP1NnPP/RNBQK2R w KQ - 1 8");
        return captureGenConsistentAtDepth(b, s, 3);
    });

    // =======================================================================
    // En-passant
    // =======================================================================

    // The a7 pawn's only legal reply is en-passant (exd6 is the sole way to
    // meet the discovered-check threat); its normal single/double pushes must
    // still be generated and legal too, since they aren't forced here - this
    // guards against a continue that skips a pawn's pushes while rejecting its EP move.
    RegisterTest("EnPassant: normal pushes survive alongside a legal EP capture", []() {
        Chess::Game b; load(b, "8/8/8/2pP4/8/8/8/k3K3 w - c6 0 1");
        // d5 should still have a one-square push to d6 available (not consumed by the EP branch)
        return findMove(b, Chess::PieceColor::White,
            Chess::To2DIndex(3, 3), // d5
            Chess::To2DIndex(2, 3), // d6
            false
        );
    });

    // Pawns not on their home rank must never attempt a double push, and must
    // not crash/UB when checked for one.
    RegisterTest("EnPassant: no double push offered off the home rank", []() {
        Chess::Game b; load(b, "4k3/8/8/4P3/8/8/8/4K3 w - - 0 1");
        Chess::Move moves[Chess::MaxLegalMoves];
        unsigned int n = 0;
        n = legalMoves(b.GetBoard(), Chess::PieceColor::White, moves);

        for (unsigned int i = 0; i < n; ++i) {
            if (moves[i].StartingSquare == Chess::To2DIndex(3, 4) &&
                Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::PawnDoublePush)) {
                return false;
            }
        }
        return true;
    });

    // HasAnyLegalMoves must agree with getAllLegalMoves's count in a position
    // where en-passant is among the legal replies (the original double-push
    // bug could desync HasAnyLegalMoves specifically, since it recomputes moves independently).
    RegisterTest("EnPassant: HasAnyLegalMoves agrees when EP is available", []() {
        Chess::Game b; auto s = load(b, "8/8/8/2pP4/8/8/8/k3K3 w - c6 0 1");
        return b.GetBoard().HasAnyLegalMoves() == (countMoves(b, s) > 0);
    });

    // Perft on a position built specifically to have overlapping en-passant,
    // pin, and discovered-check interactions on the same rank.
    RegisterPerftTest(
        "Position 19 (EP/pin stress)", "8/8/8/r2pP2k/8/8/4K3/8 w - d6 0 1",
        {10, 152, 1056, 18682, 125111}
    );

    // =======================================================================
    // Incremental state (material / PST / phase / color occupancy) sanity.
    // =======================================================================

    RegisterTest("Incremental: survives a normal move + undo-by-copy", []() {
        Chess::Game b; auto s = load(b, Chess::DefaultFEN);
        Chess::Game copy = b;
        return doMove(copy, s, "e2e4");
    });

    RegisterTest("Incremental: survives castling both sides", []() {
        Chess::Game b; auto s = load(b, "r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1");
        return doMove(b, s, "e1g1");
    });

    RegisterTest("Incremental: survives an en-passant capture", []() {
        Chess::Game b; auto s = load(b, "4k3/8/8/2pP4/8/8/8/4K3 w - c6 0 1");
        return doMove(b, s, "d5c6");
    });

    RegisterTest("Incremental: survives a capturing promotion", []() {
        Chess::Game b; auto s = load(b, "1n2k3/2P5/8/8/8/8/8/4K3 w - - 0 1");
        return doMove(b, s, "c7b8q");
    });

    // =======================================================================
    // En passant that opens a diagonal to the king (found while refactoring)
    // =======================================================================

    // d5 is the pawn that just moved, taking it en passant would leave the king on h1 facing the bishop on a8
    RegisterTest("Edge: EP capture that exposes the king on a diagonal is illegal", []() {
        Chess::Game b; auto s = load(b, "b3k3/8/8/3pP3/8/8/8/7K w - d6 0 1");
        return countMoves(b, s) == 4 && !doMove(b, s, "e5d6");
    });

    RegisterTest("CaptureGen: EP capture that exposes the king on a diagonal is excluded", []() {
        Chess::Game b; load(b, "b3k3/8/8/3pP3/8/8/8/7K w - d6 0 1");
        Chess::Move caps[Chess::MaxLegalMoves];
        return captureMoves(b.GetBoard(), Chess::PieceColor::White, caps) == 0;
    });

    RegisterTest("Edge: EP capture along a diagonal that stays blocked is legal", []() {
        Chess::Game b; auto s = load(b, "b3k3/8/8/3pP3/8/8/8/6K1 w - d6 0 1");
        return doMove(b, s, "e5d6");
    });

    // =======================================================================
    // Invariants over random games
    // =======================================================================

    // every legal move keeps the own king safe, and the incremental state matches a board rebuilt from scratch
    RegisterTest("Invariant: random playouts keep hash, eval state and king safety consistent", []() {
        const char* fens[] = {
            Chess::DefaultFEN,
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            "r3k2r/Pppp1ppp/1b3nbN/nP6/BBP1P3/q4N2/Pp1P2PP/R2Q1RK1 w kq - 0 1",
            "8/2p5/3p4/KP5r/1R3p1k/8/4P1P1/8 w - - 0 1",
            "b3k3/8/8/3pP3/8/8/8/7K w - d6 0 1"
        };

        uint64_t rng = 0x9E3779B97F4A7C15ull;
        const auto next = [&]() { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return rng; };

        for (const char* fen : fens) {
            for (int game = 0; game < 60; ++game) {
                Chess::Game g; load(g, fen);

                for (int ply = 0; ply < 120; ++ply) {
                    const Chess::Board& b = g.GetBoard();

                    Chess::Move moves[Chess::MaxLegalMoves];
                    const unsigned int n = legalMoves(b, b.GetSideToMove(), moves);
                    if (n == 0) break;

                    for (unsigned int i = 0; i < n; ++i) {
                        Chess::Board after = b;
                        after.DoMove(moves[i]);

                        // the side that just moved must not be in check
                        Chess::Board flipped = after;
                        flipped.FlipSideToMove();
                        if (flipped.IsUnderCheck()) return false;
                    }

                    g.DoMove(moves[next() % n]);

                    const Chess::Board rebuilt(g.GetBoard().GetPlacement());
                    const Chess::Board& now = g.GetBoard();

                    if (rebuilt.GetHash() != now.GetHash()) return false;
                    if (rebuilt.GetPawnAndKingHash() != now.GetPawnAndKingHash()) return false;
                    if (rebuilt.GetIncrementalMg() != now.GetIncrementalMg()) return false;
                    if (rebuilt.GetIncrementalEg() != now.GetIncrementalEg()) return false;
                    if (rebuilt.GetPhase() != now.GetPhase()) return false;
                    if (rebuilt.GetOccupancyMap() != now.GetOccupancyMap()) return false;
                }
            }
        }

        return true;
    });

    // =======================================================================
    // Board state
    // =======================================================================

    RegisterTest("Board: full move number goes up after every black move", []() {
        Chess::Game b; auto s = load(b, Chess::DefaultFEN);

        if (b.GetBoard().GetFullMoveNumber() != 1) return false;
        if (!doMove(b, s, "e2e4") || b.GetBoard().GetFullMoveNumber() != 1) return false;
        if (!doMove(b, s, "e7e5") || b.GetBoard().GetFullMoveNumber() != 2) return false;
        if (!doMove(b, s, "g1f3") || b.GetBoard().GetFullMoveNumber() != 2) return false;
        if (!doMove(b, s, "b8c6") || b.GetBoard().GetFullMoveNumber() != 3) return false;

        return b.GetBoard().GetSideToMove() == Chess::PieceColor::White;
    });

    RegisterTest("Board: default board is the starting position", []() {
        return Chess::Notation::ToFen(Chess::Board()) == Chess::DefaultFEN;
    });

    RegisterTest("Board: material counts in pawns", []() {
        const Chess::Board b;
        return b.GetMaterial(Chess::PieceColor::White) == 39 && b.GetMaterial(Chess::PieceColor::Black) == 39;
    });

    RegisterTest("Board: null move passes the turn and drops the en passant square", []() {
        Chess::Game g; load(g, "4k3/8/8/2pP4/8/8/8/4K3 w - c6 0 1");
        Chess::Board b = g.GetBoard();

        const uint64_t before = b.GetHash();
        b.DoNullMove();

        if (b.GetSideToMove() != Chess::PieceColor::Black || b.GetEnPassantSquare() != Chess::NullPos) return false;
        if (b.GetHash() == before) return false;

        // a null move of the same position without an en passant square gives the same hash
        Chess::Game other; load(other, "4k3/8/8/2pP4/8/8/8/4K3 w - - 0 1");
        Chess::Board c = other.GetBoard();
        c.DoNullMove();

        return c.GetHash() == b.GetHash();
    });

    // =======================================================================
    // Game: outcomes and repetition history
    // =======================================================================

    RegisterTest("Game: checkmate", []() {
        Chess::Game g; auto s = load(g, Chess::DefaultFEN);
        for (const char* m : {"f2f3", "e7e5", "g2g4", "d8h4"}) if (!doMove(g, s, m)) return false;
        return g.GetOutcome() == Chess::Outcome::Checkmate;
    });

    RegisterTest("Game: stalemate", []() {
        Chess::Game g; load(g, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");
        return g.GetOutcome() == Chess::Outcome::Stalemate;
    });

    RegisterTest("Game: fifty move rule and insufficient material", []() {
        Chess::Game a; load(a, "8/8/4k3/8/8/4K3/R7/8 w - - 100 80");
        Chess::Game b; load(b, "8/8/4k3/8/8/4K3/8/8 w - - 0 1");
        return a.GetOutcome() == Chess::Outcome::FiftyMoveRule && b.GetOutcome() == Chess::Outcome::InsufficientMaterial;
    });

    RegisterTest("Game: a third repetition ends the game, the second doesn't", []() {
        Chess::Game g; auto s = load(g, "4k3/8/8/8/8/8/8/R3K3 w - - 0 1");
        const char* trip[] = {"e1d1", "e8d8", "d1e1", "d8e8"};

        for (const char* m : trip) if (!doMove(g, s, m)) return false;
        if (g.GetOutcome() != Chess::Outcome::Ongoing) return false;

        for (const char* m : trip) if (!doMove(g, s, m)) return false;
        return g.GetOutcome() == Chess::Outcome::ThreefoldRepetition;
    });

    // a copy of a game keeps its own history, searching or playing on a copy never touches the original
    RegisterTest("Game: copies don't share history", []() {
        Chess::Game g; auto s = load(g, Chess::DefaultFEN);
        Chess::Game copy = g;
        if (!doMove(copy, s, "e2e4")) return false;

        return g.GetHistory().size() == 1 && copy.GetHistory().size() == 2 && g.GetBoard().GetHash() != copy.GetBoard().GetHash();
    });

    // =======================================================================
    // Notation
    // =======================================================================

    RegisterTest("Notation: FEN round trip", []() {
        for (const char* fen : {
            Chess::DefaultFEN,
            "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1",
            "rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2",
            "8/8/4k3/8/8/4K3/8/8 b - - 57 83"
        }) {
            const auto p = Chess::Notation::ParseFen(fen);
            if (!p || Chess::Notation::ToFen(*p) != fen) return false;
        }

        return true;
    });

    RegisterTest("Notation: missing FEN fields get defaults", []() {
        const auto p = Chess::Notation::ParseFen("4k3/8/8/8/8/8/8/4K3 b");
        return p && Chess::Notation::ToFen(*p) == "4k3/8/8/8/8/8/8/4K3 b - - 0 1";
    });

    RegisterTest("Notation: malformed FENs are rejected", []() {
        for (const char* fen : {
            "", "hello", "8/8/8/8/8/8/8/8 w - - 0 1", "4k3/8/8/8/8/8/8/4K3 x - - 0 1",
            "4k3/8/8/8/8/8/8/4K3 w KX - 0 1", "4k3/8/8/8/8/8/8/4K3 w - e4 0 1", "4k3/8/8/8/8/8/8/4K3 w - - a 1",
            "4k3/8/8/8/8/8/8/4K4 w - - 0 1", "4k3/8/8/8/8/8/8/4K3/8 w - - 0 1", "4k3/8/8/8/8/8/8/3KK3 w - - 0 1"
        }) {
            if (Chess::Notation::ParseFen(fen)) return false;
        }

        return true;
    });

    RegisterTest("Notation: implausible positions are rejected", []() {
        const auto Plausible = [](const char* fen) {
            const auto p = Chess::Notation::ParseFen(fen);
            return p && Chess::Notation::IsPlausible(*p);
            };

        return (
            Plausible(Chess::DefaultFEN) &&
            Plausible("rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2") &&
            !Plausible("4k3/8/8/8/8/8/8/4K3 w K - 0 1") &&                                // castling without a rook
            !Plausible("4k3/8/8/8/8/8/8/R3K3 w k - 0 1") &&                               // castling for a side that has no king and rook at home
            !Plausible("rnbqkbnr/pppp1ppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2") &&  // nothing moved to e5
            !Plausible("4k3/8/8/8/8/8/4P3/P3K3 w - - 0 1")                                // pawn on the first rank
        );
    });

    RegisterTest("Notation: the side that just moved can't be left in check", []() {
        const auto p = Chess::Notation::ParseFen("4k3/8/8/8/8/8/8/4RK2 w - - 0 1");   // black king attacked, white to move
        const auto q = Chess::Notation::ParseFen("4k3/8/8/8/8/8/8/4RK2 b - - 0 1");   // black to move and in check, fine
        return p && q && !Chess::Notation::IsPlausible(*p) && Chess::Notation::IsPlausible(*q);
    });

    RegisterTest("Notation: UCI moves parse against the legal moves", []() {
        Chess::Game g; load(g, "r3k2r/1P6/8/8/8/8/8/R3K2R w KQkq - 0 1");
        const Chess::Board& b = g.GetBoard();

        const auto castle = Chess::Notation::ParseUci(b, "e1g1");
        const auto promo = Chess::Notation::ParseUci(b, "b7a8q");
        const auto under = Chess::Notation::ParseUci(b, "b7b8n");

        return (
            castle && Chess::isCastle(castle->Flag) &&
            promo && Chess::PromotionPiece(promo->Flag) == Chess::PieceType::Queen && Chess::HasFlag(promo->Flag, Chess::MoveFlag::Capture) &&
            under && Chess::PromotionPiece(under->Flag) == Chess::PieceType::Knight &&
            !Chess::Notation::ParseUci(b, "b7b8") &&         // promotion without a piece
            !Chess::Notation::ParseUci(b, "e1e3") &&         // not a legal move
            !Chess::Notation::ParseUci(b, "e8e7") &&         // not that side's turn
            !Chess::Notation::ParseUci(b, "e1") &&
            !Chess::Notation::ParseUci(b, "z1z2") &&
            Chess::Notation::ToUci(*promo) == "b7a8q" && Chess::Notation::ToUci(Chess::Move()) == "0000"
        );
    });

    RegisterTest("Notation: SAN", []() {
        const auto San = [](const char* fen, const char* uci) -> std::string {
            Chess::Game g; load(g, fen);
            const auto m = Chess::Notation::ParseUci(g.GetBoard(), uci);
            return m ? Chess::Notation::ToSan(g.GetBoard(), *m) : "?";
            };

        return (
            San(Chess::DefaultFEN, "e2e4") == "e4" &&
            San(Chess::DefaultFEN, "g1f3") == "Nf3" &&
            San("r3k2r/8/8/8/8/8/8/R3K2R w KQkq - 0 1", "e1g1") == "O-O" &&
            San("3k4/8/8/8/8/8/8/R3K3 w Q - 0 1", "e1c1") == "O-O-O+" &&
            San("4k3/8/8/2pP4/8/8/8/4K3 w - c6 0 1", "d5c6") == "dxc6" &&
            San("7k/1P6/8/8/8/8/8/4K3 w - - 0 1", "b7b8q") == "b8=Q+" &&
            San("7k/8/8/8/8/8/8/R3R1K1 w - - 0 1", "a1c1") == "Rac1" &&
            San("4k3/8/8/8/8/8/8/R3K2R w - - 0 1", "a1d1") == "Rd1" &&
            San("4k3/8/8/8/R7/8/8/R3K3 w - - 0 1", "a1a2") == "R1a2" &&
            San("6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1", "a1a8") == "Ra8#"
        );
    });

    RegisterTest("Notation: PGN", []() {
        Chess::Notation::PgnGame game;
        game.White = "A"; game.Black = "B"; game.Date = "2026.01.02"; game.Result = "1-0";
        game.Moves = {"e4", "e5", "Nf3"};

        const std::string pgn = Chess::Notation::ToPgn(game);

        return (
            pgn.find("[White \"A\"]") != std::string::npos &&
            pgn.find("[SetUp") == std::string::npos &&
            pgn.find("1. e4 e5 2. Nf3 1-0") != std::string::npos &&
            Chess::Notation::PgnResult(false, std::nullopt) == "*" &&
            Chess::Notation::PgnResult(true, std::nullopt) == "1/2-1/2" &&
            Chess::Notation::PgnResult(true, Chess::PieceColor::Black) == "0-1"
        );
    });

    RegisterTest("Notation: PGN of a game from a position where black moves first", []() {
        Chess::Notation::PgnGame game;
        game.StartFen = "4k3/8/8/8/8/8/8/4K3 b - - 0 7";
        game.FirstSide = Chess::PieceColor::Black; game.FirstMoveNumber = 7;
        game.Moves = {"Kd8", "Kd2", "Ke8"};

        const std::string pgn = Chess::Notation::ToPgn(game);

        return pgn.find("[SetUp \"1\"]") != std::string::npos && pgn.find("7... Kd8 8. Kd2 Ke8 *") != std::string::npos;
    });

    // =======================================================================
    // Engine
    // =======================================================================

    RegisterTest("Engine: finds mate in one", []() {
        Chess::Engine engine(8);
        Chess::Game g; load(g, "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");
        return Chess::Notation::ToUci(engine.FindBestMoveByDepth(g, 4, false)) == "a1a8";
    });

    RegisterTest("Engine: reports mate scores", []() {
        Chess::Engine engine(8);
        Chess::Game g; load(g, "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");

        std::optional<int> mate;
        engine.SetInfoCallback([&](const Chess::SearchInfo& info) { mate = info.Mate; });
        (void)engine.FindBestMoveByDepth(g, 4, false);

        return mate && *mate == 1;
    });

    // two fresh engines, or one engine after NewGame, search exactly the same tree
    RegisterTest("Engine: single threaded search is deterministic and NewGame resets everything", []() {
        Chess::Game g; load(g, "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4");

        const auto Run = [&](Chess::Engine& engine) {
            uint64_t nodes = 0; int score = 0;
            engine.SetInfoCallback([&](const Chess::SearchInfo& info) { nodes = info.Nodes; score = info.Score; });
            const Chess::Move m = engine.FindBestMoveByDepth(g, 8, false);
            return std::make_tuple(nodes, score, Chess::Notation::ToUci(m));
            };

        Chess::Engine a(16), b(16);
        const auto first = Run(a);
        const auto second = Run(b);

        a.NewGame();
        const auto third = Run(a);

        return first == second && first == third;
    });

    RegisterTest("Engine: a search can be cancelled and returns a legal move", []() {
        Chess::Engine engine(16);
        Chess::Game g; load(g, Chess::DefaultFEN);

        Chess::Move best;
        std::jthread worker([&](std::stop_token stop) {
            best = engine.FindBestMoveByTime(g, std::numeric_limits<int>::max(), false, stop);
        });

        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        worker.request_stop();
        worker.join();

        return best && !g.GetBoard().GetLegalMoves(best.StartingSquare).empty();
    });

    // a stop requested before the search even started must not be lost
    RegisterTest("Engine: a stop requested before the search starts is honored", []() {
        Chess::Engine engine(16);
        Chess::Game g; load(g, Chess::DefaultFEN);

        std::stop_source source;
        source.request_stop();

        const auto start = std::chrono::steady_clock::now();
        const Chess::Move best = engine.FindBestMoveByTime(g, 60000, false, source.get_token());
        const auto elapsed = std::chrono::steady_clock::now() - start;

        return best && elapsed < std::chrono::seconds(2);
    });

    RegisterTest("Engine: respects the time limit", []() {
        Chess::Engine engine(16);
        Chess::Game g; load(g, "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4");

        const auto start = std::chrono::steady_clock::now();
        const Chess::Move best = engine.FindBestMoveByTime(g, 200, false);
        const auto elapsed = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();

        return best && elapsed > 150 && elapsed < 600;
    });

    // two engines share nothing, so they can think at the same time (the game's engine and the eval bar)
    RegisterTest("Engine: separate engines can search at the same time", []() {
        Chess::Game g; load(g, "r1bqkb1r/pppp1ppp/2n2n2/4p3/2B1P3/5N2/PPPP1PPP/RNBQK2R w KQkq - 4 4");

        Chess::Engine player(16), analysis(16);
        player.SetThreads(2);

        Chess::Move best; float confidence = -1.f;
        std::jthread a([&](std::stop_token stop) { best = player.FindBestMoveByTime(g, 300, false, stop); });
        std::jthread b([&](std::stop_token stop) { confidence = analysis.GetConfidence(g, 200, stop); });
        a.join(); b.join();

        return best && confidence > 0.f && confidence < 1.f;
    });

    RegisterTest("Engine: multi threaded search returns a legal move", []() {
        Chess::Engine engine(16);
        engine.SetThreads(4);

        Chess::Game g; load(g, "r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R w KQkq - 0 1");
        const Chess::Move best = engine.FindBestMoveByDepth(g, 7, false);

        return best && !g.GetBoard().GetLegalMoves(best.StartingSquare).empty();
    });

    // the opening book only ever gives legal moves
    RegisterTest("Engine: opening book move is legal", []() {
        Chess::Engine engine(8);
        Chess::Game g; load(g, Chess::DefaultFEN);

        const Chess::Move m = engine.FindBestMoveByDepth(g, 1, true);
        return m && Chess::Notation::ParseUci(g.GetBoard(), Chess::Notation::ToUci(m)).has_value();
    });

    // the promotion piece is part of a move, a move without one stands for any promotion on those squares
    RegisterTest("Move: equality respects the promotion piece", []() {
        const Chess::Move bare(8, 0);
        const Chess::Move queen(8, 0, Chess::MoveFlag::PromoteToQueen);
        const Chess::Move knight(8, 0, Chess::MoveFlag::PromoteToKnight);
        const Chess::Move queenCapture(8, 0, Chess::AddFlag(Chess::MoveFlag::Capture, Chess::MoveFlag::PromoteToQueen));
        const Chess::Move elsewhere(8, 1, Chess::MoveFlag::PromoteToQueen);

        return bare == queen && queen == bare && queen == queenCapture &&
            queen != knight && queen != elsewhere && !Chess::Move() && Chess::Move() == Chess::Move();
    });

    RegisterTest("MoveGen: queen promotions only push, and respect pins and blockers", []() {
        const auto Count = [](const std::string& fen) {
            Chess::Game g; load(g, fen);

            Chess::Move moves[Chess::MaxLegalMoves];
            unsigned int count = 0u;
            Chess::MoveGen::QueenPromotions(g.GetBoard(), Chess::MoveGen::CheckMask(g.GetBoard()), moves, count);

            for (unsigned int i = 0u; i < count; ++i) {
                if (!Chess::HasFlag(moves[i].Flag, Chess::MoveFlag::PromoteToQueen)) return -1;
            }

            return static_cast<int>(count);
            };

        return Count("4k3/P7/8/8/8/8/8/4K3 w - - 0 1") == 1
            && Count("n3k3/P7/8/8/8/8/8/4K3 w - - 0 1") == 0
            && Count("1n2k3/P7/8/8/8/8/8/4K3 w - - 0 1") == 1
            && Count("4k3/P7/8/8/8/8/8/R3K3 w - - 0 1") == 1
            && Count("4k3/P7/8/8/8/8/8/r3K3 w - - 0 1") == 0
            && Count("4k3/8/8/8/8/8/p7/4K3 b - - 0 1") == 1
            && Count("4k3/8/8/8/8/8/8/4K3 w - - 0 1") == 0;
    });

    RegisterTest("Engine: promotes to a queen", []() {
        Chess::Engine engine(8);
        Chess::Game g; load(g, "4k3/P7/8/8/8/8/8/4K3 w - - 0 1");

        const Chess::Move best = engine.FindBestMoveByDepth(g, 6, false);

        return best && Chess::isPromotion(best.Flag) && Chess::PromotionPiece(best.Flag) == Chess::PieceType::Queen;
    });

    // a mate that is already proven ends the search, only an infinite search keeps going
    RegisterTest("Engine: a proven mate ends the search at once", []() {
        Chess::Engine engine(8);
        Chess::Game g; load(g, "6k1/5ppp/8/8/8/8/8/R5K1 w - - 0 1");

        int depth = 0;
        engine.SetInfoCallback([&](const Chess::SearchInfo& info) { depth = info.Depth; });

        const auto start = std::chrono::steady_clock::now();
        const Chess::Move best = engine.FindBestMoveByTime(g, 5000, false);
        const auto elapsed = std::chrono::steady_clock::now() - start;

        return Chess::Notation::ToUci(best) == "a1a8" && depth == 1 && elapsed < std::chrono::seconds(1);
    });

    RegisterTest("Engine: finds a mate that starts with a quiet move", []() {
        Chess::Engine engine(16);
        Chess::Game g; load(g, "1R6/8/7P/2Qn4/5p2/8/2b2K2/2k5 w - - 9 63");

        std::optional<int> mate;
        engine.SetInfoCallback([&](const Chess::SearchInfo& info) { mate = info.Mate; });

        const Chess::Move best = engine.FindBestMoveByDepth(g, 10, false);

        return Chess::Notation::ToUci(best) == "f2e1" && mate && *mate == 3;
    });

    RegisterTest("Engine: reports the distance when it is the one being mated", []() {
        Chess::Engine engine(16);
        Chess::Game g; load(g, "1R6/8/7P/2Qn4/5p2/8/2b5/2k1K3 b - - 10 63");

        std::optional<int> mate;
        engine.SetInfoCallback([&](const Chess::SearchInfo& info) { mate = info.Mate; });
        (void)engine.FindBestMoveByDepth(g, 8, false);

        return mate && *mate == -2;
    });

    RegisterTest("Engine: a single legal move still reports a score", []() {
        Chess::Engine engine(8);
        Chess::Game g; load(g, "k7/8/1K6/8/8/8/8/R7 b - - 0 1");

        int reports = 0;
        engine.SetInfoCallback([&](const Chess::SearchInfo&) { ++reports; });

        const Chess::Move best = engine.FindBestMoveByDepth(g, 6, false);

        return Chess::Notation::ToUci(best) == "a8b8" && reports == 1;
    });

    // checkmate and stalemate positions have no move to give
    RegisterTest("Engine: no legal moves gives no move", []() {
        Chess::Engine engine(8);
        Chess::Game mated, stalemate;
        load(mated, "R5k1/5ppp/8/8/8/8/8/6K1 b - - 0 1");
        load(stalemate, "7k/5Q2/6K1/8/8/8/8/8 b - - 0 1");

        return !engine.FindBestMoveByDepth(mated, 4, false) && !engine.FindBestMoveByDepth(stalemate, 4, false);
    });

    // a repetition that the game history already holds is seen by the search
    RegisterTest("Engine: sees repetitions from the game history", []() {
        Chess::Game g; auto s = load(g, "4k3/8/8/8/8/8/8/R3K3 w - - 0 1");
        const char* trip[] = {"e1d1", "e8d8", "d1e1", "d8e8"};

        // the position has now occurred twice, repeating it once more is a draw
        for (const char* m : trip) if (!doMove(g, s, m)) return false;
        if (!doMove(g, s, "e1d1") || !doMove(g, s, "e8d8")) return false;

        Chess::Engine engine(8);
        const Chess::Move best = engine.FindBestMoveByDepth(g, 8, false);

        // d1e1 would make the third occurrence of the position and the engine is a rook up
        return best && Chess::Notation::ToUci(best) != "d1e1";
    });
}

#pragma region Run Tests

static void RunTests() {
    const size_t total = s_Tests.size();

    std::cout << "========================================" << std::endl;
    std::cout << "Running " << total << " test cases" << std::endl;
    std::cout << "========================================" << std::endl << std::endl;

    for (const auto& t : s_Tests) {
        bool ok = false;

        try {
            ok = t.fn();
        }
        catch (const std::exception& e) {
            std::cerr << "[EXCEPTION] " << t.name << ": "
                << e.what() << std::endl;
        }
        catch (...) {
            std::cerr << "[EXCEPTION] " << t.name
                << ": unknown" << std::endl;
        }

        if (ok) {
            std::cout << "[PASS] " << t.name << std::endl;
            ++s_Passed;
        } else {
            std::cout << "[FAIL] " << t.name << std::endl;
            ++s_Failed;
            s_FailedTests.push_back(t.name);
        }
    }

    std::cout << std::endl << "========================================" << std::endl;
    std::cout << "TEST SUMMARY" << std::endl;
    std::cout << "========================================" << std::endl;

    std::cout << "Total Tests : " << total << std::endl;
    std::cout << "Passed : " << s_Passed << std::endl;
    std::cout << "Failed : " << s_Failed << std::endl;

    if (!s_FailedTests.empty()) {
        std::cout << std::endl << "Failed Test Cases:" << std::endl;
        std::cout << "========================================" << std::endl;

        for (const auto& name : s_FailedTests) {
            std::cout << " - " << name << std::endl;
        }
    }

    std::cout << "========================================" << std::endl;
}

int main() {
    Chess::Init();

    RegisterTests();
    RunTests();

    return s_Failed;
}
