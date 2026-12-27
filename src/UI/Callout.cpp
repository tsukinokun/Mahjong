//-------------------------------------------------------------
//! @file    Callout.cpp
//! @brief   掛け声の表示の実装
//-------------------------------------------------------------
#include "UI/Callout.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include "View/TableLayout.hpp"

#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

namespace Mahjong::UI {
    namespace {
        // 掛け声の中心（画面の UI 座標）。席0 が手前。河の牌にかからない所に置く
        const hlslpp::float2 kCenter[kMaxPlayers] = {
            hlslpp::float2(270.0f, 484.0f),
            hlslpp::float2(1000.0f, 200.0f),
            hlslpp::float2(815.0f, 100.0f),
            hlslpp::float2(268.0f, 280.0f),
        };
        const hlslpp::float2 kBubble(230.0f, 132.0f);
        constexpr float      kTilt[kMaxPlayers] = {-3.0f, 4.0f, 2.5f, -4.0f};
        constexpr float      kShowSeconds       = 1.05f;
    }    // namespace

    void Callout::Initialize(Tsukino::ECS::Scene& scene, int playerCount) {
        m_scene       = &scene;
        m_playerCount = playerCount;
        auto& registry = scene.GetRegistry();
        for(int seat = 0; seat < playerCount; ++seat) {
            Slot& slot  = m_slots[seat];
            slot.bubble = MakeSoft(scene, seat == 1 ? Skin::BubbleRight : Skin::Bubble, kCenter[View::SideOf(seat, playerCount)], kBubble, Theme::SeatColor(seat), entt::null, 40);
            // 吹き出しのしっぽの分だけ、文字を上へ
            slot.text = MakeLabel(scene, "", hlslpp::float2(4, -14), hlslpp::float2(kBubble.x - 20.0f, 80.0f), 1.35f, slot.bubble.body, 43);
            SetOutline(scene, slot.text, Theme::Milk(), 5.0f);
            slot.star = MakeSoft(scene, Skin::Star, hlslpp::float2(96, -52), hlslpp::float2(48, 51), Theme::Hiyoko(), slot.bubble.body, 44);
            slot.burst.Initialize(scene, slot.bubble.node, 10, 39);

            Motion::IdleStyle idle = Motion::Bouncy();
            idle.tiltDeg           = kTilt[seat];
            idle.swayDeg           = 2.0f;
            Motion::Idle(registry, slot.bubble.body, idle, 900 + seat);
            Motion::Hide(registry, slot.bubble.body);
        }
    }

    void Callout::Show(int seat, const std::string& text, CalloutKind kind) {
        if(seat < 0 || seat >= m_playerCount) {
            return;
        }
        auto& registry = m_scene->GetRegistry();
        Slot& slot     = m_slots[seat];
        SetText(*m_scene, slot.text, text);
        SetSoftColor(*m_scene, slot.bubble, kind == CalloutKind::Win ? Theme::Ichigo() : Theme::SeatColor(seat));
        SetTextColor(*m_scene, slot.text, Theme::Choco());
        SetVisible(*m_scene, slot.star.node, kind == CalloutKind::Riichi);

        Motion::PopIn(registry, slot.bubble.body);
        Motion::Wiggle(registry, slot.bubble.body, 8.0f);
        const float hold = kind == CalloutKind::Win ? kShowSeconds + 0.5f : kShowSeconds;
        Motion::PopOut(registry, slot.bubble.body, hold);
        if(kind == CalloutKind::Riichi) {
            Motion::PopIn(registry, slot.star.body, 0.12f);
        }
        if(kind != CalloutKind::Call) {
            slot.burst.Play(kind == CalloutKind::Win ? 170.0f : 120.0f, 0.08f);
        }
    }
}    // namespace Mahjong::UI
