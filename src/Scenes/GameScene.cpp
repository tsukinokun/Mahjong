//-------------------------------------------------------------
//! @file    GameScene.cpp
//! @brief   対局シーンの実装
//-------------------------------------------------------------
#include "Scenes/GameScene.hpp"

#include "Game/Achievements.hpp"
#include "Game/Arrivals.hpp"
#include "Game/Clubhouse.hpp"
#include "Game/Friendship.hpp"
#include "Game/Records.hpp"
#include "Scenes/ChallengeScene.hpp"
#include "Scenes/ReplayScene.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/TableLayout.hpp"
#include "View/ToonPaint.hpp"

#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>
#include <Tsukino/Renderer/Renderer.hpp>

#include <algorithm>
#include <ctime>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::Scenes {
    namespace {
        //! 保存した記録から見て、まだ来ていない子
        std::set<std::string> LoadAway(const Game::Clubhouse& club) {
            auto records = Game::Records::Load();
            records.Adopt(club.Keepsakes());
            return Game::AwayCharacters({records, club, Game::FriendshipBook::Load()});
        }

        //! 保存した記録から見て、目標に届いている実績
        std::set<std::string> LoadMet(const Game::Clubhouse& club) {
            auto records = Game::Records::Load();
            records.Adopt(club.Keepsakes());
            return Game::MetAchievements({records, club, Game::FriendshipBook::Load()});
        }
        std::string Now() {
            const std::time_t now = std::time(nullptr);
            std::tm           local{};
            localtime_s(&local, &now);
            char text[32];
            std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M", &local);
            return text;
        }
    }    // namespace

    Tsukino::ECS::Entity BuildMatchRoom(Tsukino::ECS::Scene& scene, const Game::Clubhouse& club, View::ClubRoom& room) {
        // 自家（席0）の目線。向かいと左右のキャラの頭まで入るように引く
        const auto camera = AddCamera(scene, hlslpp::float3(0.0f, View::Eye::Y, View::Eye::Z), hlslpp::float3(0.0f, View::Eye::TargetY, 0.0f));
        scene.GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::CameraComponent>(camera).fov = View::Eye::Fov;
        View::AddRoomLight(scene, hlslpp::float3(0.3f, -1.0f, 0.45f));
        GetEngineContext(scene).renderer->SetClearColor(0.05f, 0.05f, 0.07f, 1.0f);

        // 飾った「もふもふ荘」がそのまま対局の会場になる
        room.Build(scene, club, View::ClubRoom::Layout::Match);
        return camera;
    }

    void GameScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        m_rules     = m_settings.rules;
        m_challenge = Game::FindChallenge(m_settings.challenge);
        m_club      = Game::Clubhouse::Load();
        m_camera    = BuildMatchRoom(m_scene, m_club, m_room);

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
        std::array<int, Game::kThemeCount> themes{};
        for(int i = 0; i < Game::kThemeCount; ++i) {
            themes[i] = m_club.ThemeCount(static_cast<Game::Theme>(i));
        }
        m_driver->SetRoom(themes);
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
        if(m_challenge != nullptr) {
            m_request       = UI::MakeChallengeCard(m_scene, *m_challenge, hlslpp::float2(1066, 36), 20);
            m_challengeText = UI::ChallengeProgress(*m_challenge, m_driver->Tally());
            m_presenter.Result().SetExitLabel("けいじばんへ");
        } else if(m_settings.humanSeat >= 0 && !m_rules.singleRound) {    // 一局戦では、お願いは進まない
            m_request = UI::MakeRequestCard(m_scene, m_club.CurrentRequest(), hlslpp::float2(1114, 36), false, 20);
        }
        m_input.Initialize(m_scene, m_camera, &m_presenter.Sounds());
        m_input.SetAutoPlay(m_settings.autoHuman);
        if(m_settings.humanSeat >= 0) {
            m_input.SetAssist(m_settings.assist, seated.at(m_settings.humanSeat).id, [this](const std::string& text) { m_presenter.Advise(text); });
        }
        if(m_settings.humanSeat >= 0) {
            m_help.Initialize(m_scene, m_rules.playerCount, &m_presenter.Sounds());
        }
        m_rivers.Initialize(m_scene, seated, m_settings.humanSeat, &m_presenter.Sounds());
        m_leave.Initialize(m_scene, m_settings.humanSeat >= 0 && m_settings.keepBond, &m_presenter.Sounds());
        Tsukino::Core::Log::Info("GameScene: initialized (seed " + std::to_string(m_settings.seed) + ", human " +
                                 std::to_string(m_settings.humanSeat) + ")");
    }

    void GameScene::Leave(EngineAPI& api) {
        if(m_challenge != nullptr) {
            api.ChangeScene(std::make_unique<ChallengeScene>(m_settings.cast[1], m_settings.cast[0]));
            return;
        }
        api.ChangeScene(std::make_unique<TitleScene>());
    }

    void GameScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        m_presenter.Update(deltaTime);

        const auto* keys    = GetEngineContext(m_scene).inputSystem;
        auto        pressed = [keys](Tsukino::Input::KeyCode key) { return keys != nullptr && keys->IsKeyPressed(key); };

        // 途中でやめる。確かめている間は対局を止める
        bool escape = pressed(Tsukino::Input::KeyCode::Escape);
        if(escape && m_rivers.IsOpen()) {    // 一覧が出ていれば、まずそれを閉じる
            m_rivers.Close();
            escape = false;
        }
        const bool wasAsking = m_leave.IsOpen();
        if(m_leave.Update(!m_driver->IsFinished(), escape)) {
            Tsukino::Core::Log::Info("GameScene: left the match");
            Leave(api);
            return;
        }
        if(wasAsking || m_leave.IsOpen()) {
            return;
        }

        if(m_presenter.Result().ReviewClicked()) {
            m_presenter.Sounds().Play(View::Sfx::Button, 0.6f);
            if(auto review = Game::MakeReview(m_kifu.kifu)) {
                api.ChangeScene(std::make_unique<ReplayScene>(std::move(m_kifu), std::move(*review), false));
                return;
            }
            Tsukino::Core::Log::Warn("GameScene: the match could not be replayed");
        }

        // 結果画面のボタン（次へ／タイトルへ）。Space は、演出の途中なら飛ばし、出そろっていれば押す
        bool next = m_presenter.Result().ButtonClicked();
        if(m_settings.humanSeat >= 0 && pressed(Tsukino::Input::KeyCode::Space)) {
            next = next || m_presenter.Result().ButtonReady();
            m_presenter.Result().Skip();
        }
        if(next) {
            m_presenter.Sounds().Play(View::Sfx::Button, 0.6f);
            if(m_driver->IsFinished()) {
                Leave(api);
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
        m_input.SetKeysEnabled(!m_rivers.IsOpen());
        if(m_settings.humanSeat >= 0 && !m_driver->IsFinished()) {
            m_help.Update(m_driver->GetMatch().RoundsPlayed(), !m_rivers.IsOpen());
            m_input.SetAutoHelp(m_help.State());
        }
        m_input.Update(*m_driver, m_presenter.Table());
        m_driver->Update(deltaTime);
        // 捨て牌の一覧。鳴きやロンを選ぶ場面になったら1度閉じて、ボタンを見落とさないようにする（開き直すのは自由）
        const bool choosing = m_input.IsChoosingCall();
        if(choosing && !m_choosingCall) {
            m_rivers.Close();
        }
        m_choosingCall     = choosing;
        const Round* round = m_driver->GetMatch().CurrentRoundPtr();
        m_rivers.Update(m_presenter.Table(), round != nullptr && !round->IsFinished());
        if(m_driver->IsFinished() && !m_bondGrown) {
            m_bondGrown = true;
            GrowFriendship();
            BringSouvenirs();
            TellAchievements();
            KeepKifu();
        }
        RefreshRequest();
    }

    void GameScene::GrowFriendship() {
        if(m_settings.humanSeat < 0 || !m_settings.keepBond) {
            return;
        }
        m_awayBefore     = LoadAway(m_club);
        m_metBefore      = LoadMet(m_club);
        const auto& all  = Character::AllCharacters();
        const auto& self = all.at(m_settings.cast[m_settings.humanSeat]);
        auto        book = Game::FriendshipBook::Load();
        int         gain = 0;
        bool        up   = false;
        for(const Standing& s : m_driver->GetMatch().Standings()) {
            if(s.seat == m_settings.humanSeat) {
                gain = m_rules.singleRound ? Game::kSingleRoundGain : Game::PartnerGain(s.rank);
                up   = book.Add(self.id, gain);
            } else {
                book.Add(all.at(m_settings.cast[s.seat]).id, m_rules.singleRound ? Game::kSingleRoundRivalGain : Game::RivalGain());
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
        auto                 records = Game::Records::Load();
        const Game::Request& request = m_club.CurrentRequest();
        Game::MatchReward    reward  = m_challenge != nullptr || m_rules.singleRound ? m_club.ReceiveChallenge(m_driver->Tally()) : m_club.Receive(m_driver->Tally(), m_settings.seed, m_awayBefore);
        records.Add(m_driver->Tally(), reward.requestMet);
        if(m_challenge != nullptr) {
            SettleChallenge(records, reward);
        }
        if(!m_club.Save()) {
            Tsukino::Core::Log::Warn("GameScene: could not save the clubhouse");
        }
        if(!records.Save()) {
            Tsukino::Core::Log::Warn("GameScene: could not save the records");
        }
        Tsukino::Core::Log::Info("Records: match " + std::to_string(records.matches) + ", wins " + std::to_string(records.wins) + ", yaku " + std::to_string(records.FoundYaku()));
        std::string text = "Souvenir:";
        for(int i = 0; i < Game::kMaterialCount; ++i) {
            text += std::string(" ") + Game::MaterialId(static_cast<Game::Material>(i)) + "+" + std::to_string(reward.materials[i]);
        }
        Tsukino::Core::Log::Info(text + " / request " + request.id + (reward.requestMet ? " met" : " not met") + ", next " + m_club.CurrentRequest().id);
        m_presenter.Result().ShowSouvenir(reward.materials, m_rules.singleRound ? "この局のおみやげ" : "この半荘のおみやげ");
        if(m_challenge == nullptr && !m_rules.singleRound) {
            m_presenter.Result().ShowRequest(request, reward.requestMet);
        }

        // 図鑑や仲良し度の条件が、この半荘で満たされた
        const auto away = LoadAway(m_club);
        std::string who;
        for(const auto& c : Character::AllCharacters()) {
            if(m_awayBefore.contains(c.id) && !away.contains(c.id)) {
                who += (who.empty() ? "" : "と") + c.name;
                Tsukino::Core::Log::Info("Arrival: " + c.id);
            }
        }
        if(!who.empty()) {
            m_presenter.Result().ShowNews(who + "が、もふもふ荘にやって来た！");
        }
    }

    void GameScene::TellAchievements() {
        if(m_settings.humanSeat < 0 || !m_settings.keepBond) {
            return;
        }
        const auto               met = LoadMet(m_club);
        std::vector<std::string> names;
        for(const Game::Achievement& a : Game::AllAchievements()) {
            if(met.contains(a.id) && !m_metBefore.contains(a.id)) {
                names.push_back(a.name);
                Tsukino::Core::Log::Info("Achievement: " + a.id);
            }
        }
        m_presenter.Result().ShowAchievements(names);
    }

    void GameScene::KeepKifu() {
        if(m_settings.humanSeat < 0 || !m_settings.keepBond) {
            return;
        }
        Game::Kifu& kifu = m_kifu.kifu;
        kifu.rules       = m_rules;
        kifu.seed        = m_settings.seed;
        kifu.cast        = m_settings.cast;
        kifu.humanSeat   = m_settings.humanSeat;
        kifu.date        = Now();
        kifu.challenge   = m_settings.challenge;
        kifu.actions     = m_driver->Actions();
        for(const Standing& s : m_driver->GetMatch().Standings()) {
            kifu.points[s.seat] = s.points;
            kifu.rank           = s.seat == m_settings.humanSeat ? s.rank : kifu.rank;
        }
        m_kifu.path = Game::StoreKifu(kifu);
        if(m_kifu.path.empty()) {
            Tsukino::Core::Log::Warn("GameScene: could not save the kifu");
        } else {
            Tsukino::Core::Log::Info("Kifu: saved " + m_kifu.path + " (" + std::to_string(kifu.actions.size()) + " actions)");
        }
        m_presenter.Result().ShowReviewButton();
    }

    void GameScene::SettleChallenge(Game::Records& records, Game::MatchReward& reward) {
        const auto  result = Game::SettleChallenge(*m_challenge, m_driver->Tally(), records, m_club);
        std::string text   = "「" + m_challenge->title + "」　";
        if(result.first) {
            reward.materials[static_cast<int>(m_challenge->reward)] += m_challenge->RewardCount();
            const Game::Furniture* prize = Game::FindFurniture(m_challenge->prize);
            text += prize != nullptr ? "達成！ " + prize->name + "をもらった！" : "達成！ お礼をもらったよ！";
        } else {
            text += result.met ? "また達成！ さすがだね" : "ざんねん、また挑戦してね";
        }
        m_presenter.Result().ShowChallenge(text, result.met);
        Tsukino::Core::Log::Info("Challenge: " + m_challenge->id + (result.met ? result.first ? " cleared" : " cleared again" : " failed"));
    }

    void GameScene::RefreshRequest() {
        if(m_challenge != nullptr) {
            const Game::MatchTally& tally  = m_driver->Tally();
            const bool              met    = m_challenge->IsMet(tally);
            const bool              failed = m_challenge->failed && m_challenge->failed(tally);
            const std::string       text   = met ? "挑戦状　たっせい！" : UI::ChallengeProgress(*m_challenge, tally);
            if(text != m_challengeText || (failed && !m_requestMet)) {
                m_requestMet    = failed;    // 失敗の色は1度だけ付ける
                m_challengeText = text;
                UI::SetText(m_scene, m_request.goal, text);
                UI::SetSoftColor(m_scene, m_request.soft, met ? UI::Theme::Mint() : failed ? UI::Theme::Hex(0xD9CDBF) : UI::Theme::Cream());
                UI::Motion::Bump(m_scene.GetRegistry(), m_request.soft.body, 0.2f);
            }
            return;
        }
        // 終局の後は、もう次のお願いに替わっている
        if(m_settings.humanSeat < 0 || m_rules.singleRound || m_requestMet || m_driver->IsFinished() || !m_club.CurrentRequest().met(m_driver->Tally())) {
            return;
        }
        m_requestMet = true;
        UI::SetText(m_scene, m_request.goal, "お願い かなった！");
        UI::SetSoftColor(m_scene, m_request.soft, UI::Theme::Mint());
        UI::Motion::Bump(m_scene.GetRegistry(), m_request.soft.body, 0.25f);
    }

    void GameScene::OnExit() { Tsukino::Core::Log::Info("GameScene: exit"); }
}    // namespace Mahjong::Scenes
