//-------------------------------------------------------------
//! @file    MatchPresenter.hpp
//! @brief   半荘の演出（卓の牌・席ごとの演出・HUD・結果画面）
//-------------------------------------------------------------
#pragma once
#include "Game/MatchDriver.hpp"
#include "UI/Callout.hpp"
#include "UI/Hud.hpp"
#include "UI/ResultPanel.hpp"
#include "View/SeatPresenter.hpp"
#include "View/SoundBank.hpp"
#include "View/TableView.hpp"

#include <memory>
#include <string>
#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    class MatchPresenter : public Game::IMatchPresenter {
    public:
        //! humanSeat >= 0 なら、局の結果で「次へ」を待つ
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount, int humanSeat);
        void SetNames(const std::vector<std::string>& names);
        //! 毎フレーム呼ぶ（HUD の数字の数え上げなど）
        void Update(float deltaTime);

        void  BeginRound(const Match& match, const Round& round) override;
        float Present(const Match& match, const Round& round, const Event& e) override;
        float PresentRoundEnd(const Match& match, const Round& round) override;
        void  PresentMatchEnd(const Match& match) override;

        TableView&       Table() { return m_table; }
        UI::ResultPanel& Result() { return m_result; }
        const SoundBank& Sounds() const { return m_sounds; }

    private:
        //! 出来事に合わせた効果音と掛け声。掛け声を見せる間の秒数を返す
        float PlaySoundAndCallout(const Event& e);

        Tsukino::ECS::Scene*                      m_scene     = nullptr;
        int                                         m_humanSeat = -1;
        TableView                                   m_table;
        UI::Hud                                     m_hud;
        UI::ResultPanel                             m_result;
        UI::Callout                                 m_callout;
        SoundBank                                   m_sounds;
        std::vector<std::unique_ptr<SeatPresenter>> m_seats;
        std::vector<std::string>                    m_names;
    };
}    // namespace Mahjong::View
