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
        constexpr inline const Score IsolatedOpen{-10, 13};
        constexpr inline const Score Backward{3, -13};
        constexpr inline const Score BackwardOpen{-21, 16};
        constexpr inline const Score Doubled{-9, 24};
        constexpr inline const Score DoubledPassed{-3, -20};
        constexpr inline const Score ConnectedPassers{-6, 10};

        // pawn structure, indexed by how far the pawn has advanced (1 = starting rank)
        constexpr inline const Score Supported[] = {
            {0, 0}, {0, 0}, {12, 25}, {13, 18},
            {17, 26}, {59, 38}, {144, -27}, {0, 0}
        };

        constexpr inline const Score Phalanx[] = {
            {0, 0}, {3, 6}, {4, 10}, {9, 12},
            {9, 30}, {-20, 34}, {34, 41}, {0, 0}
        };

        constexpr inline const Score Candidate[] = {
            {0, 0}, {0, 0}, {0, 0}, {-4, 34},
            {0, 37}, {-39, 102}, {18, 45}, {0, 0}
        };

        // king pawn shield and open files in front of the king
        constexpr inline const Score ShieldMissing1{-8, 9};
        constexpr inline const Score ShieldMissing2{1, 5};
        constexpr inline const Score KingFileSemi{-10, -9};
        constexpr inline const Score KingFileOpen{-24, -16};

        // passed pawns: base value by advancement, bonus by file
        constexpr inline const Score PassedBase[] = {
            {0, 0}, {3, 43}, {-1, 51}, {-4, 68},
            {18, 71}, {31, 111}, {-8, 161}, {245, 490}
        };

        constexpr inline const Score PassedFile[] = {
            {-7, 5}, {-9, 5}, {-11, -2}, {-25, 1},
            {-17, -5}, {-12, -2}, {-31, 16}, {-19, 7}
        };

        // passed pawns: blocked / path / king distance / rule of the square
        constexpr inline const int PassedBlockedPct = 82;
        constexpr inline const int PassedBehindPct = 67;
        constexpr inline const int KingProxOpp = 25;
        constexpr inline const int KingProxOwn = 4;
        constexpr inline const int PathFree = 64;
        constexpr inline const int PathClear = 32;
        constexpr inline const int PathStop = 8;
        constexpr inline const int PathDefended = 15;
        constexpr inline const int PathDiv = 6;
        constexpr inline const int UnstoppableEg = 230;

        // mobility, indexed by the number of safe squares attacked
        constexpr inline const Score KnightMobility[] = {
            {2, -50}, {21, -3}, {29, 15}, {32, 25},
            {39, 27}, {41, 31}, {45, 30}, {43, 30},
            {47, 21}
        };

        constexpr inline const Score BishopMobility[] = {
            {5, -32}, {19, -12}, {29, 0}, {34, 5},
            {36, 11}, {40, 11}, {41, 13}, {36, 16},
            {35, 15}, {30, 14}, {39, 6}, {16, 12},
            {22, 19}, {184, -44}
        };

        constexpr inline const Score RookMobility[] = {
            {4, -10}, {11, 7}, {15, 24}, {18, 27},
            {14, 32}, {18, 38}, {18, 44}, {19, 45},
            {21, 50}, {17, 54}, {14, 58}, {18, 59},
            {29, 56}, {20, 61}, {15, 66}
        };

        constexpr inline const Score QueenMobility[] = {
            {20, -7}, {15, -4}, {21, -140}, {16, -63},
            {19, -29}, {22, -29}, {19, -18}, {14, 34},
            {17, 26}, {19, 33}, {21, 37}, {23, 40},
            {22, 48}, {25, 54}, {21, 64}, {22, 67},
            {27, 62}, {43, 50}, {12, 85}, {45, 56},
            {44, 47}, {50, 47}, {43, 23}, {57, -13},
            {35, 42}, {36, 44}, {34, 43}, {36, 46}
        };

        // minor pieces
        constexpr inline const Score BishopPair{63, 40};
        constexpr inline const Score KnightFork{-7, 143};
        constexpr inline const Score KnightOutpost{24, 12};
        constexpr inline const Score KnightReach{14, 12};
        constexpr inline const Score BishopOutpost{28, -2};
        constexpr inline const Score BishopReach{17, 0};
        constexpr inline const Score MinorBehind{5, 9};
        constexpr inline const Score KingProtector{-3, 0};
        constexpr inline const Score BadBishop{-1, -2};
        constexpr inline const Score LongDiagonal{22, 12};

        // rooks
        constexpr inline const Score RookOpen{53, -3};
        constexpr inline const Score RookSemi{22, -5};
        constexpr inline const Score TrappedRook{-23, 1};
        constexpr inline const Score RookOnPawn{-16, 7};
        constexpr inline const Score RookBehindPasser{15, 11};

        // king safety: attack units per attacking piece / safe check, scaled by the number of attackers
        constexpr inline const int UnitBishop = -2;
        constexpr inline const int UnitKnight = 21;
        constexpr inline const int UnitRook = 10;
        constexpr inline const int UnitQueen = 21;
        constexpr inline const int CheckKnight = 215;
        constexpr inline const int CheckBishop = 67;
        constexpr inline const int CheckRook = 246;
        constexpr inline const int CheckQueen = 164;
        constexpr inline const int AttackerScale[] = {48, 52, 67, 102, 180, 180, 180, 180, 180};
        constexpr inline const int ZoneHitUnit = 2;
        constexpr inline const int QueenlessPct = 51;
        constexpr inline const int DangerCap = 379;
        constexpr inline const int WeakRingUnit = 37;
        constexpr inline const int KnightDefUnit = -87;
        constexpr inline const int BishopDefUnit = -49;
        constexpr inline const Score FlankAttack{5, -2};

        // threats
        constexpr inline const Score PawnAttackMinor{66, 51};
        constexpr inline const Score PawnAttackRook{96, 5};
        constexpr inline const Score PawnAttackQueen{64, 13};
        constexpr inline const Score MinorAttackRook{45, 14};
        constexpr inline const Score MinorAttackQueen{45, 2};
        constexpr inline const Score RookAttackQueen{71, 25};
        constexpr inline const Score WeakPawnByMinor{3, 10};
        constexpr inline const Score WeakKnightByMinor{15, 28};
        constexpr inline const Score WeakBishopByMinor{20, 27};
        constexpr inline const Score WeakPawnByRook{-2, 11};
        constexpr inline const Score WeakMinorByRook{17, 32};
        constexpr inline const Score WeakRookByRook{6, -9};
        constexpr inline const Score KingThreat{27, 27};
        constexpr inline const Score HangingPiece{10, 3};
        constexpr inline const Score HangingPawn{4, 17};
        constexpr inline const Score Restricted{5, 1};
        constexpr inline const Score PawnPush{18, 12};
        constexpr inline const Score KnightOnQueen{12, -11};
        constexpr inline const Score SliderOnQueen{23, -26};

        // material imbalance: per pawn above / below five
        constexpr inline const Score KnightPerPawn{12, 6};
        constexpr inline const Score RookPerPawn{11, 5};

        // endgame scaling (out of 64) and tempo
        constexpr inline const int ScaleNoPawnsWeakPawns = 4;
        constexpr inline const int ScaleNoPawns = 4;
        constexpr inline const int ScaleOcbLead = 64;
        constexpr inline const int ScaleOcb = 29;
        constexpr inline const int ScaleOcbRooks = 60;
        constexpr inline const int ScaleBase = 39;
        constexpr inline const int ScalePerPawn = 8;
        constexpr inline const int ScaleLastPawnMinors = 16;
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
                30, 59, 31, 96, 59, 72, -51, -82,
                -55, -57, -18, -13, 9, 25, -6, -46,
                -60, -51, -44, -38, -38, -33, -42, -51,
                -74, -68, -58, -42, -42, -48, -53, -63,
                -78, -72, -60, -66, -55, -54, -33, -51,
                -78, -53, -66, -58, -61, -29, -12, -50,
                -46, -46, -46, -46, -46, -46, -46, -46
            },
            // bishop, middlegame
            {
                -42, -32, -82, -111, -111, -82, -32, -42,
                -15, -8, 14, -13, -13, 14, -8, -15,
                13, 35, 34, 38, 38, 34, 35, 13,
                14, 33, 40, 43, 43, 40, 33, 14,
                7, 16, 21, 44, 44, 21, 16, 7,
                14, 14, 11, 15, 15, 11, 14, 14,
                10, 20, 21, 10, 10, 21, 20, 10,
                -19, -1, -6, -12, -12, -6, -1, -19
            },
            // knight, middlegame
            {
                -81, -182, -142, -101, -101, -142, -182, -81,
                -31, -20, 31, 11, 11, 31, -20, -31,
                -7, 18, 41, 35, 35, 41, 18, -7,
                0, 11, 15, 20, 20, 15, 11, 0,
                -10, 6, 14, 12, 12, 14, 6, -10,
                -32, -8, -1, -8, -8, -1, -8, -32,
                -24, -30, -15, -8, -8, -15, -30, -24,
                -74, -28, -43, -31, -31, -43, -28, -74
            },
            // rook, middlegame
            {
                -19, 3, -22, -10, -6, 23, 37, 45,
                -35, -35, -39, -19, -50, -13, -27, 38,
                -51, -25, -46, -35, -38, -17, 40, -18,
                -52, -24, -34, -24, -37, -19, -21, -31,
                -86, -59, -73, -62, -65, -72, -45, -74,
                -88, -60, -72, -71, -71, -59, -43, -65,
                -89, -57, -74, -64, -64, -54, -47, -100,
                -58, -55, -55, -46, -46, -42, -65, -42
            },
            // queen, middlegame
            {
                -48, -26, 20, 8, 8, 20, -26, -48,
                -30, -80, -51, -102, -102, -51, -80, -30,
                -27, -37, -30, -45, -45, -30, -37, -27,
                -45, -45, -33, -56, -56, -33, -45, -45,
                -47, -51, -43, -57, -57, -43, -51, -47,
                -47, -39, -50, -45, -45, -50, -39, -47,
                -36, -43, -28, -28, -28, -28, -43, -36,
                -61, -64, -48, -36, -36, -48, -64, -61
            },
            // king, middlegame
            {
                254, 186, 225, 187, 191, 223, 215, 245,
                66, -3, 34, -1, 0, 35, 24, 52,
                -43, -110, -76, -118, -112, -74, -74, -52,
                29, -38, -8, -48, -45, -11, -8, 14,
                -10, -69, -42, -81, -79, -46, -43, -25,
                29, -28, -4, -20, -16, -6, 8, 10,
                67, 46, 24, 3, 9, 32, 71, 64,
                68, 79, 55, 10, 42, 31, 85, 64
            },
            // pawn, endgame
            {
                -90, -90, -90, -90, -90, -90, -90, -90,
                53, 42, 43, -1, 14, 5, 57, 76,
                10, 7, -17, -37, -38, -39, -22, -8,
                -20, -35, -42, -54, -46, -45, -41, -32,
                -28, -37, -45, -52, -47, -48, -49, -41,
                -40, -44, -45, -40, -37, -41, -60, -52,
                -27, -45, -28, -40, -24, -37, -57, -50,
                -90, -90, -90, -90, -90, -90, -90, -90
            },
            // bishop, endgame
            {
                7, 28, 33, 61, 61, 33, 28, 7,
                9, 26, 32, 45, 45, 32, 26, 9,
                31, 18, 21, 29, 29, 21, 18, 31,
                22, 30, 31, 44, 44, 31, 30, 22,
                9, 26, 41, 37, 37, 41, 26, 9,
                3, 19, 17, 35, 35, 17, 19, 3,
                -18, -9, 7, 22, 22, 7, -9, -18,
                -22, 7, 10, 21, 21, 10, 7, -22
            },
            // knight, endgame
            {
                -29, 46, 58, 63, 63, 58, 46, -29,
                31, 55, 40, 64, 64, 40, 55, 31,
                31, 50, 64, 71, 71, 64, 50, 31,
                54, 66, 82, 90, 90, 82, 66, 54,
                53, 64, 76, 83, 83, 76, 64, 53,
                43, 50, 53, 75, 75, 53, 50, 43,
                26, 42, 45, 52, 52, 45, 42, 26,
                15, 10, 38, 48, 48, 38, 10, 15
            },
            // rook, endgame
            {
                28, 21, 33, 34, 37, 24, 11, 9,
                29, 37, 42, 36, 39, 44, 41, 6,
                36, 27, 34, 32, 33, 25, 14, 25,
                33, 18, 36, 23, 31, 30, 17, 28,
                36, 31, 42, 30, 33, 35, 25, 28,
                23, 14, 20, 26, 23, 15, 2, 9,
                19, 2, 18, 19, 15, 10, -9, 17,
                7, 15, 20, 13, 13, 9, 15, -14
            },
            // queen, endgame
            {
                27, 35, 8, 30, 30, 8, 35, 27,
                28, 100, 86, 145, 145, 86, 100, 28,
                32, 61, 64, 106, 106, 64, 61, 32,
                35, 71, 49, 91, 91, 49, 71, 35,
                23, 62, 43, 73, 73, 43, 62, 23,
                9, 28, 37, 35, 35, 37, 28, 9,
                -50, -7, -18, 2, 2, -18, -7, -50,
                -26, 0, -15, 6, 6, -15, 0, -26
            },
            // king, endgame
            {
                -36, 9, 16, 30, 34, 16, 5, -19,
                6, 45, 53, 70, 72, 55, 38, 16,
                -14, 44, 69, 80, 85, 84, 57, 8,
                -43, 20, 50, 60, 59, 51, 22, -24,
                -51, 8, 45, 57, 57, 34, 7, -28,
                -55, 1, 22, 35, 30, 15, -5, -34,
                -65, -30, 1, 8, 7, -8, -36, -51,
                -113, -63, -41, -30, -43, -35, -64, -92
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
