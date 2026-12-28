//-------------------------------------------------------------
//! @file    TitleScene.cpp
//! @brief   タイトル画面の実装
//-------------------------------------------------------------
#include "Scenes/TitleScene.hpp"

#include "Game/Achievements.hpp"
#include "Scenes/AlbumScene.hpp"
#include "Scenes/ChallengeScene.hpp"
#include "Scenes/ClubScene.hpp"
#include "Scenes/GameScene.hpp"
#include "Scenes/PracticeScene.hpp"
#include "Scenes/SelectScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "UI/Widgets.hpp"

#include <Tsukino/Core/Window.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <ctime>
#include <memory>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::Scenes {
    namespace {
        //! 飾りの小物（位置・大きさ・色の番号）。わざと不揃いに置く
        struct DecorSpot {
            float x, y, size;
            int   color;
        };
        const DecorSpot kSparkles[] = {
            {180, 120, 34, 0}, {1090, 96, 26, 1}, {1180, 300, 38, 2}, {96, 420, 24, 1},  {300, 610, 30, 2},
            {1010, 660, 26, 0}, {420, 80, 20, 2}, {880, 250, 22, 0}, {1200, 540, 20, 1}, {60, 230, 18, 2},
        };

        hlslpp::float4 DecorColor(int index) {
            switch(index) {
                case 0: return UI::Theme::Sakura();
                case 1: return UI::Theme::Mint();
                default: return UI::Theme::Hiyoko();
            }
        }
    }    // namespace

    void TitleScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, hlslpp::float2(1280, 720));
        m_sounds.Load(m_scene);
        m_user = Game::LoadSettings();
        // 背景は画面いっぱいのクリーム色の板（クリアの色は 3D の色の調整を通って暗く見えるため）
        CreateUIPanel(m_scene, hlslpp::float2(0, 0), hlslpp::float2(1280, 720), UI::Theme::Cream(), entt::null, 0);

        auto&         registry = m_scene.GetRegistry();
        std::uint32_t seed     = 1;
        float         delay    = 0.05f;

        // 奥の大きな丸（ゆっくり漂う）
        const hlslpp::float4 bubbles[]    = {UI::Theme::Hex(0xFDE3E6), UI::Theme::Hex(0xDDF3EA), UI::Theme::Hex(0xEDE6FB)};
        const hlslpp::float2 bubblePos[]  = {hlslpp::float2(150, 640), hlslpp::float2(1160, 150), hlslpp::float2(1120, 640)};
        const float          bubbleSize[] = {260, 220, 180};
        for(int i = 0; i < 3; ++i) {
            // 線の無い塗りだけの丸にして、手前の部品より目立たせない
            const auto bubble = UI::MakeDecor(m_scene, "Disc", bubblePos[i], hlslpp::float2(bubbleSize[i], bubbleSize[i]), bubbles[i], entt::null, 1);
            UI::Motion::IdleStyle style = UI::Motion::Floaty();
            style.floatPx               = 10.0f;
            style.period                = 5.0f;
            UI::Motion::Idle(registry, bubble, style, seed++);
        }

        // ゆっくり降る牌（奥ほど小さく）
        {
            static constexpr TileType kTypes[] = {0, 13, 22, 27, 31, 32, 33, 4, 17, 25};
            const float               xs[]     = {90, 250, 395, 905, 1050, 1200, 330, 980, 700, 1130};
            for(int i = 0; i < 10; ++i) {
                const float height = 34.0f + static_cast<float>((i * 5) % 4) * 9.0f;
                Tile        tile;
                tile.type               = kTypes[i];
                tile.red                = i == 9;
                const UI::TileChip chip = UI::MakeTileChip(m_scene, tile, hlslpp::float2(xs[i], 0.0f), height, entt::null, 2);
                const float        secs = 16.0f - height * 0.12f + static_cast<float>(i % 3) * 1.5f;
                UI::Motion::Fall(registry, chip.soft.body, -80.0f, 800.0f, secs, secs * static_cast<float>(i) / 10.0f, 14.0f);
            }
        }

        // きらきら
        for(const DecorSpot& spot : kSparkles) {
            const auto decor = UI::MakeDecor(m_scene, "Sparkle", hlslpp::float2(spot.x, spot.y), hlslpp::float2(spot.size, spot.size),
                                             DecorColor(spot.color), entt::null, 3);
            UI::Motion::Twinkle(registry, decor, seed++);
        }

        // ロゴ: 1 文字ずつ色の違う丸に乗せ、別々にふわふわさせる
        const char*          letters[]    = {"麻", "雀"};
        const hlslpp::float2 letterPos[]  = {hlslpp::float2(548, 190), hlslpp::float2(728, 204)};
        const hlslpp::float4 letterBack[] = {UI::Theme::Sakura(), UI::Theme::Mint()};
        const float          letterTilt[] = {-5.0f, 4.0f};
        for(int i = 0; i < 2; ++i) {
            const UI::Soft soft  = UI::MakeSoft(m_scene, UI::Skin::Circle, letterPos[i], hlslpp::float2(176, 186), letterBack[i], entt::null, 5);
            const auto     label = UI::MakeLabel(m_scene, letters[i], hlslpp::float2(0, -8), hlslpp::float2(176, 176), 2.5f, soft.body, 7);
            UI::SetOutline(m_scene, label, UI::Theme::Milk(), 6.0f);
            UI::Motion::IdleStyle style = UI::Motion::Floaty();
            style.tiltDeg               = letterTilt[i];
            UI::Motion::Idle(registry, soft.body, style, seed++);
            UI::Motion::PopIn(registry, soft.body, delay);
            m_logo[i] = soft.body;
            delay += 0.12f;
        }

        // 肉球のはんこ
        {
            const UI::Soft paw = UI::MakeSoft(m_scene, UI::Skin::Paw, hlslpp::float2(845, 112), hlslpp::float2(64, 66), UI::Theme::Hiyoko(), entt::null, 8);
            UI::Motion::IdleStyle style = UI::Motion::Bouncy();
            style.tiltDeg               = 18.0f;
            style.swayDeg               = 6.0f;
            UI::Motion::Idle(registry, paw.body, style, seed++);
            UI::Motion::PopIn(registry, paw.body, delay + 0.2f);
        }

        // 副題のリボン
        {
            const UI::Soft ribbon =
                UI::MakeSoft(m_scene, UI::Skin::Pill, hlslpp::float2(640, 330), hlslpp::float2(300, 58), UI::Theme::Lavender(), entt::null, 5);
            m_subtitle = UI::MakeLabel(m_scene, m_user.FormatName(), hlslpp::float2(0, -3), hlslpp::float2(300, 58),
                                       0.62f, ribbon.body, 7);
            UI::Motion::IdleStyle style = UI::Motion::Bouncy();
            style.tiltDeg               = -1.5f;
            UI::Motion::Idle(registry, ribbon.body, style, seed++);
            UI::Motion::PopIn(registry, ribbon.body, delay);
            delay += 0.15f;
            // 人数はここで切り替えられる
            const char* const names[] = {"4人", "3人"};
            for(int i = 0; i < 2; ++i) {
                m_players[i]  = UI::MakeSoftButton(m_scene, UI::Skin::Pill, names[i], hlslpp::float2(852.0f + 94.0f * static_cast<float>(i), 332.0f), hlslpp::float2(86, 52),
                                                   UI::Theme::Milk(), entt::null, 20, 0.56f);
                style.tiltDeg = i == 0 ? 2.0f : -2.0f;
                UI::Motion::Idle(registry, m_players[i].soft.body, style, seed++);
                UI::Motion::PopIn(registry, m_players[i].soft.body, delay);
            }
            RefreshFormat();
        }

        // 雲のボタン。大きさと高さを少しずつ変える
        auto cloud = [&](const char* text, const hlslpp::float2& center, float width, const hlslpp::float4& color, float textScale, float tilt) {
            const hlslpp::float2 size(width, width * 150.0f / 320.0f);
            UI::SoftButton       button = UI::MakeSoftButton(m_scene, UI::Skin::Cloud, text, center, size, color, entt::null, 20, textScale);
            UI::SetPosition(m_scene, button.label, hlslpp::float2(0, float(size.y) * 0.1f));    // 雲のふくらみの分だけ下げる
            UI::Motion::IdleStyle style = UI::Motion::Bouncy();
            style.tiltDeg               = tilt;
            UI::Motion::Idle(registry, button.soft.body, style, seed++);
            UI::Motion::PopIn(registry, button.soft.body, delay);
            delay += 0.1f;
            return button;
        };
        m_play  = cloud("対局開始", hlslpp::float2(640, 452), 300.0f, UI::Theme::Sakura(), 1.0f, 1.5f);
        m_watch = cloud("観戦", hlslpp::float2(408, 604), 206.0f, UI::Theme::Mint(), 0.85f, -2.0f);
        m_club  = cloud("もふもふ荘", hlslpp::float2(640, 596), 262.0f, UI::Theme::Hiyoko(), 0.8f, 1.0f);
        m_quit  = cloud("終了", hlslpp::float2(862, 608), 184.0f, UI::Theme::Milk(), 0.75f, 2.5f);

        // 設定のボタンと画面
        m_settingsButton = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "せってい", hlslpp::float2(1150, 664), hlslpp::float2(170, 56),
                                              UI::Theme::Lavender(), entt::null, 20, 0.6f);
        UI::Motion::IdleStyle gear = UI::Motion::Bouncy();
        gear.tiltDeg               = -3.0f;
        UI::Motion::Idle(registry, m_settingsButton.soft.body, gear, seed++);
        UI::Motion::PopIn(registry, m_settingsButton.soft.body, delay);
        // アルバム。受け取れるお礼があれば、数を付ける
        m_album = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "アルバム", hlslpp::float2(134, 660), hlslpp::float2(180, 60), UI::Theme::Sakura(), entt::null, 20, 0.62f);
        gear.tiltDeg = 3.0f;
        UI::Motion::Idle(registry, m_album.soft.body, gear, seed++);
        UI::Motion::PopIn(registry, m_album.soft.body, delay);
        m_challenge  = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "挑戦状", hlslpp::float2(146, 582), hlslpp::float2(170, 60), UI::Theme::Mint(), entt::null, 20, 0.62f);
        gear.tiltDeg = -2.0f;
        UI::Motion::Idle(registry, m_challenge.soft.body, gear, seed++);
        UI::Motion::PopIn(registry, m_challenge.soft.body, delay);
        m_practice   = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "れんしゅう", hlslpp::float2(136, 504), hlslpp::float2(176, 60), UI::Theme::Hiyoko(), entt::null, 20, 0.58f);
        gear.tiltDeg = 2.0f;
        UI::Motion::Idle(registry, m_practice.soft.body, gear, seed++);
        UI::Motion::PopIn(registry, m_practice.soft.body, delay);
        const int waiting = Game::CountClaimable({Game::Records::Load(), Game::Clubhouse::Load(), Game::FriendshipBook::Load()});
        if(waiting > 0) {
            const UI::Soft badge = UI::MakeSoft(m_scene, UI::Skin::Circle, hlslpp::float2(82, -24), hlslpp::float2(44, 47), UI::Theme::Ichigo(), m_album.soft.body, 24);
            UI::MakeLabel(m_scene, std::to_string(waiting), hlslpp::float2(0, -2), hlslpp::float2(44, 44), 0.52f, badge.body, 27);
            UI::Motion::Idle(registry, badge.body, UI::Motion::Floaty(), seed++);
        }
        m_settingsPanel.Initialize(m_scene, &m_sounds);
        if(m_openSettingsAtStart) {
            m_settingsPanel.Open(m_user);
        }
    }

    void TitleScene::RefreshFormat() {
        UI::SetText(m_scene, m_subtitle, m_user.FormatName());
        for(int i = 0; i < 2; ++i) {
            UI::SetSoftColor(m_scene, m_players[i].soft, m_user.sanma == (i == 1) ? UI::Theme::Hiyoko() : UI::Theme::Milk());
        }
    }

    void TitleScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);

        // ロゴの字がときどきぴょんと跳ねる（交互に）
        m_logoTimer += deltaTime;
        if(m_logoTimer > 2.4f) {
            m_logoTimer = 0.0f;
            UI::Motion::Bump(m_scene.GetRegistry(), m_logo[m_logoTurn], 0.14f);
            UI::Motion::Wiggle(m_scene.GetRegistry(), m_logo[m_logoTurn], 7.0f);
            m_logoTurn = 1 - m_logoTurn;
        }

        if(m_settingsPanel.IsOpen()) {
            if(m_settingsPanel.Update()) {
                m_user = m_settingsPanel.Settings();
                RefreshFormat();
                UI::Motion::Bump(m_scene.GetRegistry(), m_logo[0], 0.1f);
            }
            return;
        }
        if(UI::Clicked(m_scene, m_settingsButton.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            m_settingsPanel.Open(m_user);
            return;
        }
        for(int i = 0; i < 2; ++i) {
            if(UI::Clicked(m_scene, m_players[i].soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                m_user.sanma = i == 1;
                Game::SaveSettings(m_user);
                RefreshFormat();
                UI::Motion::Bump(m_scene.GetRegistry(), m_players[i].soft.body, 0.2f);
                return;
            }
        }
        const bool play  = UI::Clicked(m_scene, m_play.soft.body);
        const bool watch = UI::Clicked(m_scene, m_watch.soft.body);
        if(play) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<SelectScene>());
            return;
        }
        if(UI::Clicked(m_scene, m_album.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<AlbumScene>());
            return;
        }
        if(UI::Clicked(m_scene, m_challenge.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<ChallengeScene>());
            return;
        }
        if(UI::Clicked(m_scene, m_practice.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<PracticeScene>());
            return;
        }
        if(UI::Clicked(m_scene, m_club.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<ClubScene>());
            return;
        }
        if(watch) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            GameSettings settings;
            settings.seed      = static_cast<std::uint64_t>(std::time(nullptr));
            settings.humanSeat = -1;
            settings.cast      = m_user.cast;
            settings.speed     = m_user.SpeedScale();
            settings.rules     = m_user.Rules();
            api.ChangeScene(std::make_unique<GameScene>(settings));
            return;
        }
        if(UI::Clicked(m_scene, m_quit.soft.body)) {
            GetEngineContext(m_scene).window->RequestClose();
        }
    }
}    // namespace Mahjong::Scenes
