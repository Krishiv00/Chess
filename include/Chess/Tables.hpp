#pragma once

#include <cstdint>

#include "Chess/Shared.hpp"

// all tuning numbers live here
namespace Chess::Tables {
#pragma region Eval Weights

    namespace Eval {
        // middlegame and endgame value packed into one word, so both are added by one instruction:
        // endgame in the upper half, middlegame in the lower
        struct Score {
            int64_t packed{0};

            constexpr Score() = default;
            constexpr Score(int m, int e) : packed(static_cast<int64_t>(e) * (int64_t{1} << 32) + m) {}

            [[nodiscard]]
            constexpr int mg() const noexcept {
                return static_cast<int32_t>(packed);
            }

            // the middlegame half borrows from the upper one when negative
            [[nodiscard]]
            constexpr int eg() const noexcept {
                return static_cast<int>((packed - mg()) >> 32);
            }

            constexpr Score& operator+=(const Score& o) noexcept {
                packed += o.packed; return *this;
            }
            constexpr Score& operator-=(const Score& o) noexcept {
                packed -= o.packed; return *this;
            }
        };

        constexpr Score operator+(Score a, const Score& b) noexcept {
            return a += b;
        }

        constexpr Score operator-(Score a, const Score& b) noexcept {
            return a -= b;
        }

        constexpr Score operator*(Score a, int k) noexcept {
            a.packed *= k;
            return a;
        }

        constexpr Score operator/(const Score& a, int k) noexcept {
            return Score(a.mg() / k, a.eg() / k);
        }

        // material (middlegame, endgame), indexed by piece type: pawn, bishop, knight, rook, queen, king
        constexpr inline const Score PieceValue[] = {
            {14, 87}, {156, 387}, {279, 316}, {394, 715},
            {884, 1005}, {0, 0}
        };

        // pawn structure
        constexpr inline const Score IsolatedOpen{-1, -16};
        constexpr inline const Score BackwardOpen{-13, -11};
        constexpr inline const Score Doubled{0, -31};
        constexpr inline const Score DoubledPassed{-7, -44};

        // pawn structure, indexed by how far the pawn has advanced (1 = starting rank)
        constexpr inline const Score Supported[] = {
            {0, 0}, {0, 0}, {16, 15}, {9, 10},
            {11, 24}, {35, 61}, {122, 31}, {0, 0}
        };

        constexpr inline const Score Phalanx[] = {
            {0, 0}, {3, 1}, {6, 4}, {7, 10},
            {11, 31}, {26, 73}, {44, 97}, {0, 0}
        };

        constexpr inline const Score Candidate[] = {
            {0, 0}, {0, 0}, {0, 0}, {3, 17},
            {2, 17}, {-27, 10}, {18, 45}, {0, 0}
        };

        // pawns on the king's file and the two beside it, by the file's distance from the edge (a/h to d/e)
        // and the rank of the nearest pawn not behind the king, seen from its side (0 = none)
        constexpr inline const Score Shelter[4][7] = {
            {{-12, 19}, {2, -5}, {10, 0}, {14, -4}, {17, -7}, {19, 21}, {5, 9}},
            {{-17, 9}, {17, 1}, {3, -6}, {2, -8}, {1, -5}, {-2, -7}, {-2, 3}},
            {{-9, 7}, {14, 6}, {-3, 2}, {-1, -10}, {11, -16}, {-5, 0}, {-6, 11}},
            {{-12, 4}, {-10, 4}, {-8, 1}, {-6, -6}, {-4, -15}, {-19, -12}, {2, 8}}
        };
        // their nearest pawn, free to advance or stopped by ours
        constexpr inline const Score Storm[4][7] = {
            {{-8, -6}, {4, 32}, {15, 26}, {1, 16}, {-4, 4}, {0, 3}, {-1, 3}},
            {{-7, 0}, {-2, -5}, {3, 41}, {-7, 13}, {-12, 5}, {8, 6}, {-1, -1}},
            {{5, 0}, {5, -4}, {-5, 20}, {1, 11}, {-2, 7}, {2, 7}, {7, -4}},
            {{-7, 4}, {-7, -19}, {-1, 11}, {-10, 3}, {-16, 2}, {-5, 11}, {-6, -4}}
        };
        constexpr inline const Score BlockedStorm[4][7] = {
            {{0, 0}, {0, 0}, {-10, -13}, {23, -12}, {15, -17}, {6, -2}, {14, -2}},
            {{0, 0}, {0, 0}, {-8, -27}, {11, -16}, {4, -17}, {7, -14}, {6, 1}},
            {{0, 0}, {0, 0}, {0, -1}, {-12, -15}, {1, -15}, {0, -10}, {-2, 3}},
            {{0, 0}, {0, 0}, {-4, 1}, {-8, -10}, {2, -6}, {8, -1}, {-2, -8}}
        };

        // passed pawns: base value by advancement, bonus by file
        constexpr inline const Score PassedBase[] = {
            {0, 0}, {-2, 10}, {-15, 8}, {-26, 20},
            {-13, 25}, {-2, 89}, {-40, 237}, {251, 502}
        };

        constexpr inline const Score PassedFile[] = {
            {16, 12}, {20, 14}, {14, 5}, {7, 0},
            {-5, 6}, {-4, 12}, {-1, 26}, {10, 18}
        };

        // passed pawns: blocked / path / king distance / rule of the square
        constexpr inline const int PassedBlockedPct = 77;
        constexpr inline const int PassedBehindPct = 55;
        // passed pawns: king distance, free path and unstoppable bonuses
        constexpr inline const Score KingProxOpp{2, 40};
        constexpr inline const Score KingProxOwn{-5, 28};
        constexpr inline const Score PathFree{-113, 94};
        constexpr inline const Score PathClear{-10, 44};
        constexpr inline const Score PathDefended{6, 22};
        constexpr inline const int PathDiv = 6;
        constexpr inline const Score Unstoppable{-11, 161};

        // mobility, indexed by the number of squares attacked that are neither covered by an enemy pawn
        // nor held by our own king, queen or blocked pawns
        constexpr inline const Score KnightMobility[] = {
            {-10, -75}, {6, -33}, {17, 14}, {28, 33},
            {35, 40}, {40, 52}, {45, 58}, {53, 64},
            {58, 60}
        };

        constexpr inline const Score BishopMobility[] = {
            {3, -63}, {20, -44}, {31, -22}, {38, -4},
            {46, 7}, {50, 13}, {53, 20}, {56, 23},
            {55, 21}, {55, 22}, {55, 24}, {55, 26},
            {17, 47}, {45, 29}
        };

        constexpr inline const Score RookMobility[] = {
            {-35, -39}, {-23, -41}, {-2, -11}, {5, 5},
            {6, 17}, {6, 32}, {9, 34}, {11, 39},
            {13, 44}, {21, 46}, {26, 51}, {26, 58},
            {29, 60}, {24, 67}, {36, 60}
        };

        constexpr inline const Score QueenMobility[] = {
            {7, -36}, {8, -44}, {4, -72}, {12, -53},
            {3, -47}, {7, -25}, {13, -15}, {15, -6},
            {15, 7}, {16, 25}, {18, 22}, {21, 31},
            {23, 39}, {27, 44}, {31, 45}, {30, 55},
            {29, 54}, {39, 49}, {29, 60}, {54, 49},
            {55, 52}, {60, 51}, {60, 57}, {91, 18},
            {74, 46}, {64, 44}, {46, 55}, {67, 46}
        };

        // minor pieces
        constexpr inline const Score KnightOutpost{15, 13};
        constexpr inline const Score KnightReach{17, 10};
        constexpr inline const Score BishopOutpost{28, 7};
        constexpr inline const Score BishopReach{13, 6};
        constexpr inline const Score MinorBehind{5, 8};
        constexpr inline const Score BadBishop{-1, -4};
        constexpr inline const Score LongDiagonal{22, 24};

        // rooks
        constexpr inline const Score RookOpen{29, 7};
        constexpr inline const Score RookSemi{19, 3};
        constexpr inline const Score TrappedRook{-17, 0};
        constexpr inline const Score RookBehindPasser{7, 12};

        // king safety: attack units per attacking piece, scaled by the number of attackers
        constexpr inline const int UnitKnight = 21;
        constexpr inline const int UnitRook = 17;
        constexpr inline const int AttackerScale[] = {46, 42, 66, 101, 174, 174, 174, 174, 174};
        constexpr inline const int QueenlessPct = 52;
        constexpr inline const int DangerCap = 425;
        constexpr inline const int WeakRingUnit = 32;
        constexpr inline const int KnightDefUnit = -30;
        constexpr inline const int BishopDefUnit = -23;
        constexpr inline const Score FlankAttack{3, -3};

        // threats
        constexpr inline const Score WeakPawnByMinor{3, 13};
        constexpr inline const Score WeakPawnByRook{8, 14};
        constexpr inline const Score WeakMinorByRook{21, 30};
        constexpr inline const Score KingThreat{32, 13};
        constexpr inline const Score HangingPawn{-9, 24};
        constexpr inline const Score Restricted{4, 1};
        constexpr inline const Score PawnPush{15, 15};
        constexpr inline const Score KnightOnQueen{9, 2};
        constexpr inline const Score SliderOnQueen{15, 4};

        // knights: per own pawn above / below five
        constexpr inline const Score KnightPerPawn{54, -1};

        // endgame scaling (out of 64) and tempo
        constexpr inline const int ScaleNoPawnsWeakPawns = 4;
        constexpr inline const int ScaleNoPawns = 3;
        constexpr inline const int ScaleOcbLead = 50;
        constexpr inline const int ScaleOcb = 26;
        constexpr inline const int ScaleOcbRooks = 47;
        constexpr inline const int ScaleBase = 18;
        constexpr inline const int ScalePerPawn = 16;
        constexpr inline const int ScaleLastPawnMinors = 13;

        // positional extras
        constexpr inline const Score EnemyRookBehindPasser{-41, -18};
        constexpr inline const Score ConnectedRooks{13, -10};
        constexpr inline const Score PawnIsland{-13, 6};
        constexpr inline const Score Space{3, -14};
        constexpr inline const Score PawnlessFlank{10, -70};
        constexpr inline const Score RookAheadOfPasser[]{{1, 4}, {17, 0}, {10, 77}};
        constexpr inline const Score BlockedPawnAdvanced[]{{-12, -11}, {-38, -19}};
        constexpr inline const Score Tempo{17, 25};

        // king and pawn geometry, by distance to the nearest pawn
        constexpr inline const Score KingOwnPawnDist[] = {{-6, -5}, {0, 17}, {-3, 21}, {0, 9}, {-2, -2}, {16, -6}, {0, -13}, {-4, -21}};
        constexpr inline const Score KingEnemyPawnDist[] = {{6, 5}, {-5, 24}, {13, -1}, {13, 2}, {2, 1}, {-3, -6}, {-15, -8}, {-11, -14}};
        constexpr inline const Score Lever[] = {{0, 0}, {-7, -13}, {-5, -8}, {-11, 11}, {-2, 7}, {24, 21}, {0, 0}, {0, 0}};
        constexpr inline const Score PasserOutside[] = {{5, -7}, {13, -3}, {13, -6}, {7, 0}, {2, 5}, {-5, 14}, {-10, 6}, {-3, -20}};

        // pins and x-rays, by pinned piece type
        constexpr inline const Score Pinned[] = {{9, -11}, {19, 51}, {25, 58}, {59, 29}, {61, 22}};
        constexpr inline const Score WeakQueen{16, -3};

        // piece activity
        constexpr inline const Score KingMobility[] = {{-4, -41}, {-6, 0}, {-4, 11}, {1, 14}, {4, 13}, {2, 8}, {-5, 11}, {12, 3}, {-1, -20}};
        constexpr inline const Score PasserBlocker[] = {{0, 0}, {3, -28}, {-5, -19}, {1, 5}, {8, 15}, {1, 3}};

        // checks available to the attacker, by piece: bishop, knight, rook, queen
        constexpr inline const Score SafeCheck[] = {{16, 41}, {67, 16}, {66, 13}, {20, 93}};
        constexpr inline const Score UnsafeCheck[] = {{7, 23}, {5, 2}, {15, -2}, {-5, 19}};

        // weaknesses that only hurt later
        constexpr inline const Score CampHole{-4, -7};
        constexpr inline const Score LoosePiece{-4, -6};
        constexpr inline const Score KnightPerRam{-5, 10};

        // king safety seen ahead of the attack
        constexpr inline const Score KingColorHole{-8, 0};
        constexpr inline const Score KingDefenders[] = {{-16, 6}, {-4, 2}, {5, -2}, {16, -7}};

        // pawns by ranks advanced (rows) and files away from their own king
        constexpr inline const Score PawnOwnKing[] = {
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
            {29, -11}, {10, -3}, {3, -4}, {4, -6}, {-20, 4}, {-31, 2}, {-26, -2}, {-13, -16},
            {28, 2}, {5, 10}, {6, 1}, {-1, 1}, {-10, 2}, {-29, 3}, {-26, 1}, {-7, -12},
            {11, 20}, {1, 20}, {5, 5}, {4, 2}, {-6, 0}, {-9, -1}, {-9, -9}, {3, -19},
            {6, 27}, {-4, 27}, {4, 2}, {9, -1}, {1, -3}, {0, -7}, {2, -9}, {-5, -11},
            {-4, 20}, {-4, 25}, {-10, 6}, {-2, -4}, {-3, -7}, {11, -16}, {11, -5}, {11, 7},
            {7, -5}, {-50, 17}, {-4, -4}, {-6, -23}, {-19, -17}, {9, -26}, {18, -18}, {14, 16},
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}
        };
        // same, files away from the enemy king
        constexpr inline const Score PawnEnemyKing[] = {
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
            {-19, 2}, {-4, -1}, {-4, -3}, {-5, -4}, {-1, -7}, {3, -9}, {1, -8}, {-13, -6},
            {-20, 11}, {-7, 9}, {-4, -1}, {-4, -1}, {-1, -4}, {6, -3}, {4, -1}, {-11, 0},
            {-16, 5}, {1, 3}, {3, -1}, {1, 2}, {7, 1}, {11, -1}, {0, 4}, {-7, 5},
            {-2, -3}, {16, -3}, {10, -5}, {9, -3}, {10, -2}, {-6, 10}, {-8, 16}, {-14, 18},
            {5, 9}, {17, 7}, {17, -10}, {17, -20}, {-2, 10}, {-6, 23}, {-16, 11}, {-22, -4},
            {-25, -8}, {-1, -15}, {10, -28}, {-9, 15}, {-13, 24}, {11, 20}, {6, -35}, {-13, -31},
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}
        };
        // bishop, knight, rook, queen (rows) by distance to their own king
        constexpr inline const Score PieceOwnKing[] = {
            {0, 0}, {-16, 1}, {-20, 2}, {-16, -4}, {-18, -1}, {-23, 0}, {-19, -2}, {-19, -12},
            {0, 0}, {2, 4}, {6, 5}, {1, 0}, {-6, 4}, {-3, -3}, {-6, -4}, {-16, -5},
            {0, 0}, {-7, 1}, {-1, 7}, {3, 4}, {-2, 6}, {-12, 10}, {-14, 9}, {-12, 0},
            {0, 0}, {3, -32}, {-6, -26}, {-14, -19}, {-16, -18}, {-15, -17}, {-11, -16}, {-18, -11}
        };
        // same, distance to the enemy king
        constexpr inline const Score PieceEnemyKing[] = {
            {0, 0}, {-2, -7}, {-12, -3}, {-27, 1}, {-25, 1}, {-22, 0}, {-22, 2}, {-21, -8},
            {0, 0}, {39, -16}, {12, -4}, {-1, 12}, {-9, 9}, {-15, 7}, {-20, 0}, {-29, -9},
            {0, 0}, {17, -1}, {7, -4}, {-6, 2}, {-8, 4}, {-15, 9}, {-17, 12}, {-25, 16},
            {0, 0}, {0, 0}, {8, -7}, {-6, -16}, {-15, -17}, {-18, -25}, {-23, -35}, {-22, -38}
        };
        // passed pawns by ranks advanced (rows) and own king distance
        constexpr inline const Score PasserOwnKing[] = {
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
            {0, 0}, {18, -10}, {-1, 3}, {-24, 9}, {-19, 5}, {-5, -2}, {10, -15}, {4, 4},
            {0, 0}, {14, 11}, {1, 3}, {-2, 3}, {5, -8}, {-3, -2}, {14, -12}, {-6, 11},
            {0, 0}, {42, 16}, {12, 7}, {-6, 0}, {-4, 1}, {-2, -9}, {7, 4}, {-16, 17},
            {0, 0}, {26, 9}, {1, 5}, {7, -6}, {-9, 5}, {5, 2}, {-8, 19}, {10, 13},
            {0, 0}, {7, -10}, {6, -22}, {0, -26}, {-10, -12}, {-32, 12}, {6, 16}, {9, 13},
            {0, 0}, {-39, -9}, {-14, -22}, {4, -50}, {13, -26}, {-4, 3}, {-5, 29}, {14, 16},
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}
        };
        // same, enemy king distance
        constexpr inline const Score PasserEnemyKing[] = {
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0},
            {0, 0}, {1, 7}, {9, 3}, {-3, -2}, {-9, -5}, {-6, -13}, {1, -15}, {-10, 19},
            {0, 0}, {4, 6}, {-10, 1}, {-2, 1}, {-6, -3}, {-1, -12}, {13, -5}, {23, 17},
            {0, 0}, {-11, 13}, {-13, 5}, {9, -4}, {9, -5}, {5, 1}, {33, 1}, {1, 24},
            {0, 0}, {0, 33}, {5, 6}, {2, 11}, {7, 12}, {9, -3}, {11, -6}, {-2, -5},
            {0, 0}, {-21, 19}, {16, -17}, {-11, 38}, {8, 18}, {-9, -21}, {2, -26}, {-3, -42},
            {0, 0}, {0, -26}, {7, -1}, {3, 37}, {-25, 9}, {-9, -30}, {5, -17}, {-13, -31},
            {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 0}
        };
        // attacker (pawn, minor, rook, queen) x victim x (loose, defended)
        constexpr inline const Score ThreatOn[] = {
            {7, -20}, {-5, 2}, {51, 48}, {54, 59}, {55, 19}, {60, 45}, {54, 9}, {54, 33},
            {50, 9}, {56, 15}, {15, -7}, {-3, 2}, {33, 20}, {38, 31}, {34, 27}, {20, 48},
            {53, 8}, {54, 37}, {45, 17}, {39, 38}, {1, 5}, {-11, 4}, {-8, 22}, {7, 2},
            {1, 6}, {6, -7}, {-16, 1}, {4, -5}, {56, 0}, {29, 52}, {29, -40}, {3, -2},
            {24, -1}, {4, -3}, {31, -20}, {2, 9}, {15, -7}, {-3, 3}, {2, 11}, {-2, -11}
        };

        // material imbalance
        // products of piece counts, so a trade is judged by what it leaves on the board.
        // own x own, then own x theirs, lower triangle in piece type order
        constexpr inline const Score ImbalanceOwn[] = {{5, 4}, {30, 9}, {0, 36}, {-16, 6}, {5, -9}, {17, -13}, {34, 13}, {-41, 10}, {2, 3}, {-20, -25}, {53, 26}, {-63, -36}, {1, -36}, {-82, -145}, {-158, -190}};
        constexpr inline const Score ImbalanceTheirs[] = {{25, 1}, {22, 1}, {-25, 32}, {28, 1}, {-15, 6}, {5, -25}, {27, 44}, {38, 108}, {40, 55}, {-22, 167}};

        // how winnable the position is, added in favour of the side ahead in the endgame
        constexpr inline const Score WinnableBase{-18, -64};
        constexpr inline const Score WinnablePawns{-4, 4};
        constexpr inline const Score WinnableBothFlanks{75, 26};
        constexpr inline const Score WinnablePawnEnding{0, 65};

        // share of the endgame score the stronger side keeps (out of 64), by the kind of
        // ending and how many pawns it has left (0, 1, 2, 3+)
        constexpr inline const int EndgameScale[7][4] = {
            {64, 64, 64, 64},
            {14, 64, 70, 74},
            {64, 59, 46, 66},
            {25, 70, 72, 69},
            {64, 64, 64, 64},
            {14, 70, 79, 75},
            {28, 56, 70, 69}
        };

        // a king and pawn ending known to be won: base plus a little per rank the pawn has made
        constexpr inline const int KpkWin = 700;
        constexpr inline const int KpkWinPerRank = 40;

        // how much a piece counts towards the game phase, indexed by piece type
        constexpr inline const int PhaseWeight[6] = {0, 1, 1, 2, 4, 0};

        // a full board: 2 queens, 4 rooks and 8 minor pieces
        static_assert(PhaseWeight[1] == PhaseWeight[2]);
        constexpr inline const int MaxPhase = 2 * PhaseWeight[4] + 4 * PhaseWeight[3] + 8 * PhaseWeight[1];
    }

#pragma region Piece Square Tables

    namespace Pst {
        constexpr inline const int16_t Table[12][Ranks * Files] = {
            // pawn, middlegame
            {
                -48, -48, -48, -48, -48, -48, -48, -48,
                7, 23, 27, 76, 31, 118, -52, -59,
                -33, -38, -21, -16, -1, 14, -13, -42,
                -66, -69, -72, -59, -45, -45, -53, -63,
                -84, -84, -72, -67, -55, -60, -72, -79,
                -85, -75, -83, -77, -79, -69, -59, -74,
                -71, -68, -71, -75, -81, -59, -52, -64,
                -48, -48, -48, -48, -48, -48, -48, -48
            },
            // bishop, middlegame
            {
                -27, -13, -69, -80, -79, -65, -8, -30,
                -24, -27, 6, -29, -18, 1, -36, -36,
                13, 23, 9, 27, 17, 26, 25, 18,
                9, 19, 30, 37, 34, 36, 26, 14,
                8, 31, 25, 40, 38, 30, 25, 34,
                14, 40, 3, 16, 18, 2, 16, 23,
                35, 10, 23, 2, 12, 18, 12, 14,
                6, 18, 3, -4, 11, -12, 8, -2
            },
            // knight, middlegame
            {
                -144, -122, -99, -56, -54, -103, -123, -140,
                -44, -41, 2, -10, -22, -6, -40, -54,
                -17, 18, 20, 13, 10, 21, 11, -18,
                6, 7, 8, 23, 5, 20, 11, 21,
                0, 14, 3, 3, 2, 12, 18, -2,
                -14, -14, -11, -15, -11, -16, -9, -28,
                -22, -10, -1, -15, -14, -12, -2, -21,
                -49, -15, -26, -18, -8, -24, -20, -50
            },
            // rook, middlegame
            {
                -49, -23, -62, -23, -23, -37, -30, -43,
                -30, -25, -11, -13, -9, -1, -50, -25,
                -47, -39, -28, -22, -39, -39, 11, -40,
                -52, -40, -45, -36, -44, -29, -36, -56,
                -71, -51, -53, -54, -49, -43, -23, -65,
                -64, -40, -54, -52, -38, -34, -30, -39,
                -66, -49, -49, -46, -42, -33, -32, -68,
                -48, -47, -48, -47, -37, -40, -45, -31
            },
            // queen, middlegame
            {
                -50, -45, -23, -23, -18, -18, -41, -29,
                -49, -70, -52, -88, -98, -44, -56, -34,
                -26, -24, -21, -46, -43, -12, -22, -27,
                -48, -44, -48, -59, -56, -49, -46, -30,
                -34, -37, -43, -54, -46, -36, -23, -30,
                -36, -27, -39, -40, -42, -36, -29, -31,
                -44, -30, -28, -28, -30, -33, -23, -27,
                -27, -37, -41, -36, -32, -41, -48, -35
            },
            // king, middlegame
            {
                146, 114, 135, 90, 57, 82, 118, 140,
                53, 12, 10, 9, -20, 11, 3, -53,
                -10, -6, 38, -25, 6, 18, 46, -44,
                2, 8, 20, -7, -9, -4, 6, -43,
                -35, 16, 10, -14, -39, 1, 4, -61,
                13, 38, 27, 10, -2, 14, 37, -2,
                46, 60, 30, -16, -2, 34, 81, 61,
                42, 86, 47, -21, 14, 19, 76, 63
            },
            // pawn, endgame
            {
                -93, -93, -93, -93, -93, -93, -93, -93,
                14, 23, 46, 29, 64, -2, 69, 48,
                68, 51, 50, 61, 42, 48, 54, 60,
                35, 27, 27, 13, 16, 14, 22, 29,
                27, 25, 8, 4, -1, 9, 14, 9,
                18, 9, 8, 1, 6, 4, 1, 2,
                33, 14, 15, 5, 24, 6, 2, 20,
                -93, -93, -93, -93, -93, -93, -93, -93
            },
            // bishop, endgame
            {
                -3, 26, 43, 49, 49, 41, 24, -7,
                30, 9, 44, 46, 49, 38, 15, 25,
                23, 35, 5, 36, 43, 17, 27, 27,
                23, 28, 37, 35, 43, 34, 36, 23,
                11, 26, 35, 37, 33, 31, 20, 10,
                20, 19, 18, 31, 38, 4, 22, 10,
                5, -10, 14, 33, 20, 15, -17, 2,
                -9, 13, 19, 23, 22, 26, 12, -12
            },
            // knight, endgame
            {
                10, 43, 71, 65, 68, 55, 43, 7,
                46, 71, 49, 83, 73, 54, 64, 31,
                37, 54, 66, 78, 66, 61, 45, 41,
                64, 64, 76, 82, 82, 74, 64, 49,
                57, 56, 74, 77, 85, 61, 67, 52,
                38, 46, 50, 65, 65, 51, 39, 45,
                33, 53, 47, 56, 59, 58, 47, 40,
                32, 38, 47, 57, 55, 48, 34, 28
            },
            // rook, endgame
            {
                37, 36, 51, 43, 44, 43, 36, 31,
                33, 30, 37, 37, 24, 37, 43, 33,
                36, 35, 36, 33, 38, 34, 20, 30,
                40, 34, 46, 41, 43, 42, 32, 39,
                42, 33, 39, 32, 38, 37, 28, 30,
                15, 12, 16, 16, 12, 8, 13, 2,
                10, 1, 8, 5, 9, -1, -8, 10,
                6, 7, 9, 5, -3, 5, 9, -15
            },
            // queen, endgame
            {
                30, 52, 40, 49, 50, 46, 56, 41,
                34, 56, 59, 120, 126, 63, 56, 33,
                31, 42, 38, 90, 91, 43, 44, 33,
                61, 71, 72, 88, 87, 71, 82, 62,
                27, 49, 57, 77, 74, 55, 48, 40,
                29, 2, 33, 35, 38, 48, 9, 32,
                -2, -9, -3, 9, 9, 7, -10, 1,
                -23, -15, 2, 4, -2, -7, -20, -19
            },
            // king, endgame
            {
                -124, -37, -23, -29, -13, 20, -21, -83,
                -16, 28, 54, 58, 64, 68, 29, 17,
                23, 47, 51, 82, 70, 52, 53, 28,
                11, 38, 49, 58, 54, 53, 31, 13,
                -4, 18, 32, 38, 40, 28, 13, 8,
                -10, 4, 19, 27, 19, 17, 3, -6,
                -39, -17, -1, 9, 7, -7, -27, -34,
                -61, -52, -24, -17, -34, -24, -49, -60
            }
        };

        // white pov layout, black uses the vertically mirrored square
        [[nodiscard]]
        constexpr inline int Mg(int pieceType, int sq, bool isBlack) noexcept {
            return Table[pieceType][isBlack ? (sq ^ 56) : sq];
        }

        [[nodiscard]]
        constexpr inline int Eg(int pieceType, int sq, bool isBlack) noexcept {
            return Table[pieceType + 6][isBlack ? (sq ^ 56) : sq];
        }
    }

#pragma region Search Parameters

    namespace Search {
        constexpr inline const int MaxPly = 256;
        constexpr inline const int MaxMoves = 256;
        constexpr inline const int MaxDepth = 96;
        // max ply extensions along a line
        constexpr inline const int MaxExt = 6;
        constexpr inline const int MaxHistory = 16384;

        constexpr inline const int Inf = 1000000;
        constexpr inline const int MateThreshold = Inf - 512;
        constexpr inline const int CancelScore = 2000000;
        constexpr inline const int NoEval = 1 << 30;

        // values used by SEE and move ordering, indexed by piece type: pawn, bishop, knight,
        // rook, queen, king. kept apart from the eval's material, which only makes sense
        // together with its square tables and imbalance terms
        constexpr inline const int PieceValue[] = {104, 344, 309, 558, 1052, 0};
        constexpr inline const int SeeKingValue = 20000;

    #pragma region Draws

        constexpr inline const int DrawScore = 0;

        // catch-all mode: mate on the engine's side scores by the opponent's leftover pieces
        constexpr inline const int CatchAllBase = 500;
        constexpr inline const int CatchAllPerPiece = 100;

    #pragma region Transposition Table

        // near root after a reversible move, tt scores aren't reliable (repetitions)
        constexpr inline const int TTCutoffMaxHalfMove = 90;

    #pragma region Pruning

        // loosens pruning when root side is losing
        constexpr inline const float EaseMarginScale = 1.03f;
        constexpr inline const float EaseLmpScale = 2.39f;
        constexpr inline const int DesperationStart = 200;
        constexpr inline const int DesperationRange = 400;

        constexpr inline const int RfpMaxDepth = 4;
        constexpr inline const int RfpMargin = 84;
        constexpr inline const int RfpImprovingBonus = 41;

        constexpr inline const int NullMinDepth = 3;
        constexpr inline const int NullBaseReduction = 3;
        constexpr inline const int NullDepthDiv = 4;
        constexpr inline const int NullEvalDiv = 53;
        constexpr inline const int NullEvalMaxBonus = 1;

        constexpr inline const int ProbcutMinDepth = 5;
        constexpr inline const int ProbcutMargin = 167;
        constexpr inline const int ProbcutDepthReduction = 4;

        constexpr inline const int IirMinDepth = 5;

        constexpr inline const int LmpMaxDepth = 4;
        constexpr inline const int LmpTable[] = {0, 6, 11, 20, 27};

        constexpr inline const int FutilityMaxDepth = 5;
        constexpr inline const int FutilityBase = 42;
        constexpr inline const int FutilityPerDepth = 63;

        constexpr inline const int SeePruneMaxDepth = 5;
        constexpr inline const int SeePrunePerDepth = 87;
        constexpr inline const int SeeQuietMaxDepth = 6;
        constexpr inline const int SeeQuietPerDepth = 40;

        constexpr inline const int HistoryPruneMaxDepth = 4;
        constexpr inline const int HistoryPrunePerDepth = 4444;
        constexpr inline const int RazorMaxDepth = 3;
        constexpr inline const int RazorPerDepth = 380;

    #pragma region Extensions

        constexpr inline const int SingularMinDepth = 5;
        constexpr inline const int SingularTTDepthMargin = 3;
        constexpr inline const int SingularBetaPerDepth = 1;
        constexpr inline const int SingularDoubleMargin = 31;
        constexpr inline const int MaxExtensionPerMove = 2;

        // a shorter mate is searched for without reductions only this close to it
        constexpr inline const int MateHuntMaxPly = 6;

        // below this a mate seen earlier is taken to be gone, not just out of sight
        constexpr inline const int StillWinning = 600;

    #pragma region Reductions

        constexpr inline const int LmrMinDepth = 3;
        constexpr inline const int LmrMinMoveIndex = 1;
        // reduction = base + ln(depth) * ln(move number) / divisor
        constexpr inline const float LmrBase = 0.379f;
        constexpr inline const float LmrDivisor = 1.423f;
        // quiet root moves from this index get a reduced depth
        constexpr inline const unsigned int RootLmrMinMoveIndex = 4;
        constexpr inline const int LmrHistoryDiv = 9453;
        constexpr inline const int LmrHistoryClamp = 2;
        constexpr inline const int LmrDeeperMargin = 67;
        constexpr inline const int LmrShallowerMargin = 15;

    #pragma region History

        constexpr inline const int HistoryBonusMult = 7;
        constexpr inline const int HistoryBonusMax = 1627;
        constexpr inline const int KillerBonus[] = {2605, 1950};
        // divides the summed correction history into centipawns
        constexpr inline const int CorrectionDivisor = 873;

    #pragma region Move Ordering

        constexpr inline const int PromotionMult = 40;
        constexpr inline const int UnderPromotion = -30000;
        constexpr inline const int BadCapture = -20000;
        constexpr inline const int QuietOrderDiv = 7;
        // by piece type: pawn, bishop, knight, rook, queen, king
        constexpr inline const int ThreatOrderBonus[] = {0, 3780, 3780, 5040, 7560, 0};
        constexpr inline const int WinningCapture = 20000;
        constexpr inline const int EqualCapture = 14000;
        constexpr inline const int LosingCapture = 6000;
        constexpr inline const int SeeSafeCapture = 8000;
        constexpr inline const int CheckBonus = 50;
        constexpr inline const int CastleBonus = 50;

    #pragma region Quiescence

        constexpr inline const int DeltaMargin = 288;

    #pragma region Root

        constexpr inline const int AspirationMinDepth = 3;
        constexpr inline const int AspirationDelta = 12;
        constexpr inline const int AspirationMaxDelta = 400;

        // lazy smp: helpers skip some depths so they differ
        constexpr inline const int SkipSize[20] = {1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4};
        constexpr inline const int SkipPhase[20] = {0, 1, 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0, 1, 2, 3, 4, 5, 6, 7};

        // eval bar: cp to 0-1, sigmoid with this scale
        constexpr inline const float ConfidenceScale = 1.f / 300.f;
    }

#pragma region Magic Numbers

    namespace Magic {
        constexpr inline const uint64_t OrthogonalMagicNumbers[64] = {
            0x808010a180024002, 0x8040002000401005, 0x0080200028805000, 0x0680080080100004,
            0x4200040820100200, 0x4600020090080904, 0x0200080402004081, 0x0100010008204082,
            0x2000802040008002, 0x0802804000200280, 0x0001003020010048, 0x0005000900201000,
            0x0061000800850050, 0x4802000200083004, 0x485200410c282200, 0x0000800850800100,
            0x0200208005400183, 0x0040010020410a80, 0x0408120040802200, 0x8001030022100088,
            0x0028008008800c00, 0x0000808002002c00, 0x40800400100b0688, 0x8020220034014181,
            0x0500229080004001, 0x4000200080400082, 0x0003001100200040, 0x1050001080800800,
            0x0514008080040800, 0x8040040080020080, 0x18420002000803e4, 0x00004842000400a9,
            0x4810400064800090, 0x0000201000400044, 0x1282801001802007, 0x1000821000800800,
            0x0000980081800400, 0x0800800a00804400, 0x4400084264001110, 0x0acd04410a00048c,
            0x1088804001208008, 0x08b000c0a0104004, 0x8010012000808010, 0x420100241001000a,
            0x0804008028008016, 0x40820090940a0008, 0x0012021008040001, 0x0880244d038a0004,
            0x0440224100820200, 0x4c01082083400500, 0x0408408010220200, 0x8024900080080280,
            0x0820841008010100, 0x8051000804000700, 0x40441002080d0400, 0x1a40800100004080,
            0x8441008000419163, 0x0080c1108100a206, 0x0001a00842001082, 0x20e0500005000921,
            0x0001001008000245, 0x9105000400460801, 0x08060000a4080102, 0x0011802041041882
        };

        constexpr inline const int OrthogonalShifts[64] = {
            52, 53, 53, 53, 53, 53, 53, 52,
            53, 54, 54, 54, 54, 54, 54, 53,
            53, 54, 54, 54, 54, 54, 54, 53,
            53, 54, 54, 54, 54, 54, 54, 53,
            53, 54, 54, 54, 54, 54, 54, 53,
            53, 54, 54, 54, 54, 54, 54, 53,
            53, 54, 54, 54, 54, 54, 54, 53,
            52, 53, 53, 53, 53, 53, 53, 52
        };

        constexpr inline const uint64_t DiagonalMagicNumbers[64] = {
            0x0090240108046100, 0x0010161800508102, 0x0249480501008004, 0x802220820000a000,
            0x241088200c000000, 0x410208064a00c002, 0x0204190808240001, 0x00a0440201822000,
            0x8c00050802080203, 0x0040204201820184, 0x0024040810891210, 0x2056840400800080,
            0x2100420210000200, 0x2000050908c00010, 0x8100040084900810, 0x00100484c1101001,
            0x1710904050820090, 0x02c8022001010200, 0x0810040800202020, 0x0408400c04020888,
            0xa840800400a00000, 0x004280811000a000, 0x00009082c8080800, 0x0001000201820122,
            0x0020060150900208, 0x00501c1052240400, 0x0043100021004200, 0x304200600a008200,
            0x0209001005024000, 0x8041410226100201, 0x030c044201084629, 0x00040840888a0090,
            0x2044024104200404, 0x0088089844240100, 0x0001080210050400, 0x8480401808008200,
            0x2141010400020120, 0x0804010201a84804, 0x2004408200040100, 0x0090810040210400,
            0x0000882010004a02, 0x0030c8421008082c, 0x80013a4050000800, 0x0104482011001800,
            0x0080081020918400, 0x004010a480808500, 0x4128020c10480408, 0x0005560082020100,
            0x0004040402089001, 0x0002004404042000, 0x00611300a0902008, 0x0081801084110101,
            0x8181882020450004, 0x0000400408108081, 0x00100410a2820040, 0x2004034802108000,
            0x0809440084104200, 0x01002200540a0800, 0x803004808400c800, 0x0080000010228800,
            0x8100400018302400, 0x0001000408102110, 0x000020080e10c400, 0x440808010803210a
        };

        constexpr inline const int DiagonalShifts[64] = {
            58, 59, 59, 59, 59, 59, 59, 58,
            59, 59, 59, 59, 59, 59, 59, 59,
            59, 59, 57, 57, 57, 57, 59, 59,
            59, 59, 57, 55, 55, 57, 59, 59,
            59, 59, 57, 55, 55, 57, 59, 59,
            59, 59, 57, 57, 57, 57, 59, 59,
            59, 59, 59, 59, 59, 59, 59, 59,
            58, 59, 59, 59, 59, 59, 59, 58
        };
    }
}
