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
            {103, 105}, {286, 402}, {300, 318}, {439, 678},
            {961, 1143}, {0, 0}
        };

        // pawn structure
        constexpr inline const Score Isolated{-3, -11};
        constexpr inline const Score IsolatedOpen{-6, -7};
        constexpr inline const Score Backward{1, -8};
        constexpr inline const Score BackwardOpen{-16, 0};
        constexpr inline const Score Doubled{-1, -7};
        constexpr inline const Score DoubledPassed{6, -23};
        constexpr inline const Score ConnectedPassers{2, 8};

        // pawn structure, indexed by how far the pawn has advanced (1 = starting rank)
        constexpr inline const Score Supported[] = {
            {0, 0}, {0, 0}, {13, 13}, {15, 8},
            {23, 16}, {27, 56}, {122, 47}, {0, 0}
        };

        constexpr inline const Score Phalanx[] = {
            {0, 0}, {2, 1}, {6, 3}, {8, 9},
            {14, 24}, {12, 87}, {43, 81}, {0, 0}
        };

        constexpr inline const Score Candidate[] = {
            {0, 0}, {0, 0}, {0, 0}, {3, 13},
            {-4, 14}, {-32, 29}, {18, 45}, {0, 0}
        };

        // king pawn shield and open files in front of the king
        constexpr inline const Score ShieldMissing1{-8, 5};
        constexpr inline const Score ShieldMissing2{-4, 1};
        constexpr inline const Score KingFileSemi{-14, 0};
        constexpr inline const Score KingFileOpen{-19, -6};

        // passed pawns: base value by advancement, bonus by file
        constexpr inline const Score PassedBase[] = {
            {0, 0}, {-7, -2}, {-9, 6}, {-12, 28},
            {-2, 41}, {-17, 96}, {-26, 242}, {251, 502}
        };

        constexpr inline const Score PassedFile[] = {
            {5, 18}, {4, 15}, {0, 8}, {2, 4},
            {6, 3}, {14, 8}, {1, 26}, {0, 22}
        };

        // passed pawns: blocked / path / king distance / rule of the square
        constexpr inline const int PassedBlockedPct = 77;
        constexpr inline const int PassedBehindPct = 55;
        constexpr inline const int KingProxOpp = 43;
        constexpr inline const int KingProxOwn = 7;
        constexpr inline const int PathFree = 61;
        constexpr inline const int PathClear = 30;
        constexpr inline const int PathStop = 7;
        constexpr inline const int PathDefended = 17;
        constexpr inline const int PathDiv = 6;
        constexpr inline const int UnstoppableEg = 255;

        // mobility, indexed by the number of safe squares attacked
        constexpr inline const Score KnightMobility[] = {
            {6, -49}, {19, 5}, {27, 21}, {31, 30},
            {36, 36}, {39, 44}, {42, 44}, {44, 44},
            {50, 39}
        };

        constexpr inline const Score BishopMobility[] = {
            {31, -47}, {44, -27}, {51, -10}, {57, 0},
            {58, 7}, {61, 10}, {62, 15}, {59, 17},
            {59, 19}, {59, 17}, {65, 12}, {43, 26},
            {0, 47}, {44, 20}
        };

        constexpr inline const Score RookMobility[] = {
            {-6, -43}, {1, -11}, {5, 8}, {8, 8},
            {5, 16}, {9, 26}, {9, 32}, {12, 33},
            {14, 38}, {12, 44}, {15, 47}, {20, 49},
            {24, 49}, {21, 54}, {38, 49}
        };

        constexpr inline const Score QueenMobility[] = {
            {20, -36}, {18, -36}, {21, -80}, {19, -52},
            {20, -45}, {22, -26}, {19, -7}, {20, 6},
            {20, 14}, {21, 27}, {21, 38}, {24, 39},
            {23, 47}, {26, 53}, {24, 59}, {26, 65},
            {22, 77}, {41, 55}, {30, 71}, {59, 54},
            {50, 58}, {67, 44}, {46, 48}, {95, 15},
            {62, 33}, {64, 49}, {40, 52}, {68, 53}
        };

        // minor pieces
        constexpr inline const Score BishopPair{-36, 84};
        constexpr inline const Score KnightFork{59, 219};
        constexpr inline const Score KnightOutpost{24, 7};
        constexpr inline const Score KnightReach{14, 10};
        constexpr inline const Score BishopOutpost{22, 5};
        constexpr inline const Score BishopReach{16, -1};
        constexpr inline const Score MinorBehind{5, 11};
        constexpr inline const Score KingProtector{-3, 3};
        constexpr inline const Score BadBishop{-1, -3};
        constexpr inline const Score LongDiagonal{15, 23};

        // rooks
        constexpr inline const Score RookOpen{41, -2};
        constexpr inline const Score RookSemi{16, -3};
        constexpr inline const Score TrappedRook{-19, 2};
        constexpr inline const Score RookOnPawn{-2, 5};
        constexpr inline const Score RookBehindPasser{10, 13};

        // king safety: attack units per attacking piece / safe check, scaled by the number of attackers
        constexpr inline const int UnitBishop = -6;
        constexpr inline const int UnitKnight = 17;
        constexpr inline const int UnitRook = 4;
        constexpr inline const int UnitQueen = 0;
        constexpr inline const int CheckKnight = 184;
        constexpr inline const int CheckBishop = 56;
        constexpr inline const int CheckRook = 224;
        constexpr inline const int CheckQueen = 128;
        constexpr inline const int AttackerScale[] = {49, 48, 65, 100, 177, 177, 177, 177, 177};
        constexpr inline const int ZoneHitUnit = 6;
        constexpr inline const int QueenlessPct = 54;
        constexpr inline const int DangerCap = 425;
        constexpr inline const int WeakRingUnit = 35;
        constexpr inline const int KnightDefUnit = -64;
        constexpr inline const int BishopDefUnit = -40;
        constexpr inline const Score FlankAttack{4, -2};

        // threats
        constexpr inline const Score PawnAttackMinor{67, 43};
        constexpr inline const Score PawnAttackRook{105, -6};
        constexpr inline const Score PawnAttackQueen{66, 15};
        constexpr inline const Score MinorAttackRook{47, 11};
        constexpr inline const Score MinorAttackQueen{42, -13};
        constexpr inline const Score RookAttackQueen{57, 12};
        constexpr inline const Score WeakPawnByMinor{1, 10};
        constexpr inline const Score WeakKnightByMinor{13, 34};
        constexpr inline const Score WeakBishopByMinor{16, 28};
        constexpr inline const Score WeakPawnByRook{0, 14};
        constexpr inline const Score WeakMinorByRook{20, 33};
        constexpr inline const Score WeakRookByRook{13, -15};
        constexpr inline const Score KingThreat{-9, 31};
        constexpr inline const Score HangingPiece{10, 17};
        constexpr inline const Score HangingPawn{7, 22};
        constexpr inline const Score Restricted{4, 1};
        constexpr inline const Score PawnPush{16, 11};
        constexpr inline const Score KnightOnQueen{8, -5};
        constexpr inline const Score SliderOnQueen{17, -6};

        // material imbalance: per pawn above / below five
        constexpr inline const Score KnightPerPawn{11, 2};
        constexpr inline const Score RookPerPawn{12, -6};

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
        constexpr inline const Score EnemyRookBehindPasser{-18, -24};
        constexpr inline const Score RookTrapsRookPawn{12, 60};
        constexpr inline const Score RookOnSeventh{-6, -8};
        constexpr inline const Score ConnectedRooks{15, 12};
        constexpr inline const Score PawnIsland{-9, 8};
        constexpr inline const Score Space{6, -19};
        constexpr inline const Score PawnlessFlank{-3, -79};
        constexpr inline const Score QueenInfiltration{7, -11};
        constexpr inline const Score BishopPairPawns{6, -2};
        constexpr inline const Score RookAheadOfPasser[]{{-6, 3}, {20, 12}, {34, 162}};
        constexpr inline const Score PawnStorm[]{{-67, 21}, {-24, 23}, {3, 0}, {4, -3}, {11, -10}};
        constexpr inline const Score BlockedStorm[]{{0, 0}, {-10, -33}, {11, -14}, {16, -19}, {18, -16}};
        constexpr inline const Score BlockedPawnAdvanced[]{{-12, -6}, {-31, -29}};
        constexpr inline const int Tempo = 29;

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
                7, 35, 21, 83, 31, 127, -58, -68,
                -30, -42, -15, -23, 1, 13, -9, -46,
                -63, -67, -57, -58, -52, -51, -63, -64,
                -83, -85, -70, -64, -61, -60, -75, -77,
                -89, -87, -75, -82, -69, -65, -56, -69,
                -84, -71, -74, -72, -77, -46, -42, -67,
                -48, -48, -48, -48, -48, -48, -48, -48
            },
            // bishop, middlegame
            {
                -31, -8, -72, -84, -84, -72, -8, -31,
                -36, -30, 3, -25, -25, 3, -30, -36,
                25, 26, 22, 26, 26, 22, 26, 25,
                21, 38, 32, 33, 33, 32, 38, 21,
                23, 24, 24, 41, 41, 24, 24, 23,
                15, 19, 17, 15, 15, 17, 19, 15,
                13, 21, 24, 11, 11, 24, 21, 13,
                -11, 8, -1, 3, 3, -1, 8, -11
            },
            // knight, middlegame
            {
                -141, -125, -102, -59, -59, -102, -125, -141,
                -53, -42, -5, -20, -20, -5, -42, -53,
                -23, 25, 20, 13, 13, 20, 25, -23,
                4, 15, 9, 19, 19, 9, 15, 4,
                -3, 10, 19, 13, 13, 19, 10, -3,
                -25, 0, -1, -3, -3, -1, 0, -25,
                -21, -14, -9, -5, -5, -9, -14, -21,
                -50, -24, -34, -22, -22, -34, -24, -50
            },
            // rook, middlegame
            {
                -52, -24, -65, -21, -14, -37, -32, -42,
                -27, -13, -20, -12, -4, 0, -42, -21,
                -52, -39, -44, -50, -55, -44, 14, -46,
                -61, -39, -40, -41, -35, -24, -38, -54,
                -72, -51, -57, -49, -43, -46, -21, -61,
                -59, -48, -42, -40, -38, -26, -29, -50,
                -63, -40, -53, -38, -28, -25, -30, -75,
                -57, -50, -49, -38, -37, -36, -57, -38
            },
            // queen, middlegame
            {
                -38, -41, -14, -14, -14, -14, -41, -38,
                -44, -59, -37, -90, -90, -37, -59, -44,
                -23, -22, -17, -38, -38, -17, -22, -23,
                -54, -44, -52, -55, -55, -52, -44, -54,
                -40, -38, -34, -46, -46, -34, -38, -40,
                -46, -26, -37, -34, -34, -37, -26, -46,
                -43, -34, -27, -23, -23, -27, -34, -43,
                -42, -41, -38, -32, -32, -38, -41, -42
            },
            // king, middlegame
            {
                149, 116, 139, 90, 57, 86, 118, 145,
                53, 10, 9, 7, -22, 9, -1, -54,
                -11, -9, 37, -27, 3, 31, 49, -44,
                2, 5, 22, -6, -8, -2, 11, -42,
                -37, 14, 10, -15, -36, 0, 5, -61,
                5, 34, 28, 11, -1, 14, 39, -7,
                33, 60, 30, -6, 7, 35, 71, 52,
                13, 86, 49, -7, 38, 26, 77, 53
            },
            // pawn, endgame
            {
                -93, -93, -93, -93, -93, -93, -93, -93,
                23, 29, 42, 15, 61, -2, 68, 68,
                68, 66, 56, 48, 43, 37, 50, 63,
                32, 24, 20, 19, 19, 17, 23, 27,
                23, 21, 7, 11, 10, 4, 9, 7,
                8, 9, 6, 15, 12, 7, -5, -6,
                21, 9, 25, 22, 38, 15, 1, -4,
                -93, -93, -93, -93, -93, -93, -93, -93
            },
            // bishop, endgame
            {
                -12, 22, 35, 49, 49, 35, 22, -12,
                28, 17, 37, 48, 48, 37, 17, 28,
                21, 28, 12, 37, 37, 12, 28, 21,
                24, 23, 36, 49, 49, 36, 23, 24,
                12, 26, 37, 36, 36, 37, 26, 12,
                13, 27, 11, 39, 39, 11, 27, 13,
                -2, -10, 17, 27, 27, 17, -10, -2,
                -9, 13, 22, 25, 25, 22, 13, -9
            },
            // knight, endgame
            {
                6, 40, 61, 60, 60, 61, 40, 6,
                30, 64, 54, 80, 80, 54, 64, 30,
                33, 50, 71, 81, 81, 71, 50, 33,
                49, 63, 84, 90, 90, 84, 63, 49,
                51, 64, 73, 82, 82, 73, 64, 51,
                45, 48, 56, 76, 76, 56, 48, 45,
                24, 43, 50, 58, 58, 50, 43, 24,
                29, 30, 45, 56, 56, 45, 30, 29
            },
            // rook, endgame
            {
                38, 29, 51, 38, 44, 38, 31, 35,
                38, 35, 39, 35, 30, 45, 55, 38,
                34, 35, 34, 33, 34, 29, 14, 24,
                37, 25, 42, 29, 34, 38, 32, 36,
                37, 36, 40, 31, 30, 32, 26, 24,
                18, 20, 14, 12, 13, 5, 9, 0,
                12, 5, 18, 12, 3, 5, -2, 9,
                10, 14, 18, 7, 6, 6, 12, -13
            },
            // queen, endgame
            {
                33, 57, 50, 58, 58, 50, 57, 33,
                30, 54, 70, 134, 134, 70, 54, 30,
                29, 38, 37, 96, 96, 37, 38, 29,
                58, 79, 72, 89, 89, 72, 79, 58,
                32, 50, 58, 72, 72, 58, 50, 32,
                31, 7, 42, 34, 34, 42, 7, 31,
                1, -12, 4, 2, 2, 4, -12, 1,
                -21, -20, -2, 1, 1, -2, -20, -21
            },
            // king, endgame
            {
                -117, -38, -19, -34, -22, 31, -25, -76,
                -15, 29, 48, 55, 65, 61, 18, 15,
                21, 45, 48, 71, 60, 80, 62, 23,
                6, 43, 49, 63, 56, 60, 42, 13,
                -3, 14, 42, 54, 52, 36, 15, 3,
                -24, 1, 23, 36, 30, 20, 3, -8,
                -45, -25, 5, 15, 10, -4, -25, -39,
                -85, -62, -28, -13, -39, -25, -54, -77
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

        constexpr inline const int RfpMaxDepth = 4;
        constexpr inline const int RfpMargin = 82;
        constexpr inline const int RfpImprovingBonus = 47;

        constexpr inline const int NullMinDepth = 3;
        constexpr inline const float NullMaxEndgameWeight = 0.566f;
        constexpr inline const int NullBaseReduction = 3;
        constexpr inline const int NullDepthDiv = 4;
        constexpr inline const int NullEvalDiv = 69;
        constexpr inline const int NullEvalMaxBonus = 1;

        constexpr inline const int ProbcutMinDepth = 5;
        constexpr inline const int ProbcutMargin = 157;
        constexpr inline const int ProbcutDepthReduction = 4;

        constexpr inline const int IirMinDepth = 4;

        constexpr inline const int LmpMaxDepth = 4;
        constexpr inline const int LmpTable[] = {0, 9, 15, 28, 38};

        constexpr inline const int FutilityMaxDepth = 4;
        constexpr inline const int FutilityBase = 48;
        constexpr inline const int FutilityPerDepth = 61;

        constexpr inline const int SeePruneMaxDepth = 5;
        constexpr inline const int SeePrunePerDepth = 87;
        constexpr inline const int SeeQuietMaxDepth = 6;
        constexpr inline const int SeeQuietPerDepth = 33;

        constexpr inline const int HistoryPruneMaxDepth = 4;
        constexpr inline const int HistoryPrunePerDepth = 4087;
        constexpr inline const int RazorMaxDepth = 3;
        constexpr inline const int RazorPerDepth = 338;

    #pragma region Extensions

        constexpr inline const int SingularMinDepth = 5;
        constexpr inline const int SingularTTDepthMargin = 3;
        constexpr inline const int SingularBetaPerDepth = 1;
        constexpr inline const int SingularDoubleMargin = 27;
        constexpr inline const int MaxExtensionPerMove = 2;

        // a shorter mate is searched for without reductions only this close to it
        constexpr inline const int MateHuntMaxPly = 6;

    #pragma region Reductions

        constexpr inline const int LmrMinDepth = 3;
        constexpr inline const int LmrMinMoveIndex = 1;
        // reduction = base + ln(depth) * ln(move number) / divisor
        constexpr inline const float LmrBase = 0.395f;
        constexpr inline const float LmrDivisor = 1.374f;
        // quiet root moves from this index get a reduced depth
        constexpr inline const unsigned int RootLmrMinMoveIndex = 4;
        constexpr inline const int LmrHistoryDiv = 9100;
        constexpr inline const int LmrHistoryClamp = 2;
        constexpr inline const int LmrDeeperMargin = 63;
        constexpr inline const int LmrShallowerMargin = 15;

    #pragma region History

        constexpr inline const int HistoryBonusMult = 7;
        constexpr inline const int HistoryBonusMax = 1627;
        constexpr inline const int KillerBonus[] = {5209, 3900};

    #pragma region Move Ordering

        constexpr inline const int PromotionMult = 40;
        constexpr inline const int UnderPromotion = -30000;
        constexpr inline const int BadCapture = -20000;
        constexpr inline const int QuietOrderDiv = 8;
        constexpr inline const int WinningCapture = 20000;
        constexpr inline const int EqualCapture = 14000;
        constexpr inline const int LosingCapture = 6000;
        constexpr inline const int SeeSafeCapture = 8000;
        constexpr inline const int CheckBonus = 50;
        constexpr inline const int CastleBonus = 50;

    #pragma region Quiescence

        constexpr inline const int DeltaMargin = 224;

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
