//-------------------------------------------------------------
//! @file    ResultPanel.hpp
//! @brief   局の結果（和了の役・点、流局、点の増減）と最終順位の画面
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Match.hpp"
#include "UI/UiKit.hpp"

#include <string>
#include <vector>

namespace Mahjong::UI {
    class ResultPanel {
    public:
        void Initialize(Tsukino::ECS::Scene& scene);

        //! 局の結果。showButton なら「次へ」を出す
        void ShowRound(const Match& match, const Round& round, const std::vector<std::string>& names, bool showButton);
        //! 最終順位と「タイトルへ」
        void ShowStandings(const Match& match, const std::vector<std::string>& names);
        void Hide();

        bool ButtonClicked() const;

    private:
        Tsukino::ECS::Scene* m_scene = nullptr;
        Tsukino::ECS::Entity m_root{entt::null};
        Tsukino::ECS::Entity m_title{entt::null};
        Tsukino::ECS::Entity m_body{entt::null};
        Button               m_button;
    };
}    // namespace Mahjong::UI
