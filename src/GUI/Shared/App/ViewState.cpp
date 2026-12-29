#include "GUI/Shared/App/GameController.hpp"

#include <algorithm>
#include <cctype>

#include "Helpers.hpp"

using namespace Tables::Match;
using namespace Tables::Panel;

Controls GameController::controls() const {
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

    const bool moved = !m_Game.History().empty();

    Controls out;

    out.Hint = canPlayHere && !thinking && assist;
    out.Thinking = thinking;
    out.BestMove = thinking || (canPlayHere && assist && bestMoveReady && !asked(OfferKind::Takeback));
    out.Inspecting = inspecting;
    out.Inspect = !thinking && (!over || viewing || inspecting);
    out.Draw =
        !over && !inspecting && !viewing && m_Offer.Kind == OfferKind::None &&
        (!net || m_Net.Connected()) && !(m_Mode == GameMode::Engine && thinking);
    // a resignation could cross the answer and leave the two games apart
    out.Resign = !over && !inspecting && !asked(OfferKind::Takeback) && (!net || m_Net.Connected());
    out.Undo = availableUndo() > 0;
    out.Back = moved && m_Game.ViewPly() > 0;
    out.Play = moved;
    out.Playing = m_Playback.has_value();
    out.Forward = viewing;
    out.Rematch = net ? m_Net.Connected() && m_Offer.Kind == OfferKind::None : true;
    // nothing to review without a move
    out.Analyse = moved;

    return out;
}

bool GameController::bannerVisible() const {
    return m_Offer.Kind != OfferKind::None || m_MessageTimer > 0.f || (online() && m_Net.Reconnecting());
}

std::string GameController::bannerText() const {
    if (online() && m_Net.Reconnecting()) {
        return std::string("Connection lost, reconnecting... " + std::to_string(m_Net.ResumeSecondsLeft()) + "s");
    } else {
        const bool mine = m_Offer.By == m_PlayerColor;

        switch (m_Offer.Kind) {
        case OfferKind::Takeback:
            return std::string(mine ? "Takeback request sent" : "Your opponent asks to take back a move");
        case OfferKind::Rematch:
            return std::string(mine ? "Rematch offer sent" : "Your opponent offers a rematch");
        case OfferKind::Draw:
            if (m_Mode == GameMode::Engine) return std::string(std::string(Chess::EngineName) + " is considering the draw...");
            else if (!online()) return std::string(std::string(ColorName(m_Offer.By)) + " offers a draw");
            else return std::string(mine ? "Draw offer sent" : "Your opponent offers a draw");
        case OfferKind::None:
            return std::string(m_Message);
        }
    }

    return m_Message;
}

Panel::PlayerCard::Data GameController::playerInfo(Chess::PieceColor color) const {
    const UI::Palette& pal = m_Ctx.Pal;

    const bool thinking = m_Engine.Thinking();
    const bool over = m_Game.Over();
    const bool net = online();
    // the shown position is where the game ended
    const bool finished = over && !m_Game.Viewing();

    const Chess::Board& counted = review() ? m_Game.ViewBoard() : m_Game.Board();
    const int material[] = {
        counted.GetMaterial(Chess::PieceColor::White), counted.GetMaterial(Chess::PieceColor::Black)
    };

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
}

std::string GameController::greeting(float width) const {
    int hour = 12;
    const std::time_t now = std::time(nullptr);

    if (const std::tm* local = std::localtime(&now)) hour = local->tm_hour;

    // late nights count as evening
    const std::string greeting = hour >= 5 && hour < 12 ? "Good morning" : hour >= 12 && hour < 17 ? "Good afternoon" : "Good evening";

    // nobody to name until the player picks one
    const bool named = !m_Settings.PlayerName.empty() && m_Settings.PlayerName != Settings{}.PlayerName;

    if (!named) {
        return greeting;
    }

    // the label wraps between words, only a single word wider than the panel gets cut
    std::string name = m_Settings.PlayerName;
    if (name.find(' ') == std::string::npos) name = m_Ctx.Fit(name, m_Ctx.FontPx(20.f), width, true);

    return greeting + ", " + name;
}
