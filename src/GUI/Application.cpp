#include "GUI/Application.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <iostream>
#include <random>
#include <sstream>

#include "GUI/Tables.hpp"

using namespace Tables::Match;
using namespace Tables::Panel;

// tweakable numbers are in GUI/Tables.hpp

#pragma region Helpers

static std::string FormatMaterial(int difference) {
    return difference == 0 ? std::string() : (difference > 0 ? "+" : "") + std::to_string(difference);
}

static std::string FormatEvaluation(const Chess::Evaluation& evaluation) {
    if (evaluation.Mate) return "M" + std::to_string(std::abs(*evaluation.Mate));

    char text[16];
    (void)std::snprintf(text, sizeof(text), "%.1f", static_cast<float>(std::abs(evaluation.Score)) / 100.f);

    return text;
}

static std::string FormatResult(std::optional<Chess::PieceColor> winner) {
    return !winner ? "1/2" : *winner == Chess::PieceColor::White ? "1-0" : "0-1";
}

// "neo-wood" -> "Neo Wood"
static std::string DisplayName(const std::string& id) {
    std::string name = id;
    bool wordStart = true;

    for (char& c : name) {
        if (c == '-' || c == '_') c = ' ';

        if (wordStart && std::isalpha(static_cast<unsigned char>(c))) c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));

        wordStart = c == ' ';
    }

    return name;
}

static const char* ColorName(Chess::PieceColor color) {
    return color == Chess::PieceColor::White ? "White" : "Black";
}

static std::string FormatClock(int64_t ms) {
    char text[16];

    if (ms < Tables::Clock::LowTimeMs) {
        const int left = static_cast<int>(ms);
        (void)std::snprintf(text, sizeof(text), "00:%02d:%d", left / 1000, left % 1000 / 100);
    } else {
        const int seconds = static_cast<int>((ms + 999) / 1000);
        (void)std::snprintf(text, sizeof(text), "%d:%02d", seconds / 60, seconds % 60);
    }

    return text;
}

static int64_t UnixNow() {
    return static_cast<int64_t>(std::time(nullptr));
}

// the saved moves played out, false if they don't make sense
static bool Replay(Game& game, const SavedGame& save) {
    if (!game.Reset(save.StartFen)) return false;

    std::istringstream moves(save.Moves);

    for (std::string uci; moves >> uci;) {
        const std::optional<Chess::Move> move = Chess::Notation::ParseUci(game.Board(), uci);

        if (!move || game.Over()) return false;

        game.DoMove(*move);
    }

    return true;
}

struct Outcome {
    BannerTone Tone{BannerTone::Neutral};
    std::string Title;
    std::string Subtitle;
};

static Outcome DescribeResult(const Game& game, std::optional<Chess::PieceColor> viewer) {
    const std::optional<Chess::PieceColor> winner = game.Winner();

    std::string reason;

    switch (game.Result()) {
    case GameResult::Checkmate: reason = "By checkmate"; break;
    case GameResult::Stalemate: reason = "Stalemate"; break;
    case GameResult::DrawFiftyMove: reason = "Fifty-move rule"; break;
    case GameResult::DrawRepetition: reason = "Threefold repetition"; break;
    case GameResult::DrawInsufficient: reason = "Insufficient material"; break;
    case GameResult::DrawAgreement: reason = "Draw by agreement"; break;
    case GameResult::Resignation: reason = winner && viewer ? (*winner == *viewer ? "Opponent resigned" : "You resigned") : "By resignation"; break;
    case GameResult::Abandoned: reason = "Opponent left the game"; break;
    case GameResult::Timeout:
        if (!winner) reason = "Time ran out, too little left to mate";
        else reason = viewer ? (*winner == *viewer ? "Opponent ran out of time" : "You ran out of time") : "On time";
        break;
    default: return {};
    }

    if (!winner) return {BannerTone::Draw, "DRAW", reason};

    if (!viewer) return {BannerTone::Neutral, std::string(ColorName(*winner)) + " WINS", reason};

    return *winner == *viewer ? Outcome{BannerTone::Win, "YOU WIN", reason} : Outcome{BannerTone::Loss, "YOU LOSE", reason};
}

#pragma region Piece sets

void PieceSets::Scan(const std::filesystem::path& directory) {
    m_Entries.clear();

    std::error_code error;

    for (const auto& item : std::filesystem::directory_iterator(directory, error)) {
        std::string extension = item.path().extension().string();
        std::transform(extension.begin(), extension.end(), extension.begin(),
            [](unsigned char c) -> int {
                return std::tolower(c);
            }
        );

        if (!item.is_regular_file() || extension != ".png") continue;

        const std::string id = item.path().stem().string();
        m_Entries.push_back({id, DisplayName(id), item.path()});
    }

    std::sort(m_Entries.begin(), m_Entries.end(),
        [](const Entry& a, const Entry& b) -> bool {
            return a.Id < b.Id;
        }
    );

    m_Previews.assign(m_Entries.size(), std::nullopt);
    m_PreviewTried.assign(m_Entries.size(), false);
}

std::size_t PieceSets::IndexOf(const std::string& id) const {
    for (std::size_t i = 0; i < m_Entries.size(); ++i) {
        if (m_Entries[i].Id == id) return i;
    }

    return 0;
}

const sf::Texture* PieceSets::Preview(std::size_t index) const {
    if (index >= m_Entries.size()) return nullptr;

    if (!m_PreviewTried[index]) {
        m_PreviewTried[index] = true;

        sf::Image image;

        if (image.loadFromFile(m_Entries[index].Path)) {
            const unsigned int cellWidth = image.getSize().x / 6;
            const unsigned int cellHeight = image.getSize().y / 2;

            // the knights sit in the third column, white on top
            constexpr unsigned int KnightColumn = 2;

            sf::Image preview(sf::Vector2u(cellWidth * 2, cellHeight), sf::Color::Transparent);

            (void)preview.copy(image, {0, 0}, sf::IntRect({static_cast<int>(cellWidth * KnightColumn), 0}, {static_cast<int>(cellWidth), static_cast<int>(cellHeight)}));
            (void)preview.copy(image, {cellWidth, 0}, sf::IntRect({static_cast<int>(cellWidth * KnightColumn), static_cast<int>(cellHeight)}, {static_cast<int>(cellWidth), static_cast<int>(cellHeight)}));

            sf::Texture texture;

            if (texture.loadFromImage(preview)) {
                texture.setSmooth(true);
                (void)texture.generateMipmap();

                m_Previews[index] = std::move(texture);
            }
        }
    }

    return m_Previews[index] ? &*m_Previews[index] : nullptr;
}

#pragma region Side panel widgets

namespace Panel {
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

#pragma region Setup

Application::Application() {
    Chess::Init();
}

Application::~Application() {
    saveSettings();

    if (!m_Loaded) return;

    // once more for the clocks as they stand now
    writeSaved();

    // closing isn't leaving, the opponent waits for us to come back
    if (m_Rejoining || (!m_Home && online() && m_Game.LiveResult() == GameResult::None)) m_Net.Suspend();
}

void Application::saveSettings() const {
    if (!m_SettingsPath.empty()) m_Settings.Save(m_SettingsPath);
}

bool Application::LoadResources(const std::filesystem::path& root) {
    const std::filesystem::path texturePath = root / "Textures";

    m_SettingsPath = Tables::App::SettingsFile;
    m_SavePath = Tables::App::ResumeFile;
    m_FirstRun = !std::filesystem::exists(m_SettingsPath);
    m_Settings.Load(m_SettingsPath);

    if (!m_UIFont.openFromFile(root / "Fonts" / "UI.ttf")) [[unlikely]] {
        std::cerr << "Failed to open UI font" << std::endl;
        return false;
    }

    if (!m_DisplayFont.openFromFile(root / "Fonts" / "Display.ttf")) [[unlikely]] {
        std::cerr << "Failed to open display font" << std::endl;
        return false;
    }

    m_UIFont.setSmooth(false);

    if (!m_IconTexture.loadFromFile(texturePath / "Icons.png")) [[unlikely]] {
        std::cerr << "Failed to load icon texture" << std::endl;
        return false;
    }

    m_IconTexture.setSmooth(true);
    (void)m_IconTexture.generateMipmap();

    m_PieceSets.Scan(texturePath / "Pieces");

    // the saved set first, then whatever else loads
    bool piecesLoaded = false;
    const std::size_t preferred = m_PieceSets.IndexOf(m_Settings.PieceSet);

    for (std::size_t i = 0; i < m_PieceSets.Count() && !piecesLoaded; ++i) {
        piecesLoaded = setPieceSet((preferred + i) % m_PieceSets.Count());
    }

    if (!piecesLoaded) [[unlikely]] {
        std::cerr << "No piece textures found in " << (texturePath / "Pieces") << std::endl;
        return false;
    }

    const std::filesystem::path soundPath = root / "Sounds";

    constexpr std::pair<Sfx, const char*> Sounds[] = {
        {Sfx::Capture, "Capture.wav"}, {Sfx::Check, "Check.wav"}, {Sfx::GameEnd, "Game End.wav"},
        {Sfx::MoveSelf, "Move Self.wav"}, {Sfx::MoveOpponent, "Move Opp.wav"}, {Sfx::Promotion, "Promotion.wav"},
        {Sfx::Notify, "Notify.wav"}, {Sfx::Illegal, "Illegal.wav"}, {Sfx::SpecialMove, "Special Move.wav"}, {Sfx::GameStart, "Game Start.wav"},
        {Sfx::TimeLow, "Time Low.wav"}
    };

    for (const auto& [sfx, file] : Sounds) {
        if (!m_Sfx.LoadFromFile(sfx, soundPath / file)) [[unlikely]] {
            std::cerr << "Failed to load sound " << file << std::endl;
            return false;
        }
    }

    m_Ctx.UIFont = &m_UIFont;
    m_Ctx.DisplayFont = &m_DisplayFont;
    m_Ctx.Icons = &m_IconTexture;

    setTheme(Themes::IndexOf(m_Settings.Theme));
    applySound();

    m_BoardView.OnMove = [this](Chess::Move move, bool animate) {
        branchIfNeeded();
        applyMove(move, animate);

        // moves made while inspecting are throwaway
        if (online() && !m_Game.Inspecting()) sendMove(move);
        };
    m_BoardView.OnIllegalMove = [this]() { m_Sfx.Play(Sfx::Illegal); };
    m_BoardView.OnPromotionPrompt = [this]() { m_Sfx.Play(Sfx::Notify); };

    buildPanel();
    layout();

    applyEngineConfig();
    applyDisplay();
    // always starts local, other modes are picked on purpose
    (void)startNewGame(GameMode::Local, false, "", false, m_Settings.Minutes);
    m_Home = true;
    m_Loaded = true;

    loadSaved();

    if (m_FirstRun) openWelcome();

    return true;
}

void Application::SetTargetSize(sf::Vector2u size) {
    m_WindowSize = size;
    layout();
}

void Application::SetWindowState(sf::Vector2u restoredSize, bool maximized) {
    m_Settings.WindowWidth = static_cast<int>(restoredSize.x);
    m_Settings.WindowHeight = static_cast<int>(restoredSize.y);
    m_Settings.WindowMaximized = maximized;

    saveSettings();
}

void Application::layout() {
    const float width = static_cast<float>(m_WindowSize.x);
    const float height = static_cast<float>(m_WindowSize.y);

    m_Ctx.Scale = height / 800.f;

    const float evalWidth = evalBarVisible() ? height * EvalBarWidth : 0.f;

    m_EvalBarRect = sf::FloatRect({0.f, 0.f}, {evalWidth, height});
    m_BoardView.SetGeometry({evalWidth, 0.f}, height / Chess::Ranks);

    // panel takes what the board leaves, hiding the eval bar widens it
    m_PanelRect = sf::FloatRect({evalWidth + height, 0.f}, {std::max(0.f, width - evalWidth - height), height});

    if (m_Panel) m_Panel->SetRect(m_PanelRect);
    if (m_Dialog) m_Dialog->SetWindow(sf::Vector2f(m_WindowSize));
}

void Application::setTheme(std::size_t index) {
    m_ThemeIdx = std::min(index, Themes::Count - 1);
    m_Theme = Themes::Create(m_ThemeIdx);

    m_Settings.Theme = std::string(m_Theme->GetName());
    m_Ctx.Pal = UI::Palette::FromAccent(m_Theme->GetCheckerboard()[1]);

    m_BoardView.SetTheme(*m_Theme);
}

bool Application::setPieceSet(std::size_t index) {
    if (index >= m_PieceSets.Count()) return false;

    sf::Texture texture;

    if (!texture.loadFromFile(m_PieceSets.At(index).Path)) {
        notify("Couldn't load " + m_PieceSets.At(index).Name);
        return false;
    }

    m_PieceTexture = std::move(texture);
    m_PieceIdx = index;
    m_Settings.PieceSet = m_PieceSets.At(index).Id;

    return true;
}

void Application::applySound() {
    m_Sfx.SetEnabled(m_Settings.SoundEnabled);
    m_Sfx.SetVolume(static_cast<float>(m_Settings.Volume));
}

void Application::applyEngineConfig() {
    m_Engine.Reset();

    Chess::Engine& engine = m_Engine.Engine();

    const EngineProfile& profile = m_Settings.Active();

    // scores gathered under the other rules, some maybe since the toggle, no longer hold
    if (engine.GetCatchAll() != m_Settings.CatchAll) m_Readings.clear();

    engine.SetHashSize(static_cast<unsigned int>(profile.HashMB));
    engine.SetCatchAll(m_Settings.CatchAll);
    engine.SetThreads(static_cast<unsigned int>(m_Settings.Threads));
    engine.SetPonderFactor(m_Settings.PonderFactor);

    m_ConfigDirty = false;
}

void Application::scheduleEngineConfig() {
    // hash / thread changes rebuild engine tables, wait until the stepper settles
    m_ConfigDirty = true;
    m_ConfigTimer = 0.4f;
}

#pragma region Game flow

Chess::PieceColor Application::engineColor() const noexcept {
    return Chess::InvertColor(m_PlayerColor);
}

Chess::PieceColor Application::humanSide() const noexcept {
    return m_Mode == GameMode::Local ? m_Game.SideToMove() : m_PlayerColor;
}

bool Application::humanCanMove() const noexcept {
    if (m_Engine.Thinking() || m_Dialog) return false;

    // nothing follows the position a game ended on
    if (m_Game.ViewResult() != GameResult::None) return false;

    // flag down, the result is on its way
    if (timed() && !m_Game.Inspecting() && !m_Game.Viewing() && m_Clock.Remaining(m_Game.SideToMove()) == 0) return false;
    // side lines, earlier moves and imported games are free to play on, for both sides
    if (m_Game.Inspecting() || m_Game.Viewing() || review()) return true;

    // the board is held while waiting for a take back answer
    if (online()) return m_Net.Connected() && m_Takeback != Takeback::Sent && m_Game.SideToMove() == m_PlayerColor;

    return m_Mode != GameMode::Engine || m_Game.SideToMove() == m_PlayerColor;
}

bool Application::canRematch() const noexcept {
    // a side line running into mate is not the game ending
    return m_Game.Over() && !m_Game.Inspecting();
}

bool Application::engineAssist() const noexcept {
    return !online() || m_NetAssist;
}

bool Application::evalBarVisible() const noexcept {
    return m_Settings.ShowEvalBar && (!online() || m_NetEval);
}

bool Application::startNewGame(GameMode mode, bool playAsBlack, const std::string& fen, bool playSound, int minutes, const SavedGame* resume) {
    const std::string position = fen.empty() ? std::string(Chess::DefaultFEN) : fen;

    // verify first to avoid invalid positions
    const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(position);

    if (!placement || !Chess::Notation::IsPlausible(*placement)) return false;

    abandonRejoin();

    if (mode != GameMode::Online) {
        // leaving an online game gives up the seat
        if (online()) discardSaved();

        m_Net.Close();
    }

    m_Engine.Reset();
    // what is on screen now, to glide from
    const Chess::Board before = m_BoardView.Source().ViewBoard();
    m_BoardView.SetSource(m_Game);
    m_Saved.reset();

    if (resume) {
        // the preview already has the moves played out
        m_Game = *m_Preview;
        m_Game.TrackOpenings(m_Settings.ShowOpening);
    } else {
        (void)m_Game.Reset(position);
    }

    m_Engine.Engine().NewGame();
    m_Analysis.NewGame();
    m_Review.NewGame();
    m_ReviewLine.clear();
    m_ReviewScores.clear();
    m_Readings.clear();
    m_EvalBar.SetEval(0.5f, "0.0");

    m_DrawPending = false;
    m_Takeback = Takeback::None;
    m_TakebackDeclined.reset();
    m_UndoCount = 0;
    m_UndoTo = 0;

    m_StartFen = position;
    m_StartedAt = std::time(nullptr);
    m_Rematch = Rematch::None;
    m_Mode = mode;
    m_Home = false;
    m_Minutes = minutes;
    m_Clock.Reset(minutes * 60000ll);
    m_Reported[0] = m_Reported[1] = minutes * 60000ll;
    m_FlagWait = 0.f;
    m_LowWarned[0] = m_LowWarned[1] = false;
    m_ClockTracker.Reset();
    m_TimingMove = false;
    m_PlayerColor = playAsBlack ? Chess::PieceColor::Black : Chess::PieceColor::White;

    if (resume) {
        m_StartedAt = static_cast<std::time_t>(resume->StartedAt);
        m_EngineRandomSide = resume->RandomSide;

        int64_t left[2]{resume->WhiteMs, resume->BlackMs};

        if (mode == GameMode::Online) {
            m_UndoCount = static_cast<unsigned int>(resume->UndoCount);
            m_UndoTo = static_cast<std::size_t>(resume->UndoTo);

            // online time went on while we were away
            if (minutes && !m_Game.History().empty()) {
                left[static_cast<std::size_t>(m_Game.SideToMove())] -= std::max<int64_t>(0, UnixNow() - resume->SavedAt) * 1000;
            }
        }

        for (const Chess::PieceColor color : {Chess::PieceColor::White, Chess::PieceColor::Black}) {
            m_Clock.Set(color, left[static_cast<std::size_t>(color)]);
            m_Reported[static_cast<std::size_t>(color)] = m_Clock.Remaining(color);
        }
    }

    m_BoardView.NewGame();
    m_BoardView.SetFlipped(resume ? resume->Flipped : mode != GameMode::Local && playAsBlack);
    m_BoardView.AnimateJump(before);
    layout();

    if (playSound) m_Sfx.Play(Sfx::GameStart);

    concludeIfOver();
    syncClock();
    afterPositionChanged();

    return true;
}

void Application::applyMove(Chess::Move move, bool animate) {
    // back to the live board before it changes, the other side may move while I look back
    snapToLive();
    m_Home = false;

    const Chess::PieceColor mover = m_Game.SideToMove();

    m_BoardView.AnimateMove(move, animate);
    m_Game.DoMove(move);
    m_BoardView.DismissVersus();

    if (!m_Game.Inspecting()) {
        // a move answers a take back request
        m_Takeback = Takeback::None;
        m_TakebackDeclined.reset();
        m_DrawPending = false;
    }

    concludeIfOver();
    syncClock();
    playMoveSound(move, mover);
    afterPositionChanged();
}

void Application::playMoveSound(Chess::Move move, Chess::PieceColor mover) {
    const bool selfMove = (mover == Chess::PieceColor::White) != m_BoardView.Flipped();

    if (m_Game.ViewBoard().IsUnderCheck()) m_Sfx.Play(Sfx::Check);
    else if (Chess::IsCastle(move.Flag)) m_Sfx.Play(Sfx::SpecialMove);
    else if (Chess::IsPromotion(move.Flag)) m_Sfx.Play(Sfx::Promotion);
    else if (Chess::HasFlag(move.Flag, Chess::MoveFlag::Capture) || Chess::HasFlag(move.Flag, Chess::MoveFlag::EnPassant)) m_Sfx.Play(Sfx::Capture);
    else m_Sfx.Play(selfMove ? Sfx::MoveSelf : Sfx::MoveOpponent);
}

#pragma region Browsing and take backs

void Application::browseTo(std::size_t ply) {
    const std::size_t from = m_Game.ViewPly();
    ply = std::min(ply, m_Game.History().size());

    if (ply == from) return;

    dropSearch();

    const Chess::Board before = m_Game.ViewBoard();

    m_BoardView.NewGame();

    // one step forward plays like the move did
    if (ply == from + 1) {
        m_BoardView.AnimateMove(m_Game.History()[from].Move, true);
        m_Game.View(ply);
    } else {
        m_Game.View(ply);
        m_BoardView.AnimateJump(before);
    }

    // however we got here, sound like the move that reached this position
    if (ply) playMoveSound(m_Game.History()[ply - 1].Move, Chess::InvertColor(m_Game.ViewBoard().GetSideToMove()));

    // only the live position of a finished game has a result
    if (m_Game.ViewResult() != GameResult::None) m_Sfx.Play(Sfx::GameEnd);
}

void Application::loadPgn(const Chess::Notation::ParsedPgn& pgn) {
    // also closes any online session
    if (!startNewGame(GameMode::Local, false, pgn.Game.StartFen)) return;

    m_ReviewLine.push_back(m_Game.Position());

    for (const Chess::Move move : pgn.Moves) {
        m_Game.DoMove(move);
        m_ReviewLine.push_back(m_Game.Position());
    }

    m_Mode = GameMode::Review;
    m_Imported = pgn.Game;
    m_MessageTimer = 0.f;

    m_Game.View(0);
    m_BoardView.NewGame();
}

void Application::analyseGame() {
    // the whole game, not a side line or an earlier move
    leaveInspection();
    snapToLive();

    std::string problem;
    // through PGN, so names, result and tags come along as with an import
    const auto parsed = Chess::Notation::ParsePgn(buildPgn(), problem);

    if (!parsed) {
        notify(problem);
        return;
    }

    const bool flipped = m_BoardView.Flipped();

    loadPgn(*parsed);
    // still seen from the side it was played
    m_BoardView.SetFlipped(flipped);
}

void Application::branchIfNeeded() {
    // an imported game is a record, even its end is only continued on the side
    const bool record = review() && !m_Game.Inspecting();

    if (!m_Game.Viewing() && !record) return;

    m_Engine.Reset();
    m_Game.Branch();
}

void Application::snapToLive() {
    if (!m_Game.Viewing()) return;

    dropSearch();

    const Chess::Board before = m_Game.ViewBoard();

    m_Game.View(m_Game.History().size());
    // drops a held piece and anything else that belonged to the old position
    m_BoardView.NewGame();
    m_BoardView.AnimateJump(before);
}

void Application::dropSearch() {
    // a search belongs to the position it was asked on, only the engine's reply in its game outlives that
    const bool replying = m_Mode == GameMode::Engine && !m_Game.Inspecting() && m_Game.SideToMove() == engineColor();

    if (!replying) m_Engine.Cancel();
}

std::size_t Application::undoPlies(Chess::PieceColor requester) const noexcept {
    // back to before the requester's last move
    const std::size_t plies = m_Game.SideToMove() == requester ? 2u : 1u;

    return plies <= m_Game.History().size() - m_Game.MinPly() ? plies : 0u;
}

std::size_t Application::availableUndo() const noexcept {
    const std::size_t moves = m_Game.History().size();

    if (m_Game.Inspecting()) return moves > m_Game.MinPly() ? 1u : 0u;
    if (!m_Game.ResultAllowsUndo()) return 0u;

    switch (m_Mode) {
    case GameMode::Local: return moves ? 1u : 0u;
    case GameMode::Review: return 0u;
    case GameMode::Engine: return undoPlies(m_PlayerColor);
    case GameMode::Online:
        if (m_Game.Over() || !m_Net.Connected() || m_Takeback != Takeback::None || m_Game.DrawOfferedBy() || m_TakebackDeclined == moves) return 0u;

        return undoPlies(m_PlayerColor);
    }

    return 0u;
}

void Application::requestUndo() {
    const std::size_t plies = availableUndo();
    if (!plies) return;

    if (!online() || m_Game.Inspecting()) {
        performUndo(plies);
        return;
    }

    // undo works on the live game
    snapToLive();

    m_Takeback = Takeback::Sent;
    m_TakebackPly = m_Game.History().size();
    startOfferTimer(OfferDuration + 2.f);

    m_Net.Send(Net::EventType::UndoRequest, std::to_string(m_TakebackPly));
}

void Application::performUndo(std::size_t plies) {
    // drops a running search and any answer it already had
    m_Engine.Reset();

    // what is on screen now, which may be an earlier move than the live one
    const Chess::Board before = m_Game.ViewBoard();

    m_Game.Undo(plies);
    m_DrawPending = false;

    m_BoardView.NewGame();
    m_BoardView.AnimateJump(before);
    m_Sfx.Play(Sfx::MoveSelf);
    afterPositionChanged();
}

void Application::answerUndo(bool accept) {
    if (m_Takeback != Takeback::Received) return;

    m_Takeback = Takeback::None;

    std::size_t plies = 0;

    if (accept) {
        leaveInspection();
        plies = undoPlies(Chess::InvertColor(m_PlayerColor));
    }

    if (!plies || m_Game.Over() || !m_Net.Connected()) {
        if (accept) snapToLive();
        m_Net.Send(Net::EventType::UndoDecline, std::to_string(m_TakebackPly));
        return;
    }

    m_Net.Send(Net::EventType::UndoAccept, std::to_string(m_TakebackPly));

    ++m_UndoCount;
    m_UndoTo = m_Game.History().size() - plies;
    performUndo(plies);
}

#pragma region Engine and game end

void Application::afterPositionChanged() {
    m_PonderPending = false;
    m_SaveDirty = true;

    if (m_Game.Over() || m_Game.Inspecting() || m_Mode != GameMode::Engine) {
        m_Engine.StopPonder();
        return;
    }

    // engine's turn, else ponder on theirs
    if (m_Game.SideToMove() == engineColor()) {
        startSearch(false);
    } else {
        m_PonderPending = m_Settings.Ponder;
    }
}

void Application::startPonderWhenFree() {
    if (!m_PonderPending || m_Engine.Thinking() || m_Analysis.Busy()) return;

    m_PonderPending = false;

    if (m_Game.Over() || m_Game.Inspecting() || m_Mode != GameMode::Engine || m_Game.SideToMove() == engineColor()) return;

    m_Engine.Engine().SetEngineColor(engineColor());
    m_Engine.Ponder(m_Game.Position(), searchLimit());
}

void Application::startSearch(bool suggestion) {
    // hints are about the shown position, moves are played on the live one
    const Chess::Game& game = suggestion ? m_Game.ViewPosition() : m_Game.Position();
    const bool ended = suggestion ? m_Game.ViewResult() != GameResult::None : m_Game.Over();

    if (ended || m_Engine.Thinking() || !engineAssist()) return;

    const Chess::PieceColor side = game.GetBoard().GetSideToMove();
    const bool ownMove = !suggestion && m_Mode == GameMode::Engine && side == engineColor();

    // the engine gets the CPU to itself, its own scores feed the bar meanwhile
    m_Analysis.Stop();
    m_PonderPending = false;

    m_Engine.Engine().SetEngineColor(side);

    SearchLimit limit = searchLimit();

    m_TimingMove = ownMove && limit.Clock.has_value();

    if (m_TimingMove) {
        m_ClockTracker.Observe(game.GetBoard(), *limit.Clock);
        m_SearchStarted = std::chrono::steady_clock::now();
    }

    m_Engine.Search(game, limit, suggestion, ownMove);
}

SearchLimit Application::searchLimit() const {
    const EngineProfile& profile = m_Settings.Active();

    SearchLimit limit;
    limit.ByDepth = profile.LimitByDepth;
    limit.TimeMs = profile.ThinkTimeMs;
    limit.Depth = profile.SearchDepth;
    limit.UseBook = profile.OwnBook;

    // as over uci: a depth limit stands, otherwise the clock decides
    if (timed() && !limit.ByDepth) {
        Chess::TimeControl clock;
        clock.Wtime = static_cast<int>(m_Clock.Remaining(Chess::PieceColor::White));
        clock.Btime = static_cast<int>(m_Clock.Remaining(Chess::PieceColor::Black));
        clock.StartClock = m_Minutes * 60000;
        clock.Ponder = m_Mode == GameMode::Engine && m_Settings.Ponder;
        limit.Clock = clock;
    }

    return limit;
}

void Application::restartGame() {
    if (!canRematch()) return;

    // same colour again, swapped if the engine game drew it at random
    const bool black = m_Mode == GameMode::Engine && (m_PlayerColor == Chess::PieceColor::Black) != m_EngineRandomSide;

    (void)startNewGame(m_Mode, black, m_StartFen, true, m_Minutes);
}

void Application::playBestMove() {
    if (m_Engine.Thinking()) m_Engine.Skip();
    else {
        branchIfNeeded();
        startSearch(false);
    }
}

void Application::toggleInspection() {
    if (m_Engine.Thinking()) return;

    m_Engine.Reset();

    if (m_Game.Inspecting()) {
        leaveInspection(true);

        afterPositionChanged();
    } else if (m_Game.ViewResult() == GameResult::None) {
        m_Game.Branch();
        m_BoardView.NewGame();
    }
}

void Application::offerDraw() {
    if (m_Game.Over() || m_Game.Inspecting() || m_Game.Viewing()) return;

    if (m_Mode != GameMode::Engine) {
        m_Game.OfferDraw(humanSide());

        // extra time to counter the lag
        startOfferTimer(OfferDuration + (online() ? 2.f : 0.f));

        if (online()) m_Net.Send(Net::EventType::DrawOffer);
        return;
    }

    // the engine answers once the analysis is deep enough, see syncEvaluation
    if (m_DrawPending) return;

    m_DrawPending = true;
    m_DrawPly = m_Game.History().size();
}

void Application::decideDraw(const Chess::Evaluation& evaluation) {
    m_DrawPending = false;

    const float engineScore = engineColor() == Chess::PieceColor::White ? evaluation.Confidence : (1.f - evaluation.Confidence);

    if (engineScore < (0.5f - DrawMargin)) {
        m_Game.AcceptDraw();
        endGame();
    } else {
        notify(std::string(Chess::EngineName) + " declined the draw");
    }
}

void Application::startOfferTimer(float seconds) {
    m_OfferTotal = seconds;
    m_DrawOfferTimer = m_RematchTimer = m_TakebackTimer = seconds;
}

void Application::resign() {
    const std::string text = m_Mode == GameMode::Local ? std::string(ColorName(humanSide())) + " will lose this game." : "You will lose this game.";

    openConfirm("Resign?", text, "Resign", [this]() {
        if (m_Game.Over()) return;

        m_Game.Resign(humanSide());

        if (online()) m_Net.Send(Net::EventType::Resign);

        endGame();
    });
}

void Application::concludeIfOver() {
    if (!m_Game.Over()) return;

    m_Sfx.Play(Sfx::GameEnd);

    if (m_Game.Inspecting()) return;

    // confetti when my side wins, or either side if both are local
    const std::optional<Chess::PieceColor> winner = m_Game.Winner();
    const bool celebrate = winner && (m_Mode == GameMode::Local || *winner == m_PlayerColor);

    const Outcome outcome = DescribeResult(m_Game, m_Mode == GameMode::Local ? std::nullopt : std::optional(m_PlayerColor));
    m_BoardView.ShowGameOver(outcome.Tone, outcome.Title, outcome.Subtitle, celebrate);
}

void Application::endGame() {
    m_SaveDirty = true;

    // resign or agreed draw, no move was played
    m_Engine.Reset();
    snapToLive();
    m_BoardView.CancelInput();

    m_DrawPending = false;
    m_Takeback = Takeback::None;

    concludeIfOver();
    syncClock();
}

#pragma region Clock

void Application::syncClock() {
    std::optional<Chess::PieceColor> running;

    // starts with the first move, a side line doesn't stop it
    if (timed() && m_Game.LiveResult() == GameResult::None && !m_Game.LiveHistory().empty()) {
        const Chess::PieceColor side = m_Game.LivePosition().GetBoard().GetSideToMove();

        running = side;
    }

    m_Clock.Run(running);
}

void Application::warnLowTime() {
    const std::optional<Chess::PieceColor> side = m_Clock.Running();

    if (!side || m_Clock.Remaining(*side) >= Tables::Clock::LowTimeMs) return;

    // against the engine or online only my own clock is worth a warning
    if (m_Mode != GameMode::Local && *side != m_PlayerColor) return;

    bool& warned = m_LowWarned[static_cast<std::size_t>(*side)];
    if (warned) return;

    warned = true;
    m_Sfx.Play(Sfx::TimeLow);
}

void Application::checkFlag(float deltaTime) {
    const bool live = timed() && m_Game.LiveResult() == GameResult::None && !m_Game.LiveHistory().empty();
    const Chess::PieceColor side = m_Game.LivePosition().GetBoard().GetSideToMove();

    if (!live || m_Clock.Remaining(side) > 0) {
        m_FlagWait = 0.f;
        return;
    }

    if (online()) {
        // judged only while both can hear it
        if (!m_Net.Connected()) return;

        // their move or their own flag may still be on the way
        if (side != m_PlayerColor && (m_FlagWait += deltaTime) < Tables::Clock::FlagGrace) return;

        m_Net.Send(Net::EventType::Flag, std::to_string(m_Game.LiveHistory().size()));
    }

    flagGame(side);
}

void Application::flagGame(Chess::PieceColor loser) {
    leaveInspection();
    m_Game.Flag(loser);
    endGame();
}

void Application::sendMove(Chess::Move move) {
    std::string text = Chess::Notation::ToUci(move);

    // the mover is the side that isn't to move anymore
    if (timed()) text += " " + std::to_string(m_Clock.Remaining(Chess::InvertColor(m_Game.SideToMove())));

    m_Net.Send(Net::EventType::Move, text);
}

#pragma region Saved game

void Application::writeSaved() {
    // the start screen and imported games leave the file as it is
    if (!m_Loaded || m_Home || review()) return;

    const std::optional<Net::Seat> seat = online() ? m_Net.GetSeat() : std::nullopt;

    const bool keep = m_Game.LiveResult() == GameResult::None && (online() ? seat.has_value() : !m_Game.LiveHistory().empty());

    if (!keep) {
        discardSaved();
        return;
    }

    SavedGame save;
    save.Mode = m_Mode;
    save.StartFen = m_StartFen;

    for (const Game::Entry& entry : m_Game.LiveHistory()) save.Moves += Chess::Notation::ToUci(entry.Move) + " ";

    save.PlayAsBlack = m_PlayerColor == Chess::PieceColor::Black;
    save.Flipped = m_BoardView.Flipped();
    save.RandomSide = m_EngineRandomSide;
    save.Minutes = m_Minutes;
    save.WhiteMs = m_Clock.Remaining(Chess::PieceColor::White);
    save.BlackMs = m_Clock.Remaining(Chess::PieceColor::Black);
    save.StartedAt = static_cast<int64_t>(m_StartedAt);
    save.SavedAt = UnixNow();

    if (seat) {
        save.Code = seat->Code;
        save.Token = seat->Token;
        save.Owner = seat->Owner;
        save.PeerName = seat->PeerName;
        save.Host = m_NetHost;
        save.HostBlack = m_NetHostBlack;
        save.RandomHostSide = m_NetRandomSide;
        save.EvalBar = m_NetEval;
        save.Assist = m_NetAssist;
        save.UndoCount = static_cast<int>(m_UndoCount);
        save.UndoTo = static_cast<int64_t>(m_UndoTo);
    }

    save.Save(m_SavePath);
    m_OnDisk = true;
}

void Application::flushSaved(float deltaTime) {
    if (m_SaveDirty) {
        m_SaveDirty = false;
        writeSaved();
    }

    // an online seat expires: touch the file now and then, so a crash leaves its age behind
    if (!m_OnDisk || m_Home || !online() || (m_HeartbeatTimer -= deltaTime) > 0.f) return;

    m_HeartbeatTimer = Tables::Network::SaveHeartbeat;

    std::error_code error;
    std::filesystem::last_write_time(m_SavePath, std::filesystem::file_time_type::clock::now(), error);
}

void Application::discardSaved() {
    if (!m_OnDisk) return;

    std::error_code error;
    std::filesystem::remove(m_SavePath, error);
    m_OnDisk = false;
}

void Application::abandonRejoin() {
    if (!m_Rejoining) return;

    m_Rejoining = false;
    m_Saved.reset();
    m_Net.Close();
    discardSaved();
}

void Application::loadSaved() {
    std::error_code error;

    // one lookup answers both: is there a save, and how old is it
    const std::filesystem::file_time_type written = std::filesystem::last_write_time(m_SavePath, error);

    if (error) return;

    m_OnDisk = true;

    SavedGame save;
    Game& preview = m_Preview.emplace();

    // never listed, so no openings to look up
    preview.TrackOpenings(false);

    if (!save.Load(m_SavePath) || !Replay(preview, save) || preview.Over()) {
        discardSaved();
        return;
    }

    const std::size_t plies = preview.History().size() + (preview.FirstSide() == Chess::PieceColor::Black ? 1u : 0u);

    std::string note = save.Mode == GameMode::Engine ? "Engine game" : save.Mode == GameMode::Online ? "Online game" : "Two players";
    note += ", move " + std::to_string(preview.FirstMoveNumber() + plies / 2);
    if (save.Minutes) note += ", " + std::to_string(save.Minutes) + " min";

    m_ContinueButton->Note(std::move(note));

    if (save.Mode == GameMode::Online) {
        const float window = Tables::Clock::Options[Tables::Clock::IndexOf(save.Minutes)].ResumeWindow;
        const float age = std::chrono::duration<float>(std::filesystem::file_time_type::clock::now() - written).count();
        // the opponent may only have noticed once we went silent
        const float left = window + Tables::Network::SilenceLimit - std::max(0.f, age);

        if (left <= 0.f || save.Code.size() != Net::CodeLength || save.Token.empty()) {
            discardSaved();
            return;
        }

        m_Rejoining = true;
        m_Net.Resume({save.Code, save.Token, save.Owner, save.PeerName, save.Host}, netConfig(), left, window);
    }

    m_Saved = std::move(save);
}

void Application::continueSaved() {
    if (!m_Saved) return;

    // an online game comes back on its own, once the opponent answers
    if (m_Rejoining) {
        notify("Waiting for your opponent to answer...");
        return;
    }

    // a copy, starting the game drops the offer
    const SavedGame save = *m_Saved;

    if (save.Mode == GameMode::Online) {
        m_NetHost = save.Host;
        m_NetHostBlack = save.HostBlack;
        m_NetRandomSide = save.RandomHostSide;
        m_NetEval = save.EvalBar;
        m_NetAssist = save.Assist;
        m_NetFen = save.StartFen;
        m_NetMinutes = save.Minutes;
        m_NetBegun = true;
    }

    if (!startNewGame(save.Mode, save.PlayAsBlack, save.StartFen, true, save.Minutes, &save)) return;

    m_Preview.reset();

    // carrying a game on counts as using its time control
    if (m_Settings.Minutes != save.Minutes) {
        m_Settings.Minutes = save.Minutes;
        saveSettings();
    }
}

void Application::setPreview(bool shown) {
    if (shown == (&m_BoardView.Source() != &m_Game)) return;

    const Chess::Board before = m_BoardView.Source().ViewBoard();

    if (shown) m_HomeFlipped = m_BoardView.Flipped();

    m_BoardView.NewGame();
    // turned first, so the pieces glide straight to where they belong
    m_BoardView.SetFlipped(shown ? m_Saved->Flipped : m_HomeFlipped);
    m_BoardView.SetSource(shown ? *m_Preview : m_Game);
    m_BoardView.AnimateJump(before);
}

void Application::applyDisplay() {
    m_Game.TrackOpenings(m_Settings.ShowOpening);
    m_BoardView.SetSmooth(m_Settings.SmoothAnimations);
}

void Application::recordReading(const PositionReading& reading) {
    const auto [entry, added] = m_Readings.try_emplace(reading.Key, reading.Value);

    if (!added && (reading.Value.Done || reading.Value.Depth >= entry->second.Depth)) entry->second = reading.Value;
}

void Application::syncEvaluation() {
    // against the engine the bar scores the way the engine plays
    if (m_Analysis.SetRules(m_Settings.CatchAll && m_Mode == GameMode::Engine, engineColor())) m_Readings.clear();

    // the engine's own search reports live
    if (const std::optional<PositionReading> reading = m_Engine.TakeReading()) {
        recordReading(*reading);
    }

    if (const std::optional<PositionReading> reading = m_Analysis.Latest()) recordReading(*reading);

    // a pending draw lapses once the position moves on
    if (m_DrawPending && (m_Game.Over() || m_Game.Inspecting() || m_Game.History().size() != m_DrawPly)) m_DrawPending = false;

    // the bar follows the position on screen
    if (m_Game.Over() && !m_Game.Viewing()) {
        m_Analysis.Stop();

        const std::optional<Chess::PieceColor> winner = m_Game.Winner();

        m_EvalBar.SetEval(!winner ? 0.5f : *winner == Chess::PieceColor::White ? 1.f : 0.f, FormatResult(winner));
        return;
    }

    if (!evalBarVisible() && !m_DrawPending) {
        m_Analysis.Stop();
        return;
    }

    // a draw is judged on the live position, even while looking back
    const Chess::Game& game = m_DrawPending ? m_Game.Position() : m_Game.ViewPosition();
    const int depth = m_DrawPending ? std::max(m_Settings.EvalDepth, Tables::Analysis::DrawDepth) : m_Settings.EvalDepth;

    const auto it = m_Readings.find(PositionKey(game));
    const Reading* reading = it == m_Readings.end() ? nullptr : &it->second;

    if (reading) {
        m_EvalBar.SetEval(reading->Eval.Confidence, FormatEvaluation(reading->Eval));
    }

    // only what is still missing, and never beside the engine's search
    const bool needed = (!reading || (!reading->Done && reading->Depth < depth)) && !m_Engine.Thinking();

    if (needed) m_Analysis.Analyse(game, depth);
    else m_Analysis.Stop();

    if (m_DrawPending && reading && (reading->Depth >= Tables::Analysis::DrawDepth || reading->Done)) decideDraw(reading->Eval);
}

void Application::syncReview() {
    const std::size_t done = m_ReviewScores.size();

    // never beside the engine's search
    if (!review() || done >= m_ReviewLine.size() || m_Engine.Thinking()) {
        m_Review.Stop();
        return;
    }

    const Chess::Game& game = m_ReviewLine[done];

    // a finished board needs no search
    if (const Chess::Outcome outcome = game.GetOutcome(); outcome != Chess::Outcome::Ongoing) {
        const bool mate = outcome == Chess::Outcome::Checkmate;

        m_ReviewScores.push_back(!mate ? 0.5f : game.GetBoard().GetSideToMove() == Chess::PieceColor::Black ? 1.f : 0.f);
        return;
    }

    // one search to the evaluation depth, only its final answer is used
    m_Review.Analyse(game, m_Settings.EvalDepth);

    if (m_Review.Busy()) return;

    const std::optional<PositionReading> reading = m_Review.Latest();

    // the bar needn't search this one again
    if (reading) recordReading(*reading);

    m_ReviewScores.push_back(reading ? reading->Value.Eval.Confidence : 0.5f);
}

void Application::syncGraph() {
    if (!review()) return;

    std::vector<float> values;
    values.reserve(m_ReviewLine.size());

    // scaled to the biggest lead so far, so a close game still shows its swings
    float peak = 0.f;
    for (const float confidence : m_ReviewScores) peak = std::max(peak, std::abs(confidence - 0.5f));

    // a dead level game has nothing to stretch
    const float scale = peak > 0.0001f ? GraphReach / peak : 0.f;

    // the eval bar's curve, so wins and mates sit where the bar would put them
    for (const float confidence : m_ReviewScores) values.push_back(0.5f + scale * (confidence - 0.5f));
    // flat and even until a position is worked out
    values.resize(m_ReviewLine.size(), 0.5f);

    // a side line stays marked where it left the game
    const std::size_t cursor = m_Game.Inspecting() ? m_Game.MinPly() : m_Game.ViewPly();

    m_Graph->Set(std::move(values), m_ReviewScores.size(), cursor, m_Theme->GetEvaluationBar());
}

void Application::pickFromGraph(std::size_t ply) {
    // the graph shows the game itself, so a side line is left first
    leaveInspection();
    browseTo(ply);
}

std::string Application::buildPgn() const {
    Chess::Notation::PgnGame game;

    game.StartFen = m_StartFen;
    game.FirstSide = m_Game.FirstSide();
    game.FirstMoveNumber = m_Game.FirstMoveNumber();

    // only up to the position on screen
    for (std::size_t ply = 0; ply < m_Game.ViewPly(); ++ply) game.Moves.push_back(m_Game.History()[ply].San);

    const std::string opening(m_Game.ViewOpening());

    if (review()) {
        game.Event = m_Imported.Event;
        game.Site = m_Imported.Site;
        game.Round = m_Imported.Round;
        game.Date = m_Imported.Date;
        game.White = m_Imported.White;
        game.Black = m_Imported.Black;
        game.Result = m_Game.Inspecting() || m_Game.Viewing() ? "*" : m_Imported.Result;

        // whatever the source wrote stays, ratings and ECO codes included
        bool named = false;

        for (const auto& [key, value] : m_Imported.Tags) {
            // how it ended only holds for the whole game
            if (key == "Termination" && game.Result == "*") continue;

            named = named || key == "Opening";
            game.Tags.emplace_back(key, value);
        }

        if (!named && !opening.empty()) game.Tags.emplace_back("Opening", opening);

        return Chess::Notation::ToPgn(game);
    }

    if (m_Mode != GameMode::Local) {
        const std::string mine = m_Settings.PlayerName.empty() ? "Player" : m_Settings.PlayerName;
        const std::string theirs = online() ? (m_Net.PeerName().empty() ? "Opponent" : m_Net.PeerName()) : std::string(Chess::EngineName);

        (m_PlayerColor == Chess::PieceColor::White ? game.White : game.Black) = mine;
        (m_PlayerColor == Chess::PieceColor::White ? game.Black : game.White) = theirs;
    }

    // an earlier position on screen has no result yet
    const bool finished = !m_Game.Viewing() && m_Game.Over();
    game.Result = Chess::Notation::PgnResult(finished, m_Game.Winner());

    const auto stamp = [](const std::tm* time, const char* format) {
        char text[16];
        return time && std::strftime(text, sizeof(text), format, time) ? std::string(text) : std::string();
        };

    // localtime and gmtime share one buffer, so each is formatted before the next call
    const std::string date = stamp(std::localtime(&m_StartedAt), "%Y.%m.%d");
    if (!date.empty()) game.Date = date;

    const std::tm* utc = std::gmtime(&m_StartedAt);
    game.Tags.emplace_back("UTCDate", stamp(utc, "%Y.%m.%d"));
    game.Tags.emplace_back("UTCTime", stamp(utc, "%H:%M:%S"));
    game.Tags.emplace_back("Variant", m_StartFen == Chess::DefaultFEN ? "Standard" : "From Position");
    game.Tags.emplace_back("TimeControl", m_Minutes ? std::to_string(m_Minutes * 60) : "-");

    if (!opening.empty()) game.Tags.emplace_back("Opening", opening);
    if (finished) game.Tags.emplace_back("Termination", m_Game.Result() == GameResult::Abandoned ? "abandoned" : m_Game.Result() == GameResult::Timeout ? "time forfeit" : "normal");

    return Chess::Notation::ToPgn(game);
}

void Application::notify(std::string text, float seconds) {
    m_Message = std::move(text);
    m_MessageTimer = seconds;
}

#pragma region Online

Net::Session::Config Application::netConfig() const {
    return {m_Settings.PlayerName.empty() ? "Player" : m_Settings.PlayerName, Tables::Network::RelayUrl};
}

void Application::startHosting(const std::string& fen, bool playAsBlack, bool randomSide, bool evalBar, bool assist, int minutes) {
    abandonRejoin();
    const std::optional<Chess::Placement> placement = Chess::Notation::ParseFen(fen.empty() ? std::string(Chess::DefaultFEN) : fen);

    m_NetHost = true;
    // the host picks, rematches swap it only if it was drawn at random
    m_NetHostBlack = playAsBlack;
    m_NetRandomSide = randomSide;
    m_NetEval = evalBar;
    m_NetAssist = assist;
    m_NetMinutes = minutes;
    m_NetBegun = false;
    m_NetFen = placement ? Chess::Notation::ToFen(*placement) : std::string(Chess::DefaultFEN);

    m_Net.Host(Net::GenerateCode(), netConfig());

    openOnlineWait();
}

void Application::startJoining(const std::string& code) {
    abandonRejoin();

    m_NetHost = false;
    m_NetBegun = false;
    m_JoinCode = code;

    m_Net.Join(code, netConfig());

    openOnlineWait();
}

bool Application::beginOnlineGame(bool playAsBlack, const std::string& fen) {
    m_NetBegun = true;

    if (m_WaitDialog && m_Dialog.get() == m_WaitDialog) closeDialog();

    const std::string unplayable = "That starting position can't be played, the online game was cancelled.";

    if (!startNewGame(GameMode::Online, playAsBlack, fen, true, m_NetMinutes)) {
        dropOnline(unplayable);
        return false;
    }

    // hosting or joining, this is now the last one used
    m_Settings.Minutes = m_NetMinutes;
    saveSettings();

    {
        const std::string mine = m_Settings.PlayerName.empty() ? "You" : m_Settings.PlayerName;
        const std::string theirs = m_Net.PeerName().empty() ? "Opponent" : m_Net.PeerName();

        m_BoardView.ShowVersus(theirs, mine);
    }

    m_Net.SetResumable(true, Tables::Clock::Options[Tables::Clock::IndexOf(m_NetMinutes)].ResumeWindow);

    return true;
}

void Application::leaveInspection(bool toBranch) {
    if (!m_Game.Inspecting()) return;

    m_Engine.Reset();

    const Chess::Board before = m_Game.ViewBoard();
    const std::size_t branch = m_Game.MinPly();

    m_Game.EndInspection();
    if (toBranch) m_Game.View(branch);
    m_BoardView.NewGame();
    m_BoardView.AnimateJump(before);
}

void Application::offerRematch() {
    if (!online() || !m_Net.Connected() || !m_Game.Over() || m_Rematch != Rematch::None) return;

    m_Rematch = Rematch::Sent;

    // extra time for lag, like a draw offer
    startOfferTimer(OfferDuration + 2.f);

    m_Net.Send(Net::EventType::RematchOffer);
}

void Application::answerRematch(bool accept) {
    if (m_Rematch != Rematch::Received) return;

    m_Net.Send(accept ? Net::EventType::RematchAccept : Net::EventType::RematchDecline);
    m_Rematch = Rematch::None;

    if (accept) restartOnline();
    else notify("Rematch declined");
}

void Application::restartOnline() {
    // only the host starts it
    if (!m_NetHost) return;

    if (m_NetRandomSide) m_NetHostBlack = !m_NetHostBlack;

    if (beginOnlineGame(m_NetHostBlack, m_NetFen)) m_Net.Send(Net::EventType::Start, m_NetFen, !m_NetHostBlack, m_NetEval, m_NetAssist, m_NetMinutes);
}

void Application::pumpNetwork(float deltaTime) {
    m_Net.Update(deltaTime);

    while (const std::optional<Net::Event> event = m_Net.Poll()) handleNetEvent(*event);

    // waiting dialog
    if (m_WaitDialog && m_WaitStatus) {
        const bool failed = m_Net.GetState() == Net::Session::State::Closed;
        const UI::Palette& pal = m_Ctx.Pal;

        if (m_WaitCode) m_WaitCode->SetText(Net::FormatCode(m_Net.Code()));

        m_WaitStatus->SetText(m_Net.Status());
        m_WaitStatus->SetTone(failed ? UI::Tone::Danger : UI::Tone::Normal);

        switch (m_Net.GetLink()) {
        case Net::Session::Link::Connected: m_WaitHeader->SetDot(pal.StatusConnected); break;
        case Net::Session::Link::Error: m_WaitHeader->SetDot(pal.StatusError); break;
        default: m_WaitHeader->SetDot(pal.StatusConnecting, true); break;
        }
    }
}

void Application::handleNetEvent(const Net::Event& event) {
    // the seat is gone with the connection
    if (event.Type == Net::EventType::Closed) m_SaveDirty = true;

    if (m_Rejoining) {
        if (event.Type == Net::EventType::Closed) {
            abandonRejoin();
            notify("Your online game is no longer waiting for you", 10.f);
            return;
        }

        // the opponent knows us: back to the board, then carry on as after any reconnect
        if (event.Type == Net::EventType::Resumed && m_Saved) {
            m_Rejoining = false;
            closeDialog();
            continueSaved();
        }
    }

    // these act on the live game, drop any side line first
    if (m_NetBegun && online() && (event.Type == Net::EventType::Move || event.Type == Net::EventType::Resign ||
        event.Type == Net::EventType::DrawOffer || event.Type == Net::EventType::DrawAccept ||
        event.Type == Net::EventType::Resumed || event.Type == Net::EventType::Sync ||
        event.Type == Net::EventType::UndoRequest || event.Type == Net::EventType::UndoAccept ||
        event.Type == Net::EventType::RematchOffer || event.Type == Net::EventType::Start || event.Type == Net::EventType::Flag)) {
        leaveInspection();
    }

    switch (event.Type) {
    case Net::EventType::Connected:
        if (m_NetHost && beginOnlineGame(m_NetHostBlack, m_NetFen)) m_Net.Send(Net::EventType::Start, m_NetFen, !m_NetHostBlack, m_NetEval, m_NetAssist, m_NetMinutes);
        break;

    case Net::EventType::Start:
        // guest: first start, or a rematch
        if (!m_NetHost && (!m_NetBegun || m_Game.Over())) {
            m_NetEval = event.Option;
            m_NetAssist = event.Assist;
            m_NetMinutes = Tables::Clock::Options[Tables::Clock::IndexOf(event.Minutes)].Minutes;
            (void)beginOnlineGame(event.Flag, event.Text);
        }
        break;

    case Net::EventType::Closed:
        m_Rematch = Rematch::None;
        m_Takeback = Takeback::None;

        if (m_NetBegun && online() && !m_Game.Over()) forfeitOpponent(event.Text);
        break;

    case Net::EventType::Reconnecting:
        m_Takeback = Takeback::None;
        break;

    case Net::EventType::Resumed:
        if (!m_NetBegun || !online()) break;

        notify("Reconnected");

        m_Takeback = Takeback::None;
        if (timed()) m_Net.Send(Net::EventType::Clock, std::to_string(m_Clock.Remaining(m_PlayerColor)));
        // tell each other where we are, anything lost gets redone
        m_Net.Send(Net::EventType::Sync, std::to_string(m_UndoCount) + " " + std::to_string(m_Game.History().size()) + " " + std::to_string(m_UndoTo));
        break;

    case Net::EventType::Sync: {
        if (!m_NetBegun || !online()) break;

        // resync, "undos moves undoTo"
        // whoever missed an undo applies it first,
        // then the side one move ahead resends that move
        unsigned int undos = 0;
        std::size_t theirs = 0, undoTo = 0;

        const char* next = event.Text.data();
        const char* const end = next + event.Text.size();
        next = std::from_chars(next, end, undos).ptr;
        if (next != end) next = std::from_chars(next + 1, end, theirs).ptr;
        if (next != end) (void)std::from_chars(next + 1, end, undoTo);

        // sent before they heard about an undo, another sync follows
        if (undos < m_UndoCount) break;

        if (undos > m_UndoCount) {
            // their yes never arrived
            if (m_Game.History().size() > undoTo) performUndo(m_Game.History().size() - undoTo);

            m_UndoCount = undos;
            m_UndoTo = undoTo;
            m_Net.Send(Net::EventType::Sync, std::to_string(m_UndoCount) + " " + std::to_string(m_Game.History().size()) + " " + std::to_string(m_UndoTo));
        }

        const std::size_t mine = m_Game.History().size();

        if (mine == theirs + 1) sendMove(m_Game.History().back().Move);
        else if (mine != theirs && mine + 1 != theirs) dropOnline("The two games got out of sync, the online game was ended.");
        break;
    }

    case Net::EventType::UndoRequest: {
        if (!m_NetBegun || !online()) break;

        std::size_t ply = 0;
        (void)std::from_chars(event.Text.data(), event.Text.data() + event.Text.size(), ply);

        // sent before a move reached them
        if (ply != m_Game.History().size()) {
            m_Net.Send(Net::EventType::UndoDecline, event.Text);
            break;
        }

        // both asked at once: white's request stands, black answers it instead
        if (m_Takeback == Takeback::Sent) {
            if (m_PlayerColor == Chess::PieceColor::White) break;

            m_Takeback = Takeback::None;
        }

        if (m_Game.Over() || m_Game.DrawOfferedBy() || !undoPlies(Chess::InvertColor(m_PlayerColor))) {
            m_Net.Send(Net::EventType::UndoDecline, event.Text);
            break;
        }

        m_Takeback = Takeback::Received;
        m_TakebackPly = ply;
        startOfferTimer(OfferDuration);
        m_Sfx.Play(Sfx::Notify);
        break;
    }

    case Net::EventType::UndoAccept: {
        std::size_t ply = 0;
        (void)std::from_chars(event.Text.data(), event.Text.data() + event.Text.size(), ply);

        // applied whenever the position still matches, the other side already has
        if (ply != m_Game.History().size() || m_Game.Over()) break;

        m_Takeback = Takeback::None;

        if (const std::size_t plies = undoPlies(m_PlayerColor)) {
            ++m_UndoCount;
            m_UndoTo = m_Game.History().size() - plies;
            performUndo(plies);
        } else {
            snapToLive();
        }
        break;
    }

    case Net::EventType::UndoDecline: {
        std::size_t ply = 0;
        (void)std::from_chars(event.Text.data(), event.Text.data() + event.Text.size(), ply);

        // may answer an older request that a move already cancelled
        if (m_Takeback != Takeback::Sent || ply != m_TakebackPly) break;

        m_Takeback = Takeback::None;
        m_TakebackDeclined = ply;
        notify("Your opponent declined the takeback");
        break;
    }

    case Net::EventType::RematchOffer:
        if (!m_NetBegun || !online() || !m_Game.Over()) break;

        if (m_Rematch == Rematch::Sent) {
            // both asked at the same moment
            m_Rematch = Rematch::None;
            restartOnline();
        } else if (m_Rematch == Rematch::None) {
            m_Rematch = Rematch::Received;
            startOfferTimer(OfferDuration);
        }
        break;

    case Net::EventType::RematchAccept:
        if (m_Rematch == Rematch::Sent) {
            m_Rematch = Rematch::None;
            restartOnline();
        }
        break;

    case Net::EventType::RematchDecline:
        if (m_Rematch == Rematch::Sent) {
            m_Rematch = Rematch::None;
            notify("Your opponent declined the rematch");
        }
        break;

    case Net::EventType::Move:
        if (m_NetBegun && online()) receiveMove(event.Text);
        break;

    case Net::EventType::Clock:
        if (m_NetBegun && online() && timed()) {
            const Chess::PieceColor theirs = Chess::InvertColor(m_PlayerColor);
            int64_t ms = 0;
            (void)std::from_chars(event.Text.data(), event.Text.data() + event.Text.size(), ms);

            m_Reported[static_cast<int>(theirs)] = std::min(ms, m_Reported[static_cast<int>(theirs)]);
            m_Clock.Set(theirs, m_Reported[static_cast<int>(theirs)]);
        }
        break;

    case Net::EventType::Flag: {
        if (!m_NetBegun || !online() || !timed() || m_Game.Over()) break;

        std::size_t ply = 0;
        (void)std::from_chars(event.Text.data(), event.Text.data() + event.Text.size(), ply);

        // crossed with a move, or a claim against a clock with plenty left
        const Chess::PieceColor side = m_Game.SideToMove();
        const bool early = side == m_PlayerColor && m_Clock.Remaining(side) > static_cast<int64_t>(Tables::Clock::FlagGrace * 1000.f);

        if (ply == m_Game.History().size() && !early) flagGame(side);
        break;
    }

    case Net::EventType::Resign:
        if (m_NetBegun && online() && !m_Game.Over()) {
            m_Game.Resign(Chess::InvertColor(m_PlayerColor));
            endGame();
        }
        break;

    case Net::EventType::DrawOffer:
        if (m_NetBegun && online() && !m_Game.Over()) {
            m_Game.OfferDraw(Chess::InvertColor(m_PlayerColor));
            startOfferTimer(OfferDuration);
        }
        break;

    case Net::EventType::DrawAccept:
        if (m_NetBegun && online() && m_Game.DrawOfferedBy() == m_PlayerColor) {
            m_Game.AcceptDraw();
            endGame();
        }
        break;

    case Net::EventType::DrawDecline:
        if (m_NetBegun && online() && m_Game.DrawOfferedBy() == m_PlayerColor) {
            m_Game.DeclineDraw();
            notify("Your opponent declined the draw");
        }
        break;
    }
}

void Application::receiveMove(const std::string& text) {
    const std::size_t space = text.find(' ');
    const std::string uci = text.substr(0, space);
    if (m_Game.Over()) return;

    const Chess::PieceColor mover = m_Game.SideToMove();

    if (mover == m_PlayerColor) {
        kickOpponent("Your opponent moved out of turn.");
        return;
    }

    if (const std::optional<Chess::Move> move = Chess::Notation::ParseUci(m_Game.Board(), uci)) {
        applyMove(*move, true);

        // their own count of what is left, it never goes back up
        if (timed() && space != std::string::npos) {
            int64_t ms = 0;
            (void)std::from_chars(text.data() + space + 1, text.data() + text.size(), ms);

            m_Reported[static_cast<int>(mover)] = std::min(ms, m_Reported[static_cast<int>(mover)]);
            m_Clock.Set(mover, m_Reported[static_cast<int>(mover)]);
        }
        return;
    }

    kickOpponent("Your opponent sent an illegal move.");
}

void Application::forfeitOpponent(const std::string& reason) {
    leaveInspection();

    if (!m_Game.Over()) {
        m_Game.Abandon(Chess::InvertColor(m_PlayerColor));
        endGame();
    }

    notify(reason, 10.f);
}

void Application::kickOpponent(const std::string& reason) {
    m_Net.Close();
    forfeitOpponent(reason);
}

void Application::dropOnline(const std::string& reason) {
    m_Net.Close();
    m_SaveDirty = true;

    if (m_WaitDialog && m_Dialog.get() == m_WaitDialog) closeDialog();

    notify(reason, 10.f);
}

#pragma region Side panel

void Application::buildPanel() {
    using namespace UI;

    m_Panel = std::make_unique<Column>(m_Ctx, 12.f, 16.f, 16.f);

    const auto playing = [this]() { return !m_Home; };
    const auto atHome = [this]() { return m_Home; };

    // start screen
    m_Panel->AddFlex<Spacer>().ShowIf(atHome);
    // greeting, the text follows the time of day and the player's name, see syncGreeting
    Column& welcome = m_Panel->Add<Column>(4.f);
    welcome.ShowIf(atHome);
    m_GreetingText = &welcome.Add<Label>("", 20.f, Tone::Normal, true);
    welcome.Add<Label>("Ready for a game? Pick a mode, or just move a piece.", 13.f, Tone::Dim);

    const auto card = [&](const std::string& title, const std::string& note, Icon icon, std::function<void()> onClick) {
        Button& button = m_Panel->Add<Button>(title, ButtonKind::Card, icon, std::move(onClick));
        button.Note(note).ShowIf(atHome);
        };

    m_ContinueButton = &m_Panel->Add<Button>("Continue", ButtonKind::Card, Icon::Resume, [this]() { continueSaved(); });
    m_ContinueButton->ShowIf([this]() { return m_Home && m_Saved.has_value(); });
    m_ContinueButton->SetActive(true);

    card("Engine", "Play the computer", Icon::Cpu, [this]() { openNewGame(NewGameTab::Engine); });
    card("Local", "Two players, one screen", Icon::Users, [this]() { (void)startNewGame(GameMode::Local, false, "", true, m_Settings.Minutes); });
    card("Host", "Invite a friend with a code", Icon::Host, [this]() { openNewGame(NewGameTab::Host); });
    card("Join", "Enter a friend's code", Icon::Join, [this]() { openNewGame(NewGameTab::Join); });
    card("Import PGN", "Review a saved game", Icon::Import, [this]() { openImport(); });

    m_Panel->AddFlex<Spacer>().ShowIf(atHome);

    Grid& homeTools = m_Panel->Add<Grid>(2, 8.f);
    homeTools.ShowIf(atHome);
    homeTools.Add<Button>("Flip", ButtonKind::Tool, Icon::Flip, [this]() { m_BoardView.SetFlipped(!m_BoardView.Flipped()); });
    homeTools.Add<Button>("Menu", ButtonKind::Tool, Icon::Menu, [this]() { openMenu(); });

    m_TopCard = &m_Panel->Add<Panel::PlayerCard>();
    m_TopCard->ShowIf(playing);

    m_MoveList = &m_Panel->AddFlex<Panel::MoveList>(m_Game, m_Settings.ShowOpening, [this](std::size_t ply) { browseTo(ply); });
    m_MoveList->ShowIf([this]() { return !m_Home && m_Settings.ShowMoveList; });

    m_Panel->AddFlex<Spacer>().ShowIf([this]() { return !m_Home && !m_Settings.ShowMoveList; });

    m_Graph = &m_Panel->Add<Panel::EvalGraph>();
    m_Graph->OnPick = [this](std::size_t ply) { pickFromGraph(ply); };
    m_Graph->ShowIf([this]() { return review(); });

    // draw offer needing an answer, or a short message like a declined draw
    Column& banner = m_Panel->Add<Column>(10.f, 12.f, 12.f);
    banner.Background(m_Ctx.Pal.WarningBackground, m_Ctx.Pal.Warning, 8.f);
    banner.ShowIf([this]() { return m_Game.DrawOfferedBy().has_value() || m_DrawPending || m_Takeback != Takeback::None || m_Rematch != Rematch::None || m_MessageTimer > 0.f || (online() && m_Net.Reconnecting()); });

    m_BannerText = &banner.Add<Label>("", 14.f, Tone::Warning, true);

    Row& answers = banner.Add<Row>(8.f);
    answers.ShowIf([this]() {
        return m_Rematch == Rematch::Received || m_Takeback == Takeback::Received || (m_Game.DrawOfferedBy().has_value() && (!online() || *m_Game.DrawOfferedBy() != m_PlayerColor));
    });

    answers.Add<Button>("Accept", ButtonKind::Primary, std::nullopt, [this]() {
        if (m_Rematch == Rematch::Received) {
            answerRematch(true);
            return;
        }

        if (m_Takeback == Takeback::Received) {
            answerUndo(true);
            return;
        }

        leaveInspection();
        m_Game.AcceptDraw();

        if (online()) m_Net.Send(Net::EventType::DrawAccept);

        endGame();
    });
    answers.Add<Button>("Decline", ButtonKind::Standard, std::nullopt, [this]() {
        if (m_Rematch == Rematch::Received) {
            answerRematch(false);
            return;
        }

        if (m_Takeback == Takeback::Received) {
            answerUndo(false);
            return;
        }

        m_Game.DeclineDraw();

        if (online()) m_Net.Send(Net::EventType::DrawDecline);

        notify("Draw declined");
    });

    // time left on an offer
    banner.Add<Countdown>([this]() {
        const float left = m_Takeback != Takeback::None ? m_TakebackTimer : m_Rematch != Rematch::None ? m_RematchTimer : m_DrawOfferTimer;
        return std::clamp(left / m_OfferTotal, 0.f, 1.f);
    }).ShowIf([this]() { return m_Takeback != Takeback::None || m_Rematch != Rematch::None || m_Game.DrawOfferedBy().has_value(); });

    Grid& tools = m_Panel->Add<Grid>(3, 8.f);
    tools.ShowIf(playing);
    tools.Add<Button>("Flip", ButtonKind::Tool, Icon::Flip, [this]() { m_BoardView.SetFlipped(!m_BoardView.Flipped()); });
    m_HintButton = &tools.Add<Button>("Hint", ButtonKind::Tool, Icon::Hint, [this]() { startSearch(true); });
    m_PlayButton = &tools.Add<Button>("Best Move", ButtonKind::Tool, Icon::Bolt, [this]() { playBestMove(); });
    m_InspectButton = &tools.Add<Button>("Inspect", ButtonKind::Tool, Icon::Inspect, [this]() { toggleInspection(); });
    tools.Add<Button>("New", ButtonKind::Tool, Icon::Plus, [this]() { openNewGame(); });
    tools.Add<Button>("Menu", ButtonKind::Tool, Icon::Menu, [this]() { openMenu(); });

    Grid& actions = m_Panel->Add<Grid>(2, 8.f);
    // stays put, greyed out, unless Rematch takes its place
    actions.ShowIf([this]() { return !m_Home && !review() && !canRematch(); });
    m_DrawButton = &actions.Add<Button>("Offer Draw", ButtonKind::Standard, std::nullopt, [this]() { offerDraw(); });
    m_ResignButton = &actions.Add<Button>("Resign", ButtonKind::Danger, std::nullopt, [this]() { resign(); });

    Grid& finished = m_Panel->Add<Grid>(2, 8.f);
    finished.ShowIf([this]() { return !m_Home && !review() && canRematch(); });
    m_RematchButton = &finished.Add<Button>("Rematch", ButtonKind::Primary, std::nullopt, [this]() {
        if (online()) offerRematch();
        else restartGame();
    });
    m_AnalyseButton = &finished.Add<Button>("Analyse", ButtonKind::Standard, std::nullopt, [this]() { analyseGame(); });

    m_BottomCard = &m_Panel->Add<Panel::PlayerCard>();
    m_BottomCard->ShowIf(playing);

    Row& strip = m_Panel->Add<Row>(4.f);
    strip.ShowIf(playing);
    strip.Add<Button>("Share", ButtonKind::Small, Icon::Share, [this]() { openShare(); });
    strip.Add<Button>("Import", ButtonKind::Small, Icon::Import, [this]() { openImport(); });
    strip.AddFlex<Spacer>();
    m_UndoButton = &strip.Add<Button>("Undo", ButtonKind::Small, Icon::Undo, [this]() { requestUndo(); });
    m_UndoButton->ShowIf([this]() { return !review() || m_Game.Inspecting(); });
    m_FirstButton = &strip.Add<Button>("First", ButtonKind::Small, Icon::First, [this]() { browseTo(0); });
    m_PrevButton = &strip.Add<Button>("Back", ButtonKind::Small, Icon::Prev, [this]() { if (m_Game.ViewPly()) browseTo(m_Game.ViewPly() - 1); });
    m_NextButton = &strip.Add<Button>("Forward", ButtonKind::Small, Icon::Next, [this]() { browseTo(m_Game.ViewPly() + 1); });
    m_LastButton = &strip.Add<Button>("Live", ButtonKind::Small, Icon::Last, [this]() { browseTo(m_Game.History().size()); });
}

void Application::syncGreeting() {
    int hour = 12;
    const std::time_t now = std::time(nullptr);

    if (const std::tm* local = std::localtime(&now)) hour = local->tm_hour;

    // late nights count as evening
    const std::string greeting = hour >= 5 && hour < 12 ? "Good morning" : hour >= 12 && hour < 17 ? "Good afternoon" : "Good evening";

    // nobody to name until the player picks one
    const bool named = !m_Settings.PlayerName.empty() && m_Settings.PlayerName != Settings{}.PlayerName;
    const float width = std::max(0.f, m_PanelRect.size.x - m_Ctx.Px(32.f));

    if (!named) {
        m_GreetingText->SetText(greeting);
        return;
    }

    // the label wraps between words, only a single word wider than the panel gets cut
    std::string name = m_Settings.PlayerName;
    if (name.find(' ') == std::string::npos) name = m_Ctx.Fit(name, m_Ctx.FontPx(20.f), width, true);

    m_GreetingText->SetText(greeting + ", " + name);
}

void Application::syncPanel() {
    if (m_Home) syncGreeting();

    if (m_Rejoining && m_Net.ResumeSecondsLeft() != m_RejoinSeconds) {
        m_RejoinSeconds = m_Net.ResumeSecondsLeft();
        m_ContinueButton->Note("Rejoining, " + std::to_string(m_RejoinSeconds) + "s left");
    }

    const UI::Palette& pal = m_Ctx.Pal;

    const bool thinking = m_Engine.Thinking();
    const bool over = m_Game.Over();
    const bool inspecting = m_Game.Inspecting();
    const bool viewing = m_Game.Viewing();
    const bool net = online();
    const bool assist = engineAssist();
    // the shown position is where the game ended
    const bool finished = over && !viewing;
    const bool canPlayHere = !finished;
    // away from the live game the best move stays on this side of the network
    const bool bestMoveReady = !net || inspecting || viewing || (m_Net.Connected() && m_Game.SideToMove() == m_PlayerColor);

    m_HintButton->SetEnabled(canPlayHere && !thinking && assist);

    m_PlayButton->SetEnabled(thinking || (canPlayHere && assist && bestMoveReady && m_Takeback != Takeback::Sent));
    m_PlayButton->SetLabel(thinking ? "Skip" : "Best Move");
    m_PlayButton->SetIcon(thinking ? UI::Icon::Skip : UI::Icon::Bolt);

    m_InspectButton->SetActive(inspecting);
    m_InspectButton->SetLabel(inspecting ? "Exit" : "Inspect");
    m_InspectButton->SetEnabled(!thinking && (!over || viewing || inspecting));

    m_DrawButton->SetEnabled(
        !over && !inspecting && !viewing && !m_DrawPending && m_Takeback == Takeback::None && !m_Game.DrawOfferedBy() &&
        (!net || m_Net.Connected()) && !(m_Mode == GameMode::Engine && thinking)
    );
    // a resignation could cross the answer and leave the two games apart
    m_ResignButton->SetEnabled((!over && !inspecting) && m_Takeback != Takeback::Sent);

    const bool moved = !m_Game.History().empty();

    m_UndoButton->SetEnabled(availableUndo() > 0);
    m_LastButton->SetLabel(review() ? "End" : "Live");
    m_FirstButton->SetEnabled(moved && m_Game.ViewPly() > 0);
    m_PrevButton->SetEnabled(moved && m_Game.ViewPly() > 0);
    m_NextButton->SetEnabled(viewing);
    m_LastButton->SetEnabled(viewing);

    m_RematchButton->SetEnabled(net ? m_Net.Connected() && m_Rematch == Rematch::None : true);
    // nothing to review without a move
    m_AnalyseButton->SetEnabled(!m_Game.History().empty());

    if (net && m_Net.Reconnecting()) {
        m_BannerText->SetText("Connection lost, reconnecting... " + std::to_string(m_Net.ResumeSecondsLeft()) + "s");
    } else if (m_Takeback != Takeback::None) {
        m_BannerText->SetText(m_Takeback == Takeback::Sent ? "Takeback request sent" : "Your opponent asks to take back a move");
    } else if (m_DrawPending) {
        m_BannerText->SetText(std::string(Chess::EngineName) + " is considering the draw...");
    } else if (m_Rematch != Rematch::None) {
        m_BannerText->SetText(m_Rematch == Rematch::Sent ? "Rematch offer sent" : "Your opponent offers a rematch");
    } else if (const auto offer = m_Game.DrawOfferedBy()) {
        if (!net) m_BannerText->SetText(std::string(ColorName(*offer)) + " offers a draw");
        else m_BannerText->SetText(*offer == m_PlayerColor ? "Draw offer sent" : "Your opponent offers a draw");
    } else {
        m_BannerText->SetText(m_Message);
    }

    const Chess::Board& counted = review() ? m_Game.ViewBoard() : m_Game.Board();
    const int material[] = {
        counted.GetMaterial(Chess::PieceColor::White), counted.GetMaterial(Chess::PieceColor::Black)
    };

    const auto describe = [&](Chess::PieceColor color) {
        Panel::PlayerCard::Data data;
        const bool turn = review() ? !finished && m_Game.ViewBoard().GetSideToMove() == color : !over && m_Game.SideToMove() == color;
        const bool isEngine = m_Mode == GameMode::Engine && color == engineColor();

        data.Turn = turn;

        if (m_Minutes && !review()) {
            const int64_t left = m_Clock.Remaining(color);

            data.Clock = FormatClock(left);
            data.Running = m_Clock.Running() == color;
            data.Low = left < Tables::Clock::LowTimeMs;
        }

        if (turn && thinking) data.Subtitle = "Thinking...";
        else if (m_Mode == GameMode::Engine) data.Subtitle = ColorName(color);
        else if (net) data.Subtitle = std::string(ColorName(color)) + (turn ? " - to move" : "");
        else if (turn) data.Subtitle = "To move";

        if (net) {
            const bool mine = color == m_PlayerColor;
            std::string name = mine ? m_Settings.PlayerName : m_Net.PeerName();

            if (name.empty()) name = mine ? "You" : "Opponent";

            // two letters of the name for the avatar
            std::string initials;
            for (const char c : name) {
                if (std::isalnum(static_cast<unsigned char>(c)) && initials.size() < 2) initials += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
            }

            if (!mine && !over && m_Net.Reconnecting()) data.Subtitle = "Reconnecting...";
            else if (!mine && !over && !m_Net.Connected()) data.Subtitle = "Disconnected";
            else if (!mine && m_Net.Unstable()) data.Subtitle = "Connection unstable...";

            data.Name = name;
            data.Avatar = mine ? "YOU" : (initials.empty() ? "?" : initials);
            data.AvatarFill = pal.Raised;
            data.AvatarInk = pal.Text;
        } else if (m_Mode == GameMode::Engine) {
            data.Name = isEngine ? std::string(Chess::EngineName) : "You";
            data.Avatar = isEngine ? "AI" : "YOU";
            data.AvatarFill = pal.Raised;
            data.AvatarInk = pal.Text;
        } else {
            const bool white = color == Chess::PieceColor::White;

            data.Name = ColorName(color);
            if (review()) {
                data.Name = white ? m_Imported.White : m_Imported.Black;
                data.Subtitle = turn ? "To move" : ColorName(color);
            }
            data.Avatar = white ? "W" : "B";
            data.AvatarFill = white ? pal.Text : pal.Inset;
            data.AvatarInk = white ? pal.Inset : pal.Text;
        }

        data.Material = FormatMaterial(material[static_cast<int>(color)] - material[static_cast<int>(Chess::InvertColor(color))]);

        return data;
        };

    const Chess::PieceColor bottom = m_BoardView.Flipped() ? Chess::PieceColor::Black : Chess::PieceColor::White;

    m_TopCard->Set(describe(Chess::InvertColor(bottom)));
    m_BottomCard->Set(describe(bottom));
}

#pragma region Dialogs

void Application::showDialog(std::unique_ptr<UI::Dialog> dialog) {
    m_NextDialog = std::move(dialog);
    closeDialog();
}

void Application::closeDialog() {
    if (m_Dialog) m_Dialog->Close();
}

// dialogs only get destroyed here, never inside their own callbacks
void Application::reapDialogs() {
    if (m_Dialog && m_Dialog->Closed()) {
        if (m_Dialog.get() == m_WaitDialog) {
            m_WaitDialog = nullptr;
            m_WaitCode = m_WaitStatus = nullptr;
            m_WaitHeader = nullptr;

            if (!m_NetBegun) m_Net.Close();
        }

        m_Dialog.reset();

        if (m_ConfigDirty) {
            applyEngineConfig();
            afterPositionChanged();
        }

        saveSettings();
    }

    if (m_NextDialog) {
        m_Dialog = std::move(m_NextDialog);
        m_Dialog->SetWindow(sf::Vector2f(m_WindowSize));
    }
}

#pragma region Frame

void Application::Update(float deltaTime, sf::Vector2i mousePosition) {
    reapDialogs();

    checkFlag(deltaTime);

    // engine result
    if (const std::optional<EngineRunner::Result> result = m_Engine.Take()) {
        if (m_TimingMove && !result->Suggestion) {
            m_ClockTracker.Moved(static_cast<int>(std::chrono::duration_cast<std::chrono::milliseconds>(
                std::chrono::steady_clock::now() - m_SearchStarted).count()));
            m_TimingMove = false;
        }

        // the search is over, keep its last score
        if (const std::optional<PositionReading> reading = m_Engine.TakeReading()) {
            recordReading(*reading);
        }

        if (result->Move && result->Suggestion) {
            m_BoardView.AddMarker(result->Move.StartingSquare);
        } else if (result->Move && !m_Game.Over()) {
            if (!online() || m_Game.Inspecting()) {
                applyMove(result->Move, true);
            } else if (m_Net.Connected() && m_Takeback != Takeback::Sent && m_Game.SideToMove() == m_PlayerColor) {
                // online: my best move has to reach the opponent too
                applyMove(result->Move, true);
                sendMove(result->Move);
            }
        }
    }

    // network
    pumpNetwork(deltaTime);

    // settled config change
    if (m_ConfigDirty && (m_ConfigTimer -= deltaTime) <= 0.f) {
        applyEngineConfig();
        afterPositionChanged();
    }

    // offer timers
    if (m_MessageTimer > 0.f) m_MessageTimer -= deltaTime;

    if (m_Rematch != Rematch::None && (m_RematchTimer -= deltaTime) <= 0.f) {
        m_Rematch = Rematch::None;
        notify("Rematch offer expired");
    }

    if (m_Takeback != Takeback::None) {
        m_TakebackTimer -= deltaTime;

        // only the side asked may let it expire, so both games agree
        if (m_Takeback == Takeback::Received && m_TakebackTimer <= 0.f) answerUndo(false);
    }

    if (m_Game.DrawOfferedBy() && (m_DrawOfferTimer -= deltaTime) <= 0.f) {
        m_Game.DeclineDraw();
        notify("Draw offer expired");
    }

    // evaluation, then pondering once it is done, then board
    syncReview();
    syncEvaluation();
    startPonderWhenFree();
    syncClock();
    warnLowTime();
    flushSaved(deltaTime);
    setPreview(m_Home && m_Saved && !m_Dialog && m_ContinueButton->Hovered());

    // against the engine or online your pieces can be picked up during the opponent's turn
    const bool canHold = m_Mode != GameMode::Local && !m_Game.Over() && !m_Game.Viewing() && !m_Game.Inspecting() && !m_Dialog;

    // the start board is held while it previews or an online game is coming back
    const bool held = m_Rejoining || &m_BoardView.Source() != &m_Game;

    m_BoardView.SetInteractive(!held && humanCanMove(), canHold ? std::optional(m_PlayerColor) : std::nullopt);
    m_BoardView.SetInspection(m_Game.Inspecting());
    m_BoardView.SetShowCoordinates(m_Settings.ShowCoordinates);
    m_BoardView.Update(deltaTime);

    // static jumps straight to the new value
    m_EvalBar.Update(m_Settings.SmoothAnimations ? deltaTime : 1000.f);

    const sf::Vector2f mouse(mousePosition);

    // widgets come and go, relayout the panel every frame
    syncGraph();
    syncPanel();
    m_Panel->SetRect(m_PanelRect);
    m_Panel->Update(deltaTime, m_Dialog ? UI::NoMouse : mouse);

    if (m_Dialog) m_Dialog->Update(deltaTime, mouse);

    reapDialogs();
}

void Application::Render(sf::RenderTarget& target, sf::Vector2i mousePosition) const {
    const UI::Painter painter(target, m_Ctx);

    target.clear(m_Ctx.Pal.Window);

    if (evalBarVisible()) {
        m_EvalBar.Render(painter, m_EvalBarRect.position, m_EvalBarRect.size, m_BoardView.Flipped(), m_Theme->GetEvaluationBar());
    }

    m_BoardView.Render(painter, m_Dialog ? sf::Vector2i(-1, -1) : mousePosition);

    painter.Fill(m_PanelRect, m_Ctx.Pal.Panel);
    m_Panel->Render(painter);

    if (m_Dialog) m_Dialog->Render(painter);
}

#pragma region Input

void Application::HandleKeyPressed(sf::Keyboard::Scancode key, bool control, bool shift) {
    if (m_Dialog) {
        m_Dialog->OnKey(key, control, shift);
        reapDialogs();
    } else {
        const std::size_t ply = m_Game.ViewPly();

        if (key == sf::Keyboard::Scancode::Left && ply) browseTo(ply - 1);
        else if (key == sf::Keyboard::Scancode::Right) browseTo(ply + 1);
        else if (key == sf::Keyboard::Scancode::Home) browseTo(0);
        else if (key == sf::Keyboard::Scancode::End) browseTo(m_Game.History().size());
        else if (key == sf::Keyboard::Scancode::Z && control) requestUndo();
    }
}

void Application::HandleTextEntered(char32_t unicode) {
    if (m_Dialog) m_Dialog->OnText(unicode);
}

void Application::HandleMouseButtonPressed(sf::Mouse::Button button, sf::Vector2i position) {
    const sf::Vector2f point(position);

    if (m_Dialog) {
        if (button == sf::Mouse::Button::Left) m_Dialog->OnPressed(point);

        reapDialogs();
        return;
    }

    if (button == sf::Mouse::Button::Left) {
        m_BoardView.ClearAnnotations();

        if (m_PanelRect.contains(point)) {
            (void)m_Panel->OnPressed(point);
            return;
        }
    }

    m_BoardView.HandlePressed(button, position);
}

void Application::HandleMouseButtonReleased(sf::Mouse::Button button, sf::Vector2i position) {
    const sf::Vector2f point(position);

    if (m_Dialog) {
        if (button == sf::Mouse::Button::Left) m_Dialog->OnReleased(point);

        reapDialogs();
        return;
    }

    if (button == sf::Mouse::Button::Left) m_Panel->OnReleased(point);

    m_BoardView.HandleReleased(button, position);

    // a panel button may have asked for a dialog
    reapDialogs();
}

UI::CursorKind Application::CursorAt(sf::Vector2i position) const {
    const sf::Vector2f point(position);

    if (m_Dialog) return m_Dialog->CursorAt(point);
    if (m_PanelRect.contains(point)) return m_Panel->CursorAt(point);

    return m_BoardView.CursorAt(position);
}

void Application::HandleMouseMoved(sf::Vector2i position) {
    if (!m_Dialog) m_BoardView.HandleMoved(position);
}

void Application::HandleMouseWheel(sf::Vector2i position, float delta) {
    const sf::Vector2f point(position);

    if (m_Dialog) m_Dialog->OnScroll(point, delta);
    else (void)m_Panel->OnScroll(point, delta);
}
