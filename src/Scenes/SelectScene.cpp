//-------------------------------------------------------------
//! @file    SelectScene.cpp
//! @brief   キャラ選択と紹介の画面の実装
//-------------------------------------------------------------
#include "Scenes/SelectScene.hpp"

#include "Character/Tell.hpp"
#include "Game/Clubhouse.hpp"

#include "AI/CpuPlayer.hpp"
#include "Scenes/GameScene.hpp"
#include "Scenes/StoryScene.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/ToonPaint.hpp"

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/Core/Math/Random.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <ctime>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;
using hlslpp::float3;

namespace Mahjong::Scenes {
    namespace {
        constexpr float kPi         = 3.14159265358979f;
        constexpr float kStageY     = 0.72f;
        constexpr float kPlayerX    = -0.50f;
        constexpr float kRivalStep  = 0.42f;    // 舞台の相手の間隔
        constexpr int   kCardColumns = 5;
        const float2    kCardSize(232.0f, 78.0f);
        const float2    kCardStep(244.0f, 82.0f);
        constexpr float kCardTop    = 582.0f;    // 1段目の真ん中
        const float2    kProfileSize(610.0f, 410.0f);

        //! 相手が count 人のとき、slot 番目の真ん中からのずれ（-1〜1）
        float SlotOffset(int slot, int count) { return static_cast<float>(slot) - static_cast<float>(count - 1) * 0.5f; }
        //! 相手の名札の場所。舞台のキャラの足もとに合わせる
        float2 SlotPos(int slot, int count) { return float2(640.0f + 328.0f * SlotOffset(slot, count), 492.0f); }

        UI::Motion::IdleStyle Tilted(UI::Motion::IdleStyle style, float degrees) {
            style.tiltDeg = degrees;
            return style;
        }
    }    // namespace

    void SelectScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, float2(1280, 720));
        m_sounds.Load(m_scene);
        m_user   = Game::LoadSettings();
        m_book   = Game::FriendshipBook::Load();
        {
            auto                 records = Game::Records::Load();
            const auto           club    = Game::Clubhouse::Load();
            records.Adopt(club.Keepsakes());
            const Game::Progress progress{records, club, m_book};
            m_away = Game::AwayCharacters(progress);
            for(const auto& arrival : Game::AllArrivals()) {
                m_arrivalNow[arrival.id] = arrival.value(progress);
            }
        }
        m_player = m_storyCharacter >= 0 ? m_storyCharacter : IsAway(m_user.cast[0]) ? 0 : m_user.cast[0];
        std::copy(m_user.cast.begin() + 1, m_user.cast.end(), m_rivals.begin());
        for(int& rival : m_rivals) {    // 記録を消したときなど、まだ来ていない子が残っていたら外す
            rival = IsAway(rival) ? -1 : rival;
        }
        m_need = m_user.sanma ? 2 : kRivals;
        std::fill(m_rivals.begin() + m_need, m_rivals.end(), kUnused);
        m_greeting = static_cast<int>(std::time(nullptr) % 3);

        BuildStage();
        BuildCards();
        BuildProfile();
        BuildStories();

        auto& registry = m_scene.GetRegistry();
        m_heading      = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 48), float2(380, 68), UI::Theme::Hiyoko(), entt::null, 20);
        m_headingText  = UI::MakeLabel(m_scene, "", float2(0, -3), float2(380, 68), 0.86f, m_heading.body, 23);
        UI::Motion::Idle(registry, m_heading.body, Tilted(UI::Motion::Bouncy(), -1.5f), 4000);
        m_back = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "もどる", float2(104, 48), float2(150, 54), UI::Theme::Milk(), entt::null, 20, 0.56f);
        UI::Motion::Idle(registry, m_back.soft.body, Tilted(UI::Motion::Bouncy(), 2.0f), 4001);

        for(int i = 0; i < m_need; ++i) {
            m_slots[i]     = UI::MakeSoft(m_scene, UI::Skin::Pill, SlotPos(i, m_need), float2(210, 50), UI::Theme::Milk(), entt::null, 14);
            m_slotTexts[i] = UI::MakeLabel(m_scene, "", float2(0, -2), float2(200, 48), 0.54f, m_slots[i].body, 17);
            UI::Motion::Idle(registry, m_slots[i].body, Tilted(UI::Motion::Bouncy(), i == 1 ? 1.5f : -1.5f), 4010 + static_cast<std::uint32_t>(i));
            m_bubbles[i].Initialize(m_scene, float2(float(SlotPos(i, m_need).x) - 10.0f, 128.0f), UI::SpeechBubble::Anchor::Left, UI::Theme::Milk(), entt::null, 26,
                                    4020 + static_cast<std::uint32_t>(i));
        }
        m_playerBubble.Initialize(m_scene, float2(300, 140), UI::SpeechBubble::Anchor::Left, UI::Theme::Milk(), entt::null, 26, 4030);
        m_random = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "おまかせ", float2(104, 118), float2(150, 54), UI::Theme::Lavender(), entt::null, 20, 0.56f);
        UI::Motion::Idle(registry, m_random.soft.body, Tilted(UI::Motion::Bouncy(), -2.0f), 4002);
        m_start = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "対局へ！", float2(1176, 494), float2(188, 72), UI::Theme::Sakura(), entt::null, 20, 0.76f);
        UI::Motion::Idle(registry, m_start.soft.body, Tilted(UI::Motion::Bouncy(), 2.0f), 4003);

        m_request = UI::MakeRequestCard(m_scene, Game::Clubhouse::Load().CurrentRequest(), float2(1054, 38), true, 20);

        m_toast     = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 516), float2(640, 58), UI::Theme::Hiyoko(), entt::null, 40);
        m_toastText = UI::MakeLabel(m_scene, "", float2(0, -3), float2(620, 56), 0.58f, m_toast.body, 43);
        UI::Motion::Hide(registry, m_toast.body);

        ShowPlayerStep();
        if(m_storyCharacter >= 0) {    // おはなしを読んで戻ってきた
            ShowStories();
        }
        Tsukino::Core::Log::Info("SelectScene: initialized");
    }

    void SelectScene::BuildStage() {
        View::BuildCounterStage(m_scene);
        for(const auto& info : m_characters) {
            m_mascots.push_back(std::make_unique<View::Mascot>());
            m_mascots.back()->Initialize(m_scene, info, info.accent);
        }
    }

    void SelectScene::BuildCards() {
        auto&     registry = m_scene.GetRegistry();
        const int count    = static_cast<int>(m_characters.size());
        for(int i = 0; i < count; ++i) {
            const bool   away = IsAway(i);
            const float2 at(640.0f + (static_cast<float>(i % kCardColumns) - static_cast<float>(kCardColumns - 1) * 0.5f) * float(kCardStep.x),
                            kCardTop + static_cast<float>(i / kCardColumns) * float(kCardStep.y));
            std::string  name = m_characters[i].name;
            if(away) {
                const Game::Arrival& arrival = *Game::FindArrival(m_characters[i].id);
                name                         = "？？？ " + std::to_string(m_arrivalNow[arrival.id]) + "/" + std::to_string(arrival.target);
            }
            Card card;
            card.button = UI::MakeSoftButton(m_scene, UI::Skin::Pill, name, at, kCardSize, UI::Theme::Milk(), entt::null, 20, away ? 0.5f : 0.6f);
            UI::SetPosition(m_scene, card.button.label, float2(36, -2));
            card.face     = UI::MakeDecor(m_scene, "Face_" + m_characters[i].id + "_Calm", float2(-70, -6), float2(76, 76), away ? hlslpp::float4(0.16f, 0.10f, 0.10f, 0.55f) : hlslpp::float4(1, 1, 1, 1), card.button.soft.body, 23);
            card.mark     = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(76, -32), float2(74, 32), UI::Theme::Ichigo(), card.button.soft.body, 24);
            card.markText = UI::MakeLabel(m_scene, "", float2(0, -1), float2(74, 32), 0.4f, card.mark.body, 27);
            card.fresh = MakeFreshMark(float2(-104, -26), card.button.soft.body, 24, 4200 + static_cast<std::uint32_t>(i));
            UI::Motion::PopIn(registry, card.button.soft.body, 0.1f + 0.06f * static_cast<float>(i));
            m_cards.push_back(card);
        }
    }

    void SelectScene::BuildProfile() {
        auto& registry = m_scene.GetRegistry();
        m_profile      = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(930, 312), kProfileSize, UI::Theme::Cream(), entt::null, 10);
        UI::Motion::Idle(registry, m_profile.body, Tilted(UI::Motion::Gentle(), 0.6f), 4040);
        const auto body = m_profile.body;

        m_nameRibbon = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-150, -166), float2(236, 70), UI::Theme::Sakura(), body, 13);
        m_nameText   = UI::MakeLabel(m_scene, "", float2(0, -3), float2(236, 70), 0.95f, m_nameRibbon.body, 16);
        UI::Motion::Idle(registry, m_nameRibbon.body, Tilted(UI::Motion::Bouncy(), -2.5f), 4041);
        m_kindText        = UI::MakeLabel(m_scene, "", float2(90, -160), float2(220, 40), 0.56f, body, 14);
        m_personalityText = UI::MakeLabel(m_scene, "", float2(0, -98), float2(560, 64), 0.56f, body, 14);

        // 好きなもの（肉球の見出し）
        const auto paw = UI::MakeSoft(m_scene, UI::Skin::Paw, float2(-258, -46), float2(34, 35), UI::Theme::Hiyoko(), body, 13);
        UI::Motion::Idle(registry, paw.body, Tilted(UI::Motion::Bouncy(), -12.0f), 4042);
        UI::MakeLabel(m_scene, "好きなもの", float2(-178, -46), float2(130, 36), 0.5f, body, 14);
        m_likesText = UI::MakeLabel(m_scene, "", float2(80, -46), float2(380, 36), 0.54f, body, 14);

        // くせノート（仲良くなると分かる）
        const auto note = UI::MakeSoft(m_scene, UI::Skin::Star, float2(-258, -8), float2(34, 35), UI::Theme::Hiyoko(), body, 13);
        UI::Motion::Idle(registry, note.body, Tilted(UI::Motion::Bouncy(), 10.0f), 4047);
        UI::MakeLabel(m_scene, "くせ", float2(-178, -8), float2(130, 36), 0.5f, body, 14);
        m_tellText = UI::MakeLabel(m_scene, "", float2(80, -8), float2(400, 36), 0.5f, body, 14);

        // 打ち方（ハートの数）
        static const char* kTraitNames[] = {"攻め気", "鳴き", "リーチ"};
        for(int row = 0; row < 3; ++row) {
            const float y = 32.0f + 36.0f * static_cast<float>(row);
            UI::MakeLabel(m_scene, kTraitNames[row], float2(-178, y), float2(130, 36), 0.5f, body, 14);
            for(int i = 0; i < kHearts; ++i) {
                auto& heart = m_traits[row].hearts[i];
                heart       = UI::MakeSoft(m_scene, UI::Skin::Heart, float2(-60.0f + 42.0f * static_cast<float>(i), y), float2(34, 35), UI::Theme::Milk(), body, 13);
                UI::Motion::Idle(registry, heart.body, UI::Motion::Bouncy(), 4050 + static_cast<std::uint32_t>(row * 10 + i));
            }
        }
        // 仲良しレベル（大きなハートの中の数字）
        m_friendHeart = UI::MakeSoft(m_scene, UI::Skin::Heart, float2(222, 62), float2(92, 96), UI::Theme::Sakura(), body, 13);
        m_friendLevel = UI::MakeLabel(m_scene, "", float2(0, -6), float2(90, 80), 1.1f, m_friendHeart.body, 16);
        m_friendNext  = UI::MakeLabel(m_scene, "", float2(222, 119), float2(180, 28), 0.46f, body, 14);
        UI::Motion::Idle(registry, m_friendHeart.body, UI::Motion::Bouncy(), 4044);
        m_story = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "おはなし", float2(-130, 166), float2(210, 62), UI::Theme::Hiyoko(), body, 16, 0.66f);
        UI::Motion::Idle(registry, m_story.soft.body, Tilted(UI::Motion::Bouncy(), -1.5f), 4045);
        m_storyFresh = MakeFreshMark(float2(-92, -28), m_story.soft.body, 20, 4046);
        m_choose = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "この子で打つ", float2(150, 166), float2(250, 68), UI::Theme::Mint(), body, 16, 0.72f);
        UI::Motion::Idle(registry, m_choose.soft.body, UI::Motion::Bouncy(), 4043);
    }

    UI::Soft SelectScene::MakeFreshMark(const float2& center, Tsukino::ECS::Entity parent, int sort, std::uint32_t seed) {
        const auto mark = UI::MakeSoft(m_scene, UI::Skin::Star, center, float2(40, 42), UI::Theme::Hiyoko(), parent, sort);
        UI::Motion::Idle(m_scene.GetRegistry(), mark.body, Tilted(UI::Motion::Floaty(), -10.0f), seed);
        return mark;
    }

    void SelectScene::BuildStories() {
        auto& registry = m_scene.GetRegistry();
        m_stories      = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(930, 312), kProfileSize, UI::Theme::Cream(), entt::null, 10);
        UI::Motion::Idle(registry, m_stories.body, Tilted(UI::Motion::Gentle(), -0.6f), 4060);
        const auto ribbon = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-110, -172), float2(330, 62), UI::Theme::Hiyoko(), m_stories.body, 13);
        m_storiesTitle    = UI::MakeLabel(m_scene, "", float2(0, -3), float2(320, 62), 0.7f, ribbon.body, 16);
        UI::Motion::Idle(registry, ribbon.body, Tilted(UI::Motion::Bouncy(), -2.0f), 4061);
        for(int i = 0; i < Game::kMaxFriendLevel; ++i) {
            StoryRow& row = m_storyRows[i];
            row.button = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "", float2(i % 2 == 0 ? -5.0f : 5.0f, -112.0f + 55.0f * static_cast<float>(i)), float2(530, 50),
                                            UI::Theme::Milk(), m_stories.body, 13, 0.54f);
            UI::Motion::Idle(registry, row.button.soft.body, Tilted(UI::Motion::Gentle(), i % 2 == 0 ? -0.6f : 0.6f), 4062 + static_cast<std::uint32_t>(i));
            row.fresh = MakeFreshMark(float2(-250, -14), row.button.soft.body, 17, 4070 + static_cast<std::uint32_t>(i));
        }
        UI::SetVisible(m_scene, m_stories.node, false);
    }

    //-------------------------------------------------------------
    // 段の切り替え
    //-------------------------------------------------------------
    void SelectScene::ShowPlayerStep() {
        m_rivalStep = false;
        m_storyOpen = false;
        UI::SetVisible(m_scene, m_stories.node, false);
        UI::SetText(m_scene, m_headingText, "だれで打つ？");
        UI::SetVisible(m_scene, m_profile.node, true);
        UI::SetVisible(m_scene, m_random.soft.node, false);
        UI::SetVisible(m_scene, m_request.soft.node, false);
        UI::SetVisible(m_scene, m_start.soft.node, false);
        for(int i = 0; i < m_need; ++i) {
            UI::SetVisible(m_scene, m_slots[i].node, false);
            m_bubbles[i].Hide();
        }
        UI::Motion::PopIn(m_scene.GetRegistry(), m_profile.body);
        PickPlayer(m_player);
    }

    void SelectScene::ShowStories() {
        const std::string& id = m_characters[m_player].id;
        m_storyOpen           = true;
        UI::SetText(m_scene, m_headingText, "どのおはなし？");
        UI::SetText(m_scene, m_storiesTitle, m_characters[m_player].name + "のおはなし");
        UI::SetVisible(m_scene, m_profile.node, false);
        UI::SetVisible(m_scene, m_stories.node, true);
        UI::Motion::PopIn(m_scene.GetRegistry(), m_stories.body);
        const auto& episodes = Character::EpisodesOf(id);
        for(int i = 0; i < Game::kMaxFriendLevel; ++i) {
            const StoryRow& row  = m_storyRows[i];
            const bool      open = m_book.IsUnlocked(id, i);
            const bool      read = m_book.IsRead(id, i);
            UI::SetText(m_scene, row.button.label,
                        open ? "第" + std::to_string(i + 1) + "話　" + episodes[i].title : "仲良しレベル" + std::to_string(i + 1) + "で ひらくよ");
            UI::SetSoftColor(m_scene, row.button.soft, !open ? UI::Theme::Hex(0xE6DACB) : read ? UI::Theme::Milk() : UI::Theme::Hex(m_characters[m_player].accent));
            UI::SetVisible(m_scene, row.fresh.node, open && !read);
        }
    }

    void SelectScene::ShowRivalStep() {
        m_rivalStep = true;
        // 自分に選んだ子が相手にいたら、相手から外す
        std::replace(m_rivals.begin(), m_rivals.end(), m_player, -1);
        UI::SetText(m_scene, m_headingText, "だれと打つ？");
        UI::SetVisible(m_scene, m_profile.node, false);
        UI::SetVisible(m_scene, m_random.soft.node, true);
        m_playerBubble.Hide();
        auto& registry = m_scene.GetRegistry();
        for(int i = 0; i < m_need; ++i) {
            UI::SetVisible(m_scene, m_slots[i].node, true);
            UI::Motion::PopIn(registry, m_slots[i].body, 0.08f * static_cast<float>(i));
        }
        UI::Motion::PopIn(registry, m_random.soft.body);
        UI::SetVisible(m_scene, m_request.soft.node, true);
        UI::Motion::PopIn(registry, m_request.soft.body, 0.2f);
        RefreshStage();
        RefreshCards();
    }

    void SelectScene::PickPlayer(int index) {
        m_player         = index;
        const auto& info = m_characters[index];
        const int   next = Game::PointsToNextLevel(m_book.Of(info.id).points);
        UI::SetText(m_scene, m_friendLevel, std::to_string(m_book.Level(info.id)));
        UI::SetText(m_scene, m_friendNext, next > 0 ? "仲良し あと" + std::to_string(next) : "だいの仲良し");
        UI::SetVisible(m_scene, m_storyFresh.node, m_book.HasNewStory(info.id));
        UI::SetText(m_scene, m_nameText, info.name);
        UI::SetSoftColor(m_scene, m_nameRibbon, UI::Theme::Hex(info.accent));
        UI::SetText(m_scene, m_kindText, info.kind);
        UI::SetText(m_scene, m_personalityText, info.personality);
        UI::SetText(m_scene, m_likesText, info.likes);
        UI::SetText(m_scene, m_tellText, m_book.Level(info.id) >= Character::kTellNoteLevel ? Character::TellNote(info.species) : "？？？（仲良しレベル" + std::to_string(Character::kTellNoteLevel) + "で分かるよ）");

        const AI::CpuProfile profile  = AI::DefaultProfiles()[index];
        const float          values[] = {profile.aggression, profile.callTendency, profile.riichiTendency};
        auto&                registry = m_scene.GetRegistry();
        for(int row = 0; row < 3; ++row) {
            const int filled = std::clamp(static_cast<int>(std::lround(values[row] * kHearts)), 1, kHearts);
            for(int i = 0; i < kHearts; ++i) {
                UI::SetSoftColor(m_scene, m_traits[row].hearts[i], i < filled ? UI::Theme::Ichigo() : UI::Theme::Milk());
                if(i < filled) {
                    UI::Motion::PopIn(registry, m_traits[row].hearts[i].body, 0.05f * static_cast<float>(i + row));
                }
            }
        }
        UI::Motion::Bump(registry, m_nameRibbon.body, 0.16f);
        RefreshStage();
        RefreshCards();
        Greet(index, -1);
    }

    void SelectScene::ToggleRival(int index) {
        if(index == m_player) {
            return;
        }
        const auto found = std::find(m_rivals.begin(), m_rivals.end(), index);
        int        slot  = -1;
        if(found != m_rivals.end()) {
            m_bubbles[static_cast<std::size_t>(found - m_rivals.begin())].Hide();
            *found = -1;
        } else {
            const auto empty = std::find(m_rivals.begin(), m_rivals.end(), -1);
            if(empty == m_rivals.end()) {
                // 相手がそろっているときは、だれかを外してもらう
                for(int i = 0; i < m_need; ++i) {
                    UI::Motion::Wiggle(m_scene.GetRegistry(), m_slots[i].body, 6.0f);
                }
                return;
            }
            *empty = index;
            slot   = static_cast<int>(empty - m_rivals.begin());
        }
        RefreshStage();
        RefreshCards();
        if(slot >= 0) {
            Greet(index, slot);
        }
    }

    void SelectScene::PickRandomRivals() {
        std::vector<int> others;
        for(int i = 0; i < static_cast<int>(m_characters.size()); ++i) {
            if(i != m_player && !IsAway(i)) {
                others.push_back(i);
            }
        }
        Tsukino::Core::Math::Random random(static_cast<std::uint64_t>(std::time(nullptr)), static_cast<std::uint64_t>(++m_greeting));
        random.Shuffle(others);
        std::copy_n(others.begin(), m_need, m_rivals.begin());
        RefreshStage();
        RefreshCards();
        for(int i = 0; i < m_need; ++i) {
            m_bubbles[i].Hide();
        }
        Greet(m_rivals[1], 1);
    }

    //-------------------------------------------------------------
    // 表示の更新
    //-------------------------------------------------------------
    void SelectScene::RefreshStage() {
        for(int i = 0; i < static_cast<int>(m_mascots.size()); ++i) {
            View::Mascot& mascot = *m_mascots[i];
            const auto    slot   = std::find(m_rivals.begin(), m_rivals.end(), i);
            if(!m_rivalStep && i == m_player) {
                mascot.PlaceAt(float3(kPlayerX, kStageY, 0), kPi - 0.25f);
            } else if(m_rivalStep && slot != m_rivals.end()) {
                const float x = kRivalStep * SlotOffset(static_cast<int>(slot - m_rivals.begin()), m_need);
                mascot.PlaceAt(float3(x, kStageY, 0), kPi + x * 0.6f);
            } else {
                mascot.PutAway();
            }
        }
        for(int i = 0; i < m_need; ++i) {
            const int index = m_rivals[i];
            UI::SetText(m_scene, m_slotTexts[i], index < 0 ? "あと" + std::to_string(std::count(m_rivals.begin(), m_rivals.end(), -1)) + "人" : m_characters[index].name);
            UI::SetSoftColor(m_scene, m_slots[i], index < 0 ? UI::Theme::Milk() : UI::Theme::Hex(m_characters[index].accent));
        }
    }

    void SelectScene::TellHint(int index) {
        const Game::Arrival& arrival = *Game::FindArrival(m_characters[index].id);
        UI::SetText(m_scene, m_toastText, arrival.hint);
        UI::Motion::PopIn(m_scene.GetRegistry(), m_toast.body);
        UI::Motion::PopOut(m_scene.GetRegistry(), m_toast.body, 2.6f);
        UI::Motion::Wiggle(m_scene.GetRegistry(), m_cards[index].button.soft.body, 5.0f);
        Tsukino::Core::Log::Info("SelectScene: " + arrival.id + " is away (" + std::to_string(m_arrivalNow[arrival.id]) + "/" + std::to_string(arrival.target) + ")");
    }

    void SelectScene::RefreshCards() {
        auto& registry = m_scene.GetRegistry();
        for(int i = 0; i < static_cast<int>(m_cards.size()); ++i) {
            const bool  player = i == m_player;
            const bool  rival  = m_rivalStep && std::find(m_rivals.begin(), m_rivals.end(), i) != m_rivals.end();
            const Card& card   = m_cards[i];
            const auto  color  = player || rival ? UI::Theme::Hex(m_characters[i].accent) : IsAway(i) ? UI::Theme::Hex(0xE6DACB) : UI::Theme::Milk();
            UI::SetSoftColor(m_scene, card.button.soft, color);
            UI::SetVisible(m_scene, card.mark.node, player || rival);
            UI::SetVisible(m_scene, card.fresh.node, !m_rivalStep && !IsAway(i) && m_book.HasNewStory(m_characters[i].id));
            UI::SetText(m_scene, card.markText, player ? "じぶん" : "あいて");
            UI::SetSoftColor(m_scene, card.mark, player ? UI::Theme::Hiyoko() : UI::Theme::Cream());
            UI::Motion::Idle(registry, card.button.soft.body, Tilted(player || rival ? UI::Motion::Bouncy() : UI::Motion::Gentle(), i % 2 == 0 ? -1.5f : 1.5f),
                             4100 + static_cast<std::uint32_t>(i));
        }
        const bool ready = m_rivalStep && std::find(m_rivals.begin(), m_rivals.end(), -1) == m_rivals.end();
        if(ready && !UI::IsVisible(m_scene, m_start.soft.node)) {
            UI::Motion::PopIn(registry, m_start.soft.body);
        }
        UI::SetVisible(m_scene, m_start.soft.node, ready);
    }

    void SelectScene::Greet(int index, int slot) {
        const auto&        lines = m_characters[index].lines.at(Character::Cue::MatchStart);
        const std::string& line  = lines[static_cast<std::size_t>(m_greeting++) % lines.size()];
        const float        hold  = UI::SpeechBubble::ReadingSeconds(line) + 0.8f;
        (slot < 0 ? m_playerBubble : m_bubbles[slot]).Show(line, hold);
        m_mascots[index]->React(View::Mood::Happy, 0.75f);
        m_mascots[index]->Talk(1.6f);
        UI::Motion::Bump(m_scene.GetRegistry(), m_cards[index].button.soft.body, 0.14f);
    }

    //-------------------------------------------------------------
    // 操作
    //-------------------------------------------------------------
    bool SelectScene::Press(const UI::SoftButton& button) {
        if(!UI::Clicked(m_scene, button.soft.body)) {
            return false;
        }
        m_sounds.Play(View::Sfx::Button, 0.6f);
        return true;
    }

    std::array<int, 4> SelectScene::CastToSave() const {
        std::array<int, 4> cast{m_player, m_rivals[0], m_rivals[1], m_rivals[2]};
        if(cast[3] == kUnused) {
            auto               used       = [&](int index) { return std::find(cast.begin(), cast.end(), index) != cast.end(); };
            const auto&        before     = m_user.cast;
            const auto         kept       = std::find_if(before.rbegin(), before.rend(), [&](int index) { return !used(index) && !IsAway(index); });
            int                substitute = 0;
            while(used(substitute)) {
                ++substitute;
            }
            cast[3] = kept != before.rend() ? *kept : substitute;
        }
        return cast;
    }

    void SelectScene::StartMatch(EngineAPI& api) {
        m_user      = Game::LoadSettings();
        m_user.cast = CastToSave();
        if(!m_autoPlay) {    // 確かめるための自動の選択は残さない
            Game::SaveSettings(m_user);
        }

        GameSettings settings;
        settings.seed      = static_cast<std::uint64_t>(std::time(nullptr));
        settings.humanSeat = 0;
        settings.speed     = m_user.SpeedScale();
        settings.rules     = m_user.Rules();
        settings.cast      = m_user.cast;
        settings.showTells = m_user.showTells;
        settings.assist    = m_user.assist;
        settings.autoHuman = m_autoPlay;
        settings.keepBond  = !m_autoPlay;
        api.ChangeScene(std::make_unique<GameScene>(settings));
    }

    void SelectScene::AutoStep(EngineAPI& api, float deltaTime) {
        m_autoTime += deltaTime;
        if(m_autoTime < 1.6f) {
            return;
        }
        m_autoTime = 0.0f;
        Tsukino::Core::Log::Info("SelectScene: auto step " + std::to_string(m_autoStep));
        switch(m_autoStep++) {
            case 0: PickPlayer(4); break;
            case 1: ShowRivalStep(); break;
            case 2:    // いったん全員外して選び直す
                for(const int rival : std::array<int, kRivals>(m_rivals)) {
                    if(rival >= 0) {
                        ToggleRival(rival);
                    }
                }
                ToggleRival(5);
                break;
            case 3:
                ToggleRival(3);
                ToggleRival(2);
                break;
            default: StartMatch(api); break;
        }
    }

    void SelectScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        for(auto& mascot : m_mascots) {
            mascot->Update(deltaTime);
        }
        if(m_autoPlay) {
            AutoStep(api, deltaTime);
            return;
        }
        if(Press(m_back)) {
            if(m_rivalStep || m_storyOpen) {
                ShowPlayerStep();
            } else {
                api.ChangeScene(std::make_unique<TitleScene>());
            }
            return;
        }
        if(m_storyOpen) {
            for(int i = 0; i < Game::kMaxFriendLevel; ++i) {
                const auto& button = m_storyRows[i].button;
                if(!Press(button)) {
                    continue;
                }
                if(m_book.IsUnlocked(m_characters[m_player].id, i)) {
                    api.ChangeScene(std::make_unique<StoryScene>(m_player, i));
                } else {
                    UI::Motion::Wiggle(m_scene.GetRegistry(), button.soft.body, 3.0f);
                }
                return;
            }
        }
        for(int i = 0; i < static_cast<int>(m_cards.size()); ++i) {
            if(Press(m_cards[i].button)) {
                if(IsAway(i)) {
                    TellHint(i);
                    return;
                }
                if(m_rivalStep) {
                    ToggleRival(i);
                } else {
                    PickPlayer(i);
                    if(m_storyOpen) {    // 一覧を開いたまま、その子のおはなしに替える
                        ShowStories();
                    }
                }
                return;
            }
        }
        if(!m_rivalStep) {
            if(m_storyOpen) {
                return;
            }
            if(Press(m_choose)) {
                ShowRivalStep();
            } else if(Press(m_story)) {
                ShowStories();
            }
            return;
        }
        if(Press(m_random)) {
            PickRandomRivals();
        } else if(Press(m_start)) {
            StartMatch(api);
        }
    }
}    // namespace Mahjong::Scenes
