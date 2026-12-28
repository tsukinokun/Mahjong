//-------------------------------------------------------------
//! @file    PracticeScene.cpp
//! @brief   れんしゅうの画面の実装
//-------------------------------------------------------------
#include "Scenes/PracticeScene.hpp"

#include "Character/Characters.hpp"
#include "Game/Settings.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/ToonPaint.hpp"

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/UIRectComponent.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>
#include <ctime>
#include <memory>
#include <sstream>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;
using hlslpp::float3;
using Tsukino::Input::KeyCode;

namespace Mahjong::Scenes {
    namespace {
        constexpr float kPi               = 3.14159265358979f;
        constexpr float kStageY           = 0.72f;
        constexpr float kStandX           = -0.60f;    // 左のはしに立つ
        constexpr float kOutsideX         = -1.6f;
        constexpr float kLettersPerSecond = 34.0f;
        constexpr float kTileHeight       = 70.0f;
        constexpr float kWaitHeight       = 40.0f;
        constexpr float kGap              = 18.0f;
        constexpr float kQuizY            = -46.0f;    // 盤の中心から見た、手牌の高さ
        constexpr float kLessonY          = 10.0f;

        bool IsLetterHead(char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }
        int  CountLetters(const std::string& text) { return static_cast<int>(std::count_if(text.begin(), text.end(), IsLetterHead)); }
        std::string Head(const std::string& text, int count) {
            std::size_t i = 0;
            for(; i < text.size(); ++i) {
                if(IsLetterHead(text[i]) && count-- == 0) {
                    break;
                }
            }
            return text.substr(0, i);
        }

        std::vector<std::vector<Tile>> Groups(const std::string& text) {
            std::istringstream             in(text);
            std::string                    group;
            std::vector<std::vector<Tile>> groups;
            while(in >> group) {
                groups.push_back(ParseTiles(group));
            }
            return groups;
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

        UI::Motion::IdleStyle Tilted(UI::Motion::IdleStyle style, float degrees) {
            style.tiltDeg = degrees;
            return style;
        }
    }    // namespace

    void PracticeScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, float2(1280, 720));
        m_sounds.Load(m_scene);
        m_records = Game::Records::Load();
        View::BuildCounterStage(m_scene);

        const auto& all  = Character::AllCharacters();
        const auto  moko = std::find_if(all.begin(), all.end(), [](const auto& c) { return c.id == "Moko"; });
        m_moko.Initialize(m_scene, *moko, moko->accent);
        const auto& partner = all.at(static_cast<std::size_t>(Game::LoadSettings().cast[0]));
        m_partner.Initialize(m_scene, partner, partner.accent);
        m_partnerName = partner.name;
        m_mokoX       = kStandX;
        m_partnerX    = kOutsideX;

        auto& registry = m_scene.GetRegistry();
        m_screen       = CreateUIPanel(m_scene, float2(0, 0), float2(1280, 720), hlslpp::float4(1, 1, 1, 0), entt::null, 0, true);
        const auto title = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(640, 44), float2(460, 62), UI::Theme::Hiyoko(), entt::null, 20);
        m_titleText      = UI::MakeLabel(m_scene, "", float2(0, -3), float2(450, 60), 0.72f, title.body, 23);
        UI::Motion::Idle(registry, title.body, Tilted(UI::Motion::Bouncy(), -1.2f), 9000);
        m_back = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "もどる", float2(1184, 46), float2(140, 56), UI::Theme::Lavender(), entt::null, 20, 0.6f);
        UI::Motion::Idle(registry, m_back.soft.body, Tilted(UI::Motion::Bouncy(), 2.0f), 9001);
        BuildMenu();
        BuildBoard();
        OpenMenu();
        Tsukino::Core::Log::Info("PracticeScene: initialized");
    }

    //-------------------------------------------------------------
    // 部品
    //-------------------------------------------------------------
    void PracticeScene::BuildMenu() {
        auto& registry = m_scene.GetRegistry();
        m_menu         = UI::MakeNode(m_scene, float2(780, 0));
        m_quizButton   = UI::MakeSoftButton(m_scene, UI::Skin::Panel, "なに切る？", float2(0, 158), float2(820, 128), UI::Theme::Sakura(), m_menu, 10, 1.0f);
        UI::SetPosition(m_scene, m_quizButton.label, float2(0, -20));
        m_quizNote = UI::MakeLabel(m_scene, "", float2(0, 28), float2(780, 34), 0.5f, m_quizButton.soft.body, 13);
        UI::Motion::Idle(registry, m_quizButton.soft.body, UI::Motion::Gentle(), 9010);

        const auto panel = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(0, 420), float2(820, 360), UI::Theme::Cream(), m_menu, 10);
        UI::Motion::Idle(registry, panel.body, UI::Motion::Gentle(), 9011);
        UI::MakeLabel(m_scene, "はじめての麻雀", float2(0, -144), float2(500, 44), 0.74f, panel.body, 13);
        const auto& lessons = Character::AllLessons();
        for(int i = 0; i < Character::kLessonCount; ++i) {
            const float2 at(i % 2 == 0 ? -198.0f : 198.0f, -84.0f + 68.0f * static_cast<float>(i / 2));
            m_lessonButtons[i] = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "第" + std::to_string(i + 1) + "話　" + lessons[static_cast<std::size_t>(i)].title, at, float2(376, 58),
                                                    UI::Theme::Milk(), panel.body, 14, 0.56f);
            UI::Motion::Idle(registry, m_lessonButtons[i].soft.body, Tilted(UI::Motion::Bouncy(), i % 2 == 0 ? -0.6f : 0.6f), 9012 + static_cast<std::uint32_t>(i));
            m_lessonStars[i] = UI::MakeSoft(m_scene, UI::Skin::Star, float2(160, -4), float2(38, 40), UI::Theme::Hiyoko(), m_lessonButtons[i].soft.body, 18);
            UI::Motion::Idle(registry, m_lessonStars[i].body, UI::Motion::Bouncy(), 9022 + static_cast<std::uint32_t>(i));
        }
    }

    void PracticeScene::BuildBoard() {
        auto& registry = m_scene.GetRegistry();
        m_play         = UI::MakeNode(m_scene, float2(0, 0));
        m_board        = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(780, 252), float2(956, 330), UI::Theme::Cream(), m_play, 10);
        UI::Motion::Idle(registry, m_board.body, UI::Motion::Gentle(), 9100);
        const auto body = m_board.body;
        m_boardText     = UI::MakeLabel(m_scene, "", float2(-130, -134), float2(560, 34), 0.52f, body, 13);
        m_doraNode      = UI::MakeNode(m_scene, float2(330, -128), body);
        UI::MakeLabel(m_scene, "ドラ表示牌", float2(-70, -4), float2(130, 30), 0.44f, m_doraNode, 13);
        m_dora = UI::MakeTileChip(m_scene, Tile{0, 0, false}, float2(22, 0), 44.0f, m_doraNode, 13);
        m_big  = UI::MakeLabel(m_scene, "", float2(0, 0), float2(900, 200), 1.6f, body, 13);
        UI::SetOutline(m_scene, m_big, UI::Theme::Milk(), 6.0f);
        for(int i = 0; i < kMaxTiles; ++i) {
            m_chips[i]   = UI::MakeTileChip(m_scene, Tile{0, 0, false}, float2(0, 0), kTileHeight, body, 14);
            m_pickers[i] = CreateUIPanel(m_scene, float2(0, 0), float2(64.0f, kTileHeight + 14.0f), hlslpp::float4(1, 1, 1, 0), m_chips[i].soft.body, 18, true);
            registry.GetComponent<Tsukino::BuiltIn::ECS::UIRectComponent>(m_pickers[i]).pivot = float2(0.5f, 0.5f);
        }
        for(int r = 0; r < 2; ++r) {
            AnswerRow& row = m_rows[static_cast<std::size_t>(r)];
            row.node       = UI::MakeNode(m_scene, float2(0, 46.0f + 66.0f * static_cast<float>(r)), body);
            row.text       = UI::MakeLabel(m_scene, "", float2(-300, 0), float2(340, 44), 0.5f, row.node, 13);
            for(auto& chip : row.chips) {
                chip = UI::MakeTileChip(m_scene, Tile{0, 0, false}, float2(0, 0), kWaitHeight, row.node, 13);
            }
        }
        m_paw = UI::MakeSoft(m_scene, UI::Skin::Paw, float2(0, 0), float2(38, 40), UI::Theme::Sakura(), body, 24);
        UI::Motion::Idle(registry, m_paw.body, UI::Motion::Bouncy(), 9101);
        m_mine = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, 0), float2(74, 30), UI::Theme::Hiyoko(), body, 24);
        UI::MakeLabel(m_scene, "あなた", float2(0, -2), float2(74, 28), 0.36f, m_mine.body, 27);
        UI::Motion::Idle(registry, m_mine.body, UI::Motion::Bouncy(), 9102);

        m_window = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(640, 590), float2(1100, 196), UI::Theme::Cream(), m_play, 10);
        UI::Motion::Idle(registry, m_window.body, UI::Motion::Gentle(), 9103);
        m_ribbon     = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-420, -94), float2(200, 56), UI::Theme::Sakura(), m_window.body, 13);
        m_ribbonText = UI::MakeLabel(m_scene, "", float2(0, -3), float2(200, 56), 0.72f, m_ribbon.body, 16);
        UI::Motion::Idle(registry, m_ribbon.body, Tilted(UI::Motion::Bouncy(), -2.5f), 9104);
        m_windowText         = UI::MakeLabel(m_scene, "", float2(-80, 12), float2(840, 110), 0.8f, m_window.body, 14);
        auto& font           = registry.GetComponent<Tsukino::BuiltIn::ECS::FontComponent>(m_windowText);
        font.horizontalAlign = Tsukino::BuiltIn::ECS::HorizontalAlign::Left;
        font.verticalAlign   = Tsukino::BuiltIn::ECS::VerticalAlign::Top;
        m_next = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "", float2(440, 40), float2(176, 64), UI::Theme::Mint(), m_window.body, 20, 0.66f);
        UI::Motion::Idle(registry, m_next.soft.body, UI::Motion::Bouncy(), 9105);
        m_sparkle.Initialize(m_scene, body, 14, 40);
    }

    void PracticeScene::ShowTiles(const std::vector<std::vector<Tile>>& groups, float y) {
        m_tiles.clear();
        for(const auto& group : groups) {
            m_tiles.insert(m_tiles.end(), group.begin(), group.end());
        }
        if(m_tiles.size() > kMaxTiles) {
            m_tiles.resize(kMaxTiles);
        }
        const float gaps  = kGap * std::max(0.0f, static_cast<float>(groups.size()) - 1.0f);
        const float step  = m_tiles.empty() ? 0.0f : std::min(64.0f, (906.0f - gaps) / static_cast<float>(m_tiles.size()));
        float       x     = -(step * static_cast<float>(m_tiles.size()) + gaps) * 0.5f;
        std::size_t index = 0;
        for(const auto& group : groups) {
            for(std::size_t i = 0; i < group.size() && index < m_tiles.size(); ++i, ++index) {
                UI::SetPosition(m_scene, m_chips[index].soft.node, float2(x + step * 0.5f, y));
                x += step;
            }
            x += kGap;
        }
        for(std::size_t i = 0; i < kMaxTiles; ++i) {
            const bool shown = i < m_tiles.size();
            UI::SetVisible(m_scene, m_chips[i].soft.node, shown);
            if(shown) {
                UI::SetTileChip(m_scene, m_chips[i], m_tiles[i]);
                UI::SetSoftColor(m_scene, m_chips[i].soft, UI::Theme::Hex(0xFBF6EA));
                UI::Motion::PopIn(m_scene.GetRegistry(), m_chips[i].soft.body, 0.02f * static_cast<float>(i));
            }
        }
        m_hover = -1;
        UI::SetVisible(m_scene, m_paw.node, false);
        UI::SetVisible(m_scene, m_mine.node, false);
        for(const AnswerRow& row : m_rows) {
            UI::SetVisible(m_scene, row.node, false);
        }
    }

    void PracticeScene::FillAnswer(const AnswerRow& row, const std::string& text, const std::vector<TileType>& types) {
        UI::SetVisible(m_scene, row.node, true);
        UI::SetText(m_scene, row.text, text);
        const int   count = std::min(static_cast<int>(types.size()), kMaxWaits);
        const float step  = std::min(42.0f, 560.0f / static_cast<float>(std::max(count, 1)));
        for(int i = 0; i < kMaxWaits; ++i) {
            const UI::TileChip& chip = row.chips[static_cast<std::size_t>(i)];
            UI::SetVisible(m_scene, chip.soft.node, i < count);
            if(i < count) {
                Tile tile;
                tile.type = types[static_cast<std::size_t>(i)];
                UI::SetTileChip(m_scene, chip, tile);
                UI::SetPosition(m_scene, chip.soft.node, float2(-104.0f + step * static_cast<float>(i), 0));
            }
        }
    }

    void PracticeScene::Say(const std::string& text, Character::Feeling feeling) {
        m_text    = text;
        m_letters = CountLetters(text);
        m_shown   = 0;
        m_typed   = 0.0f;
        UI::SetText(m_scene, m_windowText, "");
        UI::SetText(m_scene, m_ribbonText, m_useMoko ? "モコ" : m_partnerName);
        View::Mascot& mascot = m_useMoko ? m_moko : m_partner;
        mascot.React(ToMood(feeling), feeling == Character::Feeling::Happy ? 1.8f : feeling == Character::Feeling::Surprised ? 1.2f : 30.0f);
        mascot.Talk(static_cast<float>(m_letters) / kLettersPerSecond);
    }

    void PracticeScene::SetButton(const std::string& label) {
        UI::SetVisible(m_scene, m_next.soft.node, !label.empty());
        if(!label.empty()) {
            UI::SetText(m_scene, m_next.label, label);
            UI::Motion::PopIn(m_scene.GetRegistry(), m_next.soft.body);
        }
    }

    void PracticeScene::SaveRecords() {
        if(!m_records.Save()) {
            Tsukino::Core::Log::Warn("PracticeScene: could not save the records");
        }
    }

    //-------------------------------------------------------------
    // 始めの画面
    //-------------------------------------------------------------
    void PracticeScene::OpenMenu() {
        m_mode    = Mode::Menu;
        m_useMoko = true;
        UI::SetText(m_scene, m_titleText, "れんしゅう");
        UI::SetVisible(m_scene, m_play, false);
        UI::SetVisible(m_scene, m_menu, true);
        m_moko.ResetMood();
        RefreshMenu();
    }

    void PracticeScene::RefreshMenu() {
        UI::SetText(m_scene, m_quizNote,
                    std::to_string(Game::kQuizCount) + "問で100点まんてん" + (m_records.quizBest > 0 ? "　最高 " + std::to_string(m_records.quizBest) + "点" : "　いちばんいい牌をえらんでね"));
        for(int i = 0; i < Character::kLessonCount; ++i) {
            UI::SetVisible(m_scene, m_lessonStars[i].node, (m_records.lessons >> i & 1) != 0);
        }
    }

    //-------------------------------------------------------------
    // なに切る？
    //-------------------------------------------------------------
    void PracticeScene::StartQuiz() {
        m_seed   = m_quizSeed != 0 ? m_quizSeed : static_cast<std::uint64_t>(std::time(nullptr));
        m_cursor = 0;
        if(m_quizSeed != 0) {
            ++m_quizSeed;    // もう1回あそぶと、次の問題になる
        }
        m_question = m_score = m_perfect = 0;
        m_useMoko  = false;
        UI::SetVisible(m_scene, m_menu, false);
        UI::SetVisible(m_scene, m_play, true);
        UI::SetText(m_scene, m_big, "");
        UI::SetText(m_scene, m_titleText, "なに切る？");
        Tsukino::Core::Log::Info("Practice: quiz " + std::to_string(m_seed));
        ShowQuestion();
    }

    void PracticeScene::ShowQuestion() {
        static constexpr const char* kSeats[] = {"東家", "南家", "西家", "北家"};
        auto made = Game::NextQuestion(m_seed, m_cursor);
        if(!made) {
            Tsukino::Core::Log::Warn("PracticeScene: no question was made");
            EndQuiz();
            return;
        }
        m_quiz                      = std::move(*made);
        const Game::QuizQuestion& q = m_quiz;
        m_mode                      = Mode::Quiz;
        ShowTiles({std::vector<Tile>(q.hand.begin(), q.hand.end() - 1), {q.hand.back()}}, kQuizY);
        UI::SetText(m_scene, m_boardText,
                    "第" + std::to_string(m_question + 1) + "問　東1局・" + kSeats[q.seatWind % 4] + "・" + std::to_string(q.turn) + "巡目　（いま " + std::to_string(m_score) + "点）");
        UI::SetVisible(m_scene, m_doraNode, true);
        UI::SetTileChip(m_scene, m_dora, q.indicator);
        SetButton("");
        Say("どの牌を切る？\n手がいちばん進みやすくなる牌を、えらんでね。", Character::Feeling::Thinking);
        Tsukino::Core::Log::Info("Practice: question " + std::to_string(m_question + 1) + " " + ToNotation(q.hand) + " best " + ToNotation(q.Best().type));
    }

    void PracticeScene::PlaceMark(const UI::Soft& mark, int tile, float lift) {
        const float3 at = m_scene.GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::TransformComponent>(m_chips[static_cast<std::size_t>(tile)].soft.node).position;
        UI::SetPosition(m_scene, mark.node, float2(float(at.x), float(at.y) - lift));
        UI::SetVisible(m_scene, mark.node, true);
        UI::Motion::PopIn(m_scene.GetRegistry(), mark.body);
    }

    void PracticeScene::AnswerQuiz(int index) {
        const Game::QuizQuestion& q      = m_quiz;
        const TileType            chosen = m_tiles[static_cast<std::size_t>(index)].type;
        const int                 points = q.Points(chosen);
        const auto&               best   = q.Best();
        const auto*               mine   = q.Find(chosen);
        m_score += points;
        m_perfect += points == Game::kQuizBest ? 1 : 0;
        m_mode = Mode::QuizAnswer;

        // 正解の牌に肉球、ちがう牌を選んだら「あなた」の印
        const auto answer = std::find_if(m_tiles.begin(), m_tiles.end(), [&best](const Tile& t) { return t.type == best.type; });
        PlaceMark(m_paw, points == Game::kQuizBest ? index : static_cast<int>(answer - m_tiles.begin()), 50.0f);
        FillAnswer(m_rows[0], ToJapanese(best.type) + "を切ると　" + std::to_string(best.left) + "枚", best.types);
        std::string        text;
        Character::Feeling feeling = Character::Feeling::Happy;
        if(points == Game::kQuizBest) {
            text = "だいせいかい！ +" + std::to_string(points) + "点\n進む牌が、いちばん多くなるよ。";
            m_sparkle.Play(300.0f);
        } else {
            PlaceMark(m_mine, index, 48.0f);
            const bool close = points > 0;
            FillAnswer(m_rows[1], ToJapanese(chosen) + "を切ると　" + (close ? std::to_string(mine->left) + "枚" : "1歩とおい"), mine->types);
            text    = close ? "おしい！ +" + std::to_string(points) + "点\n" + ToJapanese(best.type) + "のほうが、進む牌が" + std::to_string(best.left - mine->left) + "枚多いよ。"
                            : "ざんねん！\nその牌を切ると、手が1歩とおくなっちゃうよ。";
            feeling = close ? Character::Feeling::Surprised : Character::Feeling::Sad;
        }
        UI::SetText(m_scene, m_boardText, "第" + std::to_string(m_question + 1) + "問のこたえ　テンパイまで、あと" + std::to_string(best.shanten) + "枚の形　（いま " + std::to_string(m_score) + "点）");
        m_sounds.Play(points == Game::kQuizBest ? View::Sfx::Riichi : points > 0 ? View::Sfx::Call : View::Sfx::RoundDraw, 0.6f);
        Say(text, feeling);
        SetButton(m_question + 1 < Game::kQuizCount ? "次へ" : "けっか");
        Tsukino::Core::Log::Info("Practice: chose " + ToNotation(chosen) + " +" + std::to_string(points));
    }

    void PracticeScene::EndQuiz() {
        m_mode = Mode::QuizEnd;
        ShowTiles({}, 0.0f);
        UI::SetVisible(m_scene, m_doraNode, false);
        UI::SetText(m_scene, m_boardText, "");
        const bool record = m_score > m_records.quizBest;
        if(record) {
            m_records.quizBest = m_score;
            SaveRecords();
        }
        UI::SetText(m_scene, m_big, std::to_string(m_score) + "点");
        UI::Motion::PopIn(m_scene.GetRegistry(), m_big);
        m_sounds.Play(View::Sfx::Win, 0.6f);
        m_sparkle.Play(320.0f);
        Say("せいかい " + std::to_string(m_perfect) + "問、おしい " + std::to_string((m_score - m_perfect * Game::kQuizBest) / Game::kQuizClose) + "問だったよ。\n" +
                (record ? "いままでで、いちばんいい点だよ！" : "最高は " + std::to_string(m_records.quizBest) + "点。また、いっしょに考えようね。"),
            Character::Feeling::Happy);
        SetButton("もう1回");
        Tsukino::Core::Log::Info("Practice: score " + std::to_string(m_score) + (record ? " (best)" : ""));
    }

    //-------------------------------------------------------------
    // はじめての麻雀
    //-------------------------------------------------------------
    void PracticeScene::StartLesson(int index) {
        m_lesson  = index;
        m_page    = 0;
        m_mode    = Mode::Lesson;
        m_useMoko = true;
        UI::SetVisible(m_scene, m_menu, false);
        UI::SetVisible(m_scene, m_play, true);
        UI::SetVisible(m_scene, m_doraNode, false);
        UI::SetText(m_scene, m_big, "");
        UI::SetText(m_scene, m_boardText, "");
        UI::SetText(m_scene, m_titleText, "第" + std::to_string(index + 1) + "話　" + Character::AllLessons()[static_cast<std::size_t>(index)].title);
        Tsukino::Core::Log::Info("Practice: lesson " + std::to_string(index + 1));
        ShowPage();
    }

    void PracticeScene::ShowPage() {
        const Character::Lesson& lesson = Character::AllLessons()[static_cast<std::size_t>(m_lesson)];
        if(m_page < static_cast<int>(lesson.pages.size())) {
            const auto& page = lesson.pages[static_cast<std::size_t>(m_page)];
            ShowTiles(Groups(page.tiles), kLessonY);
            // 牌を見せないページでは、盤ごと片づける
            UI::SetVisible(m_scene, m_board.node, !page.tiles.empty());
            Say(page.text, page.feeling);
            SetButton("次へ");
            return;
        }
        m_mode = Mode::LessonAsk;
        UI::SetVisible(m_scene, m_board.node, true);
        std::vector<std::vector<Tile>> choices = Groups(lesson.tiles);
        ShowTiles(choices, kLessonY);
        Say(lesson.question, Character::Feeling::Thinking);
        SetButton("");
    }

    void PracticeScene::AnswerLesson(int index) {
        const Character::Lesson& lesson = Character::AllLessons()[static_cast<std::size_t>(m_lesson)];
        const bool               right  = m_tiles[static_cast<std::size_t>(index)].type == ParseTiles(lesson.answer).front().type;
        Tsukino::Core::Log::Info("Practice: lesson answer " + ToNotation(m_tiles[static_cast<std::size_t>(index)]) + (right ? " right" : " wrong"));
        m_sounds.Play(right ? View::Sfx::Riichi : View::Sfx::RoundDraw, 0.6f);
        if(!right) {
            UI::Motion::Wiggle(m_scene.GetRegistry(), m_chips[static_cast<std::size_t>(index)].soft.body, 8.0f);
            Say(lesson.wrong, Character::Feeling::Surprised);
            return;
        }
        m_mode = Mode::LessonRight;
        PlaceMark(m_paw, index, 50.0f);
        UI::SetSoftColor(m_scene, m_chips[static_cast<std::size_t>(index)].soft, UI::Theme::Hiyoko());
        UI::Motion::Bump(m_scene.GetRegistry(), m_chips[static_cast<std::size_t>(index)].soft.body, 0.25f);
        m_sparkle.Play(280.0f);
        Say(lesson.right, Character::Feeling::Happy);
        SetButton(m_lesson + 1 < Character::kLessonCount ? "次の話へ" : "おしまい");
        if((m_records.lessons >> m_lesson & 1) == 0) {
            m_records.lessons |= 1 << m_lesson;
            SaveRecords();
        }
    }

    void PracticeScene::Advance() {
        switch(m_mode) {
            case Mode::QuizAnswer:
                if(++m_question < Game::kQuizCount) {
                    ShowQuestion();
                } else {
                    EndQuiz();
                }
                break;
            case Mode::QuizEnd: StartQuiz(); break;
            case Mode::Lesson:
                ++m_page;
                ShowPage();
                break;
            case Mode::LessonRight:
                if(m_lesson + 1 < Character::kLessonCount) {
                    StartLesson(m_lesson + 1);
                } else {
                    OpenMenu();
                }
                break;
            default: break;
        }
    }

    void PracticeScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        // 話す子が入れかわるときは、横から出てくる
        const float follow = 1.0f - std::exp(-5.0f * deltaTime);
        m_mokoX += ((m_useMoko ? kStandX : kOutsideX) - m_mokoX) * follow;
        m_partnerX += ((m_useMoko ? kOutsideX : kStandX) - m_partnerX) * follow;
        m_moko.PlaceAt(float3(m_mokoX, kStageY, 0), kPi + m_mokoX * 0.5f);
        m_partner.PlaceAt(float3(m_partnerX, kStageY, 0), kPi + m_partnerX * 0.5f);
        m_moko.Update(deltaTime);
        m_partner.Update(deltaTime);

        if(IsTyping()) {
            m_typed += deltaTime * kLettersPerSecond;
            const int shown = std::min(static_cast<int>(m_typed), m_letters);
            if(shown != m_shown) {
                m_shown = shown;
                UI::SetText(m_scene, m_windowText, Head(m_text, m_shown));
            }
        }

        const auto* input = GetEngineContext(m_scene).inputSystem;
        const auto  key   = [input](KeyCode code) { return input != nullptr && input->IsKeyPressed(code); };
        if(UI::Clicked(m_scene, m_back.soft.body) || key(KeyCode::Escape)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            if(m_mode == Mode::Menu) {
                api.ChangeScene(std::make_unique<TitleScene>());
            } else {
                OpenMenu();
            }
            return;
        }
        if(m_mode == Mode::Menu) {
            if(UI::Clicked(m_scene, m_quizButton.soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                StartQuiz();
                return;
            }
            for(int i = 0; i < Character::kLessonCount; ++i) {
                if(UI::Clicked(m_scene, m_lessonButtons[i].soft.body)) {
                    m_sounds.Play(View::Sfx::Button, 0.6f);
                    StartLesson(i);
                    return;
                }
            }
            return;
        }

        const bool next = UI::IsVisible(m_scene, m_next.soft.node) && (UI::Clicked(m_scene, m_next.soft.body) || key(KeyCode::Space) || key(KeyCode::Enter));
        if(next) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            Advance();
            return;
        }
        if(CanChoose()) {
            int hover = -1;
            for(int i = 0; i < static_cast<int>(m_tiles.size()); ++i) {
                if(UI::Clicked(m_scene, m_pickers[i])) {
                    UI::SetSoftColor(m_scene, m_chips[i].soft, UI::Theme::Hex(0xFBF6EA));
                    m_mode == Mode::Quiz ? AnswerQuiz(i) : AnswerLesson(i);
                    return;
                }
                hover = UI::Hovered(m_scene, m_pickers[i]) ? i : hover;
            }
            if(hover != m_hover) {
                if(m_hover >= 0) {
                    UI::SetSoftColor(m_scene, m_chips[m_hover].soft, UI::Theme::Hex(0xFBF6EA));
                }
                if(hover >= 0) {
                    UI::SetSoftColor(m_scene, m_chips[hover].soft, UI::Theme::Hiyoko());
                    UI::Motion::Bump(m_scene.GetRegistry(), m_chips[hover].soft.body, 0.08f);
                }
                m_hover = hover;
            }
        }
        // 画面を押したら、文字を先に全部出す
        if(IsTyping() && UI::Clicked(m_scene, m_screen)) {
            m_shown = m_letters;
            UI::SetText(m_scene, m_windowText, m_text);
        }
    }
}    // namespace Mahjong::Scenes
