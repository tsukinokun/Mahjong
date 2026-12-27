//-------------------------------------------------------------
//! @file    LeavePanel.cpp
//! @brief   対局を途中でやめる板の実装
//-------------------------------------------------------------
#include "UI/LeavePanel.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;

namespace Mahjong::UI {
    namespace {
        constexpr int kSort = 84;    // 結果の画面より前
    }    // namespace

    void LeavePanel::Initialize(Tsukino::ECS::Scene& scene, bool keepsRecord, const View::SoundBank* sounds) {
        m_scene        = &scene;
        m_sounds       = sounds;
        auto& registry = scene.GetRegistry();

        m_button = MakeSoftButton(scene, Skin::Pill, "やめる", float2(80, 228), float2(114, 44), Theme::Milk(), entt::null, 12, 0.44f);
        Motion::IdleStyle buttonIdle = Motion::Bouncy();
        buttonIdle.tiltDeg           = 1.5f;
        Motion::Idle(registry, m_button.soft.body, buttonIdle, 4100);

        m_root = MakeNode(scene, float2(0, 0));
        CreateUIPanel(scene, float2(0, 0), float2(1280, 720), Theme::Hex(0x5A3A35, 0.3f), m_root, kSort - 2, true);
        m_panel = MakeSoft(scene, Skin::Panel, float2(640, 340), float2(560, 270), Theme::Cream(), m_root, kSort, true);
        Motion::IdleStyle idle = Motion::Gentle();
        idle.tiltDeg           = -0.8f;
        Motion::Idle(registry, m_panel.body, idle, 4101);
        MakeLabel(scene, "この対局をやめる？", float2(0, keepsRecord ? -74.0f : -56.0f), float2(520, 60), 0.85f, m_panel.body, kSort + 4);
        if(keepsRecord) {
            MakeLabel(scene, "ここまでの記録とおみやげは、残らないよ", float2(0, -20), float2(520, 36), 0.5f, m_panel.body, kSort + 4);
        }
        const auto paw = MakeSoft(scene, Skin::Paw, float2(244, -128), float2(54, 56), Theme::Sakura(), m_panel.body, kSort + 6);
        Motion::IdleStyle pawIdle = Motion::Bouncy();
        pawIdle.tiltDeg           = 18.0f;
        Motion::Idle(registry, paw.body, pawIdle, 4102);
        m_stay  = MakeSoftButton(scene, Skin::Pill, "つづける", float2(-116, 62), float2(204, 68), Theme::Mint(), m_panel.body, kSort + 4, 0.7f);
        m_leave = MakeSoftButton(scene, Skin::Pill, "やめる", float2(116, 62), float2(180, 62), Theme::Milk(), m_panel.body, kSort + 4, 0.62f);
        Motion::Idle(registry, m_stay.soft.body, Motion::Bouncy(), 4103);
        Motion::Idle(registry, m_leave.soft.body, Motion::Gentle(), 4104);
        SetVisible(scene, m_root, false);
    }

    void LeavePanel::SetOpen(bool open) {
        m_open = open;
        SetVisible(*m_scene, m_root, open);
        if(open) {
            Motion::PopIn(m_scene->GetRegistry(), m_panel.body);
        }
        if(m_sounds != nullptr) {
            m_sounds->Play(View::Sfx::Button, 0.6f);
        }
        Tsukino::Core::Log::Info(open ? "UI: leave open" : "UI: leave close");
    }

    bool LeavePanel::Update(bool canOpen, bool escape) {
        if(m_scene == nullptr) {
            return false;
        }
        if(!m_open) {
            if(canOpen && (escape || Clicked(*m_scene, m_button.soft.body))) {
                SetOpen(true);
            }
            return false;
        }
        if(Clicked(*m_scene, m_leave.soft.body)) {
            SetOpen(false);
            return true;
        }
        if(escape || Clicked(*m_scene, m_stay.soft.body)) {
            SetOpen(false);
        }
        return false;
    }
}    // namespace Mahjong::UI
