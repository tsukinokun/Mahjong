//-------------------------------------------------------------
//! @file    GameScene.cpp
//! @brief   対局シーンの実装
//-------------------------------------------------------------
#include "Scenes/GameScene.hpp"

#include "Scenes/TitleScene.hpp"
#include "View/TableLayout.hpp"

#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

#include <cmath>

using namespace Tsukino::EngineIntegration;
using namespace Tsukino::BuiltIn::ECS;

namespace Mahjong::Scenes {
    namespace {
        float ToLinear(float srgb) { return std::pow(srgb, 2.2f); }

        void Tint(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity e, float r, float g, float b) {
            scene.GetRegistry().AddComponent<MaterialPropertyBlockComponent>(e).baseColor = hlslpp::float4(ToLinear(r), ToLinear(g), ToLinear(b), 1);
        }
    }    // namespace

    void GameScene::BuildRoom() {
        using View::Dim::TableHalf;
        using View::Dim::TableTop;
        // 自家（席0）の目線。後でキャラを置けるよう、卓の外に余白を取る
        m_camera = AddCamera(m_scene,hlslpp::float3(0.0f, TableTop + 0.58f, -0.80f), hlslpp::float3(0.0f, TableTop - 0.06f, 0.0f));
        AddDirectionalLight(m_scene, hlslpp::float3(0.3f, -1.0f, 0.45f), 3.0f);
        GetEngineContext(m_scene).renderer->SetClearColor(0.05f, 0.05f, 0.07f, 1.0f);

        Tint(m_scene, CreatePrimitive(m_scene, PrimitiveShape::Plane, hlslpp::float3(0, 0, 0), hlslpp::float3(8, 1, 8)), 0.35f, 0.28f, 0.22f);
        // 卓の台と天板（緑のラシャ）、縁
        Tint(m_scene,
             CreatePrimitive(m_scene, PrimitiveShape::Cube, hlslpp::float3(0, TableTop * 0.5f - 0.01f, 0), hlslpp::float3(TableHalf * 2 + 0.1f, TableTop - 0.02f, TableHalf * 2 + 0.1f)),
             0.15f, 0.12f, 0.10f);
        Tint(m_scene, CreatePrimitive(m_scene, PrimitiveShape::Cube, hlslpp::float3(0, TableTop - 0.005f, 0), hlslpp::float3(TableHalf * 2, 0.01f, TableHalf * 2)), 0.10f, 0.38f, 0.24f);
        for(int side = 0; side < 4; ++side) {
            const float s   = side < 2 ? 1.0f : -1.0f;
            const bool  onX = side % 2 == 0;
            const hlslpp::float3 pos   = onX ? hlslpp::float3(s * (TableHalf + 0.025f), TableTop + 0.005f, 0) : hlslpp::float3(0, TableTop + 0.005f, s * (TableHalf + 0.025f));
            const hlslpp::float3 scale = onX ? hlslpp::float3(0.05f, 0.03f, TableHalf * 2 + 0.1f) : hlslpp::float3(TableHalf * 2 + 0.1f, 0.03f, 0.05f);
            Tint(m_scene, CreatePrimitive(m_scene, PrimitiveShape::Cube, pos, scale), 0.25f, 0.17f, 0.12f);
        }
    }

    void GameScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        BuildRoom();

        m_presenter.Initialize(m_scene, m_rules.playerCount, m_settings.humanSeat);
        m_driver = std::make_unique<Game::MatchDriver>(m_rules, m_settings.seed, m_settings.humanSeat, m_presenter);
        m_driver->SetSpeed(m_settings.speed);
        std::vector<std::string> names;
        for(int seat = 0; seat < m_rules.playerCount; ++seat) {
            names.push_back(m_driver->PlayerName(seat));
        }
        m_presenter.SetNames(names);
        m_input.Initialize(m_scene, m_camera, &m_presenter.Sounds());
        Tsukino::Core::Log::Info("GameScene: initialized (seed " + std::to_string(m_settings.seed) + ", human " +
                                 std::to_string(m_settings.humanSeat) + ")");
    }

    void GameScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);

        // 結果画面のボタン（次へ／タイトルへ）
        if(m_presenter.Result().ButtonClicked()) {
            m_presenter.Sounds().Play(View::Sfx::Button, 0.6f);
            if(m_driver->IsFinished()) {
                api.ChangeScene(std::make_unique<TitleScene>());
                return;
            }
            m_driver->Confirm();
        }
        m_input.Update(*m_driver, m_presenter.Table());
        m_driver->Update(deltaTime);
    }

    void GameScene::OnExit() { Tsukino::Core::Log::Info("GameScene: exit"); }
}    // namespace Mahjong::Scenes
