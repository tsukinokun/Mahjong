//-------------------------------------------------------------
//! @file    ResultPanel.cpp
//! @brief   局の結果と最終順位の画面の実装
//-------------------------------------------------------------
#include "UI/ResultPanel.hpp"

#include "Game/ResultText.hpp"

#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <cstdio>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::UI {
    namespace {
        constexpr float kWidth  = 820.0f;
        constexpr float kHeight = 420.0f;

        const char* WindName(int wind) {
            static constexpr const char* kNames[] = {"東", "南", "西", "北"};
            return kNames[wind % 4];
        }

        std::string Signed(int value) { return (value > 0 ? "+" : "") + std::to_string(value); }
    }    // namespace

    void ResultPanel::Initialize(Tsukino::ECS::Scene& scene) {
        m_scene = &scene;
        m_root  = CreateUIPanel(scene, hlslpp::float2(640.0f - kWidth * 0.5f, 92.0f), hlslpp::float2(kWidth, kHeight), Srgb(0.03f, 0.04f, 0.06f, 0.95f),
                                entt::null, 30, true);    // 後ろの牌へクリックを通さない
        m_title = CreateUIText(scene, "", hlslpp::float2(0, 14), Srgb(1.0f, 0.85f, 0.45f), m_root, 31, hlslpp::float2(kWidth, 50), 1.0f);
        m_body  = CreateUIText(scene, "", hlslpp::float2(30, 70), hlslpp::float4(1, 1, 1, 1), m_root, 31, hlslpp::float2(kWidth - 60, 280), 0.6f);
        m_button = MakeButton(scene, "次へ", hlslpp::float2(kWidth * 0.5f - 80, kHeight - 64), hlslpp::float2(160, 46), Srgb(0.2f, 0.45f, 0.3f), m_root, 32, 0.65f);
        Hide();
    }

    void ResultPanel::ShowRound(const Match& match, const Round& round, const std::vector<std::string>& names, bool showButton) {
        const RoundResult& r = round.Result();
        std::string        title;
        std::string        body;
        switch(r.kind) {
            case RoundEndKind::Ron:
            case RoundEndKind::Tsumo:
                title = r.kind == RoundEndKind::Tsumo ? "ツモ" : "ロン";
                for(const WinRecord& w : r.wins) {
                    body += names[w.seat] + (r.kind == RoundEndKind::Ron ? "（" + names[w.fromSeat] + "から）" : "") + "\n";
                    body += Game::DescribeYaku(w.result) + "\n";
                    body += Game::DescribePoints(w.result, w.received) + "\n\n";
                }
                break;
            case RoundEndKind::ExhaustiveDraw: {
                title            = "流局";
                std::string list;
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    if(r.tenpai[seat]) {
                        list += (list.empty() ? "" : "、") + names[seat];
                    }
                }
                body = "聴牌: " + (list.empty() ? std::string("なし") : list) + "\n\n";
                break;
            }
            default:
                title = "九種九牌";
                body  = "途中流局\n\n";
                break;
        }
        for(int seat = 0; seat < round.PlayerCount(); ++seat) {
            const int before = round.Setup().scores[seat];
            const int delta  = r.deltas[seat];
            body += std::string(WindName(round.SeatWind(seat))) + " " + names[seat] + "  " + std::to_string(before) + " → " + std::to_string(before + delta);
            if(delta != 0) {
                body += " (" + Signed(delta) + ")";
            }
            body += "\n";
        }
        SetText(*m_scene, m_title, match.RoundName() + "  " + title);
        SetText(*m_scene, m_body, body);
        SetText(*m_scene, m_button.label, "次へ");
        SetVisible(*m_scene, m_root, true);
        SetVisible(*m_scene, m_button.panel, showButton);
    }

    void ResultPanel::ShowStandings(const Match& match, const std::vector<std::string>& names) {
        std::string body;
        for(const Standing& s : match.Standings()) {
            char score[32];
            std::snprintf(score, sizeof(score), "%+.1f", s.score);
            body += std::to_string(s.rank) + "位  " + names[s.seat] + "  " + std::to_string(s.points) + "点  (" + score + ")\n\n";
        }
        SetText(*m_scene, m_title, "終局");
        SetText(*m_scene, m_body, body);
        SetText(*m_scene, m_button.label, "タイトルへ");
        SetVisible(*m_scene, m_root, true);
        SetVisible(*m_scene, m_button.panel, true);
    }

    void ResultPanel::Hide() { SetVisible(*m_scene, m_root, false); }

    bool ResultPanel::ButtonClicked() const { return IsVisible(*m_scene, m_root) && IsVisible(*m_scene, m_button.panel) && Clicked(*m_scene, m_button.panel); }
}    // namespace Mahjong::UI
