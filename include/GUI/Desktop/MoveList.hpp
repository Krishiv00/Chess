#pragma once

#include <algorithm>
#include <functional>
#include <memory>
#include <string>
#include <vector>

#include "GUI/Shared/App/ReviewRunner.hpp"
#include "GUI/Shared/App/Game.hpp"
#include "GUI/Shared/Tables.hpp"
#include "GUI/Shared/UI/UI.hpp"

// the move table of the desktop side panel
namespace Panel {
    using namespace Tables::Panel;

    class MoveList final : public UI::Widget {
    private:
        class Rows final : public UI::Widget {
        private:
            const Game& m_Game;
            std::optional<std::size_t> m_Hovered;

            // cells skipped in the first row when black moved first
            [[nodiscard]]
            int offset() const {
                return m_Game.FirstSide() == Chess::PieceColor::Black ? 1 : 0;
            }

            [[nodiscard]]
            int rowCount() const {
                const int plies = static_cast<int>(m_Game.History().size()) + offset();
                return (plies + 1) / 2;
            }

            [[nodiscard]]
            std::optional<std::size_t> plyAt(sf::Vector2f position) const {
                const float numberWidth = m_Ctx.Px(NumberWidth);
                const float x = position.x - m_Rect.position.x - numberWidth, y = position.y - m_Rect.position.y;

                if (!m_Rect.contains(position) || x < 0.f) return std::nullopt;

                const int column = x < (m_Rect.size.x - numberWidth) * 0.5f ? 0 : 1;
                const int ply = static_cast<int>(y / m_Ctx.Px(RowHeight)) * 2 + column - offset();

                if (ply < 0 || ply >= static_cast<int>(m_Game.History().size())) return std::nullopt;

                return static_cast<std::size_t>(ply);
            }

        public:
            std::function<void(std::size_t)> OnPick;

            Rows(const UI::Context& context, const Game& game) : Widget(context), m_Game(game) {}

            // vertical span of the row with this move, inside the list
            [[nodiscard]]
            std::pair<float, float> RowSpan(std::size_t ply) const {
                const float top = static_cast<float>((static_cast<int>(ply) + offset()) / 2) * m_Ctx.Px(RowHeight);
                return {top, top + m_Ctx.Px(RowHeight)};
            }

            void Update(float, sf::Vector2f mouse) override {
                m_Hovered = plyAt(mouse);
            }

            bool OnPressed(sf::Vector2f position) override {
                const std::optional<std::size_t> ply = plyAt(position);

                if (ply && OnPick) OnPick(*ply + 1);

                return ply.has_value();
            }

            UI::CursorKind CursorAt(sf::Vector2f position) const override {
                return plyAt(position) ? UI::CursorKind::Hand : UI::CursorKind::Arrow;
            }

            float PreferredHeight(float) const override {
                return static_cast<float>(rowCount()) * m_Ctx.Px(RowHeight);
            }

            const std::vector<MoveClass>* Marks{nullptr};
            const sf::Texture* Badges{nullptr};

            void Render(const UI::Painter& painter) const override {
                const UI::Palette& pal = m_Ctx.Pal;
                const auto& history = m_Game.History();

                const float rowHeight = m_Ctx.Px(RowHeight);
                const float numberWidth = m_Ctx.Px(NumberWidth);
                const float cellWidth = (m_Rect.size.x - numberWidth) * 0.5f;
                const unsigned int size = m_Ctx.FontPx(14.f);

                // only visible rows are touched
                const sf::FloatRect& visible = painter.VisibleRect();
                const int rows = rowCount();
                const int firstRow = std::max(0, static_cast<int>(std::floor((visible.position.y - m_Rect.position.y) / rowHeight)));
                const int lastRow = std::min(rows - 1, static_cast<int>(std::floor((visible.position.y + visible.size.y - m_Rect.position.y) / rowHeight)));

                for (int row = firstRow; row <= lastRow; ++row) {
                    const float y = m_Rect.position.y + static_cast<float>(row) * rowHeight;

                    painter.Text(
                        std::to_string(m_Game.FirstMoveNumber() + static_cast<unsigned int>(row)) + ".",
                        sf::FloatRect({m_Rect.position.x + m_Ctx.Px(4.f), y}, {numberWidth, rowHeight}), size, pal.TextDim
                    );

                    for (int column = 0; column < 2; ++column) {
                        const int ply = row * 2 + column - offset();
                        const sf::FloatRect cell(
                            {m_Rect.position.x + numberWidth + static_cast<float>(column) * cellWidth, y + m_Ctx.Px(2.f)},
                            {cellWidth - m_Ctx.Px(4.f), rowHeight - m_Ctx.Px(4.f)}
                        );

                        if (ply < 0) {
                            painter.Text("...", cell, size, pal.TextDim, UI::Align::Left);
                            continue;
                        }

                        if (ply >= static_cast<int>(history.size())) continue;

                        const bool latest = ply == static_cast<int>(m_Game.ViewPly()) - 1;

                        const bool hovered = m_Hovered == static_cast<std::size_t>(ply);

                        // fainter than the current move, so the two don't look alike
                        sf::Color faint = pal.Raised;
                        faint.a = 150;

                        if (latest) painter.Round(cell, hovered ? pal.RaisedHover : pal.Raised, m_Ctx.Px(4.f));
                        else if (hovered) painter.Round(cell, faint, m_Ctx.Px(4.f));

                        painter.Text(
                            history[static_cast<std::size_t>(ply)].San,
                            sf::FloatRect({cell.position.x + m_Ctx.Px(8.f), cell.position.y}, {cell.size.x - m_Ctx.Px(8.f), cell.size.y}),
                            size, pal.Text, UI::Align::Left, latest
                        );

                        if (Marks && static_cast<std::size_t>(ply) < Marks->size()) {
                            const float dot = m_Ctx.Px(20.f);
                            if (Badges) painter.Tile(*Badges, static_cast<int>((*Marks)[static_cast<std::size_t>(ply)]),
                                sf::FloatRect({cell.position.x + cell.size.x - dot - m_Ctx.Px(4.f), cell.position.y + (cell.size.y - dot) * 0.5f}, {dot, dot}));
                        }
                    }
                }
            }
        };

        const Game& m_Game;
        const bool& m_ShowOpening;
        // owned by the scroll view, set by makeRows: must be declared before m_Scroll
        Rows* m_Rows{nullptr};
        UI::ScrollView m_Scroll;
        std::size_t m_Count{0};
        std::size_t m_View{0};

        [[nodiscard]]
        std::unique_ptr<Rows> makeRows(const UI::Context& context, const Game& game, std::function<void(std::size_t)> onPick) {
            auto rows = std::make_unique<Rows>(context, game);
            rows->OnPick = std::move(onPick);
            m_Rows = rows.get();

            return rows;
        }

        // wrapped opening name, at most OpeningLines
        [[nodiscard]]
        std::vector<std::string> openingLines(float width) const {
            const std::string_view name = m_Game.ViewOpening();

            const unsigned int size = m_Ctx.FontPx(12.f);
            std::vector<std::string> lines = m_Ctx.Wrap(std::string(name.empty() ? UnknownOpening : name), size, width);

            for (std::size_t i = OpeningLines; i < lines.size(); ++i) lines[OpeningLines - 1] += ' ' + lines[i];
            if (lines.size() > OpeningLines) lines.resize(OpeningLines);

            if (!lines.empty()) lines.back() = m_Ctx.Fit(lines.back(), size, width);

            return lines;
        }

    public:
        void SetMarks(const std::vector<MoveClass>* marks, const sf::Texture* badges) noexcept {
            m_Rows->Marks = marks; m_Rows->Badges = badges;
        }
        MoveList(const UI::Context& context, const Game& game, const bool& showOpening, std::function<void(std::size_t)> onPick) :
            Widget(context), m_Game(game), m_ShowOpening(showOpening), m_Scroll(context, makeRows(context, game, std::move(onPick))) {}

        bool OnPressed(sf::Vector2f position) override {
            return m_Scroll.OnPressed(position);
        }

        UI::CursorKind CursorAt(sf::Vector2f position) const override {
            return m_Scroll.CursorAt(position);
        }

        float PreferredHeight(float) const override {
            return 0.f;
        }

        void SetRect(sf::FloatRect rect) override {
            Widget::SetRect(rect);

            const float pad = m_Ctx.Px(8.f);
            // room for the longest title, known or not
            const float title = m_ShowOpening ? m_Ctx.Px(OpeningPadding + OpeningLineHeight * static_cast<float>(OpeningLines)) + pad : pad;

            m_Scroll.SetRect(sf::FloatRect({rect.position.x + pad, rect.position.y + title}, {rect.size.x - 2.f * pad, rect.size.y - title - pad}));
        }

        void Update(float deltaTime, sf::Vector2f mouse) override {
            const std::size_t count = m_Game.History().size(), view = m_Game.ViewPly();

            if (view != m_View || count != m_Count) {
                if (!m_Game.Viewing()) {
                    m_Scroll.ScrollToEnd();
                } else {
                    const auto [top, bottom] = m_Rows->RowSpan(view ? view - 1 : 0);
                    m_Scroll.Reveal(top, bottom);
                }

                m_Count = count;
                m_View = view;
            }

            m_Scroll.Update(deltaTime, mouse);
        }

        void Render(const UI::Painter& painter) const override {
            painter.Round(m_Rect, m_Ctx.Pal.Inset, m_Ctx.Px(8.f));

            const float textX = m_Rect.position.x + m_Ctx.Px(14.f);
            const float textWidth = m_Rect.size.x - 2.f * m_Ctx.Px(14.f);
            const unsigned int openingSize = m_Ctx.FontPx(12.f);

            const std::vector<std::string> lines = m_ShowOpening ? openingLines(textWidth) : std::vector<std::string>{};

            // short names sit in the middle of the title area
            const float shift = 0.5f * static_cast<float>(OpeningLines - lines.size());

            for (std::size_t i = 0; i < lines.size(); ++i) {
                const float y = m_Rect.position.y + m_Ctx.Px(OpeningPadding + OpeningLineHeight * (static_cast<float>(i) + shift));

                painter.Text(lines[i], sf::FloatRect({textX, y}, {textWidth, m_Ctx.Px(OpeningLineHeight)}), openingSize, m_Ctx.Pal.TextDim);
            }

            m_Scroll.Render(painter);
        }

        bool OnScroll(sf::Vector2f position, float delta) override {
            return m_Scroll.OnScroll(position, delta);
        }
    };
}
