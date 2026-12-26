//-------------------------------------------------------------
//! @file    GameScene.cpp
//! @brief   対局シーンの実装
//-------------------------------------------------------------
#include "Scenes/GameScene.hpp"

#include "Game/Clubhouse.hpp"
#include "Game/Friendship.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/TableLayout.hpp"

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::Scenes {
    void GameScene::BuildRoom() {
        // 自家（席0）の目線。向かいと左右のキャラの頭まで入るように引く
        m_camera = AddCamera(m_scene, hlslpp::float3(0.0f, View::Eye::Y, View::Eye::Z), hlslpp::float3(0.0f, View::Eye::TargetY, 0.0f));
        AddDirectionalLight(m_scene, hlslpp::float3(0.3f, -1.0f, 0.45f), 3.0f);
        GetEngineContext(m_scene).renderer->SetClearColor(0.05f, 0.05f, 0.07f, 1.0f);

        // 飾った「もふもふ荘」がそのまま対局の会場になる
        m_club = Game::Clubhouse::Load();
        m_room.Build(m_scene, m_club);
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
        if(m_settings.humanSeat >= 0 && m_settings.showTells) {
            std::vector<bool> relaxed;    // 好きな家具があると、くつろいでくせが出やすい
            for(const auto& info : seated) {
                relaxed.push_back(m_club.HasFavoriteOf(info.id));
            }
            m_presenter.EnableTells(m_settings.seed, relaxed, m_settings.testTells);
        }
        if(m_settings.humanSeat >= 0) {
            m_request = UI::MakeRequestCard(m_scene, m_club.CurrentRequest(), hlslpp::float2(1114, 36), false, 20);
        }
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
            if(m_autoConfirm > 5.0f) {
                m_autoConfirm = 0.0f;
                m_driver->Confirm();
            }
        }
        m_input.Update(*m_driver, m_presenter.Table());
        m_driver->Update(deltaTime);
        if(m_driver->IsFinished() && !m_bondGrown) {
            m_bondGrown = true;
            GrowFriendship();
            BringSouvenirs();
        }
        RefreshRequest();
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

    void GameScene::BringSouvenirs() {
        if(m_settings.humanSeat < 0 || !m_settings.keepBond) {
            return;
        }
        const Game::Request&    request = m_club.CurrentRequest();
        const Game::MatchReward reward  = m_club.Receive(m_driver->Tally(), m_settings.seed);
        if(!m_club.Save()) {
            Tsukino::Core::Log::Warn("GameScene: could not save the clubhouse");
        }
        std::string text = "Souvenir:";
        for(int i = 0; i < Game::kMaterialCount; ++i) {
            text += std::string(" ") + Game::MaterialId(static_cast<Game::Material>(i)) + "+" + std::to_string(reward.materials[i]);
        }
        Tsukino::Core::Log::Info(text + " / request " + request.id + (reward.requestMet ? " met" : " not met") + ", next " + m_club.CurrentRequest().id);
        m_presenter.Result().ShowSouvenir(reward.materials, "この半荘のおみやげ");
        m_presenter.Result().ShowRequest(request, reward.requestMet);
    }

    void GameScene::RefreshRequest() {
        // 終局の後は、もう次のお願いに替わっている
        if(m_settings.humanSeat < 0 || m_requestMet || m_driver->IsFinished() || !m_club.CurrentRequest().met(m_driver->Tally())) {
            return;
        }
        m_requestMet = true;
        UI::SetText(m_scene, m_request.goal, "お願い かなった！");
        UI::SetSoftColor(m_scene, m_request.soft, UI::Theme::Mint());
        UI::Motion::Bump(m_scene.GetRegistry(), m_request.soft.body, 0.25f);
    }

    void GameScene::OnExit() { Tsukino::Core::Log::Info("GameScene: exit"); }
}    // namespace Mahjong::Scenes
