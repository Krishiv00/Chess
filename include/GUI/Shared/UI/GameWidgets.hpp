#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <string>
#include <vector>

#include "GUI/Shared/Tables.hpp"
#include "GUI/Shared/UI/UI.hpp"

// widgets about a game that every frontend shows
namespace Panel {
    using namespace Tables::Panel;

    class PlayerCard final : public UI::Widget {
    public:
        struct Data {
            std::string Name;
            std::string Subtitle;
            std::string Avatar;
            std::string Material;
            sf::Color AvatarFill;
            sf::Color AvatarInk;
            bool Turn{false};
            std::string Clock; // empty = no clock
            bool Running{false};
            bool Low{false};
        };

    private:
        Data m_Data;

    public:
        explicit PlayerCard(const UI::Context& context) : Widget(context) {}

        void Set(Data data) {
            m_Data = std::move(data);
        }

        float PreferredHeight(float) const override {
            return m_Ctx.Px(56.f);
        }

        void Render(const UI::Painter& painter) const override {
            const UI::Palette& pal = m_Ctx.Pal;
            const float x = m_Rect.position.x, y = m_Rect.position.y, h = m_Rect.size.y;

            const sf::FloatRect avatar({x, y + (h - m_Ctx.Px(44.f)) * 0.5f}, {m_Ctx.Px(44.f), m_Ctx.Px(44.f)});

            painter.Round(avatar, m_Data.AvatarFill, m_Ctx.Px(6.f));

            // side to move gets an accent ring on the avatar
            if (m_Data.Turn) {
                const float outset = m_Ctx.Px(3.f);
                const sf::FloatRect ring({avatar.position.x - outset, avatar.position.y - outset}, {avatar.size.x + 2.f * outset, avatar.size.y + 2.f * outset});

                painter.Ring(ring, pal.Accent, m_Ctx.Px(9.f), m_Ctx.Px(2.f));
            }

            painter.Text(m_Data.Avatar, avatar, m_Ctx.FontPx(13.f), m_Data.AvatarInk, UI::Align::Center, true);

            const float textX = x + m_Ctx.Px(56.f);
            const float clockWidth = m_Ctx.Px(84.f);
            const float textWidth = m_Rect.size.x - m_Ctx.Px(56.f) - clockWidth - m_Ctx.Px(8.f);

            const unsigned int nameSize = m_Ctx.FontPx(15.f), materialSize = m_Ctx.FontPx(12.5f);
            const float materialWidth = m_Data.Material.empty() ? 0.f : m_Ctx.TextWidth(m_Data.Material, materialSize, true) + m_Ctx.Px(8.f);

            const std::string name = m_Ctx.Fit(m_Data.Name, nameSize, textWidth - materialWidth, true);
            const sf::FloatRect nameBox({textX, y + h * 0.1f}, {textWidth, h * 0.42f});

            painter.Text(name, nameBox, nameSize, pal.Text, UI::Align::Left, true);

            if (!m_Data.Material.empty()) {
                const float offset = m_Ctx.TextWidth(name, nameSize, true) + m_Ctx.Px(8.f);

                painter.Text(m_Data.Material, sf::FloatRect({textX + offset, nameBox.position.y}, {materialWidth, nameBox.size.y}), materialSize, pal.TextDim, UI::Align::Left, true);
            }

            painter.Text(
                m_Ctx.Fit(m_Data.Subtitle, m_Ctx.FontPx(12.f), textWidth), sf::FloatRect({textX, y + h * 0.52f}, {textWidth, h * 0.36f}),
                m_Ctx.FontPx(12.f), pal.TextDim
            );

            const sf::FloatRect clock({x + m_Rect.size.x - clockWidth, y + (h - m_Ctx.Px(36.f)) * 0.5f}, {clockWidth, m_Ctx.Px(36.f)});

            // the running clock is lit
            sf::Color fill = m_Data.Running ? pal.Text : pal.Inset;
            sf::Color ink = m_Data.Running ? pal.Inset : pal.TextDim;

            // low on time: red in every theme, deeper while it waits
            if (m_Data.Low) {
                fill = m_Data.Running ? sf::Color(178, 52, 48) : sf::Color(96, 42, 40);
                ink = m_Data.Running ? sf::Color::White : sf::Color(236, 168, 164);
            }

            painter.Round(clock, fill, m_Ctx.Px(6.f));

            // an untimed game keeps the box, just with no time in it
            const bool untimed = m_Data.Clock.empty();
            painter.Text(untimed ? "--:--" : m_Data.Clock, clock, m_Ctx.FontPx(untimed ? 17.f : 20.f), ink, UI::Align::Center, true);
        }
    };

    // the game as a timeline, white fills from the bottom, black from the top
    class EvalGraph final : public UI::Widget {
    private:
        std::vector<float> m_Values; // white's share of the height, one per position
        std::size_t m_Done{0}; // positions worked out, the rest sit at even
        std::size_t m_Cursor{0};
        std::array<sf::Color, 2> m_Colors{};

        // how far the rounded corners cut in from the top and bottom at x
        [[nodiscard]]
        float cornerInset(float x) const {
            const float radius = m_Ctx.Px(8.f);
            const float edge = std::min(x - m_Rect.position.x, m_Rect.position.x + m_Rect.size.x - x);
            const float into = std::clamp(radius - edge, 0.f, radius);

            return radius - std::sqrt(radius * radius - into * into);
        }

        // change per position at i, flat at peaks so the curve never overshoots a score
        [[nodiscard]]
        float slope(std::size_t i) const {
            const std::size_t last = m_Values.size() - 1;
            if (last < 2) return m_Values[last] - m_Values[0];

            if (i == 0) return 0.5f * (3.f * (m_Values[1] - m_Values[0]) - slope(1));
            if (i == last) return 0.5f * (3.f * (m_Values[last] - m_Values[last - 1]) - slope(last - 1));

            const float before = m_Values[i] - m_Values[i - 1];
            const float after = m_Values[i + 1] - m_Values[i];

            if (before * after <= 0.f) return 0.f;

            const float size = std::min({std::abs(before), std::abs(after), 0.25f * std::abs(before + after)});

            return std::copysign(2.f * size, before);
        }

        // the smooth curve between positions, at is measured in positions
        [[nodiscard]]
        float valueAt(float at) const {
            if (m_Values.size() < 2) return m_Values.front();

            const std::size_t i = std::min(static_cast<std::size_t>(at), m_Values.size() - 2);
            const float t = at - static_cast<float>(i);
            const float t2 = t * t, t3 = t2 * t;

            return (2.f * t3 - 3.f * t2 + 1.f) * m_Values[i] + (t3 - 2.f * t2 + t) * slope(i)
                + (3.f * t2 - 2.f * t3) * m_Values[i + 1] + (t3 - t2) * slope(i + 1);
        }

    public:
        std::function<void(std::size_t)> OnPick;

        explicit EvalGraph(const UI::Context& context) : Widget(context) {}

        void Set(std::vector<float> values, std::size_t done, std::size_t cursor, const std::array<sf::Color, 2>& colors) {
            m_Values = std::move(values);
            m_Done = done;
            m_Cursor = cursor;
            m_Colors = colors;
        }

        float PreferredHeight(float) const override {
            return m_Ctx.Px(GraphHeight);
        }

        bool OnPressed(sf::Vector2f position) override {
            const std::size_t count = m_Values.size();

            if (!m_Rect.contains(position) || count < 2 || m_Rect.size.x <= 0.f) return false;

            const float share = std::clamp((position.x - m_Rect.position.x) / m_Rect.size.x, 0.f, 1.f);

            if (OnPick) OnPick(static_cast<std::size_t>(std::lround(share * static_cast<float>(count - 1))));

            return true;
        }

        UI::CursorKind CursorAt(sf::Vector2f position) const override {
            return m_Rect.contains(position) && m_Values.size() > 1 ? UI::CursorKind::Hand : UI::CursorKind::Arrow;
        }

        void Render(const UI::Painter& painter) const override {
            if (m_Values.empty() || m_Rect.size.x <= 0.f || m_Rect.size.y <= 0.f) return;

            // black behind, white drawn over it, both edge to edge
            painter.Round(m_Rect, m_Colors[1], m_Ctx.Px(8.f));

            const float left = m_Rect.position.x;
            const float top = m_Rect.position.y;
            const float bottom = top + m_Rect.size.y;
            const std::size_t count = m_Values.size();
            const float step = count > 1 ? m_Rect.size.x / static_cast<float>(count - 1) : 0.f;

            const auto yOf = [&](float value) { return bottom - value * m_Rect.size.y; };

            // one column per pixel, trimmed to the rounded corners
            const std::size_t columns = static_cast<std::size_t>(std::ceil(m_Rect.size.x));

            std::vector<sf::Vertex> strip;
            strip.reserve(columns * 2 + 2);

            for (std::size_t c = 0; c <= columns; ++c) {
                const float share = static_cast<float>(c) / static_cast<float>(columns);
                const float x = left + share * m_Rect.size.x;
                const float inset = cornerInset(x);
                const float y = std::clamp(yOf(valueAt(share * static_cast<float>(count - 1))), top + inset, bottom - inset);

                strip.emplace_back(sf::Vector2f(x, y), m_Colors[0]);
                strip.emplace_back(sf::Vector2f(x, bottom - inset), m_Colors[0]);
            }

            painter.Target.draw(strip.data(), strip.size(), sf::PrimitiveType::TriangleStrip);

            // equal
            const float line = std::max(1.f, std::round(m_Ctx.Px(2.f)));
            painter.Fill(sf::FloatRect({left, std::round(top + (m_Rect.size.y - line) * 0.5f)}, {m_Rect.size.x, line}), sf::Color(128, 128, 128, 150));

            // where the board is, once that position is on the graph
            if (m_Cursor < count) {
                const float width = std::max(2.f, m_Ctx.Px(2.f));
                const float dot = m_Ctx.Px(8.f);
                const float x = left + static_cast<float>(m_Cursor) * step;

                // both kept inside the graph at its ends
                const float lineX = std::clamp(x - width * 0.5f, left, left + m_Rect.size.x - width);
                const float inset = std::max(cornerInset(lineX), cornerInset(lineX + width));

                painter.Fill(sf::FloatRect({lineX, top + inset}, {width, m_Rect.size.y - 2.f * inset}), m_Ctx.Pal.Accent);

                const float dotX = std::clamp(x - dot * 0.5f, left, left + m_Rect.size.x - dot);
                const float dotY = std::clamp(yOf(m_Values[m_Cursor]) - dot * 0.5f, top, bottom - dot);

                painter.Round(sf::FloatRect({dotX, dotY}, {dot, dot}), m_Ctx.Pal.Accent, dot * 0.5f);
            }

            // gone once every position is in
            if (m_Done < count) {
                const float width = m_Ctx.Px(52.f);
                const float height = m_Ctx.Px(20.f);
                const sf::FloatRect badge({m_Rect.position.x + (m_Rect.size.x - width) * 0.5f, m_Rect.position.y + (m_Rect.size.y - height) * 0.5f}, {width, height});

                painter.Round(badge, m_Ctx.Pal.Panel, m_Ctx.Px(6.f));
                painter.Text(std::to_string(m_Done * 100 / count) + "%", badge, m_Ctx.FontPx(12.f), m_Ctx.Pal.Text, UI::Align::Center, true);
            }
        }
    };
}
