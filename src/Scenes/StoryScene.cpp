//-------------------------------------------------------------
//! @file    StoryScene.cpp
//! @brief   おはなしを読む画面の実装
//-------------------------------------------------------------
#include "Scenes/StoryScene.hpp"

#include "Game/Friendship.hpp"
#include "Scenes/SelectScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/ToonPaint.hpp"

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <memory>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;
using hlslpp::float3;

namespace Mahjong::Scenes {
    namespace {
        constexpr float kPi               = 3.14159265358979f;
        constexpr float kStageY           = 0.72f;
        constexpr float kPairX            = 0.27f;    // ふたりで並ぶときの左右の位置
        constexpr float kOutsideX         = 1.3f;     // 画面の外
        constexpr float kLettersPerSecond = 32.0f;

        bool IsLetterHead(char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }

        int CountLetters(const std::string& text) { return static_cast<int>(std::count_if(text.begin(), text.end(), IsLetterHead)); }

        //! 先頭から count 文字（UTF-8 の途中で切らない）
        std::string Head(const std::string& text, int count) {
            std::size_t i = 0;
            for(; i < text.size(); ++i) {
                if(IsLetterHead(text[i]) && count-- == 0) {
                    break;
                }
            }
            return text.substr(0, i);
        }

        View::Mood ToMood(Character::Feeling feeling) {
            switch(feeling) {
                case Character::Feeling::Thinking: return View::Mood::Thinking;
                case Character::Feeling::Excited: return View::Mood::Excited;
                case Character::Feeling::Happy: return View::Mood::Happy;
                case Character::Feeling::Sad: return View::Mood::Sad;
                case Character::Feeling::Surprised: return View::Mood::Surprised;
                default: return View::Mood::Neutral;
            }
        }
    }    // namespace

    void StoryScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, float2(1280, 720));
        m_sounds.Load(m_scene);

        const auto& all  = Character::AllCharacters();
        const auto& info = all.at(m_character);
        m_episode        = &Character::EpisodesOf(info.id).at(m_episodeIndex);
        View::BuildCounterStage(m_scene);
        m_self.Initialize(m_scene, info, info.accent);
        const auto guest = std::find_if(all.begin(), all.end(), [this](const auto& c) { return c.id == m_episode->guest; });
        if(guest != all.end()) {
            m_guestInfo = &*guest;
            m_guest.Initialize(m_scene, *guest, guest->accent);
        }
        m_guestX = kOutsideX;

        auto& registry = m_scene.GetRegistry();
        // どこを押しても進むように、見えない板を画面いっぱいに敷く
        m_screen = CreateUIPanel(m_scene, float2(0, 0), float2(1280, 720), hlslpp::float4(1, 1, 1, 0), entt::null, 0, true);

        const auto title = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 48), float2(500, 66), UI::Theme::Hiyoko(), entt::null, 20);
        UI::MakeLabel(m_scene, "第" + std::to_string(m_episodeIndex + 1) + "話　" + m_episode->title, float2(0, -3), float2(490, 66), 0.72f, title.body, 23);
        UI::Motion::IdleStyle style = UI::Motion::Bouncy();
        style.tiltDeg               = -1.2f;
        UI::Motion::Idle(registry, title.body, style, 5000);
        m_skip = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "とばす", float2(1176, 48), float2(150, 54), UI::Theme::Milk(), entt::null, 20, 0.56f);
        style.tiltDeg = 2.0f;
        UI::Motion::Idle(registry, m_skip.soft.body, style, 5001);

        m_window = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(640, 578), float2(1060, 210), UI::Theme::Cream(), entt::null, 10);
        UI::Motion::Idle(registry, m_window.body, UI::Motion::Gentle(), 5002);
        m_ribbon      = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-390, -100), float2(220, 62), UI::Theme::Sakura(), m_window.body, 13);
        m_ribbonText  = UI::MakeLabel(m_scene, "", float2(0, -3), float2(220, 62), 0.8f, m_ribbon.body, 16);
        style.tiltDeg = -2.5f;
        UI::Motion::Idle(registry, m_ribbon.body, style, 5003);

        // 文字は左上から順に出す（中央そろえだと、出ている途中で動いてしまう）
        m_text                = UI::MakeLabel(m_scene, "", float2(10, 14), float2(880, 120), 0.86f, m_window.body, 14);
        auto& font            = registry.GetComponent<Tsukino::BuiltIn::ECS::FontComponent>(m_text);
        font.horizontalAlign  = Tsukino::BuiltIn::ECS::HorizontalAlign::Left;
        font.verticalAlign    = Tsukino::BuiltIn::ECS::VerticalAlign::Top;

        m_next = UI::MakeSoft(m_scene, UI::Skin::Paw, float2(474, 58), float2(44, 46), UI::Theme::Hiyoko(), m_window.body, 15);
        UI::Motion::Idle(registry, m_next.body, UI::Motion::Floaty(), 5004);

        ShowLine();
        Tsukino::Core::Log::Info("StoryScene: " + info.id + " " + std::to_string(m_episodeIndex + 1));
    }

    void StoryScene::ShowLine() {
        using Character::Speaker;
        const Character::StoryLine& line = m_episode->lines[m_line];
        m_letters                        = CountLetters(line.text);
        m_shown                          = 0;
        m_typed                          = 0.0f;
        m_waited                         = 0.0f;
        UI::SetText(m_scene, m_text, "");
        UI::SetVisible(m_scene, m_next.node, false);
        UI::SetVisible(m_scene, m_ribbon.node, line.speaker != Speaker::Narration);
        Tsukino::Core::Log::Info("Story: line " + std::to_string(m_line + 1));
        if(line.speaker == Speaker::Narration) {
            return;
        }
        const bool  self    = line.speaker == Speaker::Self;
        const auto& speaker = self ? Character::AllCharacters()[m_character] : *m_guestInfo;
        m_guestIn           = m_guestIn || !self;
        UI::SetText(m_scene, m_ribbonText, speaker.name);
        UI::SetSoftColor(m_scene, m_ribbon, UI::Theme::Hex(speaker.accent));
        UI::Motion::Bump(m_scene.GetRegistry(), m_ribbon.body, 0.12f);

        View::Mascot& mascot = self ? m_self : m_guest;
        // 手を上げて喜ぶ動きは短めに。ほかの表情は次の行まで続ける
        const float seconds = line.feeling == Character::Feeling::Happy ? 1.5f : line.feeling == Character::Feeling::Surprised ? 1.2f : 30.0f;
        mascot.React(ToMood(line.feeling), seconds);
        mascot.Talk(static_cast<float>(m_letters) / kLettersPerSecond);
    }

    void StoryScene::Finish(EngineAPI& api) {
        if(!m_autoPlay) {
            const std::string& id   = Character::AllCharacters()[m_character].id;
            auto               book = Game::FriendshipBook::Load();
            book.MarkRead(id, m_episodeIndex);
            if(!book.Save()) {
                Tsukino::Core::Log::Warn("StoryScene: could not save the friendship record");
            }
        }
        Tsukino::Core::Log::Info("StoryScene: finished");
        api.ChangeScene(std::make_unique<SelectScene>(false, m_character));
    }

    void StoryScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);

        // 登場した子の場所を空けるように、なめらかに寄る
        const float follow = 1.0f - std::exp(-5.0f * deltaTime);
        m_selfX += ((m_guestIn ? -kPairX : 0.0f) - m_selfX) * follow;
        m_guestX += ((m_guestIn ? kPairX : kOutsideX) - m_guestX) * follow;
        m_self.PlaceAt(float3(m_selfX, kStageY, 0), kPi + m_selfX * 0.9f);
        m_self.Update(deltaTime);
        if(m_guestInfo != nullptr) {
            m_guest.PlaceAt(float3(m_guestX, kStageY, 0), kPi + m_guestX * 0.9f);
            m_guest.Update(deltaTime);
        }

        const std::string& text = m_episode->lines[m_line].text;
        if(IsTyping()) {
            m_typed += deltaTime * kLettersPerSecond;
            const int shown = std::min(static_cast<int>(m_typed), m_letters);
            if(shown != m_shown) {
                m_shown = shown;
                UI::SetText(m_scene, m_text, Head(text, m_shown));
            }
            if(!IsTyping()) {
                UI::SetVisible(m_scene, m_next.node, true);
            }
        } else {
            m_waited += deltaTime;
        }

        if(UI::Clicked(m_scene, m_skip.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            Finish(api);
            return;
        }
        const bool pressed = UI::Clicked(m_scene, m_screen);
        if(pressed && IsTyping()) {
            m_shown = m_letters;
            UI::SetText(m_scene, m_text, text);
            UI::SetVisible(m_scene, m_next.node, true);
        } else if(pressed || (m_autoPlay && m_waited > 1.0f)) {
            m_sounds.Play(View::Sfx::Button, 0.3f);
            if(++m_line >= m_episode->lines.size()) {
                --m_line;
                Finish(api);
                return;
            }
            ShowLine();
        }
    }
}    // namespace Mahjong::Scenes
