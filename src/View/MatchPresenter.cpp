//-------------------------------------------------------------
//! @file    MatchPresenter.cpp
//! @brief   半荘の演出の実装
//-------------------------------------------------------------
#include "View/MatchPresenter.hpp"

#include "Game/ResultText.hpp"

#include <Tsukino/Core/Log.hpp>

#include <algorithm>

namespace Mahjong::View {
    namespace {
        constexpr float kRoundEndWaitHuman = 1.0f;    // その後は「次へ」を待つ
        constexpr float kRoundEndWaitCpu   = 4.0f;
    }    // namespace

    void MatchPresenter::Initialize(Tsukino::ECS::Scene& scene, int playerCount, int humanSeat) {
        m_scene     = &scene;
        m_humanSeat = humanSeat;
        m_table.Initialize(scene, playerCount);
        m_hud.Initialize(scene, playerCount);
        m_result.Initialize(scene);
        m_callout.Initialize(scene, playerCount);
        m_sounds.Load(scene);
        for(int seat = 0; seat < playerCount; ++seat) {
            m_seats.push_back(std::make_unique<SeatPresenter>(seat));
            m_names.push_back("席" + std::to_string(seat));
        }
    }

    void MatchPresenter::SetNames(const std::vector<std::string>& names) {
        m_names = names;
        m_hud.SetNames(names);
    }

    void MatchPresenter::BeginRound(const Match& match, const Round& round) {
        m_table.BeginRound(round);
        for(auto& seat : m_seats) {
            seat->BeginRound(round);
        }
        m_result.Hide();
        m_hud.Refresh(match, round, round.Setup().dealer);
    }

    float MatchPresenter::Present(const Match& match, const Round& round, const Event& e) {
        float wait = 0.0f;
        if(e.seat >= 0 && e.seat < static_cast<int>(m_seats.size())) {
            wait = m_seats[e.seat]->Present(e, round, m_table);
        } else {
            wait = m_table.Animate(e, round);
        }
        wait = std::max(wait, PlaySoundAndCallout(e));
        m_hud.Refresh(match, round, e.seat);
        return wait;
    }

    float MatchPresenter::PlaySoundAndCallout(const Event& e) {
        const hlslpp::float4 callColor   = UI::Srgb(0.55f, 0.85f, 1.0f);
        const hlslpp::float4 riichiColor = UI::Srgb(1.0f, 0.75f, 0.25f);
        const hlslpp::float4 winColor    = UI::Srgb(1.0f, 0.35f, 0.25f);
        switch(e.type) {
            case EventType::Draw:
                if(e.seat == m_humanSeat) {
                    m_sounds.Play(Sfx::TileDraw, 0.6f);
                }
                return 0.0f;
            case EventType::Discard:
                m_sounds.Play(Sfx::TileDiscard, 0.8f);
                if(e.riichi) {
                    Tsukino::Core::Log::Info("Callout: " + m_names[e.seat] + " リーチ");
                    m_sounds.Play(Sfx::Riichi, 0.7f);
                    m_callout.Show(e.seat, "リーチ", riichiColor);
                    return 0.7f;    // 宣言を見せる間
                }
                return 0.0f;
            case EventType::Call: {
                const char* name = e.meld.type == MeldType::Chi ? "チー" : e.meld.type == MeldType::Pon ? "ポン" : "カン";
                Tsukino::Core::Log::Info("Callout: " + m_names[e.seat] + " " + name);
                m_sounds.Play(Sfx::Call, 0.7f);
                m_callout.Show(e.seat, name, callColor);
                return 0.6f;
            }
            case EventType::Win:
                m_sounds.Play(Sfx::Win, 0.8f);
                m_callout.Show(e.seat, e.fromSeat >= 0 ? "ロン" : "ツモ", winColor);
                return 1.4f;
            case EventType::ExhaustiveDraw:
            case EventType::AbortiveDraw: m_sounds.Play(Sfx::RoundDraw, 0.7f); return 0.0f;
            default: return 0.0f;
        }
    }

    float MatchPresenter::PresentRoundEnd(const Match& match, const Round& round) {
        Tsukino::Core::Log::Info(match.RoundName() + ": " + Game::DescribeRound(round));
        m_result.ShowRound(match, round, m_names, m_humanSeat >= 0);
        m_hud.Refresh(match, round, -1);
        return m_humanSeat >= 0 ? kRoundEndWaitHuman : kRoundEndWaitCpu;
    }

    void MatchPresenter::PresentMatchEnd(const Match& match) {
        std::string text = "終局";
        for(const Standing& s : match.Standings()) {
            text += " / " + std::to_string(s.rank) + "位 " + m_names[s.seat] + " " + std::to_string(s.points);
        }
        Tsukino::Core::Log::Info(text);
        m_result.ShowStandings(match, m_names);
    }
}    // namespace Mahjong::View
