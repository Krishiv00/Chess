#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// what shared code needs from the system it runs on, each frontend implements it
namespace Platform {
    // runs on a battery and gets hot, so the engine starts out gentler
    [[nodiscard]]
    bool LowPower() noexcept;

    [[nodiscard]]
    unsigned int TotalThreads() noexcept;

    [[nodiscard]]
    unsigned int MaxHashMB() noexcept;

    // a file the app writes, such as settings and the saved game
    [[nodiscard]]
    std::filesystem::path DataPath(std::string_view name);

    // a file shipped with the app, named from inside Resources
    [[nodiscard]]
    std::filesystem::path AssetPath(std::string_view name);

    // file names in a folder of assets, sorted
    [[nodiscard]]
    std::vector<std::string> ListAssets(std::string_view directory);

    // UTF-8
    [[nodiscard]]
    std::string ClipboardText();
    void SetClipboardText(std::string_view text);

    void ShareText(std::string_view text);
}
