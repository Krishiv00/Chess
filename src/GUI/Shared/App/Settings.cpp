#include <algorithm>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <type_traits>
#include <unordered_map>

#include "GUI/Shared/App/Settings.hpp"
#include "GUI/Shared/Platform.hpp"
#include "GUI/Shared/Tables.hpp"

namespace Limits = Tables::Limits;

// Self is const when saving, so load and save share one field list
template <class Self, class Visitor>
static void VisitProfile(Self& self, const std::string& prefix, Visitor&& visit) {
    visit(prefix + "LimitByDepth", self.LimitByDepth);
    visit(prefix + "ThinkTimeMs", self.ThinkTimeMs);
    visit(prefix + "SearchDepth", self.SearchDepth);
    visit(prefix + "OwnBook", self.OwnBook);
    visit(prefix + "HashMB", self.HashMB);
}

template <class Self, class Visitor>
static void VisitFields(Self& self, Visitor&& visit) {
    visit("ActiveProfile", self.ActiveProfile);
    visit("CatchAll", self.CatchAll);
    visit("Ponder", self.Ponder);
    visit("PonderFactor", self.PonderFactor);
    visit("Threads", self.Threads);
    visit("Theme", self.Theme);
    visit("PieceSet", self.PieceSet);
    visit("ShowEvalBar", self.ShowEvalBar);
    visit("EvalDepth", self.EvalDepth);
    visit("ShowMoveList", self.ShowMoveList);
    visit("ShowCoordinates", self.ShowCoordinates);
    visit("ShowOpening", self.ShowOpening);
    visit("SmoothAnimations", self.SmoothAnimations);
    visit("Minutes", self.Minutes);
    visit("SoundEnabled", self.SoundEnabled);
    visit("Volume", self.Volume);
    visit("PlayerName", self.PlayerName);
    visit("WindowWidth", self.WindowWidth);
    visit("WindowHeight", self.WindowHeight);
    visit("WindowMaximized", self.WindowMaximized);
}

static std::string ProfilePrefix(std::size_t index) {
    return "Profile" + std::to_string(index + 1) + ".";
}

template <class T>
static void FromText(const std::string& text, T& value) {
    if constexpr (std::is_same_v<T, std::string>) {
        value = text;
    } else if constexpr (std::is_same_v<T, bool>) {
        value = text == "true";
    } else {
        std::conditional_t<std::is_enum_v<T>, int, T> parsed{};
        const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), parsed);

        if (error == std::errc() && end == text.data() + text.size()) value = static_cast<T>(parsed);
    }
}

template <class T>
static std::string ToText(const T& value) {
    if constexpr (std::is_same_v<T, std::string>) return value;
    else if constexpr (std::is_same_v<T, bool>) return value ? "true" : "false";
    else if constexpr (std::is_enum_v<T>) return std::to_string(static_cast<int>(value));
    else return std::to_string(value);
}

static std::unordered_map<std::string, std::string> ReadEntries(const std::filesystem::path& path) {
    std::ifstream file(path);

    std::unordered_map<std::string, std::string> entries;

    for (std::string line; std::getline(file, line);) {
        if (!line.empty() && line.back() == '\r') line.pop_back();

        const std::size_t split = line.find('=');

        if (split != std::string::npos) entries[line.substr(0, split)] = line.substr(split + 1);
    }

    return entries;
}

template <class Self, class Visitor>
static void VisitSave(Self& self, Visitor&& visit) {
    visit("Mode", self.Mode);
    visit("StartFen", self.StartFen);
    visit("Moves", self.Moves);
    visit("PlayAsBlack", self.PlayAsBlack);
    visit("RandomSide", self.RandomSide);
    visit("Minutes", self.Minutes);
    visit("WhiteMs", self.WhiteMs);
    visit("BlackMs", self.BlackMs);
    visit("StartedAt", self.StartedAt);
    visit("SavedAt", self.SavedAt);
    visit("Code", self.Code);
    visit("Token", self.Token);
    visit("Owner", self.Owner);
    visit("PeerName", self.PeerName);
    visit("Host", self.Host);
    visit("HostBlack", self.HostBlack);
    visit("RandomHostSide", self.RandomHostSide);
    visit("EvalBar", self.EvalBar);
    visit("Assist", self.Assist);
    visit("UndoCount", self.UndoCount);
    visit("UndoTo", self.UndoTo);
}

Settings::Settings() {
    if (!Platform::LowPower()) return;

    // no thinking on the opponent's time, and much smaller tables. one thread either way
    Ponder = false;
    Profiles[0].HashMB = 32;
    Profiles[1].HashMB = 32;
    Profiles[2].HashMB = 128;
}

void Settings::Load(const std::filesystem::path& path) {
    const std::unordered_map<std::string, std::string> entries = ReadEntries(path);

    const auto read = [&entries](const std::string& key, auto& field) {
        const auto it = entries.find(key);
        if (it != entries.end()) FromText(it->second, field);
        };

    VisitFields(*this, read);

    for (std::size_t i = 0; i < ProfileCount; ++i) {
        VisitProfile(Profiles[i], ProfilePrefix(i), read);
    }

    clamp();
}

void Settings::Save(const std::filesystem::path& path) const {
    std::ofstream file(path, std::ios::trunc);

    if (!file) return;

    const auto write = [&file](const std::string& key, const auto& field) {
        file << key << '=' << ToText(field) << '\n';
        };

    VisitFields(*this, write);

    for (std::size_t i = 0; i < ProfileCount; ++i) {
        VisitProfile(Profiles[i], ProfilePrefix(i), write);
    }
}

// clamps and rounds down to a whole step
static constexpr inline int ClampTime(int value, int min, int max, int stepSize = 1) {
    value = std::clamp(value, min, max);
    return std::max(value - value % stepSize, min);
}

void Settings::clamp() {
    for (EngineProfile& profile : Profiles) {
        profile.ThinkTimeMs = ClampTime(
            profile.ThinkTimeMs, Limits::ThinkTimeMin, Limits::ThinkTimeMax, Limits::ThinkTimeStep
        );

        profile.SearchDepth = std::clamp(profile.SearchDepth, Limits::DepthMin, Limits::DepthMax);
        profile.HashMB = std::clamp(profile.HashMB, 1, static_cast<int>(Platform::MaxHashMB()));
    }

    ActiveProfile = std::min(ActiveProfile, ProfileCount - 1);
    Threads = std::clamp(Threads, 1, static_cast<int>(Platform::TotalThreads()));
    PonderFactor = std::clamp(PonderFactor, 0, Chess::MaxPonderFactor);
    EvalDepth = std::clamp(EvalDepth, Tables::Analysis::MinDepth, Tables::Analysis::MaxDepth);
    Volume = std::clamp(Volume, Limits::VolumeMin, Limits::VolumeMax);

    const auto printable = [](std::string& text, std::size_t maxLength) {
        text.erase(std::remove_if(text.begin(), text.end(), [](unsigned char c) { return c < 32 || c > 126; }), text.end());
        if (text.size() > maxLength) text.resize(maxLength);
        };

    printable(PlayerName, Limits::PlayerNameMax);

    WindowWidth = std::max(0, WindowWidth);
    Minutes = Tables::Clock::Options[Tables::Clock::IndexOf(Minutes)].Minutes;
    WindowHeight = std::max(0, WindowHeight);
}

void Settings::ResetEngine() {
    const Settings defaults{};

    Profiles = defaults.Profiles;
    CatchAll = defaults.CatchAll;
    Ponder = defaults.Ponder;
    PonderFactor = defaults.PonderFactor;
    Threads = defaults.Threads;
    EvalDepth = defaults.EvalDepth;

    clamp();
}

void Settings::ResetDisplay() {
    const Settings defaults{};

    Theme = defaults.Theme;
    PieceSet = defaults.PieceSet;
    ShowEvalBar = defaults.ShowEvalBar;
    ShowMoveList = defaults.ShowMoveList;
    ShowCoordinates = defaults.ShowCoordinates;
    ShowOpening = defaults.ShowOpening;
    SmoothAnimations = defaults.SmoothAnimations;
}

#pragma region Saved game

bool SavedGame::Load(const std::filesystem::path& path) {
    const std::unordered_map<std::string, std::string> entries = ReadEntries(path);

    if (!entries.contains("StartFen") || !entries.contains("Mode")) return false;

    VisitSave(*this, [&entries](const std::string& key, auto& field) {
        const auto it = entries.find(key);
        if (it != entries.end()) FromText(it->second, field);
    });

    Minutes = Tables::Clock::Options[Tables::Clock::IndexOf(Minutes)].Minutes;

    return Mode == GameMode::Engine || Mode == GameMode::Local || Mode == GameMode::Online;
}

void SavedGame::Save(const std::filesystem::path& path) const {
    // written beside and moved over, a crash halfway leaves the old one whole
    std::filesystem::path draft = path;
    draft += ".part";

    {
        std::ofstream file(draft, std::ios::trunc);

        if (!file) return;

        VisitSave(*this, [&file](const std::string& key, const auto& field) {
            file << key << '=' << ToText(field) << '\n';
        });

        if (!file) return;
    }

    std::error_code error;
    std::filesystem::rename(draft, path, error);
}

void Settings::ResetSound() {
    const Settings defaults{};

    SoundEnabled = defaults.SoundEnabled;
    Volume = defaults.Volume;
}

void Settings::ResetOnline() {
    const Settings defaults{};

    PlayerName = defaults.PlayerName;
}
