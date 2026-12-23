#pragma once

#include <cstdint>

#include "Chess/Shared.hpp"

// all tuning numbers live here
namespace Chess::Tables {
#pragma region Eval Weights

    namespace Eval {
        struct Score {
            int mg{0};
            int eg{0};

            constexpr Score() = default;
            constexpr Score(int m, int e) : mg(m), eg(e) {}

            constexpr Score& operator+=(const Score& o) noexcept {
                mg += o.mg; eg += o.eg; return *this;
            }
            constexpr Score& operator-=(const Score& o) noexcept {
                mg -= o.mg; eg -= o.eg; return *this;
            }
        };

        constexpr Score operator+(Score a, const Score& b) noexcept {
            return a += b;
        }

        constexpr Score operator-(Score a, const Score& b) noexcept {
            return a -= b;
        }

        constexpr Score operator*(const Score& a, int k) noexcept {
            return Score(a.mg * k, a.eg * k);
        }

        // material (middlegame, endgame), indexed by piece type: pawn, bishop, knight, rook, queen, king
        constexpr inline const Score PieceValue[] = {
            {100, 100}, {278, 365}, {288, 291}, {411, 621},
            {838, 1103}, {0, 0}
        };

        // pawn structure
        constexpr inline const Score Isolated{0, -14};
        constexpr inline const Score IsolatedOpen{-7, 2};
        constexpr inline const Score Backward{3, -11};
        constexpr inline const Score BackwardOpen{-18, 7};
        constexpr inline const Score Doubled{-7, 13};
        constexpr inline const Score DoubledPassed{0, -13};
        constexpr inline const Score ConnectedPassers{1, 7};

        // pawn structure, indexed by how far the pawn has advanced (1 = starting rank)
        constexpr inline const Score Supported[] = {
            {0, 0}, {0, 0}, {13, 18}, {13, 13},
            {21, 20}, {45, 48}, {147, -13}, {0, 0}
        };

        constexpr inline const Score Phalanx[] = {
            {0, 0}, {3, 3}, {6, 5}, {8, 9},
            {11, 26}, {-11, 57}, {35, 44}, {0, 0}
        };

        constexpr inline const Score Candidate[] = {
            {0, 0}, {0, 0}, {0, 0}, {-1, 22},
            {-4, 27}, {-30, 94}, {18, 45}, {0, 0}
        };

        // king pawn shield and open files in front of the king
        constexpr inline const Score ShieldMissing1{-7, 7};
        constexpr inline const Score ShieldMissing2{-3, 4};
        constexpr inline const Score KingFileSemi{-11, -5};
        constexpr inline const Score KingFileOpen{-17, -11};

        // passed pawns: base value by advancement, bonus by file
        constexpr inline const Score PassedBase[] = {
            {0, 0}, {0, 24}, {-3, 29}, {-4, 46},
            {12, 52}, {17, 112}, {-9, 155}, {245, 490}
        };

        constexpr inline const Score PassedFile[] = {
            {-8, 5}, {-11, 5}, {-14, -1}, {-18, 0},
            {-13, -4}, {-7, -2}, {-16, 12}, {-17, 8}
        };

        // passed pawns: blocked / path / king distance / rule of the square
        constexpr inline const int PassedBlockedPct = 88;
        constexpr inline const int PassedBehindPct = 73;
        constexpr inline const int KingProxOpp = 25;
        constexpr inline const int KingProxOwn = 4;
        constexpr inline const int PathFree = 64;
        constexpr inline const int PathClear = 32;
        constexpr inline const int PathStop = 8;
        constexpr inline const int PathDefended = 15;
        constexpr inline const int PathDiv = 6;
        constexpr inline const int UnstoppableEg = 218;

        // mobility, indexed by the number of safe squares attacked
        constexpr inline const Score KnightMobility[] = {
            {8, -51}, {23, 0}, {30, 15}, {33, 23},
            {40, 27}, {41, 32}, {46, 31}, {44, 33},
            {47, 29}
        };

        constexpr inline const Score BishopMobility[] = {
            {15, -40}, {28, -22}, {36, -6}, {40, 0},
            {42, 7}, {46, 8}, {46, 12}, {43, 14},
            {41, 16}, {39, 14}, {48, 7}, {26, 18},
            {19, 19}, {172, -35}
        };

        constexpr inline const Score RookMobility[] = {
            {11, -19}, {17, 4}, {21, 23}, {24, 24},
            {20, 31}, {24, 39}, {24, 45}, {26, 45},
            {30, 51}, {26, 55}, {24, 60}, {29, 61},
            {36, 61}, {28, 70}, {27, 71}
        };

        constexpr inline const Score QueenMobility[] = {
            {19, -8}, {17, -6}, {23, -130}, {18, -60},
            {21, -32}, {23, -24}, {19, -8}, {16, 26},
            {19, 23}, {20, 33}, {21, 39}, {24, 43},
            {21, 48}, {25, 51}, {22, 58}, {21, 64},
            {21, 63}, {41, 48}, {15, 76}, {46, 54},
            {45, 48}, {55, 48}, {46, 26}, {70, 3},
            {36, 41}, {38, 45}, {34, 43}, {38, 47}
        };

        // minor pieces
        constexpr inline const Score BishopPair{22, 34};
        constexpr inline const Score KnightFork{0, 143};
        constexpr inline const Score KnightOutpost{26, 6};
        constexpr inline const Score KnightReach{14, 9};
        constexpr inline const Score BishopOutpost{27, 1};
        constexpr inline const Score BishopReach{18, 0};
        constexpr inline const Score MinorBehind{4, 11};
        constexpr inline const Score KingProtector{-3, 1};
        constexpr inline const Score BadBishop{-1, -2};
        constexpr inline const Score LongDiagonal{19, 17};

        // rooks
        constexpr inline const Score RookOpen{51, -7};
        constexpr inline const Score RookSemi{21, -8};
        constexpr inline const Score TrappedRook{-21, 1};
        constexpr inline const Score RookOnPawn{-12, 7};
        constexpr inline const Score RookBehindPasser{16, 6};

        // king safety: attack units per attacking piece / safe check, scaled by the number of attackers
        constexpr inline const int UnitBishop = -8;
        constexpr inline const int UnitKnight = 21;
        constexpr inline const int UnitRook = 10;
        constexpr inline const int UnitQueen = 9;
        constexpr inline const int CheckKnight = 215;
        constexpr inline const int CheckBishop = 55;
        constexpr inline const int CheckRook = 234;
        constexpr inline const int CheckQueen = 158;
        constexpr inline const int AttackerScale[] = {48, 52, 67, 102, 180, 180, 180, 180, 180};
        constexpr inline const int ZoneHitUnit = 2;
        constexpr inline const int QueenlessPct = 51;
        constexpr inline const int DangerCap = 391;
        constexpr inline const int WeakRingUnit = 37;
        constexpr inline const int KnightDefUnit = -87;
        constexpr inline const int BishopDefUnit = -49;
        constexpr inline const Score FlankAttack{5, -3};

        // threats
        constexpr inline const Score PawnAttackMinor{65, 43};
        constexpr inline const Score PawnAttackRook{93, 1};
        constexpr inline const Score PawnAttackQueen{63, 11};
        constexpr inline const Score MinorAttackRook{42, 12};
        constexpr inline const Score MinorAttackQueen{39, -3};
        constexpr inline const Score RookAttackQueen{59, 19};
        constexpr inline const Score WeakPawnByMinor{2, 9};
        constexpr inline const Score WeakKnightByMinor{14, 32};
        constexpr inline const Score WeakBishopByMinor{16, 28};
        constexpr inline const Score WeakPawnByRook{-2, 12};
        constexpr inline const Score WeakMinorByRook{18, 30};
        constexpr inline const Score WeakRookByRook{13, -11};
        constexpr inline const Score KingThreat{18, 24};
        constexpr inline const Score HangingPiece{8, 4};
        constexpr inline const Score HangingPawn{4, 14};
        constexpr inline const Score Restricted{5, 0};
        constexpr inline const Score PawnPush{17, 10};
        constexpr inline const Score KnightOnQueen{9, -7};
        constexpr inline const Score SliderOnQueen{19, -9};

        // material imbalance: per pawn above / below five
        constexpr inline const Score KnightPerPawn{13, 5};
        constexpr inline const Score RookPerPawn{9, 0};

        // endgame scaling (out of 64) and tempo
        constexpr inline const int ScaleNoPawnsWeakPawns = 4;
        constexpr inline const int ScaleNoPawns = 4;
        constexpr inline const int ScaleOcbLead = 64;
        constexpr inline const int ScaleOcb = 29;
        constexpr inline const int ScaleOcbRooks = 48;
        constexpr inline const int ScaleBase = 33;
        constexpr inline const int ScalePerPawn = 8;
        constexpr inline const int ScaleLastPawnMinors = 16;

        constexpr inline const Score EnemyRookBehindPasser = {-6, -14};
        constexpr inline const Score RookTrapsRookPawn = {3, 15};
        constexpr inline const Score RookOnSeventh = {5, -6};
        constexpr inline const Score ConnectedRooks = {15, 13};
        constexpr inline const Score PawnIsland = {-5, 11};
        constexpr inline const Score Space = {0, -14};
        constexpr inline const Score PawnlessFlank = {-4, -59};
        constexpr inline const Score QueenInfiltration = {-1, -17};
        constexpr inline const Score BishopPairPawns = {2, 1};
        constexpr inline const Score RookAheadOfPasser[] = {{-3, -2}, {3, 6}, {7, 29}};
        constexpr inline const Score PawnStorm[] = {{-1, 16}, {-8, 25}, {4, 3}, {4, -3}, {12, -11}};
        constexpr inline const Score BlockedStorm[] = {{0, 0}, {-6, -21}, {5, -13}, {14, -16}, {12, -13}};
        constexpr inline const Score BlockedPawnAdvanced[] = {{-13, -1}, {-11, 1}};
        constexpr inline const int Tempo = 34;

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
                -46, -46, -46, -46, -46, -46, -46, -46,
                26, 53, 30, 95, 60, 72, -44, -78,
                -42, -54, -17, -16, 12, 19, -9, -45,
                -51, -48, -40, -34, -31, -35, -45, -49,
                -70, -68, -60, -44, -44, -49, -57, -65,
                -75, -73, -64, -68, -58, -54, -39, -54,
                -74, -54, -66, -61, -66, -36, -22, -53,
                -46, -46, -46, -46, -46, -46, -46, -46
            },
            // bishop, middlegame
            {
                -35, -26, -77, -104, -104, -77, -26, -35,
                -22, -16, 7, -14, -14, 7, -16, -22,
                24, 33, 25, 32, 32, 25, 33, 24,
                21, 39, 36, 37, 37, 36, 39, 21,
                18, 23, 26, 43, 43, 26, 23, 18,
                16, 18, 16, 17, 17, 16, 18, 16,
                15, 23, 25, 14, 14, 25, 23, 15,
                -16, 5, -2, 0, 0, -2, 5, -16
            },
            // knight, middlegame
            {
                -89, -176, -130, -92, -92, -130, -176, -89,
                -39, -27, 20, 2, 2, 20, -27, -39,
                -12, 19, 32, 26, 26, 32, 19, -12,
                -1, 12, 9, 18, 18, 9, 12, -1,
                -6, 8, 15, 12, 12, 15, 8, -6,
                -27, -5, 1, -6, -6, 1, -5, -27,
                -21, -23, -12, -6, -6, -12, -23, -21,
                -66, -24, -38, -23, -23, -38, -24, -66
            },
            // rook, middlegame
            {
                -27, -2, -29, -12, -11, 15, 30, 35,
                -35, -28, -33, -18, -42, -11, -36, 26,
                -48, -29, -43, -36, -41, -23, 35, -27,
                -55, -28, -34, -28, -37, -18, -25, -39,
                -82, -59, -68, -61, -58, -64, -37, -71,
                -77, -57, -61, -59, -56, -43, -39, -58,
                -73, -52, -65, -52, -45, -41, -39, -87,
                -61, -56, -56, -46, -45, -40, -64, -44
            },
            // queen, middlegame
            {
                -41, -27, 19, 6, 6, 19, -27, -41,
                -41, -73, -51, -99, -99, -51, -73, -41,
                -23, -33, -32, -43, -43, -32, -33, -23,
                -47, -44, -38, -58, -58, -38, -44, -47,
                -46, -49, -42, -56, -56, -42, -49, -46,
                -45, -35, -46, -40, -40, -46, -35, -45,
                -37, -42, -30, -28, -28, -30, -42, -37,
                -53, -54, -44, -36, -36, -44, -54, -53
            },
            // king, middlegame
            {
                251, 182, 220, 181, 184, 217, 211, 241,
                65, -4, 30, -3, -5, 32, 20, 46,
                -38, -102, -70, -114, -108, -68, -62, -50,
                31, -34, -8, -49, -46, -13, -6, 8,
                -8, -58, -37, -75, -76, -42, -35, -31,
                30, -17, 1, -17, -13, -2, 20, 3,
                62, 53, 26, -2, 7, 36, 71, 61,
                56, 81, 51, 0, 38, 28, 81, 58
            },
            // pawn, endgame
            {
                -90, -90, -90, -90, -90, -90, -90, -90,
                43, 35, 38, 2, 25, 7, 57, 71,
                7, 6, -14, -29, -29, -28, -18, -6,
                -6, -18, -23, -30, -26, -24, -20, -16,
                -13, -18, -26, -30, -27, -30, -29, -26,
                -24, -26, -27, -22, -22, -28, -41, -38,
                -14, -27, -11, -20, -3, -20, -37, -34,
                -90, -90, -90, -90, -90, -90, -90, -90
            },
            // bishop, endgame
            {
                1, 27, 32, 55, 55, 32, 27, 1,
                17, 16, 33, 40, 40, 33, 16, 17,
                23, 22, 17, 31, 31, 17, 22, 23,
                20, 23, 31, 42, 42, 31, 23, 20,
                12, 22, 35, 33, 33, 35, 22, 12,
                10, 21, 12, 33, 33, 12, 21, 10,
                -10, -10, 11, 21, 21, 11, -10, -10,
                -14, 10, 15, 19, 19, 15, 10, -14
            },
            // knight, endgame
            {
                -21, 50, 64, 66, 66, 64, 50, -21,
                29, 58, 43, 68, 68, 43, 58, 29,
                31, 51, 64, 74, 74, 64, 51, 31,
                52, 62, 81, 85, 85, 81, 62, 52,
                48, 61, 70, 78, 78, 70, 61, 48,
                42, 46, 52, 71, 71, 52, 46, 42,
                24, 44, 45, 52, 52, 45, 44, 24,
                20, 20, 43, 49, 49, 43, 20, 20
            },
            // rook, endgame
            {
                28, 22, 35, 32, 36, 22, 12, 8,
                34, 32, 38, 32, 36, 41, 41, 14,
                30, 27, 32, 28, 29, 22, 10, 19,
                31, 19, 37, 23, 33, 31, 21, 27,
                38, 36, 44, 32, 34, 36, 29, 29,
                23, 21, 21, 22, 19, 14, 10, 8,
                17, 8, 21, 18, 12, 10, -2, 17,
                10, 16, 19, 12, 11, 8, 16, -11
            },
            // queen, endgame
            {
                32, 35, 12, 33, 33, 12, 35, 32,
                27, 80, 80, 141, 141, 80, 80, 27,
                29, 56, 60, 100, 100, 60, 56, 29,
                45, 72, 56, 91, 91, 56, 72, 45,
                27, 58, 49, 70, 70, 49, 58, 27,
                16, 21, 40, 32, 32, 40, 21, 16,
                -37, -9, -5, 1, 1, -5, -9, -37,
                -20, -4, -9, 6, 6, -9, -4, -20
            },
            // king, endgame
            {
                -44, 2, 8, 18, 23, 15, 1, -24,
                3, 39, 46, 63, 64, 52, 29, 9,
                -4, 49, 62, 74, 73, 83, 66, 18,
                -25, 30, 45, 57, 52, 49, 30, -13,
                -33, 16, 41, 54, 51, 32, 13, -15,
                -40, 4, 19, 33, 24, 13, -4, -22,
                -62, -29, -2, 7, 2, -12, -34, -47,
                -109, -66, -37, -24, -44, -32, -61, -84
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

        // values used by SEE and move ordering, the eval's material averaged over the phases,
        // indexed by piece type: pawn, bishop, knight, rook, queen, king
        constexpr inline const int PieceValue[] = {
            (Eval::PieceValue[0].mg + Eval::PieceValue[0].eg) / 2,
            (Eval::PieceValue[1].mg + Eval::PieceValue[1].eg) / 2,
            (Eval::PieceValue[2].mg + Eval::PieceValue[2].eg) / 2,
            (Eval::PieceValue[3].mg + Eval::PieceValue[3].eg) / 2,
            (Eval::PieceValue[4].mg + Eval::PieceValue[4].eg) / 2,
            0
        };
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
        constexpr inline const float EaseMarginScale = 1.f;
        constexpr inline const float EaseLmpScale = 2.f;
        constexpr inline const int DesperationStart = 200;
        constexpr inline const int DesperationRange = 400;

        constexpr inline const int RfpMaxDepth = 6;
        constexpr inline const int RfpMargin = 97;
        constexpr inline const int RfpImprovingBonus = 57;

        constexpr inline const int NullMinDepth = 3;
        constexpr inline const float NullMaxEndgameWeight = 0.6f;
        constexpr inline const int NullBaseReduction = 3;
        constexpr inline const int NullDepthDiv = 4;
        constexpr inline const int NullEvalDiv = 184;
        constexpr inline const int NullEvalMaxBonus = 2;

        constexpr inline const int ProbcutMinDepth = 5;
        constexpr inline const int ProbcutMargin = 177;
        constexpr inline const int ProbcutDepthReduction = 4;

        constexpr inline const int IirMinDepth = 4;

        constexpr inline const int LmpMaxDepth = 4;
        constexpr inline const int LmpTable[] = {0, 8, 12, 18, 24};

        constexpr inline const int FutilityMaxDepth = 5;
        constexpr inline const int FutilityBase = 92;
        constexpr inline const int FutilityPerDepth = 84;

        constexpr inline const int SeePruneMaxDepth = 5;
        constexpr inline const int SeePrunePerDepth = 78;
        constexpr inline const int SeeQuietMaxDepth = 6;
        constexpr inline const int SeeQuietPerDepth = 60;

    #pragma region Extensions

        constexpr inline const int SingularMinDepth = 6;
        constexpr inline const int SingularTTDepthMargin = 3;
        constexpr inline const int SingularBetaPerDepth = 2;
        constexpr inline const int SingularDoubleMargin = 45;
        constexpr inline const int MaxExtensionPerMove = 2;

    #pragma region Reductions

        constexpr inline const int LmrMinDepth = 3;
        constexpr inline const int LmrMinMoveIndex = 2;
        // reduction = base + ln(depth) * ln(move number) / divisor
        constexpr inline const float LmrBase = 0.438f;
        constexpr inline const float LmrDivisor = 1.573f;
        // quiet root moves from this index get a reduced depth
        constexpr inline const unsigned int RootLmrMinMoveIndex = 3;
        constexpr inline const int LmrHistoryDiv = 5098;
        constexpr inline const int LmrHistoryClamp = 2;

    #pragma region History

        constexpr inline const int HistoryBonusMult = 3;
        constexpr inline const int HistoryBonusMax = 1600;
        constexpr inline const int KillerBonus[] = {5000, 4000};

    #pragma region Move Ordering

        constexpr inline const int PromotionMult = 40;
        constexpr inline const int UnderPromotion = -30000;
        constexpr inline const int BadCapture = -20000;
        constexpr inline const int QuietOrderDiv = 8;
        constexpr inline const int HistoryPruneMaxDepth = 4;
        constexpr inline const int HistoryPrunePerDepth = 4000;
        constexpr inline const int RazorMaxDepth = 3;
        constexpr inline const int RazorPerDepth = 280;
        constexpr inline const int LmrDeeperMargin = 60;
        constexpr inline const int LmrShallowerMargin = 10;
        constexpr inline const int WinningCapture = 20000;
        constexpr inline const int EqualCapture = 14000;
        constexpr inline const int LosingCapture = 6000;
        constexpr inline const int SeeSafeCapture = 8000;
        constexpr inline const int CheckBonus = 50;
        constexpr inline const int CastleBonus = 50;

    #pragma region Quiescence

        constexpr inline const int DeltaMargin = 216;

    #pragma region Root

        constexpr inline const int AspirationMinDepth = 4;
        constexpr inline const int AspirationDelta = 21;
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
