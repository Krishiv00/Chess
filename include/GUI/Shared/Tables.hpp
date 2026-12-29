#pragma once

#include <cstddef>
#include <cstdint>

#include "SFML/Graphics/Color.hpp"

namespace Tables {
#pragma region App

    namespace App {
        constexpr inline const char* SettingsFile = "Settings.cfg";
        // the unfinished game, only there while there is one
        constexpr inline const char* ResumeFile = "Resume.tmp";
        // how long the pointer rests on Continue before the board shows that game
        constexpr inline const float ContinueHoverDelay = 0.5f;
    }

    namespace Clock {
        struct Option {
            int Minutes; // 0 = no clock
            const char* Name;
            float ResumeWindow; // seconds an online game waits for a dropped player
        };

        constexpr inline const Option Options[] = {
            {0, "Unlimited", 120.f}, {1, "1 min", 30.f}, {3, "3 min", 45.f}, {5, "5 min", 60.f}, {10, "10 min", 90.f}
        };

        // below this the clock turns red, shows tenths and warns
        constexpr inline const int LowTimeMs = 10000;

        // an opponent's empty clock is claimed after this long without a word from them
        constexpr inline const float FlagGrace = 5.f;

        [[nodiscard]]
        constexpr inline std::size_t IndexOf(int minutes) noexcept {
            for (std::size_t i = 0; i < sizeof(Options) / sizeof(Options[0]); ++i) {
                if (Options[i].Minutes == minutes) return i;
            }

            return 0;
        }
    }

    // ranges of the user settings
    namespace Limits {
        constexpr inline const int ThinkTimeMin = 50; // ms
        constexpr inline const int ThinkTimeMax = 120000;
        constexpr inline const int ThinkTimeStep = 50;
        constexpr inline const int DepthMin = 1;
        constexpr inline const int DepthMax = 20;
        constexpr inline const int VolumeMin = 0;
        constexpr inline const int VolumeMax = 100;
        constexpr inline const int HashMaxMB = 1024;
        constexpr inline const std::size_t PlayerNameMax = 20;
        constexpr inline const std::size_t PgnMax = 100000; // bytes
    }

    namespace Window {
        constexpr inline const float MinAspect = 1.44f; // width / height
        constexpr inline const unsigned int MinHeight = 480;
        // lets a resize settle before saving
        constexpr inline const float StateDelay = 0.15f;
    }

#pragma region Match

    namespace Match {
        // draw, rematch and takeback offers lapse after this long
        constexpr inline const float OfferDuration = 10.f;
        // seconds between moves while the history plays
        constexpr inline const float PlaybackStep = 0.75f;
        // engine takes a draw only if this far below equal (0 to 1)
        constexpr inline const float DrawMargin = 0.05f;
    }

    // background evaluation
    namespace Analysis {
        constexpr inline const int DrawDepth = 18; // enough to answer a draw offer
        constexpr inline const int MinDepth = 10;
        constexpr inline const int DefaultDepth = 16; // where the bar stops, unless set otherwise
        constexpr inline const int MaxDepth = 40;
        constexpr inline const unsigned int HashMB = 32;
    }

#pragma region Side Panel

    namespace Panel {
        // share of the board height
        constexpr inline const float EvalBarWidth = 0.05f;

        // review graph
        constexpr inline const float GraphHeight = 84.f;
        // how far from the middle the biggest lead goes, share of the height. 0.5 touches the edge
        constexpr inline const float GraphReach = 0.48f;

        // move list
        constexpr inline const float RowHeight = 28.f;
        constexpr inline const float NumberWidth = 34.f;

        // opening name above the moves
        constexpr inline const std::size_t OpeningLines = 2;
        constexpr inline const float OpeningLineHeight = 16.f;
        constexpr inline const float OpeningPadding = 8.f;
        constexpr inline const char* UnknownOpening = "Unknown opening";
    }

#pragma region Board

    // durations in seconds, sizes as a share of a square
    namespace Board {
        constexpr inline const float AnimationDuration = 0.16f;
        constexpr inline const float GameOverFadeIn = 0.45f;
        constexpr inline const std::size_t GameOverParticles = 150;

        // last move target and selection fill
        constexpr inline const float FillDuration = 0.17f;

        // picking piece
        constexpr inline const float SelectPopDuration = 0.2f;
        constexpr inline const float SelectPopAmount = 0.12f;
        constexpr inline const float HintGrowSpeed = 22.f;

        // dragged piece
        constexpr inline const float MaxTilt = 0.45f; // radians
        constexpr inline const int ShadowLayers = 4;
        constexpr inline const float ShadowSpread = 0.025f;
        constexpr inline const uint8_t ShadowAlpha = 24;
        constexpr inline const float ShadowOffsetX = 0.02f;
        constexpr inline const float ShadowOffsetY = 0.035f;

        // illegal move
        constexpr inline const float IllegalFlashDuration = 0.25f;
        constexpr inline const float IllegalCircleStart = 0.29f;
        constexpr inline const float IllegalCircleGrowth = 0.21f;
        constexpr inline const sf::Color IllegalCircleColor(0, 0, 0, 40);

        // captured ghost
        constexpr inline const float GhostDuration = 0.3f;
        constexpr inline const float GhostRise = 0.3f;
        constexpr inline const float GhostGrowth = 0.35f;
        constexpr inline const uint8_t GhostAlpha = 180;

        // promotion
        constexpr inline const float PromotionDuration = 0.18f;
        constexpr inline const float PromotionPopDuration = 0.3f;
        constexpr inline const float PromotionPopAmount = 0.3f;

        // versus card
        constexpr inline const float VersusIn = 0.70f;
        constexpr inline const float VersusHold = 1.60f;
        constexpr inline const float VersusOut = 0.70f;
        constexpr inline const float VersusTotal = VersusIn + VersusHold + VersusOut;
    }

    // king in check or mated
    namespace KingEffects {
        constexpr inline const sf::Color AlertColor(235, 75, 60);
        constexpr inline const float PeakAlpha = 0.7f;

        constexpr inline const float PulsePeriod = 1.f;
        constexpr inline const float MatePulseIn = 0.5f;

        // check: king wiggles and swells
        constexpr inline const float WiggleDuration = 0.9f;
        constexpr inline const float WiggleHz = 5.f;
        constexpr inline const float WiggleAngle = 0.08f;
        constexpr inline const float Swell = 0.1f;
        constexpr inline const float SwellRise = 0.05f;
        constexpr inline const float SwellFall = 0.13f;

        // mate: king rears back, topples and bounces
        constexpr inline const float Rear = 0.15f;
        constexpr inline const float RearAngle = 0.15f;
        constexpr inline const float Fall = 0.75f;
        constexpr inline const float Landing = 0.7f;
        constexpr inline const float Rebound = 0.25f;
        constexpr inline const float RestScale = 0.92f;
    }

#pragma region Widgets

    namespace Widgets {
        // height shared by the menu and New Game
        constexpr inline const float DialogHeight = 540.f;

        // sidebar tabs
        constexpr inline const float TabsTop = 56.f;
        constexpr inline const float TabHeight = 44.f;
        constexpr inline const float TabGap = 4.f;
        constexpr inline const float SectionHeight = 22.f;
        constexpr inline const float SectionSpacing = 8.f;

        // confetti
        constexpr inline const float Gravity = 400.f;
        constexpr inline const float AirResistance = 0.98f;

        constexpr inline const float LabelScale = 0.45f;
        constexpr inline const float DisplayTracking = 1.6f;
        // seconds between steps of a held button
        constexpr inline const float RepeatInterval = 0.075f;
    }

#pragma region Network

    // times in seconds
    namespace Network {
        constexpr inline const unsigned short DiscoveryPort = 47821;
        constexpr inline const char* RelayUrl = "https://chess-relay-5fjx.onrender.com/";

        constexpr inline const float PendingTimeout = 5.f;
        constexpr inline const float PingInterval = 4.f;
        constexpr inline const float SilenceLimit = 12.f;
        constexpr inline const float ResumeWindow = 60.f;
        constexpr inline const float ResumeHandshake = 5.f;
        // how often a saved online game is marked as still alive
        constexpr inline const float SaveHeartbeat = 5.f;

        // head start for lan before trying the relay
        constexpr inline const float RelayDelay = 1.5f;
        constexpr inline const float LanOnlyJoinTime = 6.f;
        constexpr inline const float RelayJoinTime = 60.f;
        constexpr inline const float RelayRetryDelay = 3.f;
        constexpr inline const int RelayPollSeconds = 15;
        constexpr inline const int RelayHttpTimeout = 25;
        constexpr inline const float RelayDeadAfter = 20.f;
    }
}
