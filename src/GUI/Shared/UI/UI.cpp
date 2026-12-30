#include <algorithm>
#include <cmath>
#include <cctype>
#include <sstream>

#include "GUI/Shared/UI/UI.hpp"
#include "GUI/Shared/UI/Widgets.hpp"
#include "GUI/Shared/Platform.hpp"
#include "GUI/Shared/Tables.hpp"

using namespace Tables::Widgets;

#pragma region Context

// sRGB to linear, for WCAG contrast
static float Linear(uint8_t channel) {
    const float c = channel / 255.f;
    return c <= 0.03928f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f);
}

static float Luminance(sf::Color c) {
    return 0.2126f * Linear(c.r) + 0.7152f * Linear(c.g) + 0.0722f * Linear(c.b);
}

static float Contrast(sf::Color a, sf::Color b) {
    const float la = Luminance(a), lb = Luminance(b);
    return (std::max(la, lb) + 0.05f) / (std::min(la, lb) + 0.05f);
}

static sf::Color Lighten(sf::Color c, float amount) {
    const auto mix = [amount](uint8_t v) { return static_cast<uint8_t>(v + (255 - v) * amount); };
    return sf::Color(mix(c.r), mix(c.g), mix(c.b), c.a);
}

static sf::Text MakeText(const sf::Font& font, const std::string& text, unsigned int size, bool bold, bool display = false) {
    sf::Text result(font, sf::String::fromUtf8(text.begin(), text.end()), size);

    if (bold) result.setStyle(sf::Text::Style::Bold);
    if (display) result.setLetterSpacing(DisplayTracking);

    return result;
}

UI::Palette UI::Palette::FromAccent(sf::Color base) {
    Palette palette;

    // lighten until readable on panels
    sf::Color accent = base;
    for (int i = 0; i < 24 && Contrast(accent, palette.Panel) < 3.f; ++i) {
        accent = Lighten(accent, 0.08f);
    }

    accent.a = 255;

    const sf::Color dark(22, 22, 24);

    palette.Accent = accent;
    palette.AccentHover = Lighten(accent, 0.15f);
    palette.OnAccent = Contrast(accent, dark) >= Contrast(accent, sf::Color::White) ? dark : sf::Color::White;

    return palette;
}

float UI::Context::width(const TextKey& key) const {
    if (const auto it = m_Widths.find(key); it != m_Widths.end()) return it->second;
    if (m_Widths.size() > 8192) m_Widths.clear();

    const sf::Font& font = key.Display ? *DisplayFont : *UIFont;

    return m_Widths.emplace(key, MakeText(font, key.Text, key.Size, key.Bold, key.Display).getLocalBounds().size.x).first->second;
}

sf::Text& UI::Context::cached(const TextKey& key) const {
    if (const auto it = m_Texts.find(key); it != m_Texts.end()) return it->second;
    if (m_Texts.size() > 2048) m_Texts.clear();

    const sf::Font& font = key.Display ? *DisplayFont : *UIFont;

    return m_Texts.try_emplace(key, MakeText(font, key.Text, key.Size, key.Bold, key.Display)).first->second;
}

std::pair<float, float> UI::Context::caps(unsigned int size, bool bold, bool display) const {
    const unsigned int key = size << 2 | (bold ? 2u : 0u) | (display ? 1u : 0u);

    const auto it = m_CapCache.find(key);
    if (it != m_CapCache.end()) return it->second;

    const sf::Font& font = display ? *DisplayFont : *UIFont;
    const sf::FloatRect bounds = MakeText(font, "H", size, bold, display).getLocalBounds();

    return m_CapCache.emplace(key, std::make_pair(bounds.position.y, bounds.size.y)).first->second;
}

float UI::Context::TextWidth(const std::string& text, unsigned int size, bool bold) const {
    return width({text, size, bold, false});
}

sf::Text& UI::Context::CachedText(const std::string& text, unsigned int size, bool bold) const {
    return cached({text, size, bold, false});
}

std::pair<float, float> UI::Context::CapMetrics(unsigned int size, bool bold) const {
    return caps(size, bold, false);
}

float UI::Context::DisplayWidth(const std::string& text, unsigned int size) const {
    return width({text, size, false, true});
}

sf::Text& UI::Context::CachedDisplayText(const std::string& text, unsigned int size) const {
    return cached({text, size, false, true});
}

std::pair<float, float> UI::Context::DisplayCapMetrics(unsigned int size) const {
    return caps(size, false, true);
}

std::vector<std::string> UI::Context::Wrap(const std::string& text, unsigned int size, float maxWidth, bool bold) const {
    std::vector<std::string> lines;
    std::istringstream words(text);
    std::string word, line;

    while (words >> word) {
        const std::string candidate = line.empty() ? word : line + ' ' + word;

        if (!line.empty() && TextWidth(candidate, size, bold) > maxWidth) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
    }

    if (!line.empty()) lines.push_back(line);

    return lines;
}

std::string UI::Context::Fit(const std::string& text, unsigned int size, float maxWidth, bool bold) const {
    if (TextWidth(text, size, bold) <= maxWidth) return text;

    std::string result = text;

    while (!result.empty() && TextWidth(result + "..", size, bold) > maxWidth) {
        while (!result.empty() && (static_cast<unsigned char>(result.back()) & 0xC0) == 0x80) result.pop_back();
        if (!result.empty()) result.pop_back();
    }

    return result + "..";
}

#pragma region Painter

static sf::Vector2f Pos(sf::FloatRect r) {
    return r.position;
}

static sf::Vector2f Size(sf::FloatRect r) {
    return r.size;
}

UI::Painter::Painter(sf::RenderTarget& target, const Context& context) :
    m_Clip(sf::Vector2f(), sf::Vector2f(target.getSize())), Target(target), Ctx(context) {}

void UI::Painter::Tile(const sf::Texture& sheet, int index, sf::FloatRect box) const {
    const int tile = static_cast<int>(sheet.getSize().y);
    if (tile == 0) return;

    sf::Sprite sprite(sheet, sf::IntRect({index * tile, 0}, {tile, tile}));
    sprite.setPosition(box.position);
    sprite.setScale({box.size.x / static_cast<float>(tile), box.size.y / static_cast<float>(tile)});
    Target.draw(sprite);
}

void UI::Painter::Fill(sf::FloatRect rect, sf::Color color) const {
    Utils::RenderQuad(Target, color, Pos(rect), Size(rect));
}

void UI::Painter::Round(sf::FloatRect rect, sf::Color color, float radius) const {
    Utils::RenderRoundedRect(Target, color, Pos(rect), Size(rect), radius);
}

void UI::Painter::Ring(sf::FloatRect rect, sf::Color color, float radius, float thickness) const {
    Utils::RenderRoundedFrame(Target, color, Pos(rect), Size(rect), radius, thickness);
}

void UI::Painter::place(sf::Text& text, sf::FloatRect box, std::pair<float, float> caps, sf::Color color, Align align) const {
    text.setFillColor(color);

    const sf::FloatRect bounds = text.getLocalBounds();
    const auto [capTop, capHeight] = caps;

    float x = box.position.x;

    if (align == Align::Center) x += (box.size.x - bounds.size.x) * 0.5f - bounds.position.x;
    else if (align == Align::Right) x += box.size.x - bounds.size.x - bounds.position.x;

    const float y = box.position.y + box.size.y * 0.5f - capTop - capHeight * 0.5f;

    text.setPosition(sf::Vector2f(std::round(x), std::round(y)));

    Target.draw(text);
}

void UI::Painter::Text(
    const std::string& text, sf::FloatRect box, unsigned int size, sf::Color color, Align align, bool bold
) const {
    if (text.empty()) return;

    place(Ctx.CachedText(text, size, bold), box, Ctx.CapMetrics(size, bold), color, align);
}

void UI::Painter::Display(const std::string& text, sf::FloatRect box, unsigned int size, sf::Color color, Align align) const {
    if (text.empty()) return;

    place(Ctx.CachedDisplayText(text, size), box, Ctx.DisplayCapMetrics(size), color, align);
}

void UI::Painter::Icon(UI::Icon icon, sf::FloatRect box, sf::Color color) const {
    const float cell = static_cast<float>(Ctx.Icons->getSize().y);
    const float tx = static_cast<float>(icon) * cell;

    const float left = box.position.x, top = box.position.y;
    const float right = left + box.size.x, bottom = top + box.size.y;

    const sf::Vertex vertices[] = {
        sf::Vertex(sf::Vector2f(left, top), color, sf::Vector2f(tx, 0.f)),
        sf::Vertex(sf::Vector2f(right, top), color, sf::Vector2f(tx + cell, 0.f)),
        sf::Vertex(sf::Vector2f(left, bottom), color, sf::Vector2f(tx, cell)),
        sf::Vertex(sf::Vector2f(right, bottom), color, sf::Vector2f(tx + cell, cell))
    };

    Target.draw(vertices, 4, sf::PrimitiveType::TriangleStrip, Ctx.Icons);
}

UI::Painter::Clip::Clip(const Painter& painter, sf::FloatRect rect) :
    m_Painter(painter), m_PreviousView(painter.Target.getView()), m_PreviousClip(painter.m_Clip) {
    const float left = std::floor(rect.position.x), top = std::floor(rect.position.y);
    const float right = std::ceil(rect.position.x + rect.size.x), bottom = std::ceil(rect.position.y + rect.size.y);

    const std::optional<sf::FloatRect> clipped =
        painter.m_Clip.findIntersection(sf::FloatRect({left, top}, {right - left, bottom - top}));

    m_Visible = clipped && clipped->size.x >= 1.f && clipped->size.y >= 1.f;

    if (!m_Visible) return;

    const sf::Vector2f window(painter.Target.getSize());

    sf::View view(*clipped);
    view.setViewport(sf::FloatRect(
        {clipped->position.x / window.x, clipped->position.y / window.y},
        {clipped->size.x / window.x, clipped->size.y / window.y}
    ));

    painter.Target.setView(view);
    painter.m_Clip = *clipped;
}

UI::Painter::Clip::~Clip() {
    if (!m_Visible) return;

    m_Painter.Target.setView(m_PreviousView);
    m_Painter.m_Clip = m_PreviousClip;
}

#pragma region Widgets

using namespace UI;

static sf::Color Fade(sf::Color color, float factor) {
    return Utils::ConvertAlpha(color, factor);
}

static sf::FloatRect Box(float x, float y, float w, float h) {
    return sf::FloatRect({x, y}, {w, h});
}

static float Snap(float v) {
    return std::round(v);
}

// thumb down the right side of a view, only when the content overflows it
static void ScrollThumb(const Painter& painter, sf::FloatRect view, float content, float offset) {
    const float height = view.size.y;

    if (content <= height) return;

    const float thumb = std::max(painter.Ctx.Px(24.f), height * height / content);
    const float y = view.position.y + (height - thumb) * (offset / (content - height));
    const float width = painter.Ctx.Px(4.f);

    painter.Round(
        Box(view.position.x + view.size.x - width - painter.Ctx.Px(1.f), y, width, thumb),
        Fade(painter.Ctx.Pal.TextDim, 0.45f), width * 0.5f
    );
}

#pragma region Containers

void Container::Update(float deltaTime, sf::Vector2f mouse) {
    for (Child& child : m_Children) {
        if (child.Item->Visible()) child.Item->Update(deltaTime, mouse);
    }
}

void Container::Render(const Painter& painter) const {
    const sf::FloatRect& visible = painter.VisibleRect();

    for (const Child& child : m_Children) {
        if (!child.Item->Visible()) continue;
        if (!child.Item->Rect().findIntersection(visible)) continue;

        child.Item->Render(painter);
    }
}

bool Container::OnPressed(sf::Vector2f position) {
    bool taken = false;

    for (Child& child : m_Children) {
        if (!child.Item->Visible()) continue;

        if (child.Item->OnPressed(position) && !taken) {
            taken = true;
            m_Captured = child.Item.get();
        }
    }

    return taken;
}

void Container::OnReleased(sf::Vector2f position) {
    if (!m_Captured) return;

    Widget* captured = std::exchange(m_Captured, nullptr);
    captured->OnReleased(position);
}

bool Container::OnScroll(sf::Vector2f position, float delta) {
    for (Child& child : m_Children) {
        if (child.Item->Visible() && child.Item->OnScroll(position, delta)) return true;
    }

    return false;
}

void Container::OnText(char32_t unicode) {
    for (Child& child : m_Children) {
        if (child.Item->Visible()) child.Item->OnText(unicode);
    }
}

bool Container::OnKey(sf::Keyboard::Scancode key, bool control, bool shift) {
    for (Child& child : m_Children) {
        if (child.Item->Visible() && child.Item->OnKey(key, control, shift)) return true;
    }

    return false;
}

CursorKind Container::CursorAt(sf::Vector2f position) const {
    for (auto it = m_Children.rbegin(); it != m_Children.rend(); ++it) {
        if (it->Item->Visible() && it->Item->Rect().contains(position)) return it->Item->CursorAt(position);
    }

    return CursorKind::Arrow;
}

float Column::PreferredHeight(float width) const {
    const float inner = width - 2.f * m_Ctx.Px(m_PadX);

    float height = 2.f * m_Ctx.Px(m_PadY);
    int count = 0;

    for (const Child& child : m_Children) {
        if (!child.Item->Visible()) continue;

        height += child.Item->PreferredHeight(inner);
        ++count;
    }

    return height + std::max(0, count - 1) * m_Ctx.Px(m_Gap);
}

void Column::SetRect(sf::FloatRect rect) {
    Widget::SetRect(rect);

    const float x = rect.position.x + m_Ctx.Px(m_PadX);
    const float width = rect.size.x - 2.f * m_Ctx.Px(m_PadX);

    float fixed = 2.f * m_Ctx.Px(m_PadY);
    int count = 0, flexible = 0;

    for (const Child& child : m_Children) {
        if (!child.Item->Visible()) continue;

        ++count;

        if (child.Flex) ++flexible;
        else fixed += child.Item->PreferredHeight(width);
    }

    fixed += std::max(0, count - 1) * m_Ctx.Px(m_Gap);

    const float flexHeight = flexible ? std::max(0.f, (rect.size.y - fixed) / static_cast<float>(flexible)) : 0.f;

    float y = rect.position.y + m_Ctx.Px(m_PadY);

    for (Child& child : m_Children) {
        if (!child.Item->Visible()) continue;

        const float height = child.Flex ? flexHeight : child.Item->PreferredHeight(width);

        child.Item->SetRect(Box(x, y, width, height));
        y += height + m_Ctx.Px(m_Gap);
    }
}

void Column::Render(const Painter& painter) const {
    if (m_Fill) painter.Round(m_Rect, *m_Fill, m_Ctx.Px(m_Radius));
    if (m_Border) painter.Ring(m_Rect, *m_Border, m_Ctx.Px(m_Radius), std::max(1.f, m_Ctx.Px(1.f)));

    Container::Render(painter);
}

static std::vector<float> RowWidths(const std::vector<const Widget*>& items, float total, float gap) {
    float fixed = 0.f;
    int shared = 0;

    for (const Widget* item : items) {
        if (item->PreferredWidth() > 0.f) fixed += item->PreferredWidth();
        else ++shared;
    }

    fixed += std::max(0, static_cast<int>(items.size()) - 1) * gap;

    const float share = shared ? std::max(0.f, (total - fixed) / static_cast<float>(shared)) : 0.f;

    std::vector<float> widths;

    for (const Widget* item : items) {
        widths.push_back(item->PreferredWidth() > 0.f ? item->PreferredWidth() : share);
    }

    return widths;
}

float Row::PreferredHeight(float width) const {
    std::vector<const Widget*> items;

    for (const Child& child : m_Children) {
        if (child.Item->Visible()) items.push_back(child.Item.get());
    }

    const std::vector<float> widths = RowWidths(items, width, m_Ctx.Px(m_Gap));

    float height = 0.f;

    for (std::size_t i = 0; i < items.size(); ++i) height = std::max(height, items[i]->PreferredHeight(widths[i]));

    return height;
}

float Row::PreferredWidth() const {
    float total = 0.f;
    int count = 0;

    for (const Child& child : m_Children) {
        if (!child.Item->Visible()) continue;

        const float width = child.Item->PreferredWidth();

        if (width <= 0.f) return 0.f;

        total += width;
        ++count;
    }

    return total + std::max(0, count - 1) * m_Ctx.Px(m_Gap);
}

void Row::SetRect(sf::FloatRect rect) {
    Widget::SetRect(rect);

    std::vector<Widget*> items;

    for (Child& child : m_Children) {
        if (child.Item->Visible()) items.push_back(child.Item.get());
    }

    const std::vector<float> widths = RowWidths({items.begin(), items.end()}, rect.size.x, m_Ctx.Px(m_Gap));

    float x = rect.position.x;

    for (std::size_t i = 0; i < items.size(); ++i) {
        items[i]->SetRect(Box(x, rect.position.y, widths[i], rect.size.y));
        x += widths[i] + m_Ctx.Px(m_Gap);
    }
}

float Grid::PreferredHeight(float width) const {
    const float gap = m_Ctx.Px(m_Gap);
    const float cell = (width - gap * (m_Columns - 1)) / static_cast<float>(m_Columns);

    float height = 0.f, rowHeight = 0.f;
    int index = 0, rows = 0;

    for (const Child& child : m_Children) {
        if (!child.Item->Visible()) continue;

        rowHeight = std::max(rowHeight, child.Item->PreferredHeight(cell));

        if (++index % m_Columns == 0) {
            height += rowHeight;
            rowHeight = 0.f;
            ++rows;
        }
    }

    if (index % m_Columns != 0) {
        height += rowHeight;
        ++rows;
    }

    return height + std::max(0, rows - 1) * gap;
}

void Grid::SetRect(sf::FloatRect rect) {
    Widget::SetRect(rect);

    const float gap = m_Ctx.Px(m_Gap);
    const float cell = (rect.size.x - gap * (m_Columns - 1)) / static_cast<float>(m_Columns);

    std::vector<Widget*> row;
    float y = rect.position.y;

    const auto flush = [&]() {
        if (row.empty()) return;

        float height = 0.f;
        for (const Widget* item : row) height = std::max(height, item->PreferredHeight(cell));

        for (std::size_t i = 0; i < row.size(); ++i) {
            row[i]->SetRect(Box(rect.position.x + static_cast<float>(i) * (cell + gap), y, cell, height));
        }

        y += height + gap;
        row.clear();
        };

    for (Child& child : m_Children) {
        if (!child.Item->Visible()) continue;

        row.push_back(child.Item.get());

        if (static_cast<int>(row.size()) == m_Columns) flush();
    }

    flush();
}

#pragma region Text and buttons

void Label::wrap(float width) const {
    if (width == m_WrapWidth) return;

    m_WrapWidth = width;

    if (m_Display) m_Lines = m_Text.empty() ? std::vector<std::string>{} : std::vector<std::string>{m_Text};
    else m_Lines = m_Ctx.Wrap(m_Text, m_Ctx.FontPx(m_Size), width, m_Bold);
}

void Label::SetText(std::string text) {
    if (text == m_Text) return;

    m_Text = std::move(text);
    m_WrapWidth = -1.f;
}

float Label::PreferredHeight(float width) const {
    wrap(width);
    return static_cast<float>(m_Lines.size()) * m_Ctx.Px(m_Size * 1.5f);
}

void Label::Render(const Painter& painter) const {
    wrap(m_Rect.size.x);

    const Palette& pal = m_Ctx.Pal;
    sf::Color color = pal.TextDim;
    if (m_Tone == Tone::Normal) color = pal.Text;
    else if (m_Tone == Tone::Danger) color = pal.Danger;
    else if (m_Tone == Tone::Warning) color = pal.WarningText;

    const float lineHeight = m_Ctx.Px(m_Size * 1.5f);
    const float offset = m_Middle ? (m_Rect.size.y - lineHeight * static_cast<float>(m_Lines.size())) * 0.5f : 0.f;

    for (std::size_t i = 0; i < m_Lines.size(); ++i) {
        const sf::FloatRect line = Box(m_Rect.position.x, m_Rect.position.y + offset + static_cast<float>(i) * lineHeight, m_Rect.size.x, lineHeight);

        if (m_Display) painter.Display(m_Lines[i], line, m_Ctx.FontPx(m_Size), color);
        else painter.Text(m_Lines[i], line, m_Ctx.FontPx(m_Size), color, Align::Left, m_Bold);
    }
}

float Button::PreferredHeight(float) const {
    if (m_Kind == ButtonKind::Card) return m_Ctx.Px(64.f);
    return m_Ctx.Px(m_Kind == ButtonKind::Tool ? 64.f : m_Kind == ButtonKind::Small ? 32.f : 44.f);
}

float Button::PreferredWidth() const {
    if (m_Width > 0.f) return m_Ctx.Px(m_Width);
    if (m_Kind == ButtonKind::Small && m_Icon) return m_Ctx.Px(29.f);
    if (m_Kind == ButtonKind::Small) return m_Ctx.TextWidth(m_Label, m_Ctx.FontPx(12.5f), true) + m_Ctx.Px(28.f);

    return m_Kind == ButtonKind::IconOnly ? m_Ctx.Px(44.f) : 0.f;
}

void Button::Update(float, sf::Vector2f mouse) {
    m_Hovered = m_Enabled && m_Rect.contains(mouse);
}

void Button::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;
    const bool filled = m_Kind == ButtonKind::Primary && m_Enabled;

    sf::Color fill = m_Pressed ? pal.RaisedActive : m_Hovered ? pal.RaisedHover : pal.Raised;
    if (filled) fill = m_Hovered || m_Pressed ? pal.AccentHover : pal.Accent;

    sf::Color ink = pal.Text;
    if (!m_Enabled) ink = Fade(pal.TextDim, 0.55f);
    else if (filled) ink = pal.OnAccent;
    else if (m_Kind == ButtonKind::Danger) ink = pal.Danger;
    else if (m_Active) ink = pal.Accent;

    const float radius = m_Ctx.Px(m_Kind == ButtonKind::Small ? 6.f : 8.f);
    painter.Round(m_Rect, fill, radius);

    if (m_Active) painter.Ring(m_Rect, pal.Accent, radius, m_Ctx.Px(2.f));

    const float x = m_Rect.position.x, y = m_Rect.position.y, w = m_Rect.size.x, h = m_Rect.size.y;

    if (m_Kind == ButtonKind::Card) {
        const float icon = m_Ctx.Px(28.f), left = x + m_Ctx.Px(60.f);

        if (m_Icon) painter.Icon(*m_Icon, Box(Snap(x + m_Ctx.Px(16.f)), Snap(y + (h - icon) * 0.5f), icon, icon), ink);

        painter.Text(m_Label, Box(left, y + h * 0.2f, w, h * 0.32f), m_Ctx.FontPx(15.f), ink, Align::Left, true);
        painter.Text(m_Note, Box(left, y + h * 0.54f, w, h * 0.26f), m_Ctx.FontPx(12.f), filled ? ink : pal.TextDim, Align::Left);
    } else if (m_Kind == ButtonKind::Tool) {
        const float icon = m_Ctx.Px(24.f);

        if (m_Icon) painter.Icon(*m_Icon, Box(Snap(x + (w - icon) * 0.5f), Snap(y + h * 0.17f), icon, icon), ink);

        painter.Text(m_Label, Box(x, y + h * 0.64f, w, h * 0.26f), m_Ctx.FontPx(12.f), ink, Align::Center, true);
    } else if (m_Kind == ButtonKind::IconOnly) {
        const float icon = m_Ctx.Px(20.f);

        if (m_Icon) painter.Icon(*m_Icon, Box(Snap(x + (w - icon) * 0.5f), Snap(y + (h - icon) * 0.5f), icon, icon), ink);
    } else if (m_Kind == ButtonKind::Small && m_Icon) {
        const float icon = m_Ctx.Px(18.f);

        painter.Icon(*m_Icon, Box(Snap(x + (w - icon) * 0.5f), Snap(y + (h - icon) * 0.5f), icon, icon), ink);
    } else if (m_Kind == ButtonKind::Small) {
        painter.Text(m_Label, m_Rect, m_Ctx.FontPx(12.5f), ink, Align::Center, true);
    } else {
        painter.Text(m_Label, m_Rect, m_Ctx.FontPx(14.f), ink, Align::Center, true);
    }
}

bool Button::OnPressed(sf::Vector2f position) {
    m_Pressed = m_Enabled && m_Rect.contains(position);
    return m_Pressed;
}

void Button::OnReleased(sf::Vector2f position) {
    const bool click = m_Pressed && m_Enabled && m_Rect.contains(position);
    m_Pressed = false;

    if (click && m_OnClick) m_OnClick();
}

CursorKind Button::CursorAt(sf::Vector2f position) const {
    if (!m_Rect.contains(position)) return CursorKind::Arrow;

    return m_Enabled ? CursorKind::Hand : CursorKind::NotAllowed;
}

void Toggle::Update(float deltaTime, sf::Vector2f mouse) {
    m_Hovered = m_Rect.contains(mouse);
    m_Slide = Utils::ExponentiallyMoveTo(m_Slide, m_Value ? 1.f : 0.f, 24.f * deltaTime, 0.01f);
}

void Toggle::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;

    const float w = m_Ctx.Px(44.f), h = m_Ctx.Px(24.f);
    const sf::FloatRect track = Box(
        Snap(m_Rect.position.x + (m_Rect.size.x - w) * 0.5f), Snap(m_Rect.position.y + (m_Rect.size.y - h) * 0.5f), w, h
    );

    const sf::Color off = m_Hovered ? pal.RaisedActive : pal.RaisedHover;
    const sf::Color on = m_Hovered ? pal.AccentHover : pal.Accent;

    painter.Round(track, m_Value ? on : off, h * 0.5f);

    const float knob = m_Ctx.Px(18.f), inset = m_Ctx.Px(3.f);
    const float x = track.position.x + inset + m_Slide * (w - knob - 2.f * inset);

    painter.Round(Box(x, track.position.y + inset, knob, knob), m_Value ? pal.OnAccent : pal.TextDim, knob * 0.5f);
}

bool Toggle::OnPressed(sf::Vector2f position) {
    m_Pressed = m_Rect.contains(position);
    return m_Pressed;
}

void Toggle::OnReleased(sf::Vector2f position) {
    const bool click = m_Pressed && m_Rect.contains(position);
    m_Pressed = false;

    if (!click) return;

    m_Value = !m_Value;
    if (m_OnChange) m_OnChange();
}

sf::FloatRect Stepper::buttonRect(bool up) const {
    const float size = m_Ctx.Px(44.f);
    const float x = up ? m_Rect.position.x + m_Rect.size.x - size : m_Rect.position.x;

    return Box(x, m_Rect.position.y + (m_Rect.size.y - size) * 0.5f, size, size);
}

CursorKind Stepper::CursorAt(sf::Vector2f position) const {
    for (const bool up : {false, true}) {
        if (buttonRect(up).contains(position)) return m_CanStep(up) ? CursorKind::Hand : CursorKind::NotAllowed;
    }

    return CursorKind::Arrow;
}

void Stepper::step(bool up) {
    if (m_CanStep(up)) m_Step(up);
}

void Stepper::Update(float deltaTime, sf::Vector2f mouse) {
    m_Hover = buttonRect(false).contains(mouse) ? -1 : buttonRect(true).contains(mouse) ? 1 : 0;

    if (m_Held == 0) return;

    if (!sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
        m_Held = 0;
        return;
    }

    m_RepeatTimer -= deltaTime;

    // capped so a long frame can't run away
    for (int burst = 0; m_RepeatTimer <= 0.f && burst < 4; ++burst) {
        step(m_Held > 0);
        m_RepeatTimer += RepeatInterval;
    }
}

void Stepper::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;

    for (const bool up : {false, true}) {
        const sf::FloatRect rect = buttonRect(up);
        const bool enabled = m_CanStep(up);
        const bool held = m_Held == (up ? 1 : -1);

        sf::Color fill = pal.Raised;
        if (enabled && held) fill = pal.RaisedActive;
        else if (enabled && m_Hover == (up ? 1 : -1)) fill = pal.RaisedHover;

        painter.Round(rect, fill, m_Ctx.Px(8.f));

        const float icon = m_Ctx.Px(20.f);
        painter.Icon(
            up ? UI::Icon::Plus : UI::Icon::Minus,
            Box(Snap(rect.position.x + (rect.size.x - icon) * 0.5f), Snap(rect.position.y + (rect.size.y - icon) * 0.5f), icon, icon),
            enabled ? pal.Text : Fade(pal.TextDim, 0.4f)
        );
    }

    const float left = buttonRect(false).position.x + m_Ctx.Px(44.f);
    const float right = buttonRect(true).position.x;

    painter.Text(m_Text(), Box(left, m_Rect.position.y, right - left, m_Rect.size.y), m_Ctx.FontPx(16.f), pal.Text, Align::Center, true);
}

bool Stepper::OnPressed(sf::Vector2f position) {
    if (buttonRect(false).contains(position)) m_Held = -1;
    else if (buttonRect(true).contains(position)) m_Held = 1;
    else return false;

    step(m_Held > 0);
    m_RepeatTimer = 0.4f; // delay before repeating

    return true;
}

void Stepper::OnReleased(sf::Vector2f) {
    m_Held = 0;
}

std::unique_ptr<Stepper> UI::MakeIntStepper(
    const Context& context, int& value, int min, int max,
    StepFunction next, std::function<std::string(int)> format, std::function<void()> onChange
) {
    return std::make_unique<Stepper>(
        context,
        [&value, format = std::move(format)]() { return format(value); },
        [&value, min, max, next, onChange = std::move(onChange)](bool up) {
            const int target = std::clamp(next(value, up), min, max);

            if (target == value) return;

            value = target;
            if (onChange) onChange();
        },
        [&value, min, max, next](bool up) { return std::clamp(next(value, up), min, max) != value; }
    );
}

#pragma region Choices and input

ChoiceBar::ChoiceBar(
    const Context& context, std::vector<Choice> choices,
    std::function<int()> get, std::function<void(int)> set, float width
) : Widget(context), m_Choices(std::move(choices)), m_Get(std::move(get)), m_Set(std::move(set)), m_Width(width) {
    m_Cards = std::any_of(m_Choices.begin(), m_Choices.end(), [](const Choice& c) { return c.Icon.has_value(); });
}

sf::FloatRect ChoiceBar::cell(std::size_t index) const {
    const float gap = m_Ctx.Px(8.f);
    const float count = static_cast<float>(m_Choices.size());
    const float width = (m_Rect.size.x - gap * (count - 1.f)) / count;

    return Box(m_Rect.position.x + static_cast<float>(index) * (width + gap), m_Rect.position.y, width, m_Rect.size.y);
}

int ChoiceBar::indexAt(sf::Vector2f position) const {
    for (std::size_t i = 0; i < m_Choices.size(); ++i) {
        if (cell(i).contains(position)) return static_cast<int>(i);
    }

    return -1;
}

CursorKind ChoiceBar::CursorAt(sf::Vector2f position) const {
    const int index = indexAt(position);

    if (index < 0) return CursorKind::Arrow;

    return m_Choices[static_cast<std::size_t>(index)].Enabled ? CursorKind::Hand : CursorKind::NotAllowed;
}

void ChoiceBar::Update(float, sf::Vector2f mouse) {
    m_Hover = indexAt(mouse);
}

void ChoiceBar::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;
    const int selected = m_Get();

    for (std::size_t i = 0; i < m_Choices.size(); ++i) {
        const Choice& choice = m_Choices[i];
        const sf::FloatRect rect = cell(i);
        const bool hovered = choice.Enabled && m_Hover == static_cast<int>(i);
        const float alpha = choice.Enabled ? 1.f : 0.4f;

        painter.Round(rect, hovered ? pal.RaisedHover : pal.Raised, m_Ctx.Px(10.f));

        if (selected == static_cast<int>(i)) painter.Ring(rect, pal.Accent, m_Ctx.Px(10.f), m_Ctx.Px(2.f));

        const sf::Color title = Fade(selected == static_cast<int>(i) ? pal.Accent : pal.Text, alpha);
        const float x = rect.position.x, y = rect.position.y, w = rect.size.x, h = rect.size.y;

        if (!m_Cards) {
            // a narrow screen shrinks a long name rather than letting it spill out
            unsigned int size = m_Ctx.FontPx(14.f);
            while (size > m_Ctx.FontPx(10.f) && m_Ctx.TextWidth(choice.Title, size, true) > w - m_Ctx.Px(8.f)) --size;

            painter.Text(choice.Title, rect, size, title, Align::Center, true);
            continue;
        }

        const float icon = m_Ctx.Px(28.f);

        if (choice.Icon) painter.Icon(*choice.Icon, Box(Snap(x + (w - icon) * 0.5f), Snap(y + h * 0.12f), icon, icon), title);

        painter.Text(choice.Title, Box(x, y + h * 0.54f, w, h * 0.2f), m_Ctx.FontPx(14.f), title, Align::Center, true);
        painter.Text(choice.Note, Box(x, y + h * 0.74f, w, h * 0.18f), m_Ctx.FontPx(11.5f), Fade(pal.TextDim, alpha), Align::Center);
    }
}

bool ChoiceBar::OnPressed(sf::Vector2f position) {
    m_Pressed = indexAt(position);

    return m_Pressed >= 0 && m_Choices[static_cast<std::size_t>(m_Pressed)].Enabled;
}

void ChoiceBar::OnReleased(sf::Vector2f position) {
    const int index = indexAt(position);
    const int pressed = std::exchange(m_Pressed, -1);

    if (index >= 0 && index == pressed && m_Choices[static_cast<std::size_t>(index)].Enabled) m_Set(index);
}

// UTF-8 helpers, offsets always sit on a character boundary
static std::size_t NextChar(const std::string& text, std::size_t at) {
    if (at >= text.size()) return text.size();

    ++at;
    while (at < text.size() && (static_cast<unsigned char>(text[at]) & 0xC0) == 0x80) ++at;

    return at;
}

static std::size_t PrevChar(const std::string& text, std::size_t at) {
    if (at == 0) return 0;

    --at;
    while (at > 0 && (static_cast<unsigned char>(text[at]) & 0xC0) == 0x80) --at;

    return at;
}

static char32_t CharAt(const std::string& text, std::size_t at) {
    const auto lead = static_cast<unsigned char>(text[at]);

    if (lead < 0x80) return lead;

    char32_t value = lead & (lead >= 0xF0 ? 0x07 : lead >= 0xE0 ? 0x0F : 0x1F);

    for (std::size_t i = at + 1, end = NextChar(text, at); i < end; ++i) value = value << 6 | (static_cast<unsigned char>(text[i]) & 0x3F);

    return value;
}

// 0 new line, 1 space, 2 letters and digits, 3 punctuation
static int CharClass(char32_t c) {
    if (c == '\n') return 0;
    if (c == ' ') return 1;

    return c >= 128 || std::isalnum(static_cast<int>(c)) || c == '_' ? 2 : 3;
}

void UI::CopyText(const std::string& text) {
    Platform::SetClipboardText(text);
}

sf::FloatRect TextField::inner() const {
    const float padX = m_Ctx.Px(12.f), padY = multiline() ? m_Ctx.Px(10.f) : 0.f;

    return Box(m_Rect.position.x + padX, m_Rect.position.y + padY, m_Rect.size.x - 2.f * padX, m_Rect.size.y - 2.f * padY);
}

float TextField::lineHeight() const {
    return multiline() ? Snap(m_Ctx.Px(20.f)) : m_Rect.size.y;
}

// width added by the character at this offset, the way sf::Text lays it out
float TextField::advance(std::size_t at, char32_t& previous) const {
    const unsigned int size = m_Ctx.FontPx(14.f);
    const char32_t current = CharAt(m_Value, at);

    const float width = m_Ctx.UIFont->getKerning(previous, current, size) + m_Ctx.UIFont->getGlyph(current, size, false).advance;
    previous = current;

    return width;
}

float TextField::measure(std::size_t from, std::size_t to) const {
    float x = 0.f;
    char32_t previous = 0;

    for (std::size_t at = from; at < to; at = NextChar(m_Value, at)) x += advance(at, previous);

    return x;
}

void TextField::layout() const {
    // room for the scroll bar
    const float width = multiline() ? inner().size.x - m_Ctx.Px(8.f) : 0.f;
    const unsigned int size = m_Ctx.FontPx(14.f);

    if (!m_Stale && width == m_LayoutWidth && size == m_LayoutSize) return;

    m_Stale = false;
    m_LayoutWidth = width;
    m_LayoutSize = size;
    m_Lines.clear();

    std::size_t start = 0, wrapAt = 0;
    float x = 0.f;
    char32_t previous = 0;

    for (std::size_t at = 0; multiline() && at < m_Value.size(); at = NextChar(m_Value, at)) {
        if (m_Value[at] == '\n') {
            m_Lines.push_back({start, at, false});
            start = wrapAt = at + 1;
            x = 0.f;
            previous = 0;
            continue;
        }

        x += advance(at, previous);

        if (m_Value[at] == ' ') {
            wrapAt = at + 1;
        } else if (x > width && at > start) {
            // after the last space, or mid word when there is none
            const std::size_t cut = wrapAt > start ? wrapAt : at;

            m_Lines.push_back({start, cut, true});
            start = cut;
            previous = 0;
            x = measure(start, NextChar(m_Value, at));
        }
    }

    m_Lines.push_back({start, m_Value.size(), false});
}

float TextField::scrollRange() const {
    layout();

    return multiline() ? std::max(0.f, static_cast<float>(m_Lines.size()) * lineHeight() - inner().size.y) : 0.f;
}

std::size_t TextField::lineOf(std::size_t offset) const {
    layout();

    std::size_t line = m_Lines.size() - 1;
    while (line > 0 && m_Lines[line].Start > offset) --line;

    return line;
}

std::size_t TextField::lineEnd(std::size_t line) const {
    const Line& shown = m_Lines[line];

    // the very end of a wrapped line is the start of the next
    return shown.Soft && shown.End > shown.Start ? PrevChar(m_Value, shown.End) : shown.End;
}

std::size_t TextField::offsetIn(std::size_t line, float x) const {
    const std::size_t end = lineEnd(line);

    float left = 0.f;
    char32_t previous = 0;

    for (std::size_t at = m_Lines[line].Start; at < end; at = NextChar(m_Value, at)) {
        const float width = advance(at, previous);

        if (x < left + width * 0.5f) return at;
        left += width;
    }

    return end;
}

std::size_t TextField::offsetAt(sf::Vector2f position) const {
    layout();

    const sf::FloatRect area = inner();
    int line = multiline() ? static_cast<int>(std::floor((position.y - area.position.y + m_Scroll.y) / lineHeight())) : 0;
    line = std::clamp(line, 0, static_cast<int>(m_Lines.size()) - 1);

    return offsetIn(static_cast<std::size_t>(line), position.x - area.position.x + m_Scroll.x);
}

std::size_t TextField::wordLeft(std::size_t offset) const {
    while (offset > 0 && m_Value[offset - 1] == ' ') --offset;
    if (offset == 0) return 0;

    offset = PrevChar(m_Value, offset);
    const int kind = CharClass(CharAt(m_Value, offset));

    while (kind > 1 && offset > 0 && CharClass(CharAt(m_Value, PrevChar(m_Value, offset))) == kind) offset = PrevChar(m_Value, offset);

    return offset;
}

std::size_t TextField::wordRight(std::size_t offset) const {
    if (offset >= m_Value.size()) return offset;

    const int kind = CharClass(CharAt(m_Value, offset));

    if (kind == 0) return offset + 1;

    while (offset < m_Value.size() && CharClass(CharAt(m_Value, offset)) == kind) offset = NextChar(m_Value, offset);
    while (offset < m_Value.size() && m_Value[offset] == ' ') ++offset;

    return offset;
}

std::pair<std::size_t, std::size_t> TextField::unitAt(std::size_t offset) const {
    if (m_Clicks < 2) return {offset, offset};

    std::size_t from = offset, to = offset;

    if (m_Clicks == 3) {
        while (from > 0 && m_Value[from - 1] != '\n') --from;
        while (to < m_Value.size() && m_Value[to] != '\n') ++to;

        return {from, to};
    }

    // past the last character of a line, take the word before
    std::size_t probe = offset;
    if ((probe == m_Value.size() || m_Value[probe] == '\n') && probe > 0) probe = PrevChar(m_Value, probe);
    if (probe >= m_Value.size() || m_Value[probe] == '\n') return {offset, offset};

    const int kind = CharClass(CharAt(m_Value, probe));
    from = to = probe;

    while (from > 0 && CharClass(CharAt(m_Value, PrevChar(m_Value, from))) == kind) from = PrevChar(m_Value, from);
    while (to < m_Value.size() && CharClass(CharAt(m_Value, to)) == kind) to = NextChar(m_Value, to);

    return {from, to};
}

std::string TextField::selection() const {
    const auto [from, to] = std::minmax(m_Cursor, m_Anchor);

    return m_Value.substr(from, to - from);
}

void TextField::moveTo(std::size_t offset, bool select) {
    m_Cursor = offset;
    if (!select) m_Anchor = offset;

    m_PreferredX = -1.f;
    m_Typing = false;
    m_Follow = true;
    m_Time = 0.f;
}

void TextField::moveLines(int count, bool select) {
    const std::size_t line = lineOf(m_Cursor);
    const float x = m_PreferredX >= 0.f ? m_PreferredX : measure(m_Lines[line].Start, m_Cursor);
    const int target = static_cast<int>(line) + count;

    if (target < 0) moveTo(0, select);
    else if (target >= static_cast<int>(m_Lines.size())) moveTo(m_Value.size(), select);
    else moveTo(offsetIn(static_cast<std::size_t>(target), x), select);

    m_PreferredX = x;
}

void TextField::extendTo(std::size_t offset) {
    const auto [from, to] = unitAt(offset);
    const bool backwards = offset < m_DragFrom.first;

    const std::size_t anchor = backwards ? m_DragFrom.second : m_DragFrom.first;
    const std::size_t cursor = backwards ? from : std::max(to, m_DragFrom.second);

    if (anchor == m_Anchor && cursor == m_Cursor) return;

    m_Anchor = anchor;
    m_Cursor = cursor;
    m_PreferredX = -1.f;
    m_Follow = true;
    m_Time = 0.f;
}

void TextField::replace(std::size_t from, std::size_t to, const std::string& text, bool typing) {
    if (m_ReadOnly || (from == to && text.empty())) return;

    if (!typing || !m_Typing) {
        m_Undo.push_back({m_Value, m_Cursor, m_Anchor});
        if (m_Undo.size() > 100) m_Undo.erase(m_Undo.begin());
    }

    m_Redo.clear();
    m_Value.replace(from, to - from, text);
    m_Stale = true;

    moveTo(from + text.size(), false);
    // a space closes the word, so undo takes one word at a time
    m_Typing = typing && text != " ";

    if (m_OnChange) m_OnChange();
}

void TextField::insert(const std::string& text, bool typing) {
    const auto [from, to] = std::minmax(m_Cursor, m_Anchor);
    const std::size_t used = m_Value.size() - (to - from);
    const std::size_t room = m_MaxLength > used ? m_MaxLength - used : 0;

    std::string clean;

    for (std::size_t at = 0; at < text.size(); at = NextChar(text, at)) {
        std::string next = text.substr(at, NextChar(text, at) - at);

        if (next == "\r") continue;
        if (next == "\t") next = " ";
        if (next == "\n" && !multiline()) next = " ";

        // one line fields hold names, codes and FENs: plain characters only
        const auto lead = static_cast<unsigned char>(next[0]);
        if ((lead < 32 && next != "\n") || lead == 127 || (lead > 127 && !multiline())) continue;

        if (clean.size() + next.size() > room) break;
        clean += next;
    }

    if (!clean.empty() || (!typing && from != to)) replace(from, to, clean, typing);
}

void TextField::restore(std::vector<State>& from, std::vector<State>& to) {
    if (from.empty()) return;

    to.push_back({m_Value, m_Cursor, m_Anchor});

    State state = std::move(from.back());
    from.pop_back();

    m_Value = std::move(state.Value);
    m_Stale = true;
    moveTo(state.Cursor, false);
    m_Anchor = state.Anchor;

    if (m_OnChange) m_OnChange();
}

void TextField::SetValue(std::string value) {
    // fields that mirror each other set themselves too, the cursor must stay
    if (value == m_Value) return;

    m_Value = std::move(value);
    m_Stale = true;
    m_Undo.clear();
    m_Redo.clear();
    moveTo(m_Value.size(), false);
}

void TextField::follow() {
    const sf::FloatRect area = inner();
    const std::size_t line = lineOf(m_Cursor);
    const float x = measure(m_Lines[line].Start, m_Cursor);

    if (multiline()) {
        const float top = static_cast<float>(line) * lineHeight();

        m_Scroll.x = 0.f;
        m_Scroll.y = std::clamp(m_Scroll.y, top + lineHeight() - area.size.y, top);
        return;
    }

    const float room = area.size.x - m_Ctx.Px(3.f);
    const float longest = std::max(0.f, measure(0, m_Value.size()) - room);

    m_Scroll.x = std::min(std::clamp(m_Scroll.x, std::max(0.f, x - room), x), longest);
}

void TextField::Update(float deltaTime, sf::Vector2f mouse) {
    m_Time += deltaTime;

    if (m_Rect.size.x <= 0.f) return;

    layout();

    if (m_Dragging && !sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) m_Dragging = false;
    if (m_Dragging && mouse != NoMouse) extendTo(offsetAt(mouse));

    if (m_Follow) follow();
    m_Follow = false;

    m_Scroll.y = std::clamp(m_Scroll.y, 0.f, scrollRange());
}

void TextField::Render(const Painter& painter) const {
    if (m_External) return;

    const Palette& pal = m_Ctx.Pal;
    const float radius = m_Ctx.Px(8.f);

    painter.Round(m_Rect, pal.Inset, radius);
    // the focus ring says "type here"
    const bool editing = m_Focused && !m_ReadOnly;

    painter.Ring(m_Rect, editing ? pal.Accent : pal.Border, radius, m_Ctx.Px(editing ? 2.f : 1.f));

    layout();

    const sf::FloatRect area = inner();
    const unsigned int size = m_Ctx.FontPx(14.f);
    const float height = lineHeight();

    {
        const Painter::Clip clip(painter, area);
        if (!clip.Visible()) return;

        const auto [from, to] = std::minmax(m_Cursor, m_Anchor);

        for (std::size_t i = 0; i < m_Lines.size(); ++i) {
            const Line& line = m_Lines[i];
            const float x = area.position.x - m_Scroll.x, y = area.position.y - m_Scroll.y + static_cast<float>(i) * height;

            if (y + height < area.position.y || y > area.position.y + area.size.y) continue;

            if (m_Focused && from != to && from <= line.End && to > line.Start) {
                const float left = measure(line.Start, std::max(from, line.Start));
                float right = measure(line.Start, std::min(to, line.End));
                // shows that the line break is selected too
                if (to > line.End && !line.Soft) right += m_Ctx.Px(5.f);

                sf::Color highlight = pal.Accent;
                highlight.a = 90;

                const float inset = multiline() ? 0.f : height * 0.22f;
                painter.Fill(Box(Snap(x + left), y + inset, Snap(right - left), height - 2.f * inset), highlight);
            }

            if (line.End > line.Start) {
                painter.Text(m_Value.substr(line.Start, line.End - line.Start), Box(x, y, area.size.x, height), size, pal.Text);
            }
        }

        if (m_Value.empty() && (!m_Focused || multiline())) {
            painter.Text(m_Placeholder, Box(area.position.x + m_Ctx.Px(3.f), area.position.y, area.size.x, height), size, pal.TextDim);
        }

        if (m_Focused && !m_ReadOnly && std::fmod(m_Time, 1.f) < 0.6f) {
            const std::size_t line = lineOf(m_Cursor);
            const float x = area.position.x - m_Scroll.x + measure(m_Lines[line].Start, m_Cursor);
            const float y = area.position.y - m_Scroll.y + static_cast<float>(line) * height;
            const float inset = height * (multiline() ? 0.1f : 0.25f);

            painter.Fill(Box(Snap(x), y + inset, std::max(1.f, m_Ctx.Px(1.5f)), height - 2.f * inset), pal.Text);
        }
    }

    if (!multiline()) return;

    // just inside the border
    const float inset = m_Ctx.Px(4.f);
    const sf::FloatRect track = Box(m_Rect.position.x, area.position.y, m_Rect.size.x - inset, area.size.y);

    ScrollThumb(painter, track, static_cast<float>(m_Lines.size()) * height, m_Scroll.y);
}

CursorKind TextField::CursorAt(sf::Vector2f position) const {
    if (!m_Rect.contains(position)) return CursorKind::Arrow;

    return CursorKind::Text;
}

bool TextField::OnPressed(sf::Vector2f position) {
    const bool wasFocused = m_Focused;

    m_Focused = m_Rect.contains(position);
    if (!m_Focused) return false;

    if (!m_ReadOnly && m_Ctx.OnTextFocus) m_Ctx.OnTextFocus(*this);

    const bool shift = wasFocused && (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::LShift) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::RShift));

    // double and triple clicks
    const sf::Vector2f moved = position - m_ClickPosition;
    const bool again = wasFocused && m_ClickClock.getElapsedTime() < sf::milliseconds(400) && std::hypot(moved.x, moved.y) < m_Ctx.Px(6.f);

    m_ClickClock.restart();
    m_ClickPosition = position;
    m_Clicks = again ? m_Clicks % 3 + 1 : 1;

    const std::size_t offset = offsetAt(position);

    m_Dragging = true;
    m_Typing = false;
    m_Time = 0.f;

    if (shift) {
        m_DragFrom = {m_Anchor, m_Anchor};
        extendTo(offset);
    } else {
        m_DragFrom = unitAt(offset);
        m_Anchor = m_DragFrom.first;
        m_Cursor = m_DragFrom.second;
        m_PreferredX = -1.f;
        m_Follow = true;
    }

    return true;
}

bool TextField::OnScroll(sf::Vector2f position, float delta) {
    if (!multiline() || !m_Rect.contains(position)) return false;

    m_Scroll.y = std::clamp(m_Scroll.y - delta * lineHeight() * 3.f, 0.f, scrollRange());

    return true;
}

void TextField::OnText(char32_t unicode) {
    // control codes are handled as keys
    if (!m_Focused || unicode < 32 || (unicode >= 127 && unicode < 160)) return;

    const auto encoded = sf::String(unicode).toUtf8();
    insert(std::string(encoded.begin(), encoded.end()), true);
}

bool TextField::OnKey(sf::Keyboard::Scancode key, bool control, bool shift) {
    if (!m_Focused) return false;

    using Scan = sf::Keyboard::Scancode;

    const auto [from, to] = std::minmax(m_Cursor, m_Anchor);
    const bool selected = from != to;

    layout();

    switch (key) {
    case Scan::Enter:
    case Scan::NumpadEnter:
        if (multiline() && !control) {
            insert("\n");
            return true;
        }

        if (!m_OnSubmit) return false;

        m_OnSubmit();
        return true;

    case Scan::Left:
        if (selected && !shift && !control) moveTo(from, false);
        else moveTo(control ? wordLeft(m_Cursor) : PrevChar(m_Value, m_Cursor), shift);
        return true;

    case Scan::Right:
        if (selected && !shift && !control) moveTo(to, false);
        else moveTo(control ? wordRight(m_Cursor) : NextChar(m_Value, m_Cursor), shift);
        return true;

    case Scan::Up:
        if (multiline()) moveLines(-1, shift);
        else moveTo(0, shift);
        return true;

    case Scan::Down:
        if (multiline()) moveLines(1, shift);
        else moveTo(m_Value.size(), shift);
        return true;

    case Scan::PageUp:
    case Scan::PageDown: {
        if (!multiline()) return false;

        const int page = std::max(1, static_cast<int>(inner().size.y / lineHeight()) - 1);
        moveLines(key == Scan::PageUp ? -page : page, shift);
        return true;
    }

    case Scan::Home:
        moveTo(control ? 0 : m_Lines[lineOf(m_Cursor)].Start, shift);
        return true;

    case Scan::End:
        moveTo(control ? m_Value.size() : lineEnd(lineOf(m_Cursor)), shift);
        return true;

    case Scan::Backspace:
        if (selected) replace(from, to, "");
        else replace(control ? wordLeft(m_Cursor) : PrevChar(m_Value, m_Cursor), m_Cursor, "");
        return true;

    case Scan::Delete:
        if (selected) replace(from, to, "");
        else replace(m_Cursor, control ? wordRight(m_Cursor) : NextChar(m_Value, m_Cursor), "");
        return true;

    default: break;
    }

    if (!control) return false;

    // letter shortcuts follow the keyboard layout
    const sf::Keyboard::Key letter = sf::Keyboard::localize(key);

    if (letter == sf::Keyboard::Key::A) {
        moveTo(0, false);
        moveTo(m_Value.size(), true);
    } else if (letter == sf::Keyboard::Key::C) {
        if (selected) CopyText(selection());
    } else if (letter == sf::Keyboard::Key::X) {
        if (selected) {
            CopyText(selection());
            replace(from, to, "");
        }
    } else if (letter == sf::Keyboard::Key::V) {
        std::string text = Platform::ClipboardText();

        // copied codes and FENs often drag blanks or a line break along
        if (!multiline()) {
            const std::size_t first = text.find_first_not_of(" \t\r\n");
            text = first == std::string::npos ? "" : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
        }

        if (!text.empty()) insert(text);
    } else if (letter == sf::Keyboard::Key::Z && !shift) {
        restore(m_Undo, m_Redo);
    } else if (letter == sf::Keyboard::Key::Y || letter == sf::Keyboard::Key::Z) {
        restore(m_Redo, m_Undo);
    } else {
        return false;
    }

    return true;
}

#pragma region Tiles and scrolling

sf::FloatRect TileGrid::tile(std::size_t index) const {
    const float gap = m_Ctx.Px(8.f);
    const float width = (m_Rect.size.x - gap * static_cast<float>(m_Model.Columns - 1)) / static_cast<float>(m_Model.Columns);
    const float height = m_Ctx.Px(m_Model.TileHeight);

    const std::size_t column = index % static_cast<std::size_t>(m_Model.Columns);
    const std::size_t row = index / static_cast<std::size_t>(m_Model.Columns);

    return Box(
        m_Rect.position.x + static_cast<float>(column) * (width + gap),
        m_Rect.position.y + static_cast<float>(row) * (height + gap), width, height
    );
}

int TileGrid::indexAt(sf::Vector2f position) const {
    if (!m_Rect.contains(position) || m_Model.Count == 0) return -1;

    const float gap = m_Ctx.Px(8.f);
    const float width = (m_Rect.size.x - gap * static_cast<float>(m_Model.Columns - 1)) / static_cast<float>(m_Model.Columns);
    const float height = m_Ctx.Px(m_Model.TileHeight);

    const int column = static_cast<int>(std::floor((position.x - m_Rect.position.x) / (width + gap)));
    const int row = static_cast<int>(std::floor((position.y - m_Rect.position.y) / (height + gap)));

    if (column < 0 || column >= m_Model.Columns || row < 0) return -1;

    const std::size_t index = static_cast<std::size_t>(row) * static_cast<std::size_t>(m_Model.Columns) + static_cast<std::size_t>(column);

    if (index >= m_Model.Count) return -1;

    return tile(index).contains(position) ? static_cast<int>(index) : -1;
}

float TileGrid::PreferredHeight(float) const {
    const std::size_t rows = (m_Model.Count + static_cast<std::size_t>(m_Model.Columns) - 1) / static_cast<std::size_t>(m_Model.Columns);

    if (rows == 0) return 0.f;

    return static_cast<float>(rows) * m_Ctx.Px(m_Model.TileHeight) + static_cast<float>(rows - 1) * m_Ctx.Px(8.f);
}

void TileGrid::Update(float, sf::Vector2f mouse) {
    m_Hover = indexAt(mouse);
}

void TileGrid::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;
    const float pad = m_Ctx.Px(10.f);
    const sf::Vector2f preview(m_Ctx.Px(m_Model.PreviewSize.x), m_Ctx.Px(m_Model.PreviewSize.y));
    const std::size_t selected = m_Model.Selected();
    const unsigned int fontSize = m_Ctx.FontPx(13.f);
    const float textWidth = tile(0).size.x - 3.f * pad - preview.x;

    if (m_FitWidth != textWidth || m_Names.size() != m_Model.Count) {
        m_FitWidth = textWidth;
        m_Names.clear();

        for (std::size_t i = 0; i < m_Model.Count; ++i) m_Names.push_back(m_Ctx.Fit(m_Model.Name(i), fontSize, textWidth, true));
    }

    for (std::size_t i = 0; i < m_Model.Count; ++i) {
        const sf::FloatRect rect = tile(i);

        if (!rect.findIntersection(painter.VisibleRect())) continue;

        painter.Round(rect, m_Hover == static_cast<int>(i) ? pal.RaisedHover : pal.Raised, m_Ctx.Px(8.f));

        if (i == selected) painter.Ring(rect, pal.Accent, m_Ctx.Px(8.f), m_Ctx.Px(2.f));

        m_Model.DrawPreview(
            painter, Box(rect.position.x + pad, Snap(rect.position.y + (rect.size.y - preview.y) * 0.5f), preview.x, preview.y), i
        );

        painter.Text(
            m_Names[i], Box(rect.position.x + 2.f * pad + preview.x, rect.position.y, textWidth, rect.size.y),
            fontSize, i == selected ? pal.Accent : pal.Text, Align::Left, true
        );
    }
}

bool TileGrid::OnPressed(sf::Vector2f position) {
    m_Pressed = indexAt(position);
    return m_Pressed >= 0;
}

void TileGrid::OnReleased(sf::Vector2f position) {
    const int index = indexAt(position);

    if (index >= 0 && index == std::exchange(m_Pressed, -1)) m_Model.Select(static_cast<std::size_t>(index));
}

float ScrollView::maxOffset() const noexcept {
    return std::max(0.f, m_ContentHeight - m_Rect.size.y);
}

void ScrollView::layout() {
    float width = m_Rect.size.x;
    float height = m_Content->PreferredHeight(width);

    if (height > m_Rect.size.y || m_MaxHeight > 0.f) {
        width -= m_Ctx.Px(10.f);
        height = m_Content->PreferredHeight(width);
    }

    m_ContentHeight = height;

    if (m_StickToEnd) {
        m_Target = maxOffset();
        m_StickToEnd = false;
    }

    m_Target = std::clamp(m_Target, 0.f, maxOffset());
    m_Offset = std::clamp(m_Offset, 0.f, maxOffset());

    m_Content->SetRect(Box(m_Rect.position.x, m_Rect.position.y - std::round(m_Offset), width, height));
}

float ScrollView::PreferredHeight(float width) const {
    const float height = m_Content->PreferredHeight(width);

    return m_MaxHeight > 0.f ? std::min(height, m_Ctx.Px(m_MaxHeight)) : height;
}

void ScrollView::SetRect(sf::FloatRect rect) {
    Widget::SetRect(rect);
    layout();
}

void ScrollView::Update(float deltaTime, sf::Vector2f mouse) {
    m_Offset = Utils::ExponentiallyMoveTo(m_Offset, m_Target, 22.f * deltaTime, 0.5f);

    layout();

    m_Content->Update(deltaTime, m_Rect.contains(mouse) ? mouse : NoMouse);
}

void ScrollView::Render(const Painter& painter) const {
    const Painter::Clip clip(painter, m_Rect);
    if (!clip.Visible()) return;

    m_Content->Render(painter);

    ScrollThumb(painter, m_Rect, m_ContentHeight, m_Offset);
}

CursorKind ScrollView::CursorAt(sf::Vector2f position) const {
    return m_Rect.contains(position) ? m_Content->CursorAt(position) : CursorKind::Arrow;
}

bool ScrollView::OnPressed(sf::Vector2f position) {
    return m_Rect.contains(position) && m_Content->OnPressed(position);
}

void ScrollView::OnReleased(sf::Vector2f position) {
    m_Content->OnReleased(position);
}

bool ScrollView::OnScroll(sf::Vector2f position, float delta) {
    if (!m_Rect.contains(position)) return false;
    if (m_Content->OnScroll(position, delta)) return true;

    const float target = std::clamp(m_Target - delta * m_Ctx.Px(56.f), 0.f, maxOffset());

    if (target == m_Target) return false;

    m_Target = target;
    return true;
}

void ScrollView::OnText(char32_t unicode) {
    m_Content->OnText(unicode);
}

bool ScrollView::OnKey(sf::Keyboard::Scancode key, bool control, bool shift) {
    return m_Content->OnKey(key, control, shift);
}

#pragma region Rows, tabs and dialogs

void Header::SetRect(sf::FloatRect rect) {
    Widget::SetRect(rect);

    const float size = m_Ctx.Px(44.f);
    m_Close.SetRect(Box(rect.position.x + rect.size.x - size, rect.position.y + (rect.size.y - size) * 0.5f, size, size));
}

void Header::Render(const Painter& painter) const {
    const float dot = m_Ctx.Px(10.f);
    const float offset = m_Dot ? dot + m_Ctx.Px(12.f) : 0.f;

    if (m_Dot) {
        // slow fade while pending
        const float fade = m_DotPulse ? 0.3f + 0.7f * (0.5f + 0.5f * std::cos(m_Time * 4.f)) : 1.f;

        painter.Round(Box(Snap(m_Rect.position.x), Snap(m_Rect.position.y + (m_Rect.size.y - dot) * 0.5f), dot, dot), Fade(*m_Dot, fade), dot * 0.5f);
    }

    painter.Text(
        m_Title, Box(m_Rect.position.x + offset, m_Rect.position.y, m_Rect.size.x - m_Ctx.Px(56.f) - offset, m_Rect.size.y),
        m_Ctx.FontPx(22.f), m_Ctx.Pal.Text, Align::Left, true
    );

    m_Close.Render(painter);
}

void Countdown::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;

    const float left = std::clamp(m_Left(), 0.f, 1.f);
    const float radius = m_Rect.size.y * 0.5f;

    painter.Round(m_Rect, Fade(pal.Warning, 0.25f), radius);

    if (left > 0.f) painter.Round(Box(m_Rect.position.x, m_Rect.position.y, m_Rect.size.x * left, m_Rect.size.y), pal.Warning, radius);
}

float FormRow::textWidth(float width) const {
    return std::max(m_Ctx.Px(80.f), width - m_Control->PreferredWidth() - m_Ctx.Px(16.f));
}

void FormRow::wrap(float width) const {
    const float text = textWidth(width);

    if (text == m_WrapWidth) return;

    m_WrapWidth = text;
    m_Lines = m_Ctx.Wrap(m_Description, m_Ctx.FontPx(12.5f), text);
}

float FormRow::PreferredHeight(float width) const {
    wrap(width);

    const float lines = static_cast<float>(m_Lines.size());
    const float text = m_Ctx.Px(20.f) + (lines > 0.f ? m_Ctx.Px(2.f) + lines * m_Ctx.Px(17.f) : 0.f);
    const float control = m_Control->PreferredHeight(m_Control->PreferredWidth());

    return std::max(text, control) + 2.f * m_Ctx.Px(12.f);
}

void FormRow::SetRect(sf::FloatRect rect) {
    Widget::SetRect(rect);

    const float width = m_Control->PreferredWidth();
    const float height = m_Control->PreferredHeight(width);

    m_Control->SetRect(Box(rect.position.x + rect.size.x - width, Snap(rect.position.y + (rect.size.y - height) * 0.5f), width, height));
}

void FormRow::Render(const Painter& painter) const {
    wrap(m_Rect.size.x);

    const Palette& pal = m_Ctx.Pal;
    const float lines = static_cast<float>(m_Lines.size());
    const float block = m_Ctx.Px(20.f) + (lines > 0.f ? m_Ctx.Px(2.f) + lines * m_Ctx.Px(17.f) : 0.f);

    float y = Snap(m_Rect.position.y + (m_Rect.size.y - block) * 0.5f);
    const float x = m_Rect.position.x, width = m_WrapWidth;

    painter.Text(m_Title, Box(x, y, width, m_Ctx.Px(20.f)), m_Ctx.FontPx(15.f), pal.Text, Align::Left, true);
    y += m_Ctx.Px(22.f);

    for (const std::string& line : m_Lines) {
        painter.Text(line, Box(x, y, width, m_Ctx.Px(17.f)), m_Ctx.FontPx(12.5f), pal.TextDim);
        y += m_Ctx.Px(17.f);
    }

    painter.Fill(Box(x, Snap(m_Rect.position.y + m_Rect.size.y - 1.f), m_Rect.size.x, 1.f), pal.Border);

    m_Control->Render(painter);
}

bool FormRow::OnPressed(sf::Vector2f position) {
    m_Pressed = m_Control->OnPressed(position);
    return m_Pressed;
}

void FormRow::OnReleased(sf::Vector2f position) {
    if (std::exchange(m_Pressed, false)) m_Control->OnReleased(position);
}

sf::FloatRect SidePicker::cell(int index) const {
    const float side = m_Ctx.Px(44.f);
    return Box(m_Rect.position.x + m_Ctx.Px(4.f) + static_cast<float>(index) * (side + m_Ctx.Px(14.f)), m_Rect.position.y + m_Ctx.Px(4.f), side, side);
}

int SidePicker::indexAt(sf::Vector2f position) const {
    for (int i = 0; i < 3; ++i) {
        if (cell(i).contains(position)) return i;
    }
    return -1;
}

void SidePicker::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;
    const sf::Color white(240, 239, 237), black(20, 20, 20);
    constexpr const char* Names[] = {"White", "Random", "Black"};

    for (int i = 0; i < 3; ++i) {
        const sf::FloatRect rect = cell(i);

        painter.Fill(rect, i == 2 ? black : white);
        if (i == 1) painter.Fill(Box(rect.position.x + rect.size.x * 0.5f, rect.position.y, rect.size.x * 0.5f, rect.size.y), black);

        const bool chosen = i == m_Value;

        painter.Ring(rect, chosen ? pal.Accent : pal.Border, m_Ctx.Px(2.f), m_Ctx.Px(chosen ? 3.f : 1.f));
    }

    const sf::FloatRect last = cell(2);
    painter.Text(Names[m_Value], Box(last.position.x + last.size.x + m_Ctx.Px(16.f), last.position.y, m_Ctx.Px(100.f), last.size.y), m_Ctx.FontPx(14.f), pal.Text, Align::Left);
}

bool SidePicker::OnPressed(sf::Vector2f position) {
    m_Pressed = indexAt(position);
    return m_Pressed >= 0;
}

void SidePicker::OnReleased(sf::Vector2f position) {
    const int index = indexAt(position);
    if (index >= 0 && index == std::exchange(m_Pressed, -1)) m_Value = index;
}

CursorKind SidePicker::CursorAt(sf::Vector2f position) const {
    return indexAt(position) < 0 ? CursorKind::Arrow : CursorKind::Hand;
}

void TabView::AddPage(std::string name, std::unique_ptr<Widget> content, std::optional<UI::Icon> icon) {
    m_Pages.push_back({std::move(name), std::make_unique<ScrollView>(m_Ctx, std::move(content)), icon, std::exchange(m_NextSection, {})});

    if (m_Pages.size() == 1) m_Header.SetTitle(m_Pages[0].Name);
}

void TabView::SetActive(std::size_t index) {
    if (index >= m_Pages.size()) return;

    m_Active = index;
    m_Header.SetTitle(m_Pages[index].Name);
}

sf::FloatRect TabView::tabRect(std::size_t index) const {
    float y = TabsTop;

    for (std::size_t i = 0; i <= index; ++i) {
        if (i) y += TabHeight + TabGap;

        if (i < m_Pages.size() && !m_Pages[i].Section.empty()) y += SectionHeight + (i ? SectionSpacing : 0.f);
    }

    return Box(
        m_Rect.position.x + m_Ctx.Px(16.f), m_Rect.position.y + m_Ctx.Px(y),
        m_Ctx.Px(m_Rail - 32.f), m_Ctx.Px(TabHeight)
    );
}

sf::FloatRect TabView::resetRect() const {
    return Box(
        m_Rect.position.x + m_Ctx.Px(16.f), m_Rect.position.y + m_Rect.size.y - m_Ctx.Px(56.f),
        m_Ctx.Px(m_Rail - 32.f), m_Ctx.Px(40.f)
    );
}

sf::FloatRect TabView::contentRect() const {
    const float left = m_Ctx.Px(m_Rail + 28.f), pad = m_Ctx.Px(20.f);

    return Box(m_Rect.position.x + left, m_Rect.position.y + pad, m_Rect.size.x - left - m_Ctx.Px(28.f), m_Rect.size.y - 2.f * pad);
}

void TabView::SetRect(sf::FloatRect rect) {
    Widget::SetRect(rect);

    const sf::FloatRect content = contentRect();
    const float header = m_Ctx.Px(44.f), gap = m_Ctx.Px(8.f);

    m_Header.SetRect(Box(content.position.x, content.position.y, content.size.x, header));

    if (!m_Pages.empty()) {
        m_Pages[m_Active].View->SetRect(Box(
            content.position.x, content.position.y + header + gap, content.size.x, content.size.y - header - gap
        ));
    }
}

void TabView::Update(float deltaTime, sf::Vector2f mouse) {
    m_Hover = -1;

    for (std::size_t i = 0; i < m_Pages.size(); ++i) {
        if (tabRect(i).contains(mouse)) m_Hover = static_cast<int>(i);
    }

    m_ResetHover = m_OnReset && resetRect().contains(mouse);

    m_Header.Update(deltaTime, mouse);

    if (!m_Pages.empty()) m_Pages[m_Active].View->Update(deltaTime, mouse);
}

void TabView::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;

    const float rail = m_Ctx.Px(m_Rail), radius = m_Ctx.Px(14.f);
    painter.Round(Box(m_Rect.position.x, m_Rect.position.y, rail, m_Rect.size.y), pal.Panel, radius);
    painter.Fill(Box(m_Rect.position.x + radius, m_Rect.position.y, rail - radius, m_Rect.size.y), pal.Panel);

    painter.Text(
        m_Caption, Box(m_Rect.position.x + m_Ctx.Px(28.f), m_Rect.position.y + m_Ctx.Px(20.f), rail, m_Ctx.Px(24.f)),
        m_Ctx.FontPx(11.5f), pal.TextDim, Align::Left, true
    );

    for (std::size_t i = 0; i < m_Pages.size(); ++i) {
        const sf::FloatRect tab = tabRect(i);
        const bool active = i == m_Active;
        const bool hovered = m_Hover == static_cast<int>(i);

        if (!m_Pages[i].Section.empty()) {
            painter.Text(
                m_Pages[i].Section,
                Box(tab.position.x + m_Ctx.Px(4.f), tab.position.y - m_Ctx.Px(SectionHeight), tab.size.x, m_Ctx.Px(SectionHeight - 4.f)),
                m_Ctx.FontPx(11.f), pal.TextDim, Align::Left, true
            );
        }

        if (active || hovered) painter.Round(tab, active ? pal.Raised : Fade(pal.Raised, 0.5f), m_Ctx.Px(8.f));

        if (active) painter.Round(Box(tab.position.x + m_Ctx.Px(5.f), tab.position.y + tab.size.y * 0.25f, m_Ctx.Px(3.f), tab.size.y * 0.5f), pal.Accent, m_Ctx.Px(1.5f));

        float indent = m_Ctx.Px(18.f);

        if (m_Pages[i].Icon) {
            const float icon = m_Ctx.Px(20.f);
            painter.Icon(*m_Pages[i].Icon, Box(Snap(tab.position.x + indent), Snap(tab.position.y + (tab.size.y - icon) * 0.5f), icon, icon), active ? pal.Text : pal.TextDim);
            indent += m_Ctx.Px(30.f);
        }

        painter.Text(
            m_Pages[i].Name, Box(tab.position.x + indent, tab.position.y, tab.size.x - indent, tab.size.y),
            m_Ctx.FontPx(15.f), active ? pal.Text : pal.TextDim, Align::Left, active
        );
    }

    if (m_ActionLabel) {
        const sf::FloatRect action = resetRect();

        painter.Round(action, m_ResetHover ? pal.AccentHover : pal.Accent, m_Ctx.Px(8.f));
        painter.Text(m_ActionLabel(), action, m_Ctx.FontPx(14.f), pal.OnAccent, Align::Center, true);
    } else if (m_OnReset) {
        const sf::FloatRect reset = resetRect();
        const float radius = m_Ctx.Px(8.f);

        painter.Fill(Box(reset.position.x, reset.position.y - m_Ctx.Px(12.f), reset.size.x, 1.f), pal.Border);
        painter.Round(reset, m_ResetHover ? pal.RaisedHover : pal.Raised, radius);

        if (m_ResetHover) painter.Ring(reset, pal.Accent, radius, m_Ctx.Px(2.f));

        painter.Text(
            "Restore defaults", reset, m_Ctx.FontPx(13.5f),
            m_ResetHover ? pal.AccentHover : pal.Accent, Align::Center, true
        );
    }

    m_Header.Render(painter);

    if (!m_Pages.empty()) m_Pages[m_Active].View->Render(painter);
}

CursorKind TabView::CursorAt(sf::Vector2f position) const {
    for (std::size_t i = 0; i < m_Pages.size(); ++i) {
        if (tabRect(i).contains(position)) return CursorKind::Hand;
    }

    if (m_OnReset && resetRect().contains(position)) return CursorKind::Hand;

    if (const CursorKind header = m_Header.CursorAt(position); header != CursorKind::Arrow) return header;

    return m_Pages.empty() ? CursorKind::Arrow : m_Pages[m_Active].View->CursorAt(position);
}

bool TabView::OnPressed(sf::Vector2f position) {
    for (std::size_t i = 0; i < m_Pages.size(); ++i) {
        if (!tabRect(i).contains(position)) continue;

        m_Active = i;
        m_Header.SetTitle(m_Pages[i].Name);
        SetRect(m_Rect);

        return false;
    }

    if (m_OnReset && resetRect().contains(position)) {
        m_OnReset(m_Active);

        return false;
    }

    const bool header = m_Header.OnPressed(position);

    return (!m_Pages.empty() && m_Pages[m_Active].View->OnPressed(position)) || header;
}

void TabView::OnReleased(sf::Vector2f position) {
    m_Header.OnReleased(position);

    if (!m_Pages.empty()) m_Pages[m_Active].View->OnReleased(position);
}

bool TabView::OnScroll(sf::Vector2f position, float delta) {
    return !m_Pages.empty() && m_Pages[m_Active].View->OnScroll(position, delta);
}

void TabView::OnText(char32_t unicode) {
    if (!m_Pages.empty()) m_Pages[m_Active].View->OnText(unicode);
}

bool TabView::OnKey(sf::Keyboard::Scancode key, bool control, bool shift) {
    return !m_Pages.empty() && m_Pages[m_Active].View->OnKey(key, control, shift);
}

void Dialog::layout() {
    const float width = std::min(m_Ctx.Px(m_Width), m_Window.x - m_Ctx.Px(32.f));
    const float padding = m_Ctx.Px(m_Padding);

    float height = m_Height > 0.f ? m_Ctx.Px(m_Height) : m_Root->PreferredHeight(width - 2.f * padding) + 2.f * padding;
    height = std::min(height, m_Window.y - m_Ctx.Px(32.f));

    m_Frame = Box(Snap((m_Window.x - width) * 0.5f), Snap((m_Window.y - height) * 0.5f), width, height);
    m_Root->SetRect(Box(m_Frame.position.x + padding, m_Frame.position.y + padding, width - 2.f * padding, height - 2.f * padding));
}

void Dialog::SetWindow(sf::Vector2f size) {
    m_Window = size;
    layout();
}

void Dialog::Update(float deltaTime, sf::Vector2f mouse) {
    m_Appear = std::min(1.f, m_Appear + deltaTime / 0.12f);

    layout();
    m_Root->Update(deltaTime, mouse);
}

void Dialog::Render(const Painter& painter) const {
    const Palette& pal = m_Ctx.Pal;

    painter.Fill(Box(0.f, 0.f, m_Window.x, m_Window.y), Fade(pal.Scrim, m_Appear));
    painter.Round(m_Frame, pal.Window, m_Ctx.Px(14.f));
    painter.Ring(m_Frame, pal.Border, m_Ctx.Px(14.f), std::max(1.f, m_Ctx.Px(1.f)));

    m_Root->Render(painter);
}

void Dialog::OnPressed(sf::Vector2f position) {
    if (!m_Frame.contains(position)) {
        Close();
        return;
    }

    m_Root->OnPressed(position);
}

void Dialog::OnReleased(sf::Vector2f position) {
    m_Root->OnReleased(position);
}

void Dialog::OnScroll(sf::Vector2f position, float delta) {
    m_Root->OnScroll(position, delta);
}

void Dialog::OnText(char32_t unicode) {
    m_Root->OnText(unicode);
}

void Dialog::OnKey(sf::Keyboard::Scancode key, bool control, bool shift) {
    if (!m_Root->OnKey(key, control, shift) && key == sf::Keyboard::Scancode::Escape) Close();
}

CursorKind Dialog::CursorAt(sf::Vector2f position) const {
    return m_Frame.contains(position) ? m_Root->CursorAt(position) : CursorKind::Arrow;
}
