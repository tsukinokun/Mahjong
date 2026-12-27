//-------------------------------------------------------------
//! @file    ChallengeScene.cpp
//! @brief   挑戦状の掲示板の実装
//-------------------------------------------------------------
#include "Scenes/ChallengeScene.hpp"

#include "Character/Characters.hpp"
#include "Game/Arrivals.hpp"
#include "Scenes/GameScene.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <ctime>
#include <memory>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;

namespace Mahjong::Scenes {
    namespace {
        const float2    kLetterSize(386.0f, 334.0f);
        constexpr float kLetterStep = 406.0f;
        constexpr float kLetterY    = 410.0f;
        constexpr float kStripY     = 656.0f;

        hlslpp::float4 White() { return hlslpp::float4(1, 1, 1, 1); }

        UI::Motion::IdleStyle Tilted(UI::Motion::IdleStyle style, float degrees) {
            style.tiltDeg = degrees;
            return style;
        }

        int IndexOf(const std::string& id) {
            const auto& all = Character::AllCharacters();
            return static_cast<int>(std::find_if(all.begin(), all.end(), [&](const auto& c) { return c.id == id; }) - all.begin());
        }

        bool IsRival(const std::string& host, int index) {
            const auto& rivals = Game::ChallengeRivals(host);
            return std::find(rivals.begin(), rivals.end(), Character::AllCharacters()[index].id) != rivals.end();
        }
    }    // namespace

    std::array<int, 4> ChallengeScene::CastFor(const Game::Challenge& challenge, int partner) {
        const int count = static_cast<int>(Character::AllCharacters().size());
        for(int i = 0; i < count && IsRival(challenge.host, partner); ++i) {
            partner = i;    // はじめからいる子（先頭の6匹）の中に、必ず空いている子がいる
        }
        std::array<int, 4> cast{partner, 0, 0, 0};
        for(int i = 0; i < 3; ++i) {
            cast[i + 1] = IndexOf(Game::ChallengeRivals(challenge.host)[i]);
        }
        return cast;
    }

    void ChallengeScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, float2(1280, 720));
        m_sounds.Load(m_scene);
        m_user    = Game::LoadSettings();
        m_club    = Game::Clubhouse::Load();
        m_friends = Game::FriendshipBook::Load();
        m_records = Game::Records::Load();
        m_records.Adopt(m_club.Keepsakes());
        const Game::Progress progress{m_records, m_club, m_friends};
        m_away = Game::AwayCharacters(progress);

        CreateUIPanel(m_scene, float2(0, 0), float2(1280, 720), UI::Theme::Cream(), entt::null, 0);
        auto&                registry = m_scene.GetRegistry();
        const float2         spots[]  = {float2(70, 330), float2(1220, 260), float2(420, 650), float2(1040, 640)};
        const hlslpp::float4 colors[] = {UI::Theme::Hex(0xDDF3EA), UI::Theme::Hex(0xFDE3E6), UI::Theme::Hex(0xFFF0CC), UI::Theme::Hex(0xEDE6FB)};
        const float          sizes[]  = {260, 280, 190, 230};
        for(int i = 0; i < 4; ++i) {
            const auto            bubble = UI::MakeDecor(m_scene, "Disc", spots[i], float2(sizes[i], sizes[i]), colors[i], entt::null, 1);
            UI::Motion::IdleStyle style  = UI::Motion::Floaty();
            style.floatPx                = 10.0f;
            style.period                 = 5.0f;
            UI::Motion::Idle(registry, bubble, style, 8000 + static_cast<std::uint32_t>(i));
        }
        m_pages.resize(Character::AllCharacters().size());
        BuildTop();
        BuildHosts();
        BuildPartner();
        m_toast     = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 238), float2(660, 58), UI::Theme::Hiyoko(), entt::null, 60);
        m_toastText = UI::MakeLabel(m_scene, "", float2(0, -3), float2(640, 56), 0.58f, m_toast.body, 63);
        UI::Motion::Hide(registry, m_toast.body);

        if(m_host < 0) {    // まだ達成していない手紙がひらいている、最初の子
            m_host = 0;
            for(const Game::Challenge& c : Game::AllChallenges()) {
                if(Game::IsChallengeOpen(c, progress) && !m_records.cleared.contains(c.id)) {
                    m_host = IndexOf(c.host);
                    break;
                }
            }
        }
        m_wish = m_wish >= 0 ? m_wish : m_user.cast[0];
        Show(m_host);
        Tsukino::Core::Log::Info("ChallengeScene: initialized (cleared " + std::to_string(m_records.cleared.size()) + ")");
    }

    void ChallengeScene::BuildTop() {
        auto&          registry = m_scene.GetRegistry();
        const UI::Soft title    = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(138, 50), float2(232, 68), UI::Theme::Sakura(), entt::null, 20);
        UI::MakeLabel(m_scene, "挑戦状", float2(0, -3), float2(230, 66), 0.84f, title.body, 23);
        UI::Motion::Idle(registry, title.body, Tilted(UI::Motion::Bouncy(), -2.0f), 8010);
        const UI::Soft count = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 48), float2(330, 54), UI::Theme::Milk(), entt::null, 20);
        UI::MakeLabel(m_scene, "かなえた挑戦状　" + std::to_string(m_records.cleared.size()) + " / " + std::to_string(Game::AllChallenges().size()), float2(0, -2), float2(320, 50), 0.56f,
                      count.body, 23);
        UI::Motion::Idle(registry, count.body, UI::Motion::Gentle(), 8011);
        m_back = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "もどる", float2(1184, 50), float2(140, 58), UI::Theme::Lavender(), entt::null, 20, 0.62f);
        UI::Motion::Idle(registry, m_back.soft.body, Tilted(UI::Motion::Bouncy(), 2.0f), 8012);
    }

    void ChallengeScene::BuildHosts() {
        const auto& all = Character::AllCharacters();
        for(int i = 0; i < static_cast<int>(all.size()); ++i) {
            const bool     away = m_away.contains(all[i].id);
            const float    x    = 640.0f + 118.0f * (static_cast<float>(i) - static_cast<float>(all.size() - 1) * 0.5f);
            UI::SoftButton host = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "", float2(x, 144), float2(92, 96), UI::Theme::Milk(), entt::null, 20);
            UI::MakeDecor(m_scene, "Face_" + all[i].id + "_Calm", float2(0, -4), float2(80, 80), away ? hlslpp::float4(0.16f, 0.10f, 0.10f, 0.55f) : White(), host.soft.body, 24);
            int cleared = 0;
            for(int n = 1; n <= Game::kChallengesPerHost; ++n) {
                cleared += m_records.cleared.contains(all[i].id + std::to_string(n)) ? 1 : 0;
            }
            const UI::Soft tag = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, 46), float2(66, 30), cleared == Game::kChallengesPerHost ? UI::Theme::Hiyoko() : UI::Theme::Milk(), host.soft.body, 26);
            UI::MakeLabel(m_scene, away ? "？" : std::to_string(cleared) + " / 3", float2(0, -1), float2(64, 28), 0.4f, tag.body, 29);
            UI::Motion::Idle(m_scene.GetRegistry(), host.soft.body, UI::Motion::Bouncy(), 8020 + static_cast<std::uint32_t>(i));
            UI::Motion::PopIn(m_scene.GetRegistry(), host.soft.body, 0.03f * static_cast<float>(i));
            m_hosts.push_back(host);
        }
    }

    void ChallengeScene::BuildPartner() {
        auto& registry = m_scene.GetRegistry();
        m_strip        = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(640, kStripY), float2(1130, 90), UI::Theme::Milk(), entt::null, 20);
        UI::Motion::Idle(registry, m_strip.body, UI::Motion::Gentle(), 8040);
        UI::MakeLabel(m_scene, "いっしょに打つ子", float2(118, -3), float2(200, 40), 0.5f, m_strip.body, 23);
        m_previous = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＜", float2(256, -2), float2(58, 62), UI::Theme::Hiyoko(), m_strip.body, 24, 0.7f);
        m_next     = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＞", float2(516, -2), float2(58, 62), UI::Theme::Hiyoko(), m_strip.body, 24, 0.7f);
        for(const auto& info : Character::AllCharacters()) {
            m_partnerFaces.push_back(UI::MakeDecor(m_scene, "Face_" + info.id + "_Happy", float2(330, -8), float2(86, 86), White(), m_strip.body, 24));
        }
        m_partnerName = UI::MakeLabel(m_scene, "", float2(430, -3), float2(120, 40), 0.6f, m_strip.body, 24);
        UI::MakeLabel(m_scene, "相手", float2(-500, -3), float2(80, 40), 0.5f, m_strip.body, 23);
    }

    void ChallengeScene::BuildPage(int host) {
        Page& page = m_pages[host];
        if(page.node != entt::null) {
            return;
        }
        const auto& all = Character::AllCharacters();
        page.node       = UI::MakeNode(m_scene, float2(640, 0));
        for(int i = 0; i < Game::kChallengesPerHost; ++i) {
            BuildLetter(page.letters[i], Game::AllChallenges()[host * Game::kChallengesPerHost + i], kLetterStep * static_cast<float>(i - 1), page.node);
        }
        const auto& rivals = Game::ChallengeRivals(all[host].id);
        for(int i = 0; i < 3; ++i) {
            const float x    = -418.0f + 142.0f * static_cast<float>(i);
            const auto  face = UI::MakeDecor(m_scene, "Face_" + rivals[i] + "_Calm", float2(x, kStripY - 6.0f), float2(68, 68), White(), page.node, 24);
            UI::Motion::Idle(m_scene.GetRegistry(), face, UI::Motion::Bouncy(), 8060 + static_cast<std::uint32_t>(host * 3 + i));
            UI::MakeLabel(m_scene, all[IndexOf(rivals[i])].name, float2(x + 73.0f, kStripY - 3.0f), float2(84, 34), 0.44f, page.node, 24);
        }
    }

    void ChallengeScene::BuildLetter(Letter& letter, const Game::Challenge& challenge, float x, Tsukino::ECS::Entity parent) {
        auto&      registry = m_scene.GetRegistry();
        const bool cleared  = m_records.cleared.contains(challenge.id);
        const auto seed     = 8100 + static_cast<std::uint32_t>(&challenge - Game::AllChallenges().data());
        const auto accent   = UI::Theme::Hex(Character::AllCharacters()[IndexOf(challenge.host)].accent);
        letter.challenge    = &challenge;
        letter.open         = Game::IsChallengeOpen(challenge, {m_records, m_club, m_friends});
        letter.card = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(x, kLetterY), kLetterSize, letter.open ? UI::Theme::Milk() : UI::Theme::Hex(0xE9DFD3), parent, 10, true);
        const auto body = letter.card.body;
        UI::Motion::Idle(registry, body, Tilted(UI::Motion::Gentle(), challenge.number == 2 ? 0.8f : -0.8f), seed);

        const UI::Soft title = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, -150), float2(292, 54), letter.open ? accent : UI::Theme::Hex(0xD9CDBF), body, 13);
        UI::MakeLabel(m_scene, letter.open ? challenge.title : "？？？", float2(0, -3), float2(286, 52), 0.62f, title.body, 16);
        if(!letter.open) {
            const int  level = Game::ChallengeLevel(challenge.number);
            const bool close = m_friends.Level(challenge.host) >= level;    // 仲良しレベルは足りている
            UI::MakeDecor(m_scene, "Paw_Base", float2(0, -30), float2(92, 94), UI::Theme::Hex(0xD0C2B2), body, 13);
            UI::MakeLabel(m_scene, close ? "左の挑戦状をかなえると ひらくよ" : "仲良しレベル" + std::to_string(level) + "で ひらくよ", float2(0, 62), float2(366, 40), 0.54f, body, 13);
            return;
        }
        UI::MakeLabel(m_scene, challenge.line, float2(0, -88), float2(360, 66), 0.54f, body, 13);
        const UI::Soft goal = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, -22), float2(352, 54), UI::Theme::Hiyoko(), body, 13);
        UI::MakeLabel(m_scene, challenge.goal, float2(0, -2), float2(346, 50), 0.6f, goal.body, 16);
        if(!challenge.note.empty()) {
            UI::MakeLabel(m_scene, challenge.note, float2(0, 18), float2(370, 30), 0.46f, body, 13);
        }
        UI::MakeLabel(m_scene, challenge.RuleText(), float2(0, 45), float2(366, 32), 0.52f, body, 13);

        // お礼。はじめてかなえたときだけもらえる
        const Game::Furniture* prize = challenge.prize.empty() ? nullptr : Game::FindFurniture(challenge.prize);
        const float            iconX = prize != nullptr ? -140.0f : -22.0f;
        if(cleared) {
            UI::MakeLabel(m_scene, prize != nullptr ? "もらった：" + prize->name : "お礼は もらったよ", float2(0, 80), float2(340, 34), 0.48f, body, 13);
        } else {
            UI::MakeDecor(m_scene, std::string("Mat_") + Game::MaterialId(challenge.reward), float2(iconX, 79), float2(38, 38), White(), body, 13);
            UI::MakeLabel(m_scene, "×" + std::to_string(challenge.RewardCount()), float2(iconX + 42.0f, 80), float2(50, 34), 0.52f, body, 13);
            if(prize != nullptr) {
                UI::MakeLabel(m_scene, "＋ " + prize->name, float2(44, 80), float2(240, 34), 0.5f, body, 13);
            }
        }
        letter.start = UI::MakeSoftButton(m_scene, UI::Skin::Pill, cleared ? "もう一度" : "挑戦する", float2(0, 134), float2(206, 58), cleared ? UI::Theme::Lavender() : UI::Theme::Mint(), body, 14, 0.66f);
        UI::Motion::Idle(registry, letter.start.soft.body, UI::Motion::Bouncy(), seed + 40);
        if(cleared) {
            const UI::Soft stamp = UI::MakeSoft(m_scene, UI::Skin::Paw, float2(162, -128), float2(74, 76), UI::Theme::Sakura(), body, 17);
            UI::Motion::Idle(registry, stamp.body, Tilted(UI::Motion::Bouncy(), 16.0f), seed + 80);
        }
    }

    void ChallengeScene::Show(int host) {
        m_host = host;
        BuildPage(host);
        const auto& all = Character::AllCharacters();
        for(int i = 0; i < static_cast<int>(m_pages.size()); ++i) {
            if(m_pages[i].node != entt::null) {
                UI::SetVisible(m_scene, m_pages[i].node, i == host);
            }
            UI::SetSoftColor(m_scene, m_hosts[i].soft, i == host ? UI::Theme::Hex(all[i].accent) : m_away.contains(all[i].id) ? UI::Theme::Hex(0xE9DFD3) : UI::Theme::Milk());
        }
        auto& registry = m_scene.GetRegistry();
        for(int i = 0; i < Game::kChallengesPerHost; ++i) {
            UI::Motion::PopIn(registry, m_pages[host].letters[i].card.body, 0.05f * static_cast<float>(i));
        }
        UI::Motion::Bump(registry, m_hosts[host].soft.body, 0.12f);
        m_partner = m_wish;
        if(!CanPartner(m_partner)) {
            m_partner = 0;
            while(!CanPartner(m_partner)) {    // はじめからいる6匹のうち、相手は3匹までなので必ず見つかる
                ++m_partner;
            }
        }
        ShowPartner();
        Tsukino::Core::Log::Info("Challenge: board of " + all[host].id);
    }

    bool ChallengeScene::CanPartner(int index) const {
        const auto& all = Character::AllCharacters();
        return !m_away.contains(all[index].id) && !IsRival(all[m_host].id, index);
    }

    void ChallengeScene::TurnPartner(int step) {
        const int count = static_cast<int>(Character::AllCharacters().size());
        do {
            m_partner = (m_partner + step + count) % count;
        } while(!CanPartner(m_partner));
        m_wish = m_partner;
        ShowPartner();
        UI::Motion::Bump(m_scene.GetRegistry(), m_strip.body, 0.02f);
    }

    void ChallengeScene::ShowPartner() {
        for(int i = 0; i < static_cast<int>(m_partnerFaces.size()); ++i) {
            UI::SetVisible(m_scene, m_partnerFaces[i], i == m_partner);
        }
        UI::SetText(m_scene, m_partnerName, Character::AllCharacters()[m_partner].name);
    }

    void ChallengeScene::Toast(const std::string& text) {
        UI::SetText(m_scene, m_toastText, text);
        UI::Motion::PopIn(m_scene.GetRegistry(), m_toast.body);
        UI::Motion::PopOut(m_scene.GetRegistry(), m_toast.body, 2.4f);
    }

    void ChallengeScene::Start(EngineAPI& api, const Game::Challenge& challenge) {
        GameSettings settings;
        settings.seed      = static_cast<std::uint64_t>(std::time(nullptr));
        settings.humanSeat = Game::kChallengeSeat;
        settings.cast      = CastFor(challenge, m_partner);
        settings.speed     = m_user.SpeedScale();
        settings.showTells = m_user.showTells;
        settings.assist    = m_user.assist;
        settings.rules     = challenge.Rules();
        settings.challenge = challenge.id;
        Tsukino::Core::Log::Info("Challenge: start " + challenge.id);
        api.ChangeScene(std::make_unique<GameScene>(settings));
    }

    void ChallengeScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        if(UI::Clicked(m_scene, m_back.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<TitleScene>());
            return;
        }
        const auto& all = Character::AllCharacters();
        for(int i = 0; i < static_cast<int>(m_hosts.size()); ++i) {
            if(!UI::Clicked(m_scene, m_hosts[i].soft.body)) {
                continue;
            }
            m_sounds.Play(View::Sfx::Button, 0.6f);
            if(m_away.contains(all[i].id)) {
                Toast(Game::FindArrival(all[i].id)->hint);
                UI::Motion::Wiggle(m_scene.GetRegistry(), m_hosts[i].soft.body, 6.0f);
            } else if(i != m_host) {
                Show(i);
            }
            return;
        }
        const int turn = (UI::Clicked(m_scene, m_next.soft.body) ? 1 : 0) - (UI::Clicked(m_scene, m_previous.soft.body) ? 1 : 0);
        if(turn != 0) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            TurnPartner(turn);
            return;
        }
        for(const Letter& letter : m_pages[m_host].letters) {
            if(letter.open && UI::Clicked(m_scene, letter.start.soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                Start(api, *letter.challenge);
                return;
            }
            if(!letter.open && UI::Clicked(m_scene, letter.card.body)) {
                m_sounds.Play(View::Sfx::Button, 0.4f);
                UI::Motion::Wiggle(m_scene.GetRegistry(), letter.card.body, 2.5f);
                return;
            }
        }
    }
}    // namespace Mahjong::Scenes
