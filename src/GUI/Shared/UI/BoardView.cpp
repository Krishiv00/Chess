#include <algorithm>
#include <cmath>
#include <iterator>

#include "GUI/Shared/UI/BoardView.hpp"
#include "GUI/Shared/Tables.hpp"

using namespace Tables::Board;

using Utils::EaseOut;
using Utils::Pop;
using Utils::Smooth;
using Utils::Smoother;
using Utils::TwoPi;

// promotion
static constexpr inline const int PromotionSlots = 4;

static sf::Color ToneColor(const UI::Context& ctx, BannerTone tone) {
    switch (tone) {
    case BannerTone::Win: return ctx.Pal.Accent;
    case BannerTone::Loss: return ctx.Pal.StatusError;
    case BannerTone::Draw: return sf::Color(148, 163, 184);
    default: return ctx.Pal.Accent;
    }
}

// circle growing from the center, clipped to the square
static void RenderCircleFill(sf::RenderTarget& target, sf::Color color, sf::Vector2f position, float size, float t) {
    if (t >= 1.f) {
        Utils::RenderQuad(target, color, position, {size, size});
        return;
    }

    constexpr int Segments = 48;

    const sf::Vector2f center = position + sf::Vector2f(size, size) * 0.5f;
    const float radius = size * 0.7072f * t; // half diagonal reaches the corners

    sf::Vertex fan[Segments + 2];
    fan[0] = sf::Vertex(center, color);

    for (int i = 0; i <= Segments; ++i) {
        const float angle = TwoPi * static_cast<float>(i) / Segments;

        const sf::Vector2f point(
            std::clamp(center.x + std::cos(angle) * radius, position.x, position.x + size),
            std::clamp(center.y + std::sin(angle) * radius, position.y, position.y + size)
        );

        fan[i + 1] = sf::Vertex(point, color);
    }

    target.draw(fan, Segments + 2, sf::PrimitiveType::TriangleFan);
}

static float Length(sf::Vector2f v) {
    return std::sqrt(v.x * v.x + v.y * v.y);
}

static sf::Vector2f Normalized(sf::Vector2f v, float length) {
    return sf::Vector2f(v.x / length, v.y / length);
}

#pragma region Geometry and state

std::optional<int> BoardView::squareAt(sf::Vector2i position) const noexcept {
    if (m_Square <= 0.f) return std::nullopt;

    const float fx = (static_cast<float>(position.x) - m_Origin.x) / m_Square;
    const float fy = (static_cast<float>(position.y) - m_Origin.y) / m_Square;

    if (fx < 0.f || fy < 0.f || fx >= Chess::Files || fy >= Chess::Ranks) return std::nullopt;

    return Chess::To2DIndex(mapRank(static_cast<int>(fy)), mapFile(static_cast<int>(fx)));
}

sf::Vector2f BoardView::squarePosition(int idx) const noexcept {
    return sf::Vector2f(
        m_Origin.x + static_cast<float>(mapFile(Chess::ToFile(idx))) * m_Square,
        m_Origin.y + static_cast<float>(mapRank(Chess::ToRank(idx))) * m_Square
    );
}

bool BoardView::promotionOpensDown() const noexcept {
    return mapRank(Chess::ToRank(m_PromotionTarget)) < Chess::Ranks / 2;
}

sf::Vector2f BoardView::promotionSlot(int slot) const noexcept {
    const float offset = static_cast<float>(promotionOpensDown() ? slot : -slot) * m_Square;

    return squarePosition(m_PromotionTarget) + sf::Vector2f(0.f, offset);
}

int BoardView::hitTestPromotionMenu(sf::Vector2i position) const noexcept {
    if (!m_PromotionActive) return 0;

    for (int slot = 0; slot < PromotionSlots; ++slot) {
        if (sf::FloatRect(promotionSlot(slot), squareExtent()).contains(sf::Vector2f(position))) return slot + 1;
    }

    return 0;
}

void BoardView::SetGeometry(sf::Vector2f origin, float squareSize) {
    m_Origin = origin;
    m_Square = squareSize;
    m_CoordinatesDirty = true;

    rebuildBoard();
}

void BoardView::SetTheme(const Themes::Theme& theme) {
    m_Theme = &theme;
    m_IllegalFlash.Stop();
    m_CoordinatesDirty = true;

    rebuildBoard();
}

void BoardView::SetSmooth(bool smooth) {
    if (smooth == m_Smooth) return;

    m_Smooth = smooth;

    if (smooth) return;

    // drop whatever is in flight
    m_Animations.clear();
    m_Returning.clear();
    m_Ghosts.clear();
    m_Particles.RemoveAll();
    m_PromotionPop.Stop();
    m_TargetFill.Stop();
    m_IllegalFlash.Stop();
    m_VersusTimer = 0.f;
    m_DragTilt = 0.f;
    if (m_GameOverTimer > 0.f) m_GameOverTimer = std::max(m_GameOverTimer, GameOverFadeIn + 0.001f);
}

void BoardView::rebuildBoard() {
    if (!m_Theme || m_Square <= 0.f) return;

    m_BoardVertices.resize(Chess::Ranks * Chess::Files * 6);

    std::size_t index = 0;

    for (int rank = 0; rank < Chess::Ranks; ++rank) {
        for (int file = 0; file < Chess::Files; ++file) {
            const sf::Color color = m_Theme->GetCheckerboard()[(file + rank) % 2];

            const float x = m_Origin.x + static_cast<float>(file) * m_Square;
            const float y = m_Origin.y + static_cast<float>(rank) * m_Square;

            const sf::Vertex topLeft(sf::Vector2f(x, y), color);
            const sf::Vertex topRight(sf::Vector2f(x + m_Square, y), color);
            const sf::Vertex bottomRight(sf::Vector2f(x + m_Square, y + m_Square), color);
            const sf::Vertex bottomLeft(sf::Vector2f(x, y + m_Square), color);

            m_BoardVertices[index++] = topLeft;
            m_BoardVertices[index++] = topRight;
            m_BoardVertices[index++] = bottomRight;

            m_BoardVertices[index++] = topLeft;
            m_BoardVertices[index++] = bottomRight;
            m_BoardVertices[index++] = bottomLeft;
        }
    }
}

void BoardView::NewGame() {
    clearSelection();

    m_Hints.clear();
    m_HintGrow = 0.f;

    m_PromotionActive = false;
    m_PromotionOpen = 0.f;
    m_PromotionPop.Stop();
    m_TargetFill.Stop();
    m_IllegalFlash.Stop();
    m_Ghosts.clear();
    m_Returning.clear();
    m_KingAlert = KingAlert{};

    ClearAnnotations();
    m_Animations.clear();
    m_GameOverTimer = 0.f;
    m_VersusTimer = 0.f;
    m_Particles.RemoveAll();
    m_DragTilt = 0.f;
}

bool BoardView::CancelPending() noexcept {
    if (!m_PromotionActive && !hasSelection() && m_DrawingArrow.Start == Arrow::NullPos) return false;

    CancelInput();
    m_Dragging = false;
    m_DrawingArrow = Arrow();

    return true;
}

void BoardView::ClearAnnotations() {
    m_Markers = 0ull;
    m_Arrows.clear();
    m_DrawingArrow = Arrow();
}

void BoardView::toggleArrow(uint8_t start, uint8_t end) {
    const auto it = std::find_if(m_Arrows.begin(), m_Arrows.end(), [=](const Arrow& a) {
        return a.Start == start && a.End == end;
    });

    if (it != m_Arrows.end()) m_Arrows.erase(it);
    else m_Arrows.push_back({start, end});
}

void BoardView::toggleMarker(int idx) {
    m_Markers ^= Chess::IndexToMask(idx);
}

void BoardView::MarkSquare(int idx) {
    m_Markers |= Chess::IndexToMask(idx);
}

void BoardView::spawnCaptureGhost(Chess::Move move) {
    const Chess::Board& board = m_Game->ViewBoard();

    const uint8_t victimSquare = Chess::HasFlag(move.Flag, Chess::MoveFlag::EnPassant)
        ? static_cast<uint8_t>(Chess::To2DIndex(Chess::ToRank(move.StartingSquare), Chess::ToFile(move.TargetSquare)))
        : move.TargetSquare;

    const Chess::Piece victim = board.GetPieceAt(victimSquare);

    if (victim.Type == Chess::PieceType::None || victim.Color == board.GetPieceAt(move.StartingSquare).Color) return;

    SquareEffect effect;
    effect.Start(victimSquare);

    m_Ghosts.push_back({victim, effect});
}

void BoardView::AnimateMove(Chess::Move move, bool animate) {
    if (!m_Smooth) return;

    spawnCaptureGhost(move);

    // drop anything still gliding or fading onto a square this move changes
    const auto touched = [move](int square) {
        if (square == move.StartingSquare || square == move.TargetSquare) return true;
        if (Chess::HasFlag(move.Flag, Chess::MoveFlag::EnPassant) && square == Chess::EnPassantVictim(move)) return true;

        return Chess::IsCastle(move.Flag) && square == Chess::CastleRookMove(move).StartingSquare;
        };

    std::erase_if(m_Animations, [&](const PieceMoveAnim& anim) { return touched(anim.End); });
    std::erase_if(m_Returning, [&](const SquareEffect& effect) { return touched(effect.Square); });

    if (Chess::IsPromotion(move.Flag)) m_PromotionPop.Start(move.TargetSquare);

    m_TargetFill.Start(move.TargetSquare);

    if (Chess::IsCastle(move.Flag)) {
        const Chess::Move rook = Chess::CastleRookMove(move);

        m_Animations.emplace_back(rook.StartingSquare, rook.TargetSquare);
    }

    if (animate) m_Animations.emplace_back(move.StartingSquare, move.TargetSquare);
}

void BoardView::AnimateJump(const Chess::Board& before) {
    if (!m_Smooth) return;

    const Chess::Board& after = m_Game->ViewBoard();

    const auto same = [](Chess::Piece a, Chess::Piece b) {
        return a.Type == b.Type && (a.Type == Chess::PieceType::None || a.Color == b.Color);
        };

    // squares that lost a piece and squares that gained one
    std::vector<uint8_t> left, arrived;

    for (int idx = 0; idx < Chess::NullPos; ++idx) {
        const Chess::Piece was = before.GetPieceAt(idx), now = after.GetPieceAt(idx);

        if (same(was, now)) continue;

        if (was.Type != Chess::PieceType::None) left.push_back(static_cast<uint8_t>(idx));
        if (now.Type != Chess::PieceType::None) arrived.push_back(static_cast<uint8_t>(idx));
    }

    const auto distance = [](uint8_t a, uint8_t b) {
        const int ranks = Chess::ToRank(a) - Chess::ToRank(b), files = Chess::ToFile(a) - Chess::ToFile(b);
        return ranks * ranks + files * files;
        };

    // closest pairs first, the second pass lets a pawn turn into its promoted piece and back
    for (const bool promotion : {false, true}) {
        while (true) {
            auto bestLeft = left.end(), bestArrived = arrived.end();

            for (auto from = left.begin(); from != left.end(); ++from) {
                for (auto to = arrived.begin(); to != arrived.end(); ++to) {
                    const Chess::Piece was = before.GetPieceAt(*from), now = after.GetPieceAt(*to);

                    const bool matches = promotion
                        ? was.Color == now.Color && (was.Type == Chess::PieceType::Pawn || now.Type == Chess::PieceType::Pawn)
                        : same(was, now);

                    if (!matches) continue;
                    if (bestLeft != left.end() && distance(*from, *to) >= distance(*bestLeft, *bestArrived)) continue;

                    bestLeft = from;
                    bestArrived = to;
                }
            }

            if (bestLeft == left.end()) break;

            m_Animations.emplace_back(*bestLeft, *bestArrived);
            left.erase(bestLeft);
            arrived.erase(bestArrived);
        }
    }

    // no origin: a captured piece coming back
    for (const uint8_t square : arrived) {
        SquareEffect effect;
        effect.Start(square);

        m_Returning.push_back(effect);
    }

    // no destination: captured on the way forward
    for (const uint8_t square : left) {
        SquareEffect effect;
        effect.Start(square);

        m_Ghosts.push_back({before.GetPieceAt(square), effect});
    }
}

void BoardView::ShowVersus(std::string top, std::string bottom) {
    if (!m_Smooth) return;

    m_VersusTop = std::move(top);
    m_VersusBottom = std::move(bottom);
    m_VersusTimer = 0.0001f;
}

void BoardView::ShowGameOver(BannerTone tone, std::string title, std::string subtitle, bool confetti) {
    m_VersusTimer = 0.f;
    m_GameOverTone = tone;
    m_GameOverTitle = std::move(title);
    m_GameOverSubtitle = std::move(subtitle);
    // static shows the finished card at once
    m_GameOverTimer = m_Smooth ? 0.0001f : GameOverFadeIn + 0.001f;

    if (confetti && m_Smooth) {
        m_Particles.Spawn(GameOverParticles, sf::FloatRect(m_Origin, {boardSide(), boardSide()}));
    } else {
        m_Particles.RemoveAll();
    }
}

bool BoardView::isSliding(int idx) const noexcept {
    return std::any_of(m_Animations.begin(), m_Animations.end(), [idx](const PieceMoveAnim& anim) {
        return anim.End == idx;
    });
}

void BoardView::Update(float deltaTime) {
    const float decrement = deltaTime / AnimationDuration;

    std::erase_if(m_Animations, [decrement](PieceMoveAnim& anim) {
        anim.Timer -= decrement;
        return anim.Timer <= 0.f;
    });

    for (SquareEffect& effect : m_Returning) effect.Update(deltaTime, AnimationDuration);
    std::erase_if(m_Returning, [](const SquareEffect& effect) { return !effect.Playing(); });

    if (m_GameOverTimer > 0.f) m_GameOverTimer += deltaTime;

    if (m_VersusTimer > 0.f) {
        m_VersusTimer += deltaTime;

        if (m_VersusTimer >= VersusTotal) m_VersusTimer = 0.f;
    }

    m_SelectWatch.Update(deltaTime);
    m_TargetFill.Update(deltaTime, FillDuration);
    m_IllegalFlash.Update(deltaTime, IllegalFlashDuration);

    for (CaptureGhost& ghost : m_Ghosts) ghost.Effect.Watch.Update(deltaTime);
    std::erase_if(m_Ghosts,
        [](const CaptureGhost& ghost) -> bool {
            return ghost.Effect.Watch.Finished(GhostDuration);
        }
    );

    // a huge step lands on the target at once
    const float ease = m_Smooth ? deltaTime : 1000.f;

    m_HintGrow = Utils::ExponentiallyMoveTo(m_HintGrow, hasSelection() ? 1.f : 0.f, HintGrowSpeed * ease);
    if (!hasSelection() && m_HintGrow <= 0.f) m_Hints.clear();

    updatePromotion(deltaTime);
    updateKingAlert(deltaTime);

    m_Particles.Update(deltaTime);

    m_InspectionT = Utils::ExponentiallyMoveTo(m_InspectionT, m_Inspection ? 1.f : 0.f, 7.5f * ease);
    m_DragTilt = Utils::ExponentiallyMoveTo(m_DragTilt, 0.f, 7.5f * deltaTime);
}

void BoardView::updatePromotion(float deltaTime) {
    const float step = m_Smooth ? deltaTime / PromotionDuration : 1.f;
    m_PromotionOpen = std::clamp(m_PromotionOpen + (m_PromotionActive ? step : -step), 0.f, 1.f);

    if (!m_PromotionPop.Playing() || m_PromotionOpen > 0.f) return;

    if (!isSliding(m_PromotionPop.Square)) m_PromotionPop.Update(deltaTime, PromotionPopDuration);
}

uint8_t BoardView::findCheckedKing() const {
    const Chess::Board& board = m_Game->ViewBoard();

    if (!board.IsUnderCheck()) return Chess::NullPos;

    for (int idx = 0; idx < Chess::NullPos; ++idx) {
        const Chess::Piece piece = board.GetPieceAt(idx);

        if (piece.Type == Chess::PieceType::King && piece.Color == board.GetSideToMove()) return static_cast<uint8_t>(idx);
    }

    return Chess::NullPos;
}

void BoardView::updateKingAlert(float deltaTime) {
    const uint8_t king = findCheckedKing();
    const bool mate = king != Chess::NullPos && m_Game->ViewResult() == GameResult::Checkmate;

    if (king != m_KingAlert.Square || mate != m_KingAlert.Mate) m_KingAlert = KingAlert{king, mate, {}};

    m_KingAlert.Watch.Update(deltaTime);
}

#pragma region Input

bool BoardView::canMove(int idx) const {
    const Chess::Piece piece = m_Game->ViewBoard().GetPieceAt(idx);

    return m_Interactive && piece.Type != Chess::PieceType::None && piece.Color == m_Game->ViewBoard().GetSideToMove();
}

bool BoardView::canGrab(int idx) const {
    if (!m_OwnColor) return canMove(idx);

    const Chess::Piece piece = m_Game->ViewBoard().GetPieceAt(idx);

    return piece.Type != Chess::PieceType::None && piece.Color == *m_OwnColor;
}

void BoardView::select(int idx) {
    if (!canGrab(idx) || idx == m_Selected) return;

    m_Selected = static_cast<uint8_t>(idx);
    updateMoves();

    m_SelectWatch.Restart();
}

// moves of the selected piece in the position on the board, also before its turn
void BoardView::updateMoves() {
    Chess::Board board = m_Game->ViewBoard();
    m_MovesHash = board.GetHash();

    // the generator expects the piece's side to move: pass the turn on a copy,
    // which also drops an en passant square that isn't meant for this side
    if (board.GetPieceAt(m_Selected).Color != board.GetSideToMove()) board.DoNullMove();

    m_LegalMoves = board.GetLegalMoves(m_Selected);

    m_Hints.clear();
    std::copy_if(m_LegalMoves.begin(), m_LegalMoves.end(), std::back_inserter(m_Hints),
        [](const Chess::Move& move) -> bool {
            return !Chess::IsPromotion(move.Flag) || Chess::HasFlag(move.Flag, Chess::MoveFlag::PromoteToQueen);
        }
    );

    m_HintGrow = 0.f;
}

void BoardView::clearSelection() {
    m_Selected = Chess::NullPos;
    m_Dragging = false;
    m_LegalMoves.clear();
}

// the board may have changed under a selected piece
void BoardView::syncSelection() {
    if (!hasSelection() || m_PromotionActive) return;

    // captured by the opponent, or it may no longer be touched
    if (!canGrab(m_Selected)) clearSelection();
    else if (m_Game->ViewBoard().GetHash() != m_MovesHash) updateMoves();
}

UI::CursorKind BoardView::CursorAt(sf::Vector2i position) const {
    if (m_PromotionActive) return hitTestPromotionMenu(position) ? UI::CursorKind::Hand : UI::CursorKind::Arrow;

    const std::optional<int> idx = squareAt(position);

    if (idx) {
        if (m_Dragging && pointerHeld()) return UI::CursorKind::Grabbing;
        if (canGrab(*idx)) return UI::CursorKind::Grab;

        if (hasSelection()) {
            const Chess::Move probe(m_Selected, static_cast<uint8_t>(*idx));

            const bool legal = std::find(m_LegalMoves.begin(), m_LegalMoves.end(), probe) != m_LegalMoves.end();

            if (legal && canMove(m_Selected)) return UI::CursorKind::Hand;
        }
    }

    if (m_VersusTimer > 0.f && m_Interactive) return UI::CursorKind::Hand;
    if (m_GameOverTimer > GameOverFadeIn && m_Particles.GetParticles().empty()) return UI::CursorKind::Hand;

    return UI::CursorKind::Arrow;
}

void BoardView::drop(int idx, bool animate, bool reportIllegal) {
    m_IllegalFlash.Stop();

    if (idx == m_Selected) {
        clearSelection();

        return;
    }

    const bool dragged = !animate;
    const auto it = std::find(m_LegalMoves.begin(), m_LegalMoves.end(), Chess::Move(m_Selected, static_cast<uint8_t>(idx)));
    const bool legal = it != m_LegalMoves.end();

    if (legal && canMove(m_Selected)) {
        if (Chess::IsPromotion(it->Flag)) {
            // stays selected until a promotion piece is picked
            m_PromotionActive = true;
            m_PromotionAnimate = animate;
            m_PromotionTarget = static_cast<uint8_t>(idx);
            m_PromotionColor = m_Game->ViewBoard().GetSideToMove();

            if (OnPromotionPrompt) OnPromotionPrompt();

            return;
        }

        const Chess::Move move = *it;

        clearSelection();

        if (OnMove) OnMove(move, animate);

        return;
    }

    if (!legal && reportIllegal) {
        // the flash marks every illegal attempt, the sound only those of a pinned piece
        if (OnIllegalMove && m_Game->ViewBoard().IsPinned(m_Selected)) OnIllegalMove();

        if (m_Smooth && m_Theme->DrawIllegalMoveHighlight()) m_IllegalFlash.Start(static_cast<uint8_t>(idx));
    }

    // a missed drop keeps the selection to try again, so does trying a move before its turn
    if (dragged || legal) return;

    clearSelection();
}

void BoardView::commitPromotion(Chess::MoveFlag flag) {
    for (const Chess::Move& move : m_LegalMoves) {
        if (move.StartingSquare != m_Selected || move.TargetSquare != m_PromotionTarget) continue;
        if (!Chess::HasFlag(move.Flag, flag)) continue;

        const Chess::Move chosen = move;

        m_PromotionActive = false;
        clearSelection();

        if (OnMove) OnMove(chosen, m_PromotionAnimate);

        return;
    }
}

void BoardView::handleSquare(int idx, bool released) {
    const bool onSelected = idx == m_Selected;

    if (!released) m_PressedSelected = onSelected;

    // a second click on the selected square deselects it
    if (hasSelection() && (!onSelected || (released && m_PressedSelected))) {
        const bool switching = !released && canGrab(idx);
        drop(idx, !released, !switching); // dragged pieces don't glide

        // the press that made a move is used up, or a finger held down would pick
        // the piece it just put there straight back up
        if (!released && !switching) return;
    }

    if (!released) select(idx);
}

void BoardView::HandlePressed(sf::Mouse::Button button, sf::Vector2i position) {
    if (button == sf::Mouse::Button::Left) {
        ClearAnnotations();

        // a click by the player to move dismisses the versus card
        if (m_Interactive) m_VersusTimer = 0.f;

        if (m_PromotionActive) {
            if (const int hit = hitTestPromotionMenu(position)) {
                commitPromotion(Chess::PromotionFlags[hit - 1]);
            } else {
                m_PromotionActive = false;
                clearSelection();
            }

            return;
        }

        m_Dragging = false;

        if (const std::optional<int> idx = squareAt(position)) {
            handleSquare(*idx, false);
            m_Dragging = hasSelection() && *idx == m_Selected;
        }

        // game over card closes on click once it faded in and confetti is gone
        if (m_GameOverTimer > GameOverFadeIn && m_Particles.GetParticles().empty()) m_GameOverTimer = 0.f;
    } else if (button == sf::Mouse::Button::Right) {
        m_DrawingArrow = Arrow();

        if (const std::optional<int> idx = squareAt(position)) m_DrawingArrow.Start = static_cast<uint8_t>(*idx);
    }
}

void BoardView::HandleReleased(sf::Mouse::Button button, sf::Vector2i position) {
    if (button == sf::Mouse::Button::Left) {
        m_Dragging = false;

        if (m_PromotionActive) return;

        if (const std::optional<int> idx = squareAt(position)) handleSquare(*idx, true);
    } else if (button == sf::Mouse::Button::Right) {
        const std::optional<int> idx = squareAt(position);

        if (idx && m_DrawingArrow.Start == *idx) {
            toggleMarker(*idx);
        } else if (idx && m_DrawingArrow.Start != Arrow::NullPos) {
            toggleArrow(m_DrawingArrow.Start, static_cast<uint8_t>(*idx));
        }

        m_DrawingArrow = Arrow();
    }
}

void BoardView::HandleMoved(sf::Vector2i position) {
    if (m_PromotionActive) return;

    if (hasSelection()) {
        const sf::Vector2f delta(
            static_cast<float>(position.x - m_LastMouse.x),
            static_cast<float>(position.y - m_LastMouse.y)
        );

        const float speed = Length(delta);

        if (m_Smooth && speed > 0.5f) {
            m_DragTilt = (delta.x / speed) * std::min(speed / 18.f, 1.f) * MaxTilt;
        }
    }

    if (m_DrawingArrow.Start != Arrow::NullPos && sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)) {
        const std::optional<int> idx = squareAt(position);
        m_DrawingArrow.End = idx ? static_cast<uint8_t>(*idx) : Arrow::NullPos;
    }

    m_LastMouse = position;
}

#pragma region Rendering

void BoardView::rebuildCoordinates(const sf::Font& font) const {
    m_Coordinates.clear();
    m_Coordinates.reserve(Chess::Ranks + Chess::Files);
    m_CoordinatesDirty = false;

    const unsigned int charSize = static_cast<unsigned int>(m_Square * 0.175f);
    const float padding = m_Square * 0.06f;

    // ranks
    for (int rank = 0; rank < Chess::Ranks; ++rank) {
        const char rankChar = static_cast<char>((m_Flipped ? rank : Chess::Ranks - 1 - rank) + '1');

        sf::Text& text = m_Coordinates.emplace_back(font, std::string(1, rankChar), charSize);
        text.setStyle(sf::Text::Style::Bold);
        text.setFillColor(m_Theme->GetCheckerboard()[(rank + m_Flipped) % 2]);

        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.position);

        const float x = m_Flipped
            ? m_Origin.x + padding
            : m_Origin.x + Chess::Files * m_Square - bounds.size.x - padding;

        text.setPosition(sf::Vector2f(x, m_Origin.y + static_cast<float>(rank) * m_Square + padding));
    }

    // files
    for (int file = 0; file < Chess::Files; ++file) {
        const char fileChar = static_cast<char>((m_Flipped ? Chess::Files - 1 - file : file) + 'a');

        sf::Text& text = m_Coordinates.emplace_back(font, std::string(1, fileChar), charSize);
        text.setStyle(sf::Text::Style::Bold);
        text.setFillColor(m_Theme->GetCheckerboard()[file % 2]);

        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.position);

        text.setPosition(sf::Vector2f(
            m_Origin.x + static_cast<float>(file) * m_Square + m_Square - bounds.size.x - padding,
            m_Origin.y + Chess::Ranks * m_Square - bounds.size.y - padding
        ));
    }
}

void BoardView::fillBoard(sf::RenderTarget& target, sf::Color color) const {
    Utils::RenderQuad(target, color, m_Origin, {boardSide(), boardSide()});
}

void BoardView::renderBoard(const UI::Painter& painter) const {
    sf::RenderTarget& target = painter.Target;

    target.draw(m_BoardVertices);

    if (!m_ShowCoordinates) return;

    if (m_CoordinatesDirty) rebuildCoordinates(*painter.Ctx.UIFont);

    for (const sf::Text& text : m_Coordinates) target.draw(text);
}

PieceTransform BoardView::pieceTransform(int idx) const {
    PieceTransform transform;

    if (!m_Smooth) return transform;

    if (idx == m_Selected && m_Theme->PopSelectedPiece()) {
        transform.Scale = Pop(m_SelectWatch.Progress(SelectPopDuration), SelectPopAmount);
    }

    transform.Scale *= Pop(m_PromotionPop.ProgressAt(idx, PromotionPopDuration), PromotionPopAmount);

    if (idx == m_KingAlert.Square && idx != m_Selected) {
        const float direction = mapFile(Chess::ToFile(idx)) < Chess::Files / 2 ? 1.f : -1.f;

        transform = transform.Then(KingEffects::Transform(m_KingAlert.Watch.Seconds(), m_KingAlert.Mate, direction));
    }

    return transform;
}

void BoardView::appendPiece(
    std::vector<sf::Vertex>& out, Chess::Piece piece, sf::Vector2f position, const PieceTransform& transform
) const {
    // sprite sheet: piece types in columns, colors in rows
    const float cellWidth = static_cast<float>(m_Pieces.getSize().x) / 6.f;
    const float cellHeight = static_cast<float>(m_Pieces.getSize().y) / 2.f;

    const float tx = static_cast<float>(piece.Type) * cellWidth;
    const float ty = static_cast<float>(piece.Color) * cellHeight;

    const sf::Vector2f center = position + squareExtent() * 0.5f;
    const float half = m_Square * 0.5f * transform.Scale;
    const float cosA = std::cos(transform.Angle);
    const float sinA = std::sin(transform.Angle);

    const auto corner = [&](float dx, float dy) {
        return sf::Vector2f(center.x + (dx * cosA - dy * sinA) * half, center.y + (dx * sinA + dy * cosA) * half);
        };

    const sf::Vertex tl(corner(-1.f, -1.f), transform.Tint, sf::Vector2f(tx, ty));
    const sf::Vertex tr(corner(1.f, -1.f), transform.Tint, sf::Vector2f(tx + cellWidth, ty));
    const sf::Vertex bl(corner(-1.f, 1.f), transform.Tint, sf::Vector2f(tx, ty + cellHeight));
    const sf::Vertex br(corner(1.f, 1.f), transform.Tint, sf::Vector2f(tx + cellWidth, ty + cellHeight));

    out.push_back(tl);
    out.push_back(tr);
    out.push_back(bl);

    out.push_back(tr);
    out.push_back(br);
    out.push_back(bl);
}

void BoardView::appendShadow(
    std::vector<sf::Vertex>& out, Chess::Piece piece, sf::Vector2f position, const PieceTransform& transform
) const {
    const sf::Vector2f offset(ShadowOffsetX * m_Square, ShadowOffsetY * m_Square);

    PieceTransform shadow = transform;
    shadow.Tint = sf::Color(0, 0, 0, ShadowAlpha);

    for (int layer = 0; layer < ShadowLayers; ++layer) {
        shadow.Scale = transform.Scale * (1.f + ShadowSpread * static_cast<float>(layer));

        appendPiece(out, piece, position + offset, shadow);
    }
}

void BoardView::drawPieceBatch(sf::RenderTarget& target) const {
    if (!m_PieceBatch.empty()) target.draw(m_PieceBatch.data(), m_PieceBatch.size(), sf::PrimitiveType::Triangles, &m_Pieces);
}

void BoardView::renderPiece(
    sf::RenderTarget& target, Chess::Piece piece, sf::Vector2f position, const PieceTransform& transform
) const {
    m_PieceBatch.clear();
    appendPiece(m_PieceBatch, piece, position, transform);
    drawPieceBatch(target);
}

void BoardView::renderDraggedPiece(sf::RenderTarget& target, sf::Vector2i mouse) const {
    const Chess::Piece piece = m_Game->ViewBoard().GetPieceAt(m_Selected);
    const sf::Vector2f position = sf::Vector2f(mouse) - squareExtent() * 0.5f - sf::Vector2f(0.f, squareExtent().y * m_DragLift);
    const PieceTransform transform = pieceTransform(m_Selected).Then({.Angle = m_DragTilt});

    m_PieceBatch.clear();
    appendShadow(m_PieceBatch, piece, position, transform);
    appendPiece(m_PieceBatch, piece, position, transform);
    drawPieceBatch(target);
}

void BoardView::renderPieces(const UI::Painter& painter, bool mouseHeld, sf::Vector2i mouse) const {
    const Chess::Board& board = m_Game->ViewBoard();

    // dragged piece is drawn at the mouse
    const int dragged = mouseHeld ? m_Selected : Chess::NullPos;

    std::vector<sf::Vertex>& batch = m_PieceBatch;
    batch.clear();
    batch.reserve((Chess::NullPos + 4) * 6);

    for (int idx = 0; idx < Chess::NullPos; ++idx) {
        if (idx == dragged || board.GetPieceAt(idx).Type == Chess::PieceType::None) continue;

        if (isSliding(idx)) continue;

        // promoted piece stays behind the menu until it's gone
        if (m_PromotionPop.Square == idx && m_PromotionOpen > 0.f) continue;

        PieceTransform transform = pieceTransform(idx);

        for (const SquareEffect& effect : m_Returning) {
            if (effect.Square == idx) transform.Tint.a = static_cast<uint8_t>(255.f * effect.Watch.Progress(AnimationDuration));
        }

        appendPiece(batch, board.GetPieceAt(idx), squarePosition(idx), transform);
    }

    for (const PieceMoveAnim& anim : m_Animations) {
        const sf::Vector2f end(
            static_cast<float>(mapFile(Chess::ToFile(anim.End))), static_cast<float>(mapRank(Chess::ToRank(anim.End)))
        );

        const sf::Vector2f start(
            static_cast<float>(mapFile(Chess::ToFile(anim.Start))), static_cast<float>(mapRank(Chess::ToRank(anim.Start)))
        );

        const sf::Vector2f back = start - end; // timer runs from 1 to 0
        const sf::Vector2f position = (end + back * anim.Timer) * m_Square;

        const float length = Length(back);
        const float tilt = length ? -back.x / length * 1.2f * anim.Timer * (1.f - anim.Timer) : 0.f;

        appendPiece(batch, board.GetPieceAt(anim.End), m_Origin + position, {.Angle = tilt});
    }

    for (const CaptureGhost& ghost : m_Ghosts) {
        const float progress = ghost.Effect.Watch.Progress(GhostDuration);
        const float eased = EaseOut(progress);

        appendPiece(
            batch, ghost.Piece, squarePosition(ghost.Effect.Square) - sf::Vector2f(0.f, m_Square * GhostRise * eased),
            {.Scale = 1.f + GhostGrowth * eased, .Tint = sf::Color(255, 255, 255, static_cast<uint8_t>(GhostAlpha * (1.f - progress)))}
        );
    }

    // static: the dragged piece and the one it leaves behind join the same draw call
    if (!m_Smooth && dragged != Chess::NullPos) {
        const Chess::Piece piece = board.GetPieceAt(dragged);

        if (m_Theme->DrawSelectedPieceGhost()) appendPiece(batch, piece, squarePosition(dragged));

        appendPiece(batch, piece, sf::Vector2f(mouse) - squareExtent() * 0.5f - sf::Vector2f(0.f, squareExtent().y * m_DragLift));
    }

    drawPieceBatch(painter.Target);
}

void BoardView::highlightSquare(sf::RenderTarget& target, uint8_t square, sf::Color color, float fill) const {
    if (m_Markers & Chess::IndexToMask(square)) return;

    RenderCircleFill(target, color, squarePosition(square), m_Square, fill);
}

void BoardView::renderIllegalFlash(sf::RenderTarget& target) const {
    if (!m_IllegalFlash.Playing()) return;

    const float remaining = 1.f - m_IllegalFlash.Watch.Progress(IllegalFlashDuration);
    const sf::Vector2f position = squarePosition(m_IllegalFlash.Square);

    Utils::RenderQuad(target, Utils::ConvertAlpha(m_Theme->GetMarkerHighlight(), remaining), position, squareExtent());

    const float radius = m_Square * (IllegalCircleStart + IllegalCircleGrowth * (1.f - remaining));

    sf::CircleShape circle(radius);
    circle.setOrigin(sf::Vector2f(radius, radius));
    circle.setPosition(position + squareExtent() * 0.5f);
    circle.setFillColor(Utils::ConvertAlpha(IllegalCircleColor, remaining));

    target.draw(circle);
}

void BoardView::renderKingAlert(sf::RenderTarget& target) const {
    if (m_KingAlert.Square == Chess::NullPos) return;

    // static keeps a steady highlight instead of the pulse
    const sf::Color color = m_Smooth
        ? KingEffects::Pulse(m_KingAlert.Watch.Seconds(), m_KingAlert.Mate)
        : KingEffects::Pulse(KingEffects::MatePulseIn, true);

    Utils::RenderQuad(target, color, squarePosition(m_KingAlert.Square), squareExtent());
}

void BoardView::renderHints(sf::RenderTarget& target, std::optional<int> hovered) const {
    if (m_HintGrow <= 0.f) return;

    const float dotRadius = m_Square * 0.15f * m_HintGrow;
    const float dotOffset = m_Square * 0.5f - dotRadius;
    std::optional<sf::CircleShape> dot;

    for (const Chess::Move& move : m_Hints) {
        const sf::Vector2f position = squarePosition(move.TargetSquare);

        if (m_Theme->DrawHoveredLegalSq() && hasSelection() && hovered && move.TargetSquare == *hovered) {
            Utils::RenderQuad(target, m_Theme->GetLegalMoveHighlight(), position, squareExtent());
        } else if (Chess::HasFlag(move.Flag, Chess::MoveFlag::Capture) && !Chess::HasFlag(move.Flag, Chess::MoveFlag::EnPassant)) {
            m_Theme->RenderCaptureOverlay(target, position, m_Square, m_HintGrow);
        } else {
            if (!dot) {
                dot.emplace(dotRadius);
                dot->setFillColor(m_Theme->GetLegalMoveHighlight());
            }

            dot->setPosition(sf::Vector2f(position.x + dotOffset, position.y + dotOffset));

            target.draw(*dot);
        }
    }
}

void BoardView::renderHighlights(const UI::Painter& painter, sf::Vector2i mouse) const {
    sf::RenderTarget& target = painter.Target;
    const std::optional<int> hovered = squareAt(mouse);

    for (uint64_t remaining = m_Markers; remaining; remaining &= remaining - 1) {
        m_Theme->RenderMarker(target, squarePosition(Chess::MaskToIndex(remaining)), m_Square);
    }

    renderIllegalFlash(target);

    const Chess::Move last = m_Game->ViewLastMove();

    if (last && m_Mark) {
        const unsigned int rgb = ColorOf(*m_Mark);
        const sf::Color color(rgb >> 16, (rgb >> 8) & 255, rgb & 255, 165);
        highlightSquare(target, last.StartingSquare, color);
        highlightSquare(target, last.TargetSquare, color);
    } else if (last) {
        highlightSquare(target, last.StartingSquare, m_Theme->GetLastMoveHighlight());

        const bool targetIsLegalForSelection = std::any_of(m_LegalMoves.begin(), m_LegalMoves.end(), [&](Chess::Move move) {
            return move.TargetSquare == last.TargetSquare;
        });

        if (m_Theme->DrawLastMoveTargetIfCapturable() || !targetIsLegalForSelection) {
            const float fill = EaseOut(m_TargetFill.ProgressAt(last.TargetSquare, FillDuration));

            highlightSquare(target, last.TargetSquare, m_Theme->GetLastMoveHighlight(), fill);
        }
    }

    renderKingAlert(target);

    if (hasSelection()) {
        if (m_Smooth && m_Theme->DrawSelectedPieceGhost()) renderPiece(target, m_Game->ViewBoard().GetPieceAt(m_Selected), squarePosition(m_Selected));

        highlightSquare(target, m_Selected, m_Theme->GetSelectedHighlight(), m_Smooth ? EaseOut(m_SelectWatch.Progress(FillDuration)) : 1.f);
    }

    renderHints(target, hovered);

    if (hasSelection() && hovered && m_Theme->DrawHoveredSqOutline() && m_Dragging && pointerHeld()) {
        Utils::RenderFrame(target, sf::Color(255, 255, 255, 166), squarePosition(*hovered), squareExtent(), 0.05f);
    }
}

void BoardView::renderArrow(sf::RenderTarget& target, Arrow arrow, sf::Color color) const {
    const float arrowWidth = m_Square * 0.185f;
    const float headLength = m_Square * 0.40f;
    const float headWidth = m_Square * 0.45f;

    const sf::Vector2f half(m_Square * 0.5f, m_Square * 0.5f);
    const sf::Vector2f startPos = squarePosition(arrow.Start) + half;
    const sf::Vector2f endPos = squarePosition(arrow.End) + half;

    const int rankDiff = std::abs(Chess::ToRank(arrow.End) - Chess::ToRank(arrow.Start));
    const int fileDiff = std::abs(Chess::ToFile(arrow.End) - Chess::ToFile(arrow.Start));

    const bool knightMove = (rankDiff == 2 && fileDiff == 1) || (rankDiff == 1 && fileDiff == 2);

    if (m_Theme->DrawKnightArrowAsL() && knightMove) {
        const sf::Vector2f midPos = rankDiff == 2 ? sf::Vector2f(startPos.x, endPos.y) : sf::Vector2f(endPos.x, startPos.y);

        const sf::Vector2f dir1 = midPos - startPos;
        const sf::Vector2f dir2 = endPos - midPos;
        const float len1 = Length(dir1), len2 = Length(dir2);

        if (len1 <= 0.f || len2 <= 0.f) return;

        const sf::Vector2f norm1 = Normalized(dir1, len1);
        const sf::Vector2f perp1(-norm1.y, norm1.x);
        const sf::Vector2f norm2 = Normalized(dir2, len2);
        const sf::Vector2f perp2(-norm2.y, norm2.x);

        const sf::Vector2f seg1End = midPos + norm1 * (arrowWidth * 0.5f);
        const sf::Vector2f seg2Start = midPos + norm2 * (arrowWidth * 0.5f);
        const sf::Vector2f shaftEnd = endPos - norm2 * headLength;

        const sf::Vertex shaft1[] = {
            sf::Vertex(startPos + perp1 * (arrowWidth * 0.5f), color),
            sf::Vertex(startPos - perp1 * (arrowWidth * 0.5f), color),
            sf::Vertex(seg1End + perp1 * (arrowWidth * 0.5f), color),
            sf::Vertex(seg1End - perp1 * (arrowWidth * 0.5f), color)
        };

        const sf::Vertex shaft2[] = {
            sf::Vertex(seg2Start + perp2 * (arrowWidth * 0.5f), color),
            sf::Vertex(seg2Start - perp2 * (arrowWidth * 0.5f), color),
            sf::Vertex(shaftEnd + perp2 * (arrowWidth * 0.5f), color),
            sf::Vertex(shaftEnd - perp2 * (arrowWidth * 0.5f), color)
        };

        const sf::Vertex head[] = {
            sf::Vertex(shaftEnd + perp2 * (headWidth * 0.5f), color),
            sf::Vertex(endPos, color),
            sf::Vertex(shaftEnd - perp2 * (headWidth * 0.5f), color)
        };

        target.draw(shaft1, 4, sf::PrimitiveType::TriangleStrip);
        target.draw(shaft2, 4, sf::PrimitiveType::TriangleStrip);
        target.draw(head, 3, sf::PrimitiveType::Triangles);

        return;
    }

    const sf::Vector2f dir = endPos - startPos;
    const float length = Length(dir);

    if (length == 0.f) return;

    const sf::Vector2f norm = Normalized(dir, length);
    const sf::Vector2f perp(-norm.y, norm.x);

    const sf::Vector2f adjustedStart = startPos + norm * (m_Square * 0.15f);
    const sf::Vector2f adjustedEnd = endPos - norm * (m_Square * 0.15f);
    const sf::Vector2f shaftEnd = adjustedEnd - norm * headLength;

    const sf::Vertex shaft[] = {
        sf::Vertex(adjustedStart + perp * (arrowWidth * 0.5f), color),
        sf::Vertex(adjustedStart - perp * (arrowWidth * 0.5f), color),
        sf::Vertex(shaftEnd + perp * (arrowWidth * 0.5f), color),
        sf::Vertex(shaftEnd - perp * (arrowWidth * 0.5f), color)
    };

    const sf::Vertex head[] = {
        sf::Vertex(shaftEnd + perp * (headWidth * 0.5f), color),
        sf::Vertex(adjustedEnd, color),
        sf::Vertex(shaftEnd - perp * (headWidth * 0.5f), color)
    };

    target.draw(shaft, 4, sf::PrimitiveType::TriangleStrip);
    target.draw(head, 3, sf::PrimitiveType::Triangles);
}

void BoardView::renderPromotionMenu(const UI::Painter& painter) const {
    sf::RenderTarget& target = painter.Target;
    const float open = Smooth(m_PromotionOpen);

    fillBoard(target, Utils::ConvertAlpha(sf::Color(0, 0, 0, 130), open));

    const sf::Vector2f anchor = promotionSlot(0);
    const float height = PromotionSlots * m_Square * open;
    const float top = promotionOpensDown() ? anchor.y : anchor.y + m_Square - height;

    Utils::RenderRoundedQuad(target, sf::Color(255, 255, 255, 245), {anchor.x, top}, {m_Square, height}, 0.12f);

    int slot = 0;
    for (const Chess::PieceType type : Chess::PromotionTypes) {
        const float reveal = std::clamp(height / m_Square - static_cast<float>(slot), 0.f, 1.f);

        if (reveal > 0.f) renderPiece(target, Chess::Piece{type, m_PromotionColor}, promotionSlot(slot), {.Scale = reveal});

        ++slot;
    }
}

void BoardView::renderGameOver(const UI::Painter& painter) const {
    sf::RenderTarget& target = painter.Target;
    const UI::Context& ctx = painter.Ctx;

    const float eased = Smooth(std::min(1.f, m_GameOverTimer / GameOverFadeIn));
    const float boardSize = boardSide();

    fillBoard(target, Utils::ConvertAlpha(ctx.Pal.Scrim, eased));

    const unsigned int titleSize = static_cast<unsigned int>(m_Square * 0.85f);
    const unsigned int subSize = static_cast<unsigned int>(m_Square * 0.22f);

    const float titleWidth = ctx.DisplayWidth(m_GameOverTitle, titleSize);
    const float subWidth = ctx.TextWidth(m_GameOverSubtitle, subSize);
    const float titleHeight = ctx.DisplayCapMetrics(titleSize).second;
    const float subHeight = ctx.CapMetrics(subSize, false).second;

    const float padH = m_Square * 0.60f;
    const float padV = m_Square * 0.50f;
    const float gap = m_Square * 0.26f;

    const float cardWidth = std::max(titleWidth, subWidth) + padH * 2.f;
    const float cardHeight = titleHeight + subHeight + gap + padV * 2.f;

    const sf::Vector2f center = m_Origin + sf::Vector2f(boardSize, boardSize) * 0.5f;
    const float slide = (1.f - eased) * m_Square * 0.55f;
    const sf::Vector2f cardPosition(center.x - cardWidth * 0.5f, center.y - cardHeight * 0.5f + slide);

    Utils::RenderRoundedQuad(target, Utils::ConvertAlpha(ctx.Pal.Panel, eased), cardPosition, {cardWidth, cardHeight}, 0.1f);

    // separator in the color of the outcome
    const float lineWidth = cardWidth * 0.5f;
    const float lineY = cardPosition.y + padV + titleHeight + gap * 0.5f;

    Utils::RenderQuad(target, Utils::ConvertAlpha(ToneColor(ctx, m_GameOverTone), eased), {center.x - lineWidth * 0.5f, lineY}, {lineWidth, 2.f});

    painter.Display(
        m_GameOverTitle, sf::FloatRect({cardPosition.x, cardPosition.y + padV}, {cardWidth, titleHeight}),
        titleSize, Utils::ConvertAlpha(ctx.Pal.Text, eased), UI::Align::Center
    );

    painter.Text(
        m_GameOverSubtitle, sf::FloatRect({cardPosition.x, cardPosition.y + padV + titleHeight + gap}, {cardWidth, subHeight}),
        subSize, Utils::ConvertAlpha(ctx.Pal.TextDim, eased), UI::Align::Center
    );

    // confetti falls in front of the card
    m_Particles.Render(target, m_Theme->GetParticles(), eased);
}

void BoardView::renderVersus(const UI::Painter& painter) const {
    sf::RenderTarget& target = painter.Target;
    const UI::Context& ctx = painter.Ctx;

    float eased = 1.f;

    if (m_VersusTimer < VersusIn) eased = Smoother(m_VersusTimer / VersusIn);
    else if (m_VersusTimer > VersusIn + VersusHold) eased = 1.f - Smoother((m_VersusTimer - VersusIn - VersusHold) / VersusOut);

    if (eased <= 0.f) return;

    const float boardSize = boardSide();
    const float middle = m_Origin.y + boardSize * 0.5f;
    const float halfHeight = boardSize * 0.5f;

    const float topY = middle - halfHeight - (1.f - eased) * (boardSize * 0.5f);
    const float bottomY = middle + (1.f - eased) * (boardSize * 0.5f);

    const sf::Color band = Utils::ConvertAlpha(sf::Color(16, 15, 14, 205), eased);

    const float left = std::floor(m_Origin.x);
    const float width = std::ceil(m_Origin.x + boardSize) - left;

    const float topStart = std::floor(topY - 0.01f);
    const float topEnd = std::round(topY + halfHeight);
    const float bottomStart = std::round(bottomY);
    const float bottomEnd = std::ceil(bottomY + halfHeight + 0.01f);

    Utils::RenderQuad(target, band, {left, topStart}, {width, topEnd - topStart});
    Utils::RenderQuad(target, band, {left, bottomStart}, {width, bottomEnd - bottomStart});

    const float pop = 0.88f + 0.12f * eased;

    const auto fitted = [&](const std::string& name) {
        unsigned int size = static_cast<unsigned int>(boardSize * 0.085f * pop);
        const float maxWidth = boardSize * 0.66f;
        const float measured = ctx.DisplayWidth(name, size);

        if (measured > maxWidth) size = std::max(8u, static_cast<unsigned int>(static_cast<float>(size) * maxWidth / measured));

        return size;
        };

    const unsigned int topSize = fitted(m_VersusTop), bottomSize = fitted(m_VersusBottom);
    const unsigned int vsSize = std::max(8u, static_cast<unsigned int>(boardSize * 0.04f * pop));

    const float topCap = ctx.DisplayCapMetrics(topSize).second;
    const float bottomCap = ctx.DisplayCapMetrics(bottomSize).second;
    const float vsCap = ctx.DisplayCapMetrics(vsSize).second;
    const float vsWidth = ctx.DisplayWidth("VS", vsSize);

    const float padH = boardSize * 0.06f * pop;
    const float padV = boardSize * 0.04f * pop;
    const float gap = boardSize * 0.03f * pop;

    const float contentWidth = std::max({ctx.DisplayWidth(m_VersusTop, topSize), ctx.DisplayWidth(m_VersusBottom, bottomSize), boardSize * 0.36f * pop});
    const sf::Vector2f card(contentWidth + padH * 2.f, topCap + bottomCap + vsCap + gap * 2.f + padV * 2.f);
    const sf::Vector2f cardPosition(m_Origin.x + (boardSize - card.x) * 0.5f, middle - card.y * 0.5f);

    const float stroke = std::max(2.f, std::round(m_Square * 0.03f));
    const float border = std::max(1.f, std::round(m_Square * 0.02f));

    Utils::RenderRoundedQuad(target, Utils::ConvertAlpha(ctx.Pal.Border, eased), cardPosition - sf::Vector2f(border, border), card + sf::Vector2f(border, border) * 2.f, 0.1f);
    Utils::RenderRoundedQuad(target, Utils::ConvertAlpha(ctx.Pal.Panel, eased), cardPosition, card, 0.1f);

    const float topNameY = cardPosition.y + padV;
    const float vsY = topNameY + topCap + gap;
    const float bottomNameY = vsY + vsCap + gap;

    painter.Display(
        m_VersusTop, sf::FloatRect({cardPosition.x, topNameY}, {card.x, topCap}),
        topSize, Utils::ConvertAlpha(ctx.Pal.Text, eased), UI::Align::Center
    );

    painter.Display(
        m_VersusBottom, sf::FloatRect({cardPosition.x, bottomNameY}, {card.x, bottomCap}),
        bottomSize, Utils::ConvertAlpha(ctx.Pal.Text, eased), UI::Align::Center
    );

    const sf::Color accent = Utils::ConvertAlpha(ctx.Pal.Accent, eased);
    const float center = m_Origin.x + boardSize * 0.5f;
    const float lineY = std::round(vsY + vsCap * 0.5f - stroke * 0.5f);
    const float lineGap = boardSize * 0.025f * pop;
    const float lineLength = contentWidth * 0.5f - vsWidth * 0.5f - lineGap;

    Utils::RenderQuad(target, accent, {center - vsWidth * 0.5f - lineGap - lineLength, lineY}, {lineLength, stroke});
    Utils::RenderQuad(target, accent, {center + vsWidth * 0.5f + lineGap, lineY}, {lineLength, stroke});

    painter.Display("VS", sf::FloatRect({cardPosition.x, vsY}, {card.x, vsCap}), vsSize, accent, UI::Align::Center);
}

void BoardView::renderBadge(const UI::Painter& painter) const {
    const Chess::Move last = m_Game->ViewLastMove();
    if (!m_Mark || !last) return;

    // top right of the piece, kept on the board whichever way it faces
    const float size = m_Square * 0.42f;
    const sf::Vector2f corner = squarePosition(last.TargetSquare), a = squarePosition(0), h = squarePosition(63);
    const float right = std::max(a.x, h.x) + m_Square, top = std::min(a.y, h.y);
    const float x = std::min(corner.x + m_Square - size * 0.65f, right - size);
    const float y = std::max(corner.y - size * 0.35f, top);

    if (m_Badges) painter.Tile(*m_Badges, static_cast<int>(*m_Mark), sf::FloatRect({x, y}, {size, size}));
}

void BoardView::Render(const UI::Painter& painter, sf::Vector2i mouse) const {
    if (!m_Theme) return;

    sf::RenderTarget& target = painter.Target;
    const bool mouseHeld = m_Dragging && pointerHeld();

    renderBoard(painter);

    if (m_InspectionT > 0.f) fillBoard(target, sf::Color(255, 245, 255, static_cast<uint8_t>(38 * m_InspectionT)));

    renderHighlights(painter, mouse);
    renderPieces(painter, mouseHeld, mouse);
    renderBadge(painter);

    if (m_Missed) {
        sf::Color best(ColorOf(MoveClass::Best) << 8 | 0xD0);
        renderArrow(target, m_Missed, best);
    }
    if (m_DrawingArrow) renderArrow(target, m_DrawingArrow, m_Theme->GetArrow());
    for (const Arrow arrow : m_Arrows) renderArrow(target, arrow, m_Theme->GetArrow());

    if (m_Smooth && mouseHeld && hasSelection()) renderDraggedPiece(target, mouse);

    if (m_VersusTimer > 0.f) renderVersus(painter);
    if (m_GameOverTimer > 0.f) renderGameOver(painter);
    if (m_PromotionOpen > 0.f) renderPromotionMenu(painter);
}
