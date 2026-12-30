#pragma once

#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "SFML/Graphics.hpp"

#include "GUI/Shared/App/ReviewRunner.hpp"
#include "GUI/Shared/App/Game.hpp"
#include "GUI/Shared/UI/Themes.hpp"
#include "GUI/Shared/UI/Animation.hpp"
#include "GUI/Shared/UI/UI.hpp"
#include "GUI/Shared/UI/Widgets.hpp"

enum class BannerTone : uint8_t {
    Win, Loss, Draw, Neutral
};

class BoardView final {
private:
    [[nodiscard]]
    inline int mapRank(int rank) const noexcept {
        return m_Flipped ? (Chess::Ranks - 1 - rank) : rank;
    }

    [[nodiscard]]
    inline int mapFile(int file) const noexcept {
        return m_Flipped ? (Chess::Files - 1 - file) : file;
    }

    [[nodiscard]]
    inline bool hasSelection() const noexcept {
        return m_Selected != Chess::NullPos;
    }

    [[nodiscard]]
    inline float boardSide() const noexcept {
        return Chess::Files * m_Square;
    }

    [[nodiscard]]
    inline sf::Vector2f squareExtent() const noexcept {
        return {m_Square, m_Square};
    }

    [[nodiscard]]
    std::optional<int> squareAt(sf::Vector2i position) const noexcept;

    [[nodiscard]]
    sf::Vector2f squarePosition(int idx) const noexcept;

    [[nodiscard]]
    bool promotionOpensDown() const noexcept;

    [[nodiscard]]
    sf::Vector2f promotionSlot(int slot) const noexcept;

    [[nodiscard]]
    int hitTestPromotionMenu(sf::Vector2i position) const noexcept;

    [[nodiscard]]
    bool isSliding(int idx) const noexcept;

    // may be moved right now
    [[nodiscard]]
    bool canMove(int idx) const;

    // may be picked up, which outside its turn is all it can do
    [[nodiscard]]
    bool canGrab(int idx) const;

    void select(int idx);
    void updateMoves();
    void syncSelection();
    void clearSelection();
    void handleSquare(int idx, bool released);

    void drop(int idx, bool animate, bool reportIllegal);
    void commitPromotion(Chess::MoveFlag flag);
    void toggleArrow(uint8_t start, uint8_t end);
    void toggleMarker(int idx);
    void rebuildBoard();

    void spawnCaptureGhost(Chess::Move move);
    void updatePromotion(float deltaTime);
    void updateKingAlert(float deltaTime);

    [[nodiscard]]
    uint8_t findCheckedKing() const;

    [[nodiscard]]
    PieceTransform pieceTransform(int idx) const;

    std::optional<MoveClass> m_Mark;
    const sf::Texture* m_Badges{nullptr};
    void renderBadge(const UI::Painter& painter) const;

    void renderBoard(const UI::Painter& painter) const;
    void fillBoard(sf::RenderTarget& target, sf::Color color) const;
    void renderHighlights(const UI::Painter& painter, sf::Vector2i mouse) const;
    void highlightSquare(sf::RenderTarget& target, uint8_t square, sf::Color color, float fill = 1.f) const;
    void renderIllegalFlash(sf::RenderTarget& target) const;
    void renderKingAlert(sf::RenderTarget& target) const;
    void renderHints(sf::RenderTarget& target, std::optional<int> hovered) const;

    void appendPiece(std::vector<sf::Vertex>& out, Chess::Piece piece, sf::Vector2f position, const PieceTransform& transform = {}) const;
    void appendShadow(std::vector<sf::Vertex>& out, Chess::Piece piece, sf::Vector2f position, const PieceTransform& transform) const;
    void drawPieceBatch(sf::RenderTarget& target) const;
    void renderPiece(sf::RenderTarget& target, Chess::Piece piece, sf::Vector2f position, const PieceTransform& transform = {}) const;
    void renderDraggedPiece(sf::RenderTarget& target, sf::Vector2i mouse) const;

    void rebuildCoordinates(const sf::Font& font) const;
    void renderPieces(const UI::Painter& painter, bool mouseHeld, sf::Vector2i mouse) const;
    void renderArrow(sf::RenderTarget& target, Arrow arrow, sf::Color color) const;
    void renderPromotionMenu(const UI::Painter& painter) const;
    void renderGameOver(const UI::Painter& painter) const;
    void renderVersus(const UI::Painter& painter) const;

    // the game on screen, another one while a saved game is previewed
    const Game* m_Game;
    const sf::Texture& m_Pieces;
    const Themes::Theme* m_Theme{nullptr};

    sf::Vector2f m_Origin;
    float m_Square{0.f};
    sf::VertexArray m_BoardVertices{sf::PrimitiveType::Triangles};

    // built lazily on first render
    mutable std::vector<sf::Text> m_Coordinates;
    mutable bool m_CoordinatesDirty{true};

    mutable std::vector<sf::Vertex> m_PieceBatch;

    bool m_Flipped{false};
    bool m_Interactive{false};

    // the player's color when the opponent isn't at this board, empty otherwise
    std::optional<Chess::PieceColor> m_OwnColor;
    bool m_ShowCoordinates{true};
    // off: nothing moves, pulses or fades
    bool m_Smooth{true};

    // NullPos when nothing is selected
    uint8_t m_Selected{Chess::NullPos};
    std::vector<Chess::Move> m_LegalMoves;
    uint64_t m_MovesHash{0}; // position the legal moves were made for

    bool m_PressedSelected{false}; // last press was on the selected square
    bool m_Dragging{false}; // the mouse went down on the selected piece and is still down

    Utils::Stopwatch m_SelectWatch;

    std::vector<Chess::Move> m_Hints;
    float m_HintGrow{0.f};

    bool m_PromotionActive{false};
    std::optional<bool> m_Touch; // unset where there is a mouse
    float m_DragLift{0.f};

    [[nodiscard]]
    bool pointerHeld() const {
        return m_Touch ? *m_Touch : sf::Mouse::isButtonPressed(sf::Mouse::Button::Left);
    }
    bool m_PromotionAnimate{false};
    uint8_t m_PromotionTarget{Chess::NullPos};
    Chess::PieceColor m_PromotionColor{Chess::PieceColor::White};
    float m_PromotionOpen{0.f};

    SquareEffect m_PromotionPop;
    SquareEffect m_TargetFill;
    SquareEffect m_IllegalFlash;

    struct CaptureGhost {
        Chess::Piece Piece;
        SquareEffect Effect;
    };

    std::vector<CaptureGhost> m_Ghosts;

    // pieces fading back onto the board
    std::vector<SquareEffect> m_Returning;

    struct KingAlert {
        uint8_t Square{Chess::NullPos};
        bool Mate{false};
        Utils::Stopwatch Watch;
    };

    KingAlert m_KingAlert;

    uint64_t m_Markers{0ull};
    std::vector<Arrow> m_Arrows;
    Arrow m_DrawingArrow;
    Arrow m_Missed; // the review's better move, apart from the arrows drawn by hand

    std::vector<PieceMoveAnim> m_Animations;

    float m_DragTilt{0.f};
    float m_InspectionT{0.f};
    bool m_Inspection{false};

    // timers count up while shown, 0 = hidden
    float m_VersusTimer{0.f};
    std::string m_VersusTop;
    std::string m_VersusBottom;

    float m_GameOverTimer{0.f};
    BannerTone m_GameOverTone{BannerTone::Neutral};
    std::string m_GameOverTitle;
    std::string m_GameOverSubtitle;
    ParticleSystem m_Particles;

    sf::Vector2i m_LastMouse;

public:
    inline void SetBadges(const sf::Texture* sheet) noexcept {
        m_Badges = sheet;
    }

    inline void SetMark(std::optional<MoveClass> mark) noexcept {
        m_Mark = mark;
    }

    inline void SetMissed(Arrow arrow) noexcept {
        m_Missed = arrow;
    }

    BoardView(const Game& game, const sf::Texture& pieces) : m_Game(&game), m_Pieces(pieces) {}

    // follow with NewGame and AnimateJump to glide between the two
    inline void SetSource(const Game& game) noexcept {
        m_Game = &game;
    }

    [[nodiscard]]
    inline const Game& Source() const noexcept {
        return *m_Game;
    }

    void SetSmooth(bool smooth);

    std::function<void(Chess::Move, bool animate)> OnMove;
    std::function<void()> OnIllegalMove;
    std::function<void()> OnPromotionPrompt;

    void SetGeometry(sf::Vector2f origin, float squareSize);
    void SetTheme(const Themes::Theme& theme);

    // call every frame, after the position is up to date
    inline void SetInteractive(bool interactive, std::optional<Chess::PieceColor> ownColor = std::nullopt) {
        m_Interactive = interactive;
        m_OwnColor = ownColor;

        syncSelection();
    }

    inline void SetInspection(bool inspection) noexcept {
        m_Inspection = inspection;
    }

    inline void SetShowCoordinates(bool show) noexcept {
        m_ShowCoordinates = show;
    }

    inline void SetFlipped(bool flipped) noexcept {
        if (m_Flipped != flipped) m_CoordinatesDirty = true;

        m_Flipped = flipped;
    }

    [[nodiscard]]
    inline bool Flipped() const noexcept {
        return m_Flipped;
    }

    void NewGame();

    // drops a half made move, the game can end while one is being picked
    inline void CancelInput() noexcept {
        m_PromotionActive = false;
        clearSelection();
    }

    // drops a held or selected piece, a promotion menu or an arrow being drawn
    // false if there was nothing to drop
    [[nodiscard]]
    bool CancelPending() noexcept;
    [[nodiscard]]
    bool PromotionOpen() const noexcept {
        return m_PromotionActive;
    }

    void ClearAnnotations();
    // marks a square, asking twice leaves it marked
    void MarkSquare(int idx);

    void AnimateMove(Chess::Move move, bool animate);

    // glides pieces from an earlier board to the shown one, in the current orientation
    void AnimateJump(const Chess::Board& before);

    void ShowGameOver(BannerTone tone, std::string title, std::string subtitle, bool confetti);

    void ShowVersus(std::string top, std::string bottom);

    inline void DismissVersus() noexcept {
        m_VersusTimer = 0.f;
    }

    [[nodiscard]]
    inline bool VersusActive() const noexcept {
        return m_VersusTimer > 0.f;
    }

    // for touch screens: whether a finger is down, and how far above it, in squares,
    // a dragged piece is drawn
    void SetTouch(bool held, float lift) noexcept {
        m_Touch = held;
        m_DragLift = lift;
    }

    void Update(float deltaTime);
    void Render(const UI::Painter& painter, sf::Vector2i mouse) const;

    void HandlePressed(sf::Mouse::Button button, sf::Vector2i position);
    void HandleReleased(sf::Mouse::Button button, sf::Vector2i position);
    void HandleMoved(sf::Vector2i position);

    [[nodiscard]]
    UI::CursorKind CursorAt(sf::Vector2i position) const;
};
