//-------------------------------------------------------------
//! @file    GameScene.cpp
//! @brief   対局シーンの実装
//-------------------------------------------------------------
#include "Scenes/GameScene.hpp"

#include "Game/Friendship.hpp"
#include "Scenes/TitleScene.hpp"
#include "View/TableLayout.hpp"
#include "View/ToonPaint.hpp"

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::Scenes {
    void GameScene::BuildRoom() {
        using View::Dim::TableHalf;
        using View::Dim::TableTop;
        // 自家（席0）の目線。向かいと左右のキャラの頭まで入るように引く
        m_camera = AddCamera(m_scene, hlslpp::float3(0.0f, View::Eye::Y, View::Eye::Z), hlslpp::float3(0.0f, View::Eye::TargetY, 0.0f));
        AddDirectionalLight(m_scene, hlslpp::float3(0.3f, -1.0f, 0.45f), 3.0f);
        GetEngineContext(m_scene).renderer->SetClearColor(0.05f, 0.05f, 0.07f, 1.0f);

        View::BuildBackdrop(m_scene);
        // 卓の下の丸い敷物
        View::PaintToon(m_scene, CreatePrimitive(m_scene, PrimitiveShape::Sphere, hlslpp::float3(0, 0, 0), hlslpp::float3(3.4f, 0.03f, 3.4f)), 0.80f, 0.74f, 0.93f);
        // 卓の台と天板（緑のラシャ）、縁
        View::PaintToon(m_scene,
             CreatePrimitive(m_scene, PrimitiveShape::Cube, hlslpp::float3(0, TableTop * 0.5f - 0.01f, 0), hlslpp::float3(TableHalf * 2 + 0.1f, TableTop - 0.02f, TableHalf * 2 + 0.1f)),
             0.70f, 0.50f, 0.40f);
        View::PaintToon(m_scene, CreatePrimitive(m_scene, PrimitiveShape::Cube, hlslpp::float3(0, TableTop - 0.005f, 0), hlslpp::float3(TableHalf * 2, 0.01f, TableHalf * 2)), 0.27f, 0.56f, 0.50f);    // ミント寄りのラシャ
        for(int side = 0; side < 4; ++side) {
            const float s   = side < 2 ? 1.0f : -1.0f;
            const bool  onX = side % 2 == 0;
            const hlslpp::float3 pos   = onX ? hlslpp::float3(s * (TableHalf + 0.025f), TableTop + 0.005f, 0) : hlslpp::float3(0, TableTop + 0.005f, s * (TableHalf + 0.025f));
            const hlslpp::float3 scale = onX ? hlslpp::float3(0.05f, 0.03f, TableHalf * 2 + 0.1f) : hlslpp::float3(TableHalf * 2 + 0.1f, 0.03f, 0.05f);
            View::PaintToon(m_scene, CreatePrimitive(m_scene, PrimitiveShape::Cube, pos, scale), 0.86f, 0.64f, 0.48f);    // 明るい木の縁
        }
    }

    void GameScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        m_rules = m_settings.rules;
        BuildRoom();

        m_presenter.Initialize(m_scene, m_rules.playerCount, m_settings.humanSeat);
        // 選んだ顔ぶれを席の順に並べる（打ち方と見た目は同じ番号）
        const auto                            styles = AI::DefaultProfiles();
        std::vector<AI::CpuProfile>           profiles;
        std::vector<Character::CharacterInfo> seated;
        for(int seat = 0; seat < m_rules.playerCount; ++seat) {
            profiles.push_back(styles.at(m_settings.cast[seat]));
            seated.push_back(Character::AllCharacters().at(m_settings.cast[seat]));
        }
        m_driver = std::make_unique<Game::MatchDriver>(m_rules, m_settings.seed, m_settings.humanSeat, profiles, m_presenter);
        m_driver->SetSpeed(m_settings.speed);
        std::vector<std::string> names;
        for(int seat = 0; seat < m_rules.playerCount; ++seat) {
            names.push_back(m_driver->PlayerName(seat));
        }
        m_presenter.SetNames(names);
        m_presenter.SetCharacters(seated, m_settings.seed);
        m_input.Initialize(m_scene, m_camera, &m_presenter.Sounds());
        m_input.SetAutoPlay(m_settings.autoHuman);
        Tsukino::Core::Log::Info("GameScene: initialized (seed " + std::to_string(m_settings.seed) + ", human " +
                                 std::to_string(m_settings.humanSeat) + ")");
    }

    void GameScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        m_presenter.Update(deltaTime);

        // 結果画面のボタン（次へ／タイトルへ）
        if(m_presenter.Result().ButtonClicked()) {
            m_presenter.Sounds().Play(View::Sfx::Button, 0.6f);
            if(m_driver->IsFinished()) {
                api.ChangeScene(std::make_unique<TitleScene>());
                return;
            }
            m_driver->Confirm();
        }
        // おまかせのときは、結果を少し見せてから自分で次へ進む
        if(m_settings.autoHuman && m_driver->IsWaitingForConfirm()) {
            m_autoConfirm += deltaTime;
            if(m_autoConfirm > 4.0f) {
                m_autoConfirm = 0.0f;
                m_driver->Confirm();
            }
        }
        m_input.Update(*m_driver, m_presenter.Table());
        m_driver->Update(deltaTime);
        if(m_driver->IsFinished() && !m_bondGrown) {
            m_bondGrown = true;
            GrowFriendship();
        }
    }

    void GameScene::GrowFriendship() {
        if(m_settings.humanSeat < 0 || !m_settings.keepBond) {
            return;
        }
        const auto& all  = Character::AllCharacters();
        const auto& self = all.at(m_settings.cast[m_settings.humanSeat]);
        auto        book = Game::FriendshipBook::Load();
        int         gain = 0;
        bool        up   = false;
        for(const Standing& s : m_driver->GetMatch().Standings()) {
            if(s.seat == m_settings.humanSeat) {
                gain = Game::PartnerGain(s.rank);
                up   = book.Add(self.id, gain);
            } else {
                book.Add(all.at(m_settings.cast[s.seat]).id, Game::RivalGain());
            }
        }
        if(!book.Save()) {
            Tsukino::Core::Log::Warn("GameScene: could not save the friendship record");
        }
        Tsukino::Core::Log::Info("Friendship: " + self.id + " +" + std::to_string(gain) + " = " + std::to_string(book.Of(self.id).points) + (up ? " (level up)" : ""));
        m_presenter.Result().ShowFriendship(self.id, up ? "仲良しアップ！ 新しいおはなし" : self.name + "との仲良し +" + std::to_string(gain), up);
    }

    void GameScene::OnExit() { Tsukino::Core::Log::Info("GameScene: exit"); }
}    // namespace Mahjong::Scenes
