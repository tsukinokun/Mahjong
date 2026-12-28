//-------------------------------------------------------------
//! @file    HelpButtons.cpp
//! @brief   便利ボタンの実装
//-------------------------------------------------------------
#include "UI/HelpButtons.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

using Tsukino::Input::KeyCode;

namespace Mahjong::UI {
    namespace {
        struct Entry {
            const char*             name;
            bool Game::AutoHelp::*  flag;
            KeyCode                 key;
        };
        constexpr Entry kEntries[] = {
            {"オート和了", &Game::AutoHelp::win, KeyCode::A},
            {"鳴かない", &Game::AutoHelp::noCall, KeyCode::S},
            {"ツモ切り", &Game::AutoHelp::tsumogiri, KeyCode::D},
            {"北抜き", &Game::AutoHelp::kita, KeyCode::F},    // 三人打ちだけ
        };
        constexpr float kX = 1212.0f, kTop = 104.0f, kStep = 48.0f;
    }    // namespace

    void HelpButtons::Initialize(Tsukino::ECS::Scene& scene, int playerCount, const View::SoundBank* sounds) {
        m_scene         = &scene;
        m_sounds        = sounds;
        const int count = playerCount == 3 ? 4 : 3;
        for(int i = 0; i < count; ++i) {
            m_buttons.push_back(MakeSoftButton(scene, Skin::Pill, kEntries[i].name, hlslpp::float2(kX, kTop + kStep * static_cast<float>(i)), hlslpp::float2(118, 42), Theme::Milk(),
                                               entt::null, 12, 0.42f));
        }
        Refresh();
    }

    void HelpButtons::Refresh() {
        for(std::size_t i = 0; i < m_buttons.size(); ++i) {
            const bool on = m_state.*kEntries[i].flag;
            SetSoftColor(*m_scene, m_buttons[i].soft, on ? Theme::Hiyoko() : Theme::Milk());
            Motion::IdleStyle style = on ? Motion::Bouncy() : Motion::Gentle();
            style.tiltDeg           = i % 2 == 0 ? -1.5f : 1.5f;
            Motion::Idle(m_scene->GetRegistry(), m_buttons[i].soft.body, style, 1700 + static_cast<std::uint32_t>(i));
        }
    }

    void HelpButtons::Update(int round, bool keysEnabled) {
        if(round != m_round) {
            m_round = round;
            if(m_state.Any()) {
                m_state = Game::AutoHelp{};
                Refresh();
            }
        }
        const auto* input = Tsukino::EngineIntegration::GetEngineContext(*m_scene).inputSystem;
        for(std::size_t i = 0; i < m_buttons.size(); ++i) {
            if(!Clicked(*m_scene, m_buttons[i].soft.body) && !(keysEnabled && input != nullptr && input->IsKeyPressed(kEntries[i].key))) {
                continue;
            }
            bool& flag = m_state.*kEntries[i].flag;
            flag       = !flag;
            Refresh();
            Motion::Bump(m_scene->GetRegistry(), m_buttons[i].soft.body, 0.2f);
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Button, 0.6f);
            }
            Tsukino::Core::Log::Info(std::string("UI: help ") + kEntries[i].name + (flag ? " on" : " off"));
        }
    }
}    // namespace Mahjong::UI
