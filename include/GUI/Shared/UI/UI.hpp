#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "SFML/Graphics.hpp"

namespace UI {
    enum class Icon : uint8_t {
        Flip, Hint, Bolt, Skip, Inspect, Plus, Menu, Close, Minus, Cpu, Users, Host, Join, Share, First, Prev, Next, Last, Undo, Import, Resume,
        Play = Resume,
        Pause,
        Options,
        Count,
        NewGame = Plus
    };

    struct Palette {
        sf::Color Window{22, 22, 24};
        sf::Color Panel{29, 29, 32};
        sf::Color Inset{16, 16, 18};
        sf::Color Raised{39, 39, 43};
        sf::Color RaisedHover{50, 50, 56};
        sf::Color RaisedActive{63, 63, 70};
        sf::Color Border{50, 50, 56};
        sf::Color Text{244, 244, 245};
        sf::Color TextDim{161, 161, 170};
        sf::Color Danger{244, 160, 144};
        sf::Color Warning{232, 163, 61};
        sf::Color WarningText{246, 196, 112};
        sf::Color WarningBackground{51, 41, 26};
        sf::Color Scrim{0, 0, 0, 170};

        sf::Color StatusConnecting{255, 191, 0};
        sf::Color StatusConnected{16, 185, 129};
        sf::Color StatusError{239, 68, 68};

        sf::Color Accent{129, 182, 76};
        sf::Color AccentHover{150, 196, 100};
        sf::Color OnAccent{22, 22, 24};

        [[nodiscard]]
        static Palette FromAccent(sf::Color accent);
    };

    class TextField;

    struct Context {
        // set where the system provides the typing, called when a field is picked
        std::function<void(TextField&)> OnTextFocus;

        float Scale{1.f};
        Palette Pal;
        const sf::Font* UIFont{nullptr};
        const sf::Font* DisplayFont{nullptr};
        const sf::Texture* Icons{nullptr};

        [[nodiscard]]
        inline float Px(float designUnits) const noexcept {
            return designUnits * Scale;
        }

        [[nodiscard]]
        inline unsigned int FontPx(float designUnits) const noexcept {
            return static_cast<unsigned int>(std::max(1.f, std::round(designUnits * Scale)));
        }

        [[nodiscard]]
        float TextWidth(const std::string& text, unsigned int size, bool bold = false) const;

        // top offset and height of a capital, for vertical centering
        [[nodiscard]]
        std::pair<float, float> CapMetrics(unsigned int size, bool bold) const;

        [[nodiscard]]
        std::vector<std::string> Wrap(const std::string& text, unsigned int size, float maxWidth, bool bold = false) const;

        // shortens text with ".." until it fits
        [[nodiscard]]
        std::string Fit(const std::string& text, unsigned int size, float maxWidth, bool bold = false) const;

        [[nodiscard]]
        sf::Text& CachedText(const std::string& text, unsigned int size, bool bold) const;

        [[nodiscard]]
        float DisplayWidth(const std::string& text, unsigned int size) const;

        [[nodiscard]]
        std::pair<float, float> DisplayCapMetrics(unsigned int size) const;

        [[nodiscard]]
        sf::Text& CachedDisplayText(const std::string& text, unsigned int size) const;

    private:
        struct TextKey {
            std::string Text;
            unsigned int Size;
            bool Bold;
            bool Display;

            bool operator==(const TextKey&) const = default;
        };

        struct TextKeyHash {
            std::size_t operator()(const TextKey& key) const noexcept {
                return std::hash<std::string>{}(key.Text) ^ (static_cast<std::size_t>(key.Size) << 1) ^
                    (key.Bold ? 0x9e3779b9u : 0u) ^ (key.Display ? 0x85ebca6bu : 0u);
            }
        };

        [[nodiscard]]
        float width(const TextKey& key) const;

        [[nodiscard]]
        std::pair<float, float> caps(unsigned int size, bool bold, bool display) const;

        [[nodiscard]]
        sf::Text& cached(const TextKey& key) const;

        mutable std::unordered_map<unsigned int, std::pair<float, float>> m_CapCache;

        mutable std::unordered_map<TextKey, sf::Text, TextKeyHash> m_Texts;
        mutable std::unordered_map<TextKey, float, TextKeyHash> m_Widths;
    };

    // UTF-8 to the clipboard
    void CopyText(const std::string& text);

    enum class Align : uint8_t {
        Left, Center, Right
    };

    class Painter final {
    private:
        mutable sf::FloatRect m_Clip;

        void place(sf::Text& text, sf::FloatRect box, std::pair<float, float> caps, sf::Color color, Align align) const;

    public:
        Painter(sf::RenderTarget& target, const Context& context);

        sf::RenderTarget& Target;
        const Context& Ctx;

        void Fill(sf::FloatRect rect, sf::Color color) const;
        // one square tile of a sheet that holds them in a row
        void Tile(const sf::Texture& sheet, int index, sf::FloatRect box) const;
        void Round(sf::FloatRect rect, sf::Color color, float radius) const;
        void Ring(sf::FloatRect rect, sf::Color color, float radius, float thickness) const;

        void Text(
            const std::string& text, sf::FloatRect box, unsigned int size, sf::Color color,
            Align align = Align::Left, bool bold = false
        ) const;

        void Display(const std::string& text, sf::FloatRect box, unsigned int size, sf::Color color, Align align = Align::Left) const;

        void Icon(UI::Icon icon, sf::FloatRect box, sf::Color color) const;

        [[nodiscard]]
        inline const sf::FloatRect& VisibleRect() const noexcept {
            return m_Clip;
        }

        class Clip final {
        private:
            const Painter& m_Painter;
            sf::View m_PreviousView;
            sf::FloatRect m_PreviousClip;
            bool m_Visible;

        public:
            Clip(const Painter& painter, sf::FloatRect rect);
            ~Clip();

            Clip(const Clip&) = delete;
            Clip& operator=(const Clip&) = delete;

            [[nodiscard]]
            inline bool Visible() const noexcept {
                return m_Visible;
            }
        };
    };

    constexpr inline const sf::Vector2f NoMouse{-1e6f, -1e6f};

    enum class CursorKind : uint8_t {
        Arrow, Hand, Text, NotAllowed, Grab, Grabbing
    };

    class Widget {
    protected:
        const Context& m_Ctx;
        sf::FloatRect m_Rect;
        std::function<bool()> m_ShowIf;

    public:
        explicit Widget(const Context& context) : m_Ctx(context) {}
        virtual ~Widget() = default;

        Widget(const Widget&) = delete;
        Widget& operator=(const Widget&) = delete;

        [[nodiscard]]
        virtual float PreferredHeight(float width) const = 0;

        // 0 = shares the remaining width
        [[nodiscard]]
        virtual float PreferredWidth() const {
            return 0.f;
        }

        virtual void SetRect(sf::FloatRect rect) {
            m_Rect = rect;
        }

        virtual void Update(float, sf::Vector2f) {}
        virtual void Render(const Painter& painter) const = 0;

        virtual bool OnPressed(sf::Vector2f) {
            return false;
        }
        virtual void OnReleased(sf::Vector2f) {}

        virtual bool OnScroll(sf::Vector2f, float) {
            return false;
        }

        virtual void OnText(char32_t) {}
        virtual bool OnKey(sf::Keyboard::Scancode, bool, bool) {
            return false;
        }

        [[nodiscard]]
        virtual CursorKind CursorAt(sf::Vector2f) const {
            return CursorKind::Arrow;
        }

        inline Widget& ShowIf(std::function<bool()> predicate) {
            m_ShowIf = std::move(predicate);
            return *this;
        }

        [[nodiscard]]
        inline bool Visible() const {
            return !m_ShowIf || m_ShowIf();
        }

        [[nodiscard]]
        inline const sf::FloatRect& Rect() const noexcept {
            return m_Rect;
        }
    };

    class Container : public Widget {
    protected:
        struct Child {
            std::unique_ptr<Widget> Item;
            bool Flex;
        };

        std::vector<Child> m_Children;
        Widget* m_Captured{nullptr};

    public:
        using Widget::Widget;

        template <class T, class... Args>
        T& Add(Args&&... args) {
            std::unique_ptr<T> item = std::make_unique<T>(m_Ctx, std::forward<Args>(args)...);
            T& added = *item;
            m_Children.push_back({std::move(item), false});
            return added;
        }

        template <class T, class... Args>
        T& AddFlex(Args&&... args) {
            T& item = Add<T>(std::forward<Args>(args)...);
            m_Children.back().Flex = true;
            return item;
        }

        inline Widget& Adopt(std::unique_ptr<Widget> widget) {
            m_Children.push_back({std::move(widget), false});
            return *m_Children.back().Item;
        }

        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        bool OnScroll(sf::Vector2f position, float delta) override;
        void OnText(char32_t unicode) override;
        bool OnKey(sf::Keyboard::Scancode key, bool control, bool shift) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    class Column final : public Container {
    private:
        float m_Gap, m_PadX, m_PadY;
        std::optional<sf::Color> m_Fill, m_Border;
        float m_Radius{0.f};

    public:
        Column(const Context& context, float gap = 0.f, float padX = 0.f, float padY = 0.f) :
            Container(context), m_Gap(gap), m_PadX(padX), m_PadY(padY) {}

        inline Column& Background(sf::Color fill, std::optional<sf::Color> border, float radius) {
            m_Fill = fill;
            m_Border = border;
            m_Radius = radius;
            return *this;
        }

        float PreferredHeight(float width) const override;
        void SetRect(sf::FloatRect rect) override;
        void Render(const Painter& painter) const override;
    };

    class Row final : public Container {
    private:
        float m_Gap;

    public:
        Row(const Context& context, float gap = 0.f) : Container(context), m_Gap(gap) {}

        float PreferredHeight(float width) const override;
        float PreferredWidth() const override;
        void SetRect(sf::FloatRect rect) override;
    };

    class Grid final : public Container {
    private:
        int m_Columns;
        float m_Gap;

    public:
        Grid(const Context& context, int columns, float gap = 0.f) :
            Container(context), m_Columns(columns), m_Gap(gap) {}

        float PreferredHeight(float width) const override;
        void SetRect(sf::FloatRect rect) override;
    };

    class Spacer final : public Widget {
    private:
        float m_Height;

    public:
        Spacer(const Context& context, float height = 0.f) : Widget(context), m_Height(height) {}

        float PreferredHeight(float) const override {
            return m_Ctx.Px(m_Height);
        }
        void Render(const Painter&) const override {}
    };

    enum class Tone : uint8_t {
        Normal, Dim, Danger, Warning
    };

    class Label final : public Widget {
    private:
        std::string m_Text;
        float m_Size;
        Tone m_Tone;
        bool m_Bold;
        bool m_Display{false};
        bool m_Middle{false};

        mutable float m_WrapWidth{-1.f};
        mutable std::vector<std::string> m_Lines;

        void wrap(float width) const;

    public:
        Label(const Context& context, std::string text, float size = 13.f, Tone tone = Tone::Dim, bool bold = false) :
            Widget(context), m_Text(std::move(text)), m_Size(size), m_Tone(tone), m_Bold(bold) {}

        inline Label& Display() noexcept {
            m_Display = true; return *this;
        }

        inline Label& Middle() noexcept {
            m_Middle = true; return *this;
        }

        void SetText(std::string text);
        void SetTone(Tone tone) noexcept {
            m_Tone = tone;
        }

        float PreferredHeight(float width) const override;
        void Render(const Painter& painter) const override;
    };

    enum class ButtonKind : uint8_t {
        Standard, Primary, Danger,
        Tool, // icon above a small label
        IconOnly,
        Small,
        Card, // icon beside a title and a note
    };

    class Button final : public Widget {
    private:
        std::string m_Label;
        std::string m_Note;
        ButtonKind m_Kind;
        std::optional<UI::Icon> m_Icon;
        std::function<void()> m_OnClick;
        float m_Width{0.f};
        bool m_Enabled{true};
        bool m_Active{false};
        bool m_Hovered{false};
        bool m_Pressed{false};

    public:
        Button(
            const Context& context, std::string label, ButtonKind kind = ButtonKind::Standard,
            std::optional<UI::Icon> icon = std::nullopt, std::function<void()> onClick = {}
        ) : Widget(context), m_Label(std::move(label)), m_Kind(kind), m_Icon(icon), m_OnClick(std::move(onClick)) {}

        inline Button& Width(float designUnits) noexcept {
            m_Width = designUnits; return *this;
        }
        inline Button& Note(std::string note) {
            m_Note = std::move(note); return *this;
        }
        inline void SetLabel(std::string label) {
            m_Label = std::move(label);
        }
        inline void SetIcon(UI::Icon icon) noexcept {
            m_Icon = icon;
        }
        inline void SetEnabled(bool enabled) noexcept {
            m_Enabled = enabled;
        }
        inline void SetActive(bool active) noexcept {
            m_Active = active;
        }
        [[nodiscard]]
        inline bool Hovered() const noexcept {
            return m_Hovered;
        }
        inline void SetOnClick(std::function<void()> onClick) {
            m_OnClick = std::move(onClick);
        }

        float PreferredHeight(float) const override;
        float PreferredWidth() const override;
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    class Toggle final : public Widget {
    private:
        bool& m_Value;
        std::function<void()> m_OnChange;
        float m_Slide;
        bool m_Hovered{false};
        bool m_Pressed{false};

    public:
        Toggle(const Context& context, bool& value, std::function<void()> onChange = {}) :
            Widget(context), m_Value(value), m_OnChange(std::move(onChange)), m_Slide(value ? 1.f : 0.f) {}

        float PreferredHeight(float) const override {
            return m_Ctx.Px(44.f);
        }
        float PreferredWidth() const override {
            return m_Ctx.Px(44.f);
        }
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        CursorKind CursorAt(sf::Vector2f position) const override {
            return m_Rect.contains(position) ? CursorKind::Hand : CursorKind::Arrow;
        }
    };

    class Stepper final : public Widget {
    private:
        std::function<std::string()> m_Text;
        std::function<void(bool up)> m_Step;
        std::function<bool(bool up)> m_CanStep;

        // -1 minus, +1 plus, 0 neither
        int m_Held{0};
        int m_Hover{0};
        float m_RepeatTimer{0.f};

        [[nodiscard]]
        sf::FloatRect buttonRect(bool up) const;

        void step(bool up);

    public:
        Stepper(
            const Context& context, std::function<std::string()> text,
            std::function<void(bool)> step, std::function<bool(bool)> canStep
        ) : Widget(context), m_Text(std::move(text)), m_Step(std::move(step)), m_CanStep(std::move(canStep)) {}

        float PreferredHeight(float) const override {
            return m_Ctx.Px(44.f);
        }
        float PreferredWidth() const override {
            return m_Ctx.Px(176.f);
        }
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    using StepFunction = std::function<int(int value, bool up)>;

    [[nodiscard]]
    std::unique_ptr<Stepper> MakeIntStepper(
        const Context& context, int& value, int min, int max,
        StepFunction next, std::function<std::string(int)> format, std::function<void()> onChange
    );

    struct Choice {
        std::string Title;
        std::string Note;
        std::optional<UI::Icon> Icon;
        bool Enabled{true};
    };

    class ChoiceBar final : public Widget {
    private:
        std::vector<Choice> m_Choices;
        std::function<int()> m_Get;
        std::function<void(int)> m_Set;
        float m_Width;
        bool m_Cards;
        int m_Hover{-1};
        int m_Pressed{-1};

        [[nodiscard]]
        sf::FloatRect cell(std::size_t index) const;

        [[nodiscard]]
        int indexAt(sf::Vector2f position) const;

    public:
        ChoiceBar(
            const Context& context, std::vector<Choice> choices,
            std::function<int()> get, std::function<void(int)> set, float width = 0.f
        );

        float PreferredHeight(float) const override {
            return m_Ctx.Px(m_Cards ? 84.f : 44.f);
        }
        float PreferredWidth() const override {
            return m_Ctx.Px(m_Width);
        }
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    // one line, or a wrapping editor after Multiline()
    class TextField final : public Widget {
    private:
        // byte offsets of one shown line, the text is UTF-8
        struct Line {
            std::size_t Start, End;
            bool Soft; // wrapped, not ended by a new line
        };

        struct State {
            std::string Value;
            std::size_t Cursor, Anchor;
        };

        std::string m_Value;
        bool m_External{false};
        std::string m_Placeholder;
        std::function<void()> m_OnChange;
        std::function<void()> m_OnSubmit;
        bool m_Focused{false};
        float m_Time{0.f};
        float m_Width{0.f};
        float m_Height{0.f}; // above 0 = multiline
        std::size_t m_MaxLength{120};
        bool m_ReadOnly{false}; // select and copy only

        // the selection runs between the two
        std::size_t m_Cursor{0};
        std::size_t m_Anchor{0};
        float m_PreferredX{-1.f}; // column kept while moving up and down

        sf::Vector2f m_Scroll;
        bool m_Follow{true}; // bring the cursor back into view

        bool m_Dragging{false};
        int m_Clicks{0}; // 1 characters, 2 words, 3 lines
        std::pair<std::size_t, std::size_t> m_DragFrom;
        sf::Clock m_ClickClock;
        sf::Vector2f m_ClickPosition;

        std::vector<State> m_Undo, m_Redo;
        bool m_Typing{false}; // typed letters undo together

        mutable std::vector<Line> m_Lines;
        mutable float m_LayoutWidth{-1.f};
        mutable unsigned int m_LayoutSize{0};
        mutable bool m_Stale{true};

        [[nodiscard]]
        inline bool multiline() const noexcept {
            return m_Height > 0.f;
        }

        [[nodiscard]]
        sf::FloatRect inner() const;
        [[nodiscard]]
        float lineHeight() const;
        [[nodiscard]]
        float advance(std::size_t at, char32_t& previous) const;
        [[nodiscard]]
        float measure(std::size_t from, std::size_t to) const;
        void layout() const;
        [[nodiscard]]
        float scrollRange() const;
        [[nodiscard]]
        std::size_t lineOf(std::size_t offset) const;
        [[nodiscard]]
        std::size_t lineEnd(std::size_t line) const;
        [[nodiscard]]
        std::size_t offsetIn(std::size_t line, float x) const;
        [[nodiscard]]
        std::size_t offsetAt(sf::Vector2f position) const;
        [[nodiscard]]
        std::size_t wordLeft(std::size_t offset) const;
        [[nodiscard]]
        std::size_t wordRight(std::size_t offset) const;
        // the character, word or line around an offset
        [[nodiscard]]
        std::pair<std::size_t, std::size_t> unitAt(std::size_t offset) const;
        [[nodiscard]]
        std::string selection() const;

        void moveTo(std::size_t offset, bool select);
        void moveLines(int count, bool select);
        void extendTo(std::size_t offset);
        // swaps a range for new text, every edit goes through here
        void replace(std::size_t from, std::size_t to, const std::string& text, bool typing = false);
        void insert(const std::string& text, bool typing = false);
        void restore(std::vector<State>& from, std::vector<State>& to);
        void follow();

    public:
        TextField(const Context& context, std::string placeholder, std::function<void()> onChange = {}) :
            Widget(context), m_Placeholder(std::move(placeholder)), m_OnChange(std::move(onChange)) {}

        [[nodiscard]]
        inline const std::string& Value() const noexcept {
            return m_Value;
        }
        void Focus() noexcept {
            m_Focused = true;
        }
        void SetValue(std::string value);
        void SetOnChange(std::function<void()> onChange) {
            m_OnChange = std::move(onChange);
        }
        void SetOnSubmit(std::function<void()> onSubmit) {
            m_OnSubmit = std::move(onSubmit);
        }

        // as if typed, so whoever watches the field hears of it
        void Type(std::string value) {
            if (value == m_Value) return;

            SetValue(std::move(value));
            if (m_OnChange) m_OnChange();
        }
        // while the system's own box stands in for this one, nothing is drawn here
        void SetExternal(bool external) noexcept {
            m_External = external;
        }
        [[nodiscard]]
        const std::string& Placeholder() const noexcept {
            return m_Placeholder;
        }

        [[nodiscard]]
        bool IsMultiline() const noexcept {
            return m_Height > 0.f;
        }
        [[nodiscard]]
        std::size_t Limit() const noexcept {
            return m_MaxLength;
        }

        TextField& Width(float designUnits) noexcept {
            m_Width = designUnits; return *this;
        }
        TextField& MaxLength(std::size_t length) noexcept {
            m_MaxLength = length; return *this;
        }
        // shows this text, which can be selected and copied but not changed
        TextField& ReadOnly(std::string value) {
            SetValue(std::move(value));
            m_Cursor = m_Anchor = 0; // starts at the top
            m_ReadOnly = true;
            return *this;
        }
        // Enter makes a new line, Ctrl+Enter submits
        TextField& Multiline(float designHeight) noexcept {
            m_Height = designHeight; return *this;
        }

        float PreferredWidth() const override {
            return m_Ctx.Px(m_Width);
        }
        float PreferredHeight(float) const override {
            return m_Ctx.Px(multiline() ? m_Height : 44.f);
        }
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f) override {
            m_Dragging = false;
        }
        bool OnScroll(sf::Vector2f position, float delta) override;
        void OnText(char32_t unicode) override;
        bool OnKey(sf::Keyboard::Scancode key, bool control, bool shift) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    class TileGrid final : public Widget {
    public:
        struct Model {
            std::size_t Count;
            int Columns;
            float TileHeight;
            sf::Vector2f PreviewSize;
            std::function<std::string(std::size_t)> Name;
            std::function<void(const Painter&, sf::FloatRect, std::size_t)> DrawPreview;
            std::function<std::size_t()> Selected;
            std::function<void(std::size_t)> Select;
        };

    private:
        Model m_Model;
        int m_Hover{-1};
        int m_Pressed{-1};

        mutable float m_FitWidth{-1.f};
        mutable std::vector<std::string> m_Names;

        [[nodiscard]]
        sf::FloatRect tile(std::size_t index) const;

        [[nodiscard]]
        int indexAt(sf::Vector2f position) const;

    public:
        TileGrid(const Context& context, Model model) : Widget(context), m_Model(std::move(model)) {}

        float PreferredHeight(float width) const override;
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        CursorKind CursorAt(sf::Vector2f position) const override {
            return indexAt(position) >= 0 ? CursorKind::Hand : CursorKind::Arrow;
        }
    };

    class ScrollView final : public Widget {
    private:
        std::unique_ptr<Widget> m_Content;
        float m_MaxHeight; // 0 = no limit
        float m_Offset{0.f};
        float m_Target{0.f};
        float m_ContentHeight{0.f};
        bool m_StickToEnd{false};

        [[nodiscard]]
        float maxOffset() const noexcept;

        void layout();

    public:
        ScrollView(const Context& context, std::unique_ptr<Widget> content, float maxHeight = 0.f) :
            Widget(context), m_Content(std::move(content)), m_MaxHeight(maxHeight) {}

        void ScrollToEnd() noexcept {
            m_StickToEnd = true;
        }

        // scrolls just enough to show this part of the content
        void Reveal(float top, float bottom) noexcept {
            if (top < m_Target) m_Target = top;
            else if (bottom > m_Target + m_Rect.size.y) m_Target = bottom - m_Rect.size.y;
        }

        float PreferredHeight(float width) const override;
        void SetRect(sf::FloatRect rect) override;
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        bool OnScroll(sf::Vector2f position, float delta) override;
        void OnText(char32_t unicode) override;
        bool OnKey(sf::Keyboard::Scancode key, bool control, bool shift) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    class Countdown final : public Widget {
    private:
        std::function<float()> m_Left;

    public:
        Countdown(const Context& context, std::function<float()> left) : Widget(context), m_Left(std::move(left)) {}

        float PreferredHeight(float) const override {
            return m_Ctx.Px(4.f);
        }
        void Render(const Painter& painter) const override;
    };

    class Header final : public Widget {
    private:
        std::string m_Title;
        Button m_Close;
        std::optional<sf::Color> m_Dot;
        bool m_DotPulse{false};
        float m_Time{0.f};

    public:
        Header(const Context& context, std::string title, std::function<void()> onClose) :
            Widget(context), m_Title(std::move(title)),
            m_Close(context, "", ButtonKind::IconOnly, UI::Icon::Close, std::move(onClose)) {}

        void SetTitle(std::string title) {
            m_Title = std::move(title);
        }

        void SetDot(std::optional<sf::Color> color, bool pulse = false) noexcept {
            m_Dot = color;
            m_DotPulse = pulse;
        }

        float PreferredHeight(float) const override {
            return m_Ctx.Px(44.f);
        }
        void SetRect(sf::FloatRect rect) override;
        void Update(float deltaTime, sf::Vector2f mouse) override {
            m_Time += deltaTime;
            m_Close.Update(deltaTime, mouse);
        }
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override {
            return m_Close.OnPressed(position);
        }
        void OnReleased(sf::Vector2f position) override {
            m_Close.OnReleased(position);
        }
        CursorKind CursorAt(sf::Vector2f position) const override {
            return m_Close.CursorAt(position);
        }
    };

    class FormRow final : public Widget {
    private:
        std::string m_Title;
        std::string m_Description;
        std::unique_ptr<Widget> m_Control;
        bool m_Pressed{false};

        mutable float m_WrapWidth{-1.f};
        mutable std::vector<std::string> m_Lines;

        [[nodiscard]]
        float textWidth(float width) const;

        void wrap(float width) const;

    public:
        FormRow(const Context& context, std::string title, std::string description, std::unique_ptr<Widget> control) :
            Widget(context), m_Title(std::move(title)), m_Description(std::move(description)), m_Control(std::move(control)) {}

        float PreferredHeight(float width) const override;
        void SetRect(sf::FloatRect rect) override;
        void Update(float deltaTime, sf::Vector2f mouse) override {
            m_Control->Update(deltaTime, mouse);
        }
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        bool OnScroll(sf::Vector2f, float) override {
            return false;
        }
        void OnText(char32_t unicode) override {
            m_Control->OnText(unicode);
        }
        bool OnKey(sf::Keyboard::Scancode key, bool control, bool shift) override {
            return m_Control->OnKey(key, control, shift);
        }
        CursorKind CursorAt(sf::Vector2f position) const override {
            return m_Control->CursorAt(position);
        }
    };

    // white, random or black, as three small squares
    class SidePicker final : public Widget {
    private:
        int& m_Value;
        int m_Pressed{-1};

        [[nodiscard]]
        sf::FloatRect cell(int index) const;

        [[nodiscard]]
        int indexAt(sf::Vector2f position) const;

    public:
        SidePicker(const Context& context, int& value) : Widget(context), m_Value(value) {}

        float PreferredHeight(float) const override {
            return m_Ctx.Px(52.f);
        }
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    class TabView final : public Widget {
    private:
        struct Page {
            std::string Name;
            std::unique_ptr<ScrollView> View;
            std::optional<UI::Icon> Icon;
            std::string Section; // heading above this tab, empty = none
        };

        std::vector<Page> m_Pages;
        std::string m_NextSection;
        std::string m_Caption{"MENU"};
        float m_Rail{168.f};
        Header m_Header;
        std::function<void(std::size_t)> m_OnReset;
        std::function<std::string()> m_ActionLabel; // set when the bottom button is the main action
        std::size_t m_Active{0};
        int m_Hover{-1};
        bool m_ResetHover{false};

        [[nodiscard]]
        sf::FloatRect tabRect(std::size_t index) const;

        [[nodiscard]]
        sf::FloatRect resetRect() const;

        [[nodiscard]]
        sf::FloatRect contentRect() const;

    public:
        TabView(const Context& context, std::function<void()> onClose) :
            Widget(context), m_Header(context, "", std::move(onClose)) {}

        void AddPage(std::string name, std::unique_ptr<Widget> content, std::optional<UI::Icon> icon = std::nullopt);

        inline void SetSidebar(std::string caption, float width) {
            m_Caption = std::move(caption);
            m_Rail = width;
        }
        void SetActive(std::size_t index);

        // the next page added starts a new group
        inline void AddSection(std::string name) {
            m_NextSection = std::move(name);
        }

        [[nodiscard]]
        inline std::size_t Active() const noexcept {
            return m_Active;
        }

        // one main button shared by all pages
        inline void SetAction(std::function<std::string()> label, std::function<void(std::size_t)> onClick) {
            m_ActionLabel = std::move(label);
            m_OnReset = std::move(onClick);
        }

        inline void SetOnReset(std::function<void(std::size_t)> onReset) {
            m_OnReset = std::move(onReset);
        }

        float PreferredHeight(float) const override {
            return 0.f;
        }
        void SetRect(sf::FloatRect rect) override;
        void Update(float deltaTime, sf::Vector2f mouse) override;
        void Render(const Painter& painter) const override;
        bool OnPressed(sf::Vector2f position) override;
        void OnReleased(sf::Vector2f position) override;
        bool OnScroll(sf::Vector2f position, float delta) override;
        void OnText(char32_t unicode) override;
        bool OnKey(sf::Keyboard::Scancode key, bool control, bool shift) override;
        CursorKind CursorAt(sf::Vector2f position) const override;
    };

    class Dialog final {
    private:
        const Context& m_Ctx;
        std::unique_ptr<Widget> m_Root;
        float m_Width, m_Height, m_Padding; // design units, height 0 = fits content
        sf::Vector2f m_Window;
        sf::FloatRect m_Frame;
        float m_Appear{0.f};
        bool m_Closed{false};

        void layout();

    public:
        Dialog(const Context& context, std::unique_ptr<Widget> root, float width, float height = 0.f, float padding = 24.f) :
            m_Ctx(context), m_Root(std::move(root)), m_Width(width), m_Height(height), m_Padding(padding) {}

        void SetWindow(sf::Vector2f size);
        void Update(float deltaTime, sf::Vector2f mouse);
        void Render(const Painter& painter) const;

        void OnPressed(sf::Vector2f position);
        void OnReleased(sf::Vector2f position);
        void OnScroll(sf::Vector2f position, float delta);
        void OnText(char32_t unicode);
        void OnKey(sf::Keyboard::Scancode key, bool control, bool shift);

        [[nodiscard]]
        CursorKind CursorAt(sf::Vector2f position) const;

        inline void Close() noexcept {
            m_Closed = true;
        }

        [[nodiscard]]
        inline bool Closed() const noexcept {
            return m_Closed;
        }
    };
}
