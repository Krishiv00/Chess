#include <algorithm>
#include <random>
#include <unordered_set>

#include "Chess/Board.hpp"
#include "Chess/MoveGen.hpp"
#include "Chess/Tables.hpp"

using namespace Chess;

#pragma region Hashing

// zobrist hashing: a random key per feature of a position, xored together
// xoring a key again removes it, so moves update the hash cheaply
namespace Zobrist {
    static uint64_t PieceHash[12][Ranks * Files];
    static uint64_t SideHash;
    static uint64_t CastlingHash[16];
    static uint64_t EnPassantHash[Files];

    [[nodiscard]]
    static inline uint64_t HashSideToMove(uint64_t hash) noexcept {
        return hash ^ SideHash;
    }

    [[nodiscard]]
    static inline uint64_t HashCastlingRights(uint64_t hash, uint8_t castlingRights) noexcept {
        return hash ^ CastlingHash[castlingRights];
    }

    [[nodiscard]]
    static inline uint64_t HashEnPassantSquare(uint64_t hash, int enPassantSquare) noexcept {
        return hash ^ EnPassantHash[ToFile(enPassantSquare)];
    }

    [[nodiscard]]
    static inline uint64_t HashPiece(uint64_t hash, Piece piece, int sq) noexcept {
        return hash ^ PieceHash[PieceIndex(piece.Type, piece.Color)][sq];
    }
}

uint64_t Board::ZobristPieceKey(int pieceIdx, int sq) noexcept {
    return Zobrist::PieceHash[pieceIdx][sq];
}

uint64_t Board::ZobristSideKey() noexcept {
    return Zobrist::SideHash;
}

void Board::Init() {
    std::unordered_set<uint64_t> usedHashes;
    usedHashes.reserve(12 * Ranks * Files + 1 + 16 + Files);

    std::seed_seq seed{0x517CC1B727220A95ull, 0x3C6EF372FE94F82Aull};
    std::mt19937_64 gen(seed);

    const auto uniqueHash = [&]() -> uint64_t {
        // same order every run
        uint64_t hash;

        do {
            hash = gen();
        } while (usedHashes.contains(hash));

        usedHashes.insert(hash);

        return hash;
        };

    // order matters, book hashes depend on it
    for (auto& pieceHashes : Zobrist::PieceHash) {
        for (uint64_t& hash : pieceHashes) hash = uniqueHash();
    }

    Zobrist::SideHash = uniqueHash();

    for (uint64_t& hash : Zobrist::CastlingHash) hash = uniqueHash();
    for (uint64_t& hash : Zobrist::EnPassantHash) hash = uniqueHash();
}

#pragma region Incremental Eval

static inline void UpdateIncremental(int& mg, int& eg, int& phase, PieceType type, bool black, int sq, int sign) noexcept {
    if (type == PieceType::Pawn || type == PieceType::King) return;

    const int t = static_cast<int>(type);
    // sign 1 adds, -1 removes
    const int s = black ? -sign : sign;

    mg += s * (Tables::Eval::PieceValue[t].mg() + Tables::Pst::Mg(t, sq, black));
    eg += s * (Tables::Eval::PieceValue[t].eg() + Tables::Pst::Eg(t, sq, black));

    phase += sign * Tables::Eval::PhaseWeight[t];
}

#pragma region Setup

Board::Board() : Board([]() {
    constexpr PieceType BackRank[Files] = {
        PieceType::Rook, PieceType::Knight, PieceType::Bishop, PieceType::Queen,
        PieceType::King, PieceType::Bishop, PieceType::Knight, PieceType::Rook
    };

    Placement start;
    start.CastlingRights = (
        CastlingRights::WhiteKingSideBit | CastlingRights::WhiteQueenSideBit |
        CastlingRights::BlackKingSideBit | CastlingRights::BlackQueenSideBit
    );

    for (int file = 0; file < Files; ++file) {
        start.Squares[To2DIndex(0, file)] = Piece(BackRank[file], PieceColor::Black);
        start.Squares[To2DIndex(1, file)] = Piece(PieceType::Pawn, PieceColor::Black);
        start.Squares[To2DIndex(6, file)] = Piece(PieceType::Pawn, PieceColor::White);
        start.Squares[To2DIndex(7, file)] = Piece(BackRank[file], PieceColor::White);
    }

    return start;
}()) {}

Board::Board(const Placement& placement) {
    for (int sq = 0; sq < Ranks * Files; ++sq) {
        const Piece piece = placement.Squares[sq];

        m_Mailbox[sq] = piece;

        if (piece.Type != PieceType::None) {
            m_PieceMask[PieceIndex(piece.Type, piece.Color)] |= IndexToMask(sq);
        }
    }

    m_SideToMove = placement.SideToMove;
    m_CastlingRights = placement.CastlingRights;
    m_EnPassantSquare = placement.EnPassantSquare;
    m_HalfMoveClock = placement.HalfMoveClock;
    m_FullMoveNumber = placement.FullMoveNumber;

    refreshDerivedState();

    // built from scratch, moves update them incrementally
    for (int pieceIdx = 0; pieceIdx < 12; ++pieceIdx) {
        for (uint64_t mask = m_PieceMask[pieceIdx]; mask; mask &= mask - 1) {
            m_Hash ^= Zobrist::PieceHash[pieceIdx][MaskToIndex(mask)];
        }
    }

    if (m_SideToMove == PieceColor::Black) m_Hash = Zobrist::HashSideToMove(m_Hash);

    m_Hash = Zobrist::HashCastlingRights(m_Hash, m_CastlingRights);

    refreshEnPassantHash();

    for (const int pieceIdx : {0, 5, 6, 11}) {
        for (uint64_t mask = m_PieceMask[pieceIdx]; mask; mask &= mask - 1) {
            m_PawnAndKingHash ^= Zobrist::PieceHash[pieceIdx][MaskToIndex(mask)];
        }
    }
}

void Board::refreshDerivedState() {
    m_ColorOcc[0] = 0ull;
    m_ColorOcc[1] = 0ull;

    for (int i = 0; i < 6; ++i) {
        m_ColorOcc[0] |= m_PieceMask[i];
        m_ColorOcc[1] |= m_PieceMask[i + Idx::Black];
    }

    m_IncMg = 0;
    m_IncEg = 0;
    m_Phase = 0;

    for (int c = 0; c < 2; ++c) {
        // bishop, knight, rook, queen
        for (int t = 1; t <= 4; ++t) {
            for (uint64_t mask = m_PieceMask[c * Idx::Black + t]; mask; mask &= mask - 1) {
                UpdateIncremental(m_IncMg, m_IncEg, m_Phase, static_cast<PieceType>(t), c == 1, MaskToIndex(mask), 1);
            }
        }
    }
}

Placement Board::GetPlacement() const {
    Placement placement;

    for (int sq = 0; sq < Ranks * Files; ++sq) placement.Squares[sq] = m_Mailbox[sq];

    placement.SideToMove = m_SideToMove;
    placement.CastlingRights = m_CastlingRights;
    placement.EnPassantSquare = m_EnPassantSquare;
    placement.HalfMoveClock = m_HalfMoveClock;
    placement.FullMoveNumber = m_FullMoveNumber;

    return placement;
}

void Board::refreshEnPassantHash() noexcept {
    const bool wanted = m_EnPassantSquare != NullPos && MoveGen::CanCaptureEnPassant(*this);

    if (wanted != m_EnPassantHashed) {
        m_Hash = Zobrist::HashEnPassantSquare(m_Hash, m_EnPassantSquare);
        m_EnPassantHashed = wanted;
    }
}

#pragma region Move

void Board::DoMove(Move move) {
    const uint64_t fromMask = IndexToMask(move.StartingSquare);
    const uint64_t toMask = IndexToMask(move.TargetSquare);

    const Piece mover = m_Mailbox[move.StartingSquare];
    const bool moverIsBlack = mover.Color == PieceColor::Black;

    const int srcColorOff = moverIsBlack ? Idx::Black : 0;
    const int srcIdx = static_cast<int>(mover.Type) + srcColorOff;

    const int myColor = moverIsBlack ? 1 : 0;
    const int enemyColor = myColor ^ 1;

    const bool isCapture = HasFlag(move.Flag, MoveFlag::Capture);
    const bool isEnPassant = HasFlag(move.Flag, MoveFlag::EnPassant);

    // lift the mover
    m_Hash = Zobrist::HashPiece(m_Hash, mover, move.StartingSquare);

    if (mover.Type == PieceType::Pawn || mover.Type == PieceType::King) {
        m_PawnAndKingHash = Zobrist::HashPiece(m_PawnAndKingHash, mover, move.StartingSquare);
    }

    // captured piece
    if (isCapture && !isEnPassant) {
        const Piece captured = m_Mailbox[move.TargetSquare];

        m_PieceMask[PieceIndex(captured.Type, captured.Color)] &= ~toMask;

        m_ColorOcc[enemyColor] &= ~toMask;
        UpdateIncremental(m_IncMg, m_IncEg, m_Phase, captured.Type, !moverIsBlack, move.TargetSquare, -1);

        m_Hash = Zobrist::HashPiece(m_Hash, captured, move.TargetSquare);

        if (captured.Type == PieceType::Pawn) {
            m_PawnAndKingHash = Zobrist::HashPiece(m_PawnAndKingHash, captured, move.TargetSquare);
        }
    }

    // side and move number
    m_Hash = Zobrist::HashSideToMove(m_Hash);
    m_SideToMove = InvertColor(m_SideToMove);

    if (moverIsBlack) ++m_FullMoveNumber;

    // old ep key out
    if (m_EnPassantHashed) {
        m_Hash = Zobrist::HashEnPassantSquare(m_Hash, m_EnPassantSquare);
        m_EnPassantHashed = false;
    }

    // castling rights
    if (m_CastlingRights) {
        // to see if rights changed
        const uint8_t prevCastlingRights = m_CastlingRights;

        if (mover.Type == PieceType::King) {
            if (moverIsBlack) {
                m_CastlingRights &= ~(CastlingRights::BlackKingSideBit | CastlingRights::BlackQueenSideBit);
            } else {
                m_CastlingRights &= ~(CastlingRights::WhiteKingSideBit | CastlingRights::WhiteQueenSideBit);
            }
        } else if (mover.Type == PieceType::Rook) {
            // rook leaves its home square
            if (move.StartingSquare == 63) {
                m_CastlingRights &= ~CastlingRights::WhiteKingSideBit;
            } else if (move.StartingSquare == 56) {
                m_CastlingRights &= ~CastlingRights::WhiteQueenSideBit;
            } else if (move.StartingSquare == 7) {
                m_CastlingRights &= ~CastlingRights::BlackKingSideBit;
            } else if (move.StartingSquare == 0) {
                m_CastlingRights &= ~CastlingRights::BlackQueenSideBit;
            }
        }

        if (isCapture && !isEnPassant) {
            // a rook on its home square gets captured
            if (move.TargetSquare == 63) {
                m_CastlingRights &= ~CastlingRights::WhiteKingSideBit;
            } else if (move.TargetSquare == 56) {
                m_CastlingRights &= ~CastlingRights::WhiteQueenSideBit;
            } else if (move.TargetSquare == 7) {
                m_CastlingRights &= ~CastlingRights::BlackKingSideBit;
            } else if (move.TargetSquare == 0) {
                m_CastlingRights &= ~CastlingRights::BlackQueenSideBit;
            }
        }

        if (m_CastlingRights != prevCastlingRights) {
            m_Hash = Zobrist::HashCastlingRights(m_Hash, prevCastlingRights);
            m_Hash = Zobrist::HashCastlingRights(m_Hash, m_CastlingRights);
        }
    }

    // move the piece
    m_PieceMask[srcIdx] &= ~fromMask;

    m_ColorOcc[myColor] = (m_ColorOcc[myColor] & ~fromMask) | toMask;
    UpdateIncremental(m_IncMg, m_IncEg, m_Phase, mover.Type, moverIsBlack, move.StartingSquare, -1);

    m_Mailbox[move.TargetSquare].Color = mover.Color; // type set below after promotion
    m_Mailbox[move.StartingSquare].Type = PieceType::None;

    // reset ep, set below if needed
    m_EnPassantSquare = NullPos;

    // 50-move rule
    if (mover.Type == PieceType::Pawn || isCapture) {
        m_HalfMoveClock = 0;
    } else {
        ++m_HalfMoveClock;
    }

    PieceType landingType = mover.Type;

    // castling, the rook moves too
    if (IsCastle(move.Flag)) {
        const Move rookMove = CastleRookMove(move);
        const int rookIdx = 3 + srcColorOff;
        const Piece rook(PieceType::Rook, mover.Color);

        m_Hash = Zobrist::HashPiece(m_Hash, rook, rookMove.StartingSquare);

        m_PieceMask[rookIdx] &= ~IndexToMask(rookMove.StartingSquare);
        m_PieceMask[rookIdx] |= IndexToMask(rookMove.TargetSquare);

        m_ColorOcc[myColor] = (m_ColorOcc[myColor] & ~IndexToMask(rookMove.StartingSquare)) | IndexToMask(rookMove.TargetSquare);
        UpdateIncremental(m_IncMg, m_IncEg, m_Phase, PieceType::Rook, moverIsBlack, rookMove.StartingSquare, -1);
        UpdateIncremental(m_IncMg, m_IncEg, m_Phase, PieceType::Rook, moverIsBlack, rookMove.TargetSquare, 1);

        m_Mailbox[rookMove.TargetSquare] = rook;
        m_Mailbox[rookMove.StartingSquare].Type = PieceType::None;

        m_Hash = Zobrist::HashPiece(m_Hash, rook, rookMove.TargetSquare);
    }

    else if (HasFlag(move.Flag, MoveFlag::PawnDoublePush)) {
        const int dir = moverIsBlack ? Files : -Files;

        // hashed at the end, once the pawn has landed
        m_EnPassantSquare = move.StartingSquare + dir;
    }

    // en passant
    else if (isEnPassant) {
        const Piece enemyPawn(PieceType::Pawn, InvertColor(mover.Color));
        const int enemyPawnIdx = (!moverIsBlack) * Idx::Black;
        const int capturedPos = EnPassantVictim(move);

        m_Hash = Zobrist::HashPiece(m_Hash, enemyPawn, capturedPos);
        m_PawnAndKingHash = Zobrist::HashPiece(m_PawnAndKingHash, enemyPawn, capturedPos);

        m_PieceMask[enemyPawnIdx] &= ~IndexToMask(capturedPos);
        m_ColorOcc[enemyColor] &= ~IndexToMask(capturedPos);
        m_Mailbox[capturedPos].Type = PieceType::None;
    }

    // promotion
    else if (IsPromotion(move.Flag)) {
        landingType = PromotionPiece(move.Flag);
    }

    // put it down
    m_PieceMask[static_cast<int>(landingType) + srcColorOff] |= toMask;
    m_Mailbox[move.TargetSquare].Type = landingType;

    UpdateIncremental(m_IncMg, m_IncEg, m_Phase, landingType, moverIsBlack, move.TargetSquare, 1);

    const Piece lander = Piece(landingType, mover.Color);

    m_Hash = Zobrist::HashPiece(m_Hash, lander, move.TargetSquare);

    if (landingType == PieceType::Pawn || landingType == PieceType::King) {
        m_PawnAndKingHash = Zobrist::HashPiece(m_PawnAndKingHash, lander, move.TargetSquare);
    }

    // ep key goes in last, legality needs the finished board
    if (m_EnPassantSquare != NullPos) refreshEnPassantHash();
}

void Board::DoNullMove() {
    if (m_EnPassantHashed) {
        m_Hash = Zobrist::HashEnPassantSquare(m_Hash, m_EnPassantSquare);
        m_EnPassantHashed = false;
    }

    m_EnPassantSquare = NullPos;

    FlipSideToMove();
}

void Board::FlipSideToMove() {
    m_Hash = Zobrist::HashSideToMove(m_Hash);
    m_SideToMove = InvertColor(m_SideToMove);

    // ep legality depends on who is to move
    if (m_EnPassantSquare != NullPos) refreshEnPassantHash();
}

#pragma region Rules

bool Board::IsThreefoldRepetition(std::span<const uint64_t> history) const noexcept {
    int count = 1;

    const int histSize = static_cast<int>(history.size());
    const int lookback = std::min<int>(histSize - 1, m_HalfMoveClock);

    // last entry is skipped: the current position, or the root which search checks itself
    for (int i = histSize - 2; i >= histSize - 1 - lookback; --i) {
        if (history[i] == m_Hash && ++count >= 3) return true;
    }

    return false;
}

bool Board::hasInsufficientMinors() const noexcept {
    const uint64_t whiteBishops = m_PieceMask[Idx::Bishop];
    const uint64_t blackBishops = m_PieceMask[Idx::Black + Idx::Bishop];
    const uint64_t whiteKnights = m_PieceMask[Idx::Knight];
    const uint64_t blackKnights = m_PieceMask[Idx::Black + Idx::Knight];

    const int whiteBishopCount = NumBitsOn(whiteBishops);
    const int blackBishopCount = NumBitsOn(blackBishops);
    const int whiteKnightCount = NumBitsOn(whiteKnights);
    const int blackKnightCount = NumBitsOn(blackKnights);

    const int whiteMinors = whiteBishopCount + whiteKnightCount;
    const int blackMinors = blackBishopCount + blackKnightCount;

    // K vs K
    if (whiteMinors == 0 && blackMinors == 0) return true;

    // K+minor vs K
    if (whiteMinors == 1 && blackMinors == 0) return true;
    if (blackMinors == 1 && whiteMinors == 0) return true;

    // K+N+N vs K, no forced mate
    if (whiteKnightCount == 2 && blackMinors == 0 && whiteBishopCount == 0) return true;
    if (blackKnightCount == 2 && whiteMinors == 0 && blackBishopCount == 0) return true;

    // K+N vs K+N, no mating potential
    if (
        whiteKnightCount == 1 && blackKnightCount == 1 &&
        whiteBishopCount == 0 && blackBishopCount == 0
    ) {
        return true;
    }

    // K+B* vs K+B*, every bishop on the same color
    if (
        whiteKnightCount == 0 && blackKnightCount == 0 &&
        whiteBishopCount >= 1 && blackBishopCount >= 1
    ) {
        constexpr uint64_t SquaresOfOneColor = 0x55AA55AA55AA55AAull;

        const uint64_t bishops = whiteBishops | blackBishops;

        if (!(bishops & ~SquaresOfOneColor) || !(bishops & SquaresOfOneColor)) return true;
    }

    return false;
}

int Board::GetMaterial(PieceColor color) const noexcept {
    const int off = color == PieceColor::Black ? Idx::Black : 0;

    int material = 0;

    for (int type = 0; type < 5; ++type) {
        material += PieceValues[type] * NumBitsOn(m_PieceMask[off + type]);
    }

    return material;
}

#pragma region Game

Game::Game() : Game(Board()) {}

Game::Game(const Board& board) {
    Reset(board);
}

void Game::Reset(const Board& board) {
    m_Board = board;

    m_History.clear();
    m_History.push_back(m_Board.GetHash());
    m_RecaptureSquare = NullPos;
}

void Game::DoMove(Move move) {
    const bool capture = HasFlag(move.Flag, MoveFlag::Capture) || HasFlag(move.Flag, MoveFlag::EnPassant);
    m_RecaptureSquare = capture ? move.TargetSquare : NullPos;

    m_Board.DoMove(move);
    m_History.push_back(m_Board.GetHash());
}

bool Game::Matches(const Game& other) const noexcept {
    return m_History == other.m_History && m_Board.GetHalfMoveClock() == other.m_Board.GetHalfMoveClock();
}

bool Game::IsThreefoldRepetition() const noexcept {
    return m_Board.IsThreefoldRepetition(m_History);
}

Outcome Game::GetOutcome() const {
    if (!m_Board.HasAnyLegalMoves()) {
        return m_Board.IsUnderCheck() ? Outcome::Checkmate : Outcome::Stalemate;
    }

    if (m_Board.FiftyMoveRule()) return Outcome::FiftyMoveRule;
    if (m_Board.HasInsufficientMaterial()) return Outcome::InsufficientMaterial;
    if (IsThreefoldRepetition()) return Outcome::ThreefoldRepetition;

    return Outcome::Ongoing;
}
