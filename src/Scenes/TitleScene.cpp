//-------------------------------------------------------------
//! @file    TitleScene.cpp
//! @brief   タイトル画面の実装
//-------------------------------------------------------------
#include "Scenes/TitleScene.hpp"

#include "Scenes/GameScene.hpp"

#include <Tsukino/Core/Window.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

#include <ctime>
#include <memory>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::Scenes {
    void TitleScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        GetEngineContext(m_scene).renderer->SetClearColor(0.03f, 0.12f, 0.08f, 1.0f);
        m_sounds.Load(m_scene);

        CreateUIText(m_scene, "麻雀", hlslpp::float2(0, 150), UI::Srgb(1.0f, 0.9f, 0.6f), entt::null, 5, hlslpp::float2(1280, 140), 2.6f);
        CreateUIText(m_scene, "四人打ち 半荘戦", hlslpp::float2(0, 300), UI::Srgb(0.85f, 0.9f, 0.85f), entt::null, 5, hlslpp::float2(1280, 50), 0.7f);

        const hlslpp::float2 size(280, 60);
        m_play  = UI::MakeButton(m_scene, "対局開始", hlslpp::float2(500, 390), size, UI::Srgb(0.7f, 0.25f, 0.15f), entt::null, 10, 0.8f);
        m_watch = UI::MakeButton(m_scene, "観戦（CPU 4人）", hlslpp::float2(500, 470), size, UI::Srgb(0.15f, 0.4f, 0.55f), entt::null, 10, 0.7f);
        m_quit  = UI::MakeButton(m_scene, "終了", hlslpp::float2(500, 550), size, UI::Srgb(0.3f, 0.3f, 0.33f), entt::null, 10, 0.7f);
    }

    void TitleScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        if(UI::Clicked(m_scene, m_play.panel) || UI::Clicked(m_scene, m_watch.panel)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            GameSettings settings;
            settings.seed      = static_cast<std::uint64_t>(std::time(nullptr));
            settings.humanSeat = UI::Clicked(m_scene, m_play.panel) ? 0 : -1;
            api.ChangeScene(std::make_unique<GameScene>(settings));
            return;
        }
        if(UI::Clicked(m_scene, m_quit.panel)) {
            GetEngineContext(m_scene).window->RequestClose();
        }
    }
}    // namespace Mahjong::Scenes
