#pragma once

#include <cstdint>

#include "Chess/Shared.hpp"

// every hardcoded number the engine is tuned with lives here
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

        // Material (middlegame, endgame), indexed by piece type: pawn, bishop, knight, rook, queen, king
        constexpr Score PieceValue[] = {
            {100, 100}, {278, 365}, {288, 291}, {411, 621},
            {838, 1103}, {0, 0}
        };

        // Pawn structure
        constexpr Score Isolated{-1, -17};
        constexpr Score IsolatedOpen{-3, 16};
        constexpr Score Backward{-14, -11};
        constexpr Score BackwardOpen{-2, 40};
        constexpr Score Doubled{-12, 10};
        constexpr Score DoubledPassed{-12, -34};
        constexpr Score ConnectedPassers{-15, 20};

        // Pawn structure, indexed by how far the pawn has advanced (1 = starting rank)
        constexpr Score Supported[] = {
            {0, 0}, {0, 0}, {10, 22}, {6, 15},
            {26, 22}, {82, 12}, {141, -40}, {0, 0}
        };

        constexpr Score Phalanx[] = {
            {0, 0}, {1, 6}, {8, 10}, {8, 12},
            {4, 37}, {-33, 0}, {34, 38}, {0, 0}
        };

        constexpr Score Candidate[] = {
            {0, 0}, {0, 0}, {0, 0}, {-5, 50},
            {-3, 36}, {-58, 110}, {18, 45}, {0, 0}
        };

        // King pawn shield and open files in front of the king
        constexpr Score ShieldMissing1{-5, 7};
        constexpr Score ShieldMissing2{-2, -3};
        constexpr Score KingFileSemi{-3, -10};
        constexpr Score KingFileOpen{-30, -15};

        // Passed pawns: base value by advancement, bonus by file
        constexpr Score PassedBase[] = {
            {0, 0}, {28, 51}, {27, 86}, {24, 123},
            {48, 145}, {70, 147}, {3, 225}, {245, 490}
        };

        constexpr Score PassedFile[] = {
            {5, 4}, {24, 2}, {29, -8}, {-16, -3},
            {-14, -1}, {-26, -15}, {-71, 6}, {-11, 21}
        };

        // Passed pawns: blocked / path / king distance / rule of the square
        constexpr int PassedBlockedPct = 63;
        constexpr int PassedBehindPct = 73;
        constexpr int KingProxOpp = 19;
        constexpr int KingProxOwn = 3;
        constexpr int PathFree = 69;
        constexpr int PathClear = 43;
        constexpr int PathStop = 11;
        constexpr int PathDefended = 14;
        constexpr int PathDiv = 6;
        constexpr int UnstoppableEg = 230;

        // Mobility, indexed by the number of safe squares attacked
        constexpr Score KnightMobility[] = {
            {-8, -49}, {1, -17}, {8, -5}, {7, 22},
            {16, 16}, {14, 23}, {19, 26}, {25, 11},
            {33, 7}
        };

        constexpr Score BishopMobility[] = {
            {-7, -19}, {15, 16}, {16, 14}, {18, 36},
            {22, 27}, {21, 27}, {27, 17}, {22, 43},
            {30, 20}, {5, 37}, {33, 23}, {-1, 10},
            {27, 26}, {196, -41}
        };

        constexpr Score RookMobility[] = {
            {-21, 2}, {-8, 12}, {3, 22}, {4, 36},
            {1, 30}, {12, 19}, {11, 28}, {16, 33},
            {9, 43}, {7, 45}, {-1, 49}, {2, 46},
            {23, 38}, {13, 32}, {14, 36}
        };

        constexpr Score QueenMobility[] = {
            {32, -7}, {14, -3}, {11, -150}, {7, -69},
            {2, -28}, {3, -39}, {1, -40}, {3, 39},
            {6, 21}, {2, 17}, {7, 16}, {15, 21},
            {23, 31}, {23, 40}, {19, 60}, {22, 52},
            {27, 42}, {33, 29}, {1, 76}, {26, 30},
            {26, 16}, {29, 20}, {32, 5}, {31, -50},
            {33, 39}, {33, 40}, {34, 43}, {35, 45}
        };

        // Minor pieces
        constexpr Score BishopPair{45, 68};
        constexpr Score KnightFork{-14, 143};
        constexpr Score KnightOutpost{12, 23};
        constexpr Score KnightReach{12, 18};
        constexpr Score BishopOutpost{30, -11};
        constexpr Score BishopReach{7, 3};
        constexpr Score MinorBehind{3, -1};
        constexpr Score KingProtector{-4, 4};
        constexpr Score BadBishop{-2, -1};
        constexpr Score LongDiagonal{11, 13};

        // Rooks
        constexpr Score RookOpen{17, 19};
        constexpr Score RookSemi{1, 18};
        constexpr Score TrappedRook{-13, 7};
        constexpr Score RookOnPawn{-10, 3};
        constexpr Score RookBehindPasser{15, 12};

        // King safety: attack units per attacking piece / safe check, scaled by the number of attackers
        constexpr int UnitBishop = -2;
        constexpr int UnitKnight = 12;
        constexpr int UnitRook = 15;
        constexpr int UnitQueen = 45;
        constexpr int CheckKnight = 95;
        constexpr int CheckBishop = 85;
        constexpr int CheckRook = 204;
        constexpr int CheckQueen = 80;
        constexpr int AttackerScale[] = {24, 40, 62, 114, 144, 100, 100, 100, 100};
        constexpr int ZoneHitUnit = 1;
        constexpr int QueenlessPct = 69;
        constexpr int DangerCap = 205;
        constexpr int WeakRingUnit = 24;
        constexpr int KnightDefUnit = -39;
        constexpr int BishopDefUnit = -7;
        constexpr Score FlankAttack{3, -2};

        // Threats
        constexpr Score PawnAttackMinor{79, 96};
        constexpr Score PawnAttackRook{98, 20};
        constexpr Score PawnAttackQueen{58, 19};
        constexpr Score MinorAttackRook{59, 41};
        constexpr Score MinorAttackQueen{56, 15};
        constexpr Score RookAttackQueen{105, 47};
        constexpr Score WeakPawnByMinor{4, 9};
        constexpr Score WeakKnightByMinor{11, 10};
        constexpr Score WeakBishopByMinor{36, 19};
        constexpr Score WeakPawnByRook{3, 11};
        constexpr Score WeakMinorByRook{15, 25};
        constexpr Score WeakRookByRook{-7, -11};
        constexpr Score KingThreat{60, 28};
        constexpr Score HangingPiece{28, 20};
        constexpr Score HangingPawn{12, 19};
        constexpr Score Restricted{5, 8};
        constexpr Score PawnPush{16, 22};
        constexpr Score KnightOnQueen{18, 4};
        constexpr Score SliderOnQueen{20, -1};

        // Material imbalance: per pawn above / below five
        constexpr Score KnightPerPawn{11, 9};
        constexpr Score RookPerPawn{-4, -1};

        // Endgame scaling (out of 64) and tempo
        constexpr int ScaleNoPawnsWeakPawns = 19;
        constexpr int ScaleNoPawns = 31;
        constexpr int ScaleOcbLead = 21;
        constexpr int ScaleOcb = 29;
        constexpr int ScaleOcbRooks = 39;
        constexpr int ScaleBase = 42;
        constexpr int ScalePerPawn = 7;
        constexpr int Tempo = 27;

        // how much a piece counts towards the game phase, indexed by piece type
        constexpr inline int PhaseWeight[6] = {0, 1, 1, 2, 4, 0};

        // a full board: 2 queens, 4 rooks and 8 minor pieces
        static_assert(PhaseWeight[1] == PhaseWeight[2]);
        constexpr inline int MaxPhase = 2 * PhaseWeight[4] + 4 * PhaseWeight[3] + 8 * PhaseWeight[1];
    }

#pragma region Piece Square Tables

    namespace Pst {
        constexpr int16_t Table[12][Ranks * Files] = {
            // Pawn, middlegame
            {
                -46, -46, -46, -46, -46, -46, -46, -46,
                33, 68, 34, 98, 57, 73, -61, -86,
                -71, -45, -5, 4, 5, 28, -3, -44,
                -81, -53, -44, -39, -20, -29, -28, -47,
                -96, -60, -61, -35, -41, -52, -38, -67,
                -97, -66, -61, -64, -48, -60, -23, -51,
                -94, -60, -65, -76, -57, -28, 6, -48,
                -46, -46, -46, -46, -46, -46, -46, -46
            },
            // Bishop, middlegame
            {
                -55, -38, -88, -116, -116, -88, -38, -55,
                -1, 16, 26, -5, -5, 26, 16, -1,
                -11, 34, 50, 45, 45, 50, 34, -11,
                -1, 6, 45, 65, 65, 45, 6, -1,
                -16, 3, 5, 42, 42, 5, 3, -16,
                6, 2, 0, 9, 9, 0, 2, 6,
                4, 19, 15, -5, -5, 15, 19, 4,
                -18, -5, -27, -22, -22, -27, -5, -18
            },
            // Knight, middlegame
            {
                -80, -188, -162, -114, -114, -162, -188, -80,
                -18, -13, 43, 22, 22, 43, -13, -18,
                -1, 11, 45, 43, 43, 45, 11, -1,
                0, -9, 21, 23, 23, 21, -9, 0,
                -20, -5, -3, 2, 2, -3, -5, -20,
                -40, -25, -20, -10, -10, -20, -25, -40,
                -32, -36, -26, -19, -19, -26, -36, -32,
                -82, -50, -53, -49, -49, -53, -50, -82
            },
            // Rook, middlegame
            {
                -11, 7, -11, -2, 2, 33, 44, 58,
                -46, -40, -43, -18, -56, -14, -13, 46,
                -52, -21, -47, -29, -28, -9, 46, -1,
                -44, -17, -37, -15, -34, -20, -17, -12,
                -76, -57, -74, -53, -69, -72, -54, -66,
                -91, -60, -82, -73, -85, -75, -44, -60,
                -101, -70, -84, -77, -92, -75, -59, -100,
                -79, -60, -78, -53, -76, -72, -81, -102
            },
            // Queen, middlegame
            {
                -67, -28, 17, 8, 8, 17, -28, -67,
                -7, -88, -48, -105, -105, -48, -88, -7,
                -39, -37, -30, -47, -47, -30, -37, -39,
                -29, -44, -29, -40, -40, -29, -44, -29,
                -49, -61, -52, -55, -55, -52, -61, -49,
                -60, -62, -62, -67, -67, -62, -62, -60,
                -40, -57, -41, -51, -51, -41, -57, -40,
                -89, -101, -75, -65, -65, -75, -101, -89
            },
            // King, middlegame
            {
                257, 189, 229, 192, 196, 227, 217, 247,
                66, -2, 38, 1, 5, 36, 26, 56,
                -49, -117, -77, -114, -110, -79, -89, -59,
                24, -44, -4, -41, -37, -6, -16, 14,
                -14, -82, -42, -79, -75, -44, -54, -24,
                25, -43, -3, -15, -11, -5, -15, 15,
                74, 31, 21, 9, 13, 19, 59, 64,
                86, 68, 58, 21, 25, 56, 96, 76
            },
            // Pawn, endgame
            {
                -90, -90, -90, -90, -90, -90, -90, -90,
                67, 60, 56, 2, 2, 10, 66, 86,
                18, 22, -10, -34, -39, -57, -14, 1,
                -45, -56, -76, -89, -91, -94, -78, -59,
                -67, -70, -88, -94, -90, -94, -85, -74,
                -77, -75, -93, -82, -82, -91, -85, -80,
                -68, -66, -75, -69, -64, -78, -81, -77,
                -90, -90, -90, -90, -90, -90, -90, -90
            },
            // Bishop, endgame
            {
                13, 30, 36, 80, 80, 36, 30, 13,
                -5, 56, 35, 69, 69, 35, 56, -5,
                45, -1, 35, 24, 24, 35, -1, 45,
                8, 59, 26, 69, 69, 26, 59, 8,
                -6, 43, 71, 58, 58, 71, 43, -6,
                -9, 15, 42, 61, 61, 42, 15, -9,
                -28, -3, -7, 48, 48, -7, -3, -28,
                -37, 6, -4, 46, 46, -4, 6, -37
            },
            // Knight, endgame
            {
                -43, 38, 37, 49, 49, 37, 38, -43,
                34, 46, 33, 59, 59, 33, 46, 34,
                28, 35, 48, 58, 58, 48, 35, 28,
                49, 74, 79, 98, 98, 79, 74, 49,
                62, 66, 87, 106, 106, 87, 66, 62,
                44, 56, 63, 97, 97, 63, 56, 44,
                30, 36, 44, 55, 55, 44, 36, 30,
                8, -20, 23, 37, 37, 23, -20, 8
            },
            // Rook, endgame
            {
                16, 12, 32, 43, 43, 32, 12, 16,
                -10, 56, 58, 53, 53, 58, 56, -10,
                43, 23, 35, 46, 46, 35, 23, 43,
                32, 10, 24, 27, 27, 24, 10, 32,
                27, 11, 35, 28, 28, 35, 11, 27,
                16, -18, 12, 39, 39, 12, -18, 16,
                19, -25, 1, 16, 16, 1, -25, 19,
                -36, 4, 18, 21, 21, 18, 4, -36
            },
            // Queen, endgame
            {
                6, 26, -5, 21, 21, -5, 26, 6,
                36, 129, 90, 147, 147, 90, 129, 36,
                27, 64, 61, 105, 105, 61, 64, 27,
                9, 65, 32, 82, 82, 32, 65, 9,
                -1, 53, 16, 62, 62, 16, 53, -1,
                -12, 26, 12, 36, 36, 12, 26, -12,
                -71, -16, -53, -5, -5, -53, -16, -71,
                -50, -12, -41, -18, -18, -41, -12, -50
            },
            // King, endgame
            {
                -28, 16, 26, 42, 45, 16, 7, -14,
                8, 53, 63, 78, 81, 53, 44, 22,
                -31, 36, 91, 106, 109, 81, 27, -17,
                -72, -5, 72, 87, 90, 62, -14, -58,
                -80, -13, 64, 79, 82, 54, -22, -66,
                -79, -12, 43, 58, 61, 33, -21, -65,
                -61, -39, 16, 9, 12, 6, -48, -47,
                -109, -43, -55, -62, -59, -65, -52, -95
            }
        };

        // tables are laid out from white's point of view, black looks up the vertically mirrored square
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
        constexpr inline int MaxPly = 256;
        constexpr inline int MaxMoves = 256;
        constexpr inline int MaxDepth = 96;
        // maximum number of ply extensions allowed along a line
        constexpr inline int MaxExt = 6;
        constexpr inline int MaxHistory = 16384;

        constexpr inline int Inf = 1'000'000;
        constexpr inline int MateThreshold = Inf - 512;
        constexpr inline int CancelScore = 2'000'000;
        constexpr inline int NoEval = 1 << 30;

        // values used by SEE and move ordering, the eval's material averaged over the phases,
        // indexed by piece type: pawn, bishop, knight, rook, queen, king
        constexpr inline int PieceValue[] = {
            (Eval::PieceValue[0].mg + Eval::PieceValue[0].eg) / 2,
            (Eval::PieceValue[1].mg + Eval::PieceValue[1].eg) / 2,
            (Eval::PieceValue[2].mg + Eval::PieceValue[2].eg) / 2,
            (Eval::PieceValue[3].mg + Eval::PieceValue[3].eg) / 2,
            (Eval::PieceValue[4].mg + Eval::PieceValue[4].eg) / 2,
            0
        };
        constexpr inline int SeeKingValue = 20000;

    #pragma region Draws

        constexpr inline int DefaultContempt = 50;
        constexpr inline int ContemptEvalDiv = 20;
        constexpr inline int ContemptMax = 200;

        // checkmate on the engine's side in catch-all mode scores by the pieces the opponent has left
        constexpr inline int CatchAllBase = 500;
        constexpr inline int CatchAllPerPiece = 100;

    #pragma region Transposition Table

        // close to the root with a reversible move played, repetitions make table scores unreliable
        constexpr inline int TTCutoffMaxHalfMove = 90;

    #pragma region Pruning

        // pruning loosens when the root side is losing
        constexpr inline float EaseMarginScale = 1.f;
        constexpr inline float EaseLmpScale = 2.f;
        constexpr inline int DesperationStart = 200;
        constexpr inline int DesperationRange = 400;

        constexpr inline int RfpMaxDepth = 6;
        constexpr inline int RfpMargin = 97;
        constexpr inline int RfpImprovingBonus = 57;

        constexpr inline int NullMinDepth = 3;
        constexpr inline float NullMaxEndgameWeight = 0.6f;
        constexpr inline int NullBaseReduction = 3;
        constexpr inline int NullDepthDiv = 4;
        constexpr inline int NullEvalDiv = 184;
        constexpr inline int NullEvalMaxBonus = 2;

        constexpr inline int ProbcutMinDepth = 5;
        constexpr inline int ProbcutMargin = 177;
        constexpr inline int ProbcutDepthReduction = 4;

        constexpr inline int IirMinDepth = 4;

        constexpr inline int LmpMaxDepth = 4;
        constexpr inline int LmpTable[] = {0, 8, 12, 18, 24};

        constexpr inline int FutilityMaxDepth = 5;
        constexpr inline int FutilityBase = 92;
        constexpr inline int FutilityPerDepth = 84;

        constexpr inline int SeePruneMaxDepth = 5;
        constexpr inline int SeePrunePerDepth = 78;
        constexpr inline int SeeQuietMaxDepth = 6;
        constexpr inline int SeeQuietPerDepth = 60;

    #pragma region Extensions

        constexpr inline int SingularMinDepth = 6;
        constexpr inline int SingularTTDepthMargin = 3;
        constexpr inline int SingularBetaPerDepth = 2;
        constexpr inline int SingularDoubleMargin = 45;
        constexpr inline int MaxExtensionPerMove = 2;

    #pragma region Reductions

        constexpr inline int LmrMinDepth = 3;
        constexpr inline int LmrMinMoveIndex = 2;
        // reduction = base + ln(depth) * ln(move number) / divisor
        constexpr inline float LmrBase = 0.438f;
        constexpr inline float LmrDivisor = 1.573f;
        // quiet root moves from this index on are scouted at a reduced depth
        constexpr inline unsigned int RootLmrMinMoveIndex = 3;
        constexpr inline int LmrHistoryDiv = 5098;
        constexpr inline int LmrHistoryClamp = 2;

    #pragma region History

        constexpr inline int HistoryBonusMult = 3;
        constexpr inline int HistoryBonusMax = 1600;
        constexpr inline int KillerBonus[] = {5000, 4000};

    #pragma region Move Ordering

        constexpr inline int PromotionMult = 40;
        constexpr inline int UnderPromotion = -30'000;
        constexpr inline int BadCapture = -20'000;
        constexpr inline int QuietOrderDiv = 8;
        constexpr inline int WinningCapture = 20'000;
        constexpr inline int EqualCapture = 14'000;
        constexpr inline int LosingCapture = 6'000;
        constexpr inline int SeeSafeCapture = 8'000;
        constexpr inline int CheckBonus = 50;
        constexpr inline int CastleBonus = 50;

    #pragma region Quiescence

        constexpr inline int DeltaMargin = 216;

    #pragma region Root

        constexpr inline int AspirationMinDepth = 4;
        constexpr inline int AspirationDelta = 21;
        constexpr inline int AspirationMaxDelta = 400;

        // lazy smp: helper threads skip some depths so they don't all search the same one
        constexpr inline int SkipSize[20] = {1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4};
        constexpr inline int SkipPhase[20] = {0, 1, 0, 1, 2, 3, 0, 1, 2, 3, 4, 5, 0, 1, 2, 3, 4, 5, 6, 7};

        // eval bar: centipawns to a 0 - 1 share, a sigmoid with this scale
        constexpr inline float ConfidenceScale = 1.f / 300.f;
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
