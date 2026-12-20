//-------------------------------------------------------------
//! @file    Hud.cpp
//! @brief   対局中の表示の実装
//-------------------------------------------------------------
#include "UI/Hud.hpp"

#include "UI/UiKit.hpp"

#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::UI {
    namespace {
        // 各席の名札の左上（画面の手前・右・奥・左。席0 がカメラ側）
        constexpr float kLabelW = 230.0f;
        constexpr float kLabelH = 34.0f;
        const hlslpp::float2 kLabelPos[kMaxPlayers] = {
            hlslpp::float2(640.0f - kLabelW * 0.5f, 676.0f),
            hlslpp::float2(1040.0f, 420.0f),
            hlslpp::float2(640.0f - kLabelW * 0.5f, 90.0f),
            hlslpp::float2(10.0f, 420.0f),
        };

        const char* WindName(int wind) {
            static constexpr const char* kNames[] = {"東", "南", "西", "北"};
            return kNames[wind % 4];
        }
    }    // namespace

    void Hud::Initialize(Tsukino::ECS::Scene& scene, int playerCount) {
        m_scene       = &scene;
        m_playerCount = playerCount;

        const auto panel = CreateUIPanel(scene, hlslpp::float2(14, 10), hlslpp::float2(380, 78), Srgb(0.05f, 0.05f, 0.06f, 0.7f), entt::null, 5);
        m_roundText      = CreateUIText(scene, "", hlslpp::float2(12, 6), hlslpp::float4(1, 1, 1, 1), panel, 6, hlslpp::float2(0, 0), 0.75f);
        m_doraText       = CreateUIText(scene, "", hlslpp::float2(12, 44), Srgb(1.0f, 0.85f, 0.5f), panel, 6, hlslpp::float2(0, 0), 0.6f);

        for(int seat = 0; seat < playerCount; ++seat) {
            SeatLabel& label = m_seats[seat];
            label.panel      = CreateUIPanel(scene, kLabelPos[seat], hlslpp::float2(kLabelW, kLabelH), Srgb(0.05f, 0.05f, 0.06f, 0.7f), entt::null, 5);
            label.text       = CreateUIText(scene, "", hlslpp::float2(0, 0), hlslpp::float4(1, 1, 1, 1), label.panel, 6, hlslpp::float2(kLabelW, kLabelH), 0.55f);
        }
    }

    void Hud::Refresh(const Match& match, const Round& round, int activeSeat) {
        SetText(*m_scene, m_roundText,
                match.RoundName() + "  供託" + std::to_string(round.Deposits()) + "  残り" + std::to_string(round.GetWall().LiveRemaining()));
        std::string dora = "ドラ表示";
        for(const Tile& t : round.GetWall().DoraIndicators()) {
            dora += " " + ToJapanese(t.type);
        }
        SetText(*m_scene, m_doraText, dora);

        for(int seat = 0; seat < m_playerCount; ++seat) {
            const SeatLabel&  label = m_seats[seat];
            const std::string name  = seat < static_cast<int>(m_names.size()) ? m_names[seat] : "席" + std::to_string(seat);
            std::string       text  = std::string(WindName(round.SeatWind(seat))) + " " + name + "  " + std::to_string(round.Score(seat));
            if(round.Player(seat).riichi) {
                text += " リーチ";
            }
            SetText(*m_scene, label.text, text);
            SetPanelColor(*m_scene, label.panel, seat == activeSeat ? Srgb(0.55f, 0.42f, 0.12f, 0.85f) : Srgb(0.05f, 0.05f, 0.06f, 0.7f));
        }
    }
}    // namespace Mahjong::UI
