//-------------------------------------------------------------
//! @file    RequestCard.cpp
//! @brief   お客さんのお願いの札の実装
//-------------------------------------------------------------
#include "UI/RequestCard.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/Engine/ECS/Scene.hpp>

namespace Mahjong::UI {
    RequestCard MakeRequestCard(Tsukino::ECS::Scene& scene, const Game::Request& request, const hlslpp::float2& center, bool detailed, int sort) {
        using hlslpp::float2;
        const hlslpp::float4 white(1, 1, 1, 1);
        const float          width = detailed ? 414.0f : 300.0f;
        const float          face  = detailed ? 74.0f : 56.0f;
        RequestCard          card;
        card.soft       = MakeSoft(scene, Skin::Pill, center, float2(width, detailed ? 66.0f : 48.0f), Theme::Cream(), entt::null, sort);
        const auto body = card.soft.body;
        MakeDecor(scene, "Face_" + request.from + "_Happy", float2(-width * 0.5f + face * 0.45f, -5), float2(face, face), white, body, sort + 3);
        const float textX = detailed ? 0.0f : -2.0f;
        if(detailed) {
            MakeLabel(scene, request.line, float2(textX, -17), float2(270, 26), 0.38f, body, sort + 3);
        }
        card.goal = MakeLabel(scene, detailed ? "お願い　" + request.goal : request.goal, float2(textX, detailed ? 8.0f : -2.0f), float2(detailed ? 270.0f : 176.0f, 32), detailed ? 0.52f : 0.46f, body,
                              sort + 3);
        const float iconX = width * 0.5f - (detailed ? 56.0f : 50.0f);
        const float icon  = detailed ? 40.0f : 32.0f;
        MakeDecor(scene, std::string("Mat_") + Game::MaterialId(request.reward), float2(iconX, -3), float2(icon, icon), white, body, sort + 3);
        MakeLabel(scene, std::to_string(request.RewardCount()), float2(iconX + icon * 0.5f + 11.0f, -2), float2(30, 32), 0.52f, body, sort + 4);
        Motion::IdleStyle style = Motion::Gentle();
        style.tiltDeg           = -1.0f;
        Motion::Idle(scene.GetRegistry(), body, style, 6400);
        return card;
    }
}    // namespace Mahjong::UI
