//-------------------------------------------------------------
//! @file    HumanInput.cpp
//! @brief   人の操作の実装
//-------------------------------------------------------------
#include "UI/HumanInput.hpp"

#include "Character/AdviceLines.hpp"
#include "Game/HumanChoices.hpp"
#include "Mahjong/Shanten.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/BuiltIn/ECS/Camera/CameraUtility.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/SpriteComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>

#include <algorithm>
#include <utility>

using namespace Tsukino::EngineIntegration;
using Tsukino::BuiltIn::ECS::CameraComponent;
using Tsukino::Input::KeyCode;
using Mahjong::Game::FindByTile;

namespace Mahjong::UI {
    namespace {
        const hlslpp::float2 kScreen(1280.0f, 720.0f);    // UI の基準の大きさ

        // ボタンの並び（右下から左へ、2 つで次の段へ上がる。河にかからない幅）
        constexpr float kButtonRight  = 1252.0f;
        constexpr float kButtonBottom = 554.0f;
        constexpr float kButtonGap    = 14.0f;
        constexpr float kRowStep      = 78.0f;
        constexpr int   kPerRow       = 2;
        const hlslpp::float2 kButtonSize(138.0f, 58.0f);
        const hlslpp::float2 kWideSize(168.0f, 58.0f);
        const hlslpp::float2 kWinSize(176.0f, 74.0f);

        // 手番の札（自分の名札の上）
        const hlslpp::float2 kNotePos(285.0f, 510.0f);

        // そうだんのボタン（自分のキャラの顔の上。押すと同じ所に吹き出しが出る）
        const hlslpp::float2 kAskPos(104.0f, 474.0f);

        // 安全・あぶないの印（手牌の左上のかど）と、その説明の札
        const hlslpp::float2 kSafetySize(26.0f, 27.0f);
        const hlslpp::float2 kSafetyOffset(-21.0f, -5.0f);
        const hlslpp::float2 kLegendPos(290.0f, 510.0f);

        // 待ちの表示（右の席の河の右下。左の端をそろえる）
        constexpr float kWaitLeft   = 884.0f;
        constexpr float kWaitY      = 542.0f;
        constexpr float kWaitHeight = 118.0f;
        constexpr float kWaitStep   = 44.0f;
        constexpr float kWaitChipH  = 46.0f;
        constexpr int   kWaitPerRow = 4;        // これより多い待ちは段を分ける
        constexpr float kWaitRowH   = 74.0f;

        // 便利ボタンで打つまでの間（ツモった牌やボタンが見えるように）
        constexpr int kHelpFrames = 18;

        //! "456s" の形（数牌3枚、赤は 0）
        std::string RunNotation(std::vector<Tile> tiles) {
            std::sort(tiles.begin(), tiles.end(), [](const Tile& a, const Tile& b) { return a.type < b.type; });
            std::string text;
            for(const Tile& t : tiles) {
                text += ToNotation(t).substr(0, 1);
            }
            return text + ToNotation(tiles.back()).substr(1);
        }

        std::string ButtonLabel(const Action& a) {
            switch(a.type) {
                case ActionType::Riichi: return "リーチ";
                case ActionType::Tsumo: return "ツモ";
                case ActionType::Ron: return "ロン";
                case ActionType::Pon: return a.tiles[0].red || a.tiles[1].red ? "ポン 赤" : "ポン";    // 赤を使うかで2つ並ぶことがある
                case ActionType::Chi: return "チー " + RunNotation({a.tiles[0], a.tiles[1], a.tile});
                case ActionType::Daiminkan: return "カン";
                case ActionType::Ankan: return "カン " + ToNotation(a.tiles.front().type);
                case ActionType::Kakan: return "カン " + ToNotation(a.tile.type);
                case ActionType::KyuushuKyuuhai: return "九種九牌";
                case ActionType::Kita: return "北抜き";
                case ActionType::Pass: return "スキップ";
                default: return "";
            }
        }

        bool IsWin(ActionType type) { return type == ActionType::Tsumo || type == ActionType::Ron; }

        hlslpp::float4 ButtonColor(ActionType type) {
            switch(type) {
                case ActionType::Tsumo:
                case ActionType::Ron: return Theme::Ichigo();
                case ActionType::Riichi: return Theme::Hiyoko();
                case ActionType::Pass: return Theme::Cream();
                case ActionType::Kita: return Theme::Sakura();
                case ActionType::KyuushuKyuuhai: return Theme::Lavender();
                default: return Theme::Mint();
            }
        }

        hlslpp::float2 ButtonSize(const Action& a) {
            if(IsWin(a.type)) {
                return kWinSize;
            }
            return a.type == ActionType::Chi || a.type == ActionType::Ankan || a.type == ActionType::Kakan || a.type == ActionType::KyuushuKyuuhai
                       ? kWideSize
                       : kButtonSize;
        }

        //! 待ちの表示の見出しと、注意の色にするか
        std::pair<std::string, bool> WaitTitle(AI::WaitLimit limit, bool preview, bool canRiichi) {
            const std::string head = preview ? "切ると" : "";
            switch(limit) {
                case AI::WaitLimit::Part: return {head + "待ち・うすい牌は役なし", false};
                case AI::WaitLimit::TsumoOnly: return {head + (canRiichi ? "役なし・リーチかツモで" : "役なし・ツモだけ"), !canRiichi};
                case AI::WaitLimit::Furiten: return {head + "フリテン・ツモだけ", true};
                case AI::WaitLimit::NoWin: return {head + "役なし・あがれない", true};
                default: return {preview ? "切ると待ち" : "待ち", false};
            }
        }

        //! UTF-8 の文字数
        int CountLetters(const std::string& text) {
            return static_cast<int>(std::count_if(text.begin(), text.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
        }

        bool Pressed(Tsukino::ECS::Scene& scene, KeyCode key) {
            const auto* input = GetEngineContext(scene).inputSystem;
            return input != nullptr && input->IsKeyPressed(key);
        }

        int Total(const TileCounts& counts) {
            int n = 0;
            for(auto c : counts) {
                n += c;
            }
            return n;
        }
    }    // namespace

    void HumanInput::Initialize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity camera, const View::SoundBank* sounds) {
        m_scene        = &scene;
        m_camera       = camera;
        m_sounds       = sounds;
        auto& registry = scene.GetRegistry();
        for(auto& picker : m_pickers) {
            picker = CreateUIPanel(scene, hlslpp::float2(0, 0), hlslpp::float2(10, 10), hlslpp::float4(0, 0, 0, 0), entt::null, 2, true);
            SetVisible(scene, picker, false);
        }
        for(int i = 0; i < kMaxPickers; ++i) {
            m_marks[i] = MakeSoft(scene, Skin::Star, hlslpp::float2(0, 0), hlslpp::float2(24, 26), Theme::Mint(), entt::null, 3);
            Motion::IdleStyle style = Motion::Bouncy();
            style.swayDeg           = 10.0f;
            style.floatPx           = 3.0f;
            Motion::Idle(registry, m_marks[i].body, style, 1000 + i);
            SetVisible(scene, m_marks[i].node, false);
        }
        for(int i = 0; i < kMaxButtons; ++i) {
            SoftButton& button = m_buttons[i];
            button = MakeSoftButton(scene, Skin::Pill, "", hlslpp::float2(0, 0), kButtonSize, Theme::Mint(), entt::null, 30, 0.66f);
            m_buttonSparkles[i] = MakeNode(scene, hlslpp::float2(0, 0), button.soft.body);
            const auto a        = MakeDecor(scene, "Sparkle", hlslpp::float2(-80, -30), hlslpp::float2(28, 28), Theme::Hiyoko(), m_buttonSparkles[i], 34);
            const auto b        = MakeDecor(scene, "Sparkle", hlslpp::float2(82, 26), hlslpp::float2(22, 22), Theme::Milk(), m_buttonSparkles[i], 34);
            Motion::Twinkle(registry, a, 1100 + i);
            Motion::Twinkle(registry, b, 1120 + i);
            SetVisible(scene, button.soft.node, false);
        }

        m_note     = MakeSoft(scene, Skin::Pill, kNotePos, hlslpp::float2(196, 46), Theme::Hiyoko(), entt::null, 36);
        m_noteText = MakeLabel(scene, "", hlslpp::float2(0, -2), hlslpp::float2(196, 46), 0.52f, m_note.body, 38);
        Motion::Idle(registry, m_note.body, Motion::Bouncy(), 1200);
        Motion::Hide(registry, m_note.body);

        m_askButton = MakeSoftButton(scene, Skin::Pill, "そうだん", kAskPos, hlslpp::float2(142, 50), Theme::Mint(), entt::null, 20, 0.5f);
        Motion::IdleStyle askIdle = Motion::Bouncy();
        askIdle.tiltDeg           = -2.0f;
        Motion::Idle(registry, m_askButton.soft.body, askIdle, 1210);
        SetVisible(scene, m_askButton.soft.node, false);
        m_adviceMark = MakeSoft(scene, Skin::Paw, hlslpp::float2(0, 0), hlslpp::float2(38, 40), Theme::Sakura(), entt::null, 4);
        Motion::IdleStyle markIdle = Motion::Bouncy();
        markIdle.floatPx           = 5.0f;
        markIdle.swayDeg           = 8.0f;
        Motion::Idle(registry, m_adviceMark.body, markIdle, 1211);
        SetVisible(scene, m_adviceMark.node, false);
        m_buttonMark = MakeSoft(scene, Skin::Paw, hlslpp::float2(0, 0), hlslpp::float2(38, 40), Theme::Sakura(), entt::null, 37);
        Motion::Idle(registry, m_buttonMark.body, markIdle, 1213);
        SetVisible(scene, m_buttonMark.node, false);

        for(int i = 0; i < kMaxPickers; ++i) {
            Motion::IdleStyle style = Motion::Bouncy();
            style.swayDeg           = 5.0f;
            style.floatPx           = 1.5f;
            m_safeMarks[i]          = MakeSoft(scene, Skin::Heart, hlslpp::float2(0, 0), kSafetySize, Theme::Mint(), entt::null, 5);
            m_riskyMarks[i]         = MakeRiskyMark(hlslpp::float2(0, 0), entt::null, 5);
            Motion::Idle(registry, m_safeMarks[i].body, style, 1220 + i);
            Motion::Idle(registry, m_riskyMarks[i].body, style, 1240 + i);
            SetVisible(scene, m_safeMarks[i].node, false);
            SetVisible(scene, m_riskyMarks[i].node, false);
        }
        m_legend = MakeSoft(scene, Skin::Pill, kLegendPos, hlslpp::float2(222, 40), Theme::Milk(), entt::null, 7);
        MakeSoft(scene, Skin::Heart, hlslpp::float2(-90, -2), kSafetySize, Theme::Mint(), m_legend.body, 9);
        MakeLabel(scene, "安全", hlslpp::float2(-50, -2), hlslpp::float2(56, 34), 0.42f, m_legend.body, 10);
        MakeRiskyMark(hlslpp::float2(-4, -2), m_legend.body, 9);
        MakeLabel(scene, "あぶない", hlslpp::float2(54, -2), hlslpp::float2(90, 34), 0.42f, m_legend.body, 10);
        Motion::Idle(registry, m_legend.body, Motion::Gentle(), 1212);
        SetVisible(scene, m_legend.node, false);

        m_waitPanel = MakeSoft(scene, Skin::Panel, hlslpp::float2(200, kWaitY), hlslpp::float2(200, kWaitHeight), Theme::Milk(), entt::null, 6);
        m_waitTitle = MakeLabel(scene, "待ち", hlslpp::float2(0, 0), hlslpp::float2(110, 28), 0.42f, m_waitPanel.body, 9);
        for(int i = 0; i < kMaxWaits; ++i) {
            m_waitChips[i] = MakeTileChip(scene, Tile{}, hlslpp::float2(0, 0), kWaitChipH, m_waitPanel.body, 8);
            m_waitLeft[i]  = MakeLabel(scene, "", hlslpp::float2(0, 0), hlslpp::float2(48, 26), 0.4f, m_waitPanel.body, 11);
        }
        Motion::IdleStyle waitIdle = Motion::Gentle();
        waitIdle.tiltDeg           = 1.2f;
        Motion::Idle(registry, m_waitPanel.body, waitIdle, 1300);
        SetVisible(scene, m_waitPanel.node, false);
    }

    bool HumanInput::IsSelectable(const Tile& tile) const {
        if(!m_selfTurn) {
            return false;
        }
        return FindByTile(m_riichiMode ? m_riichiDiscards : m_discards, tile) != nullptr;
    }

    //-------------------------------------------------------------
    // 小さな札
    //-------------------------------------------------------------
    void HumanInput::ShowNote(const std::string& text, const hlslpp::float4& color, const hlslpp::float2& center, float seconds) {
        auto& registry = m_scene->GetRegistry();
        SetText(*m_scene, m_noteText, text);
        SetSoftColor(*m_scene, m_note, color);
        SetPosition(*m_scene, m_note.node, center);
        Motion::PopIn(registry, m_note.body);
        if(seconds > 0.0f) {
            Motion::PopOut(registry, m_note.body, seconds);
        }
    }

    void HumanInput::HideNote() { Motion::PopOut(m_scene->GetRegistry(), m_note.body); }

    //-------------------------------------------------------------
    // 助言（そうだん）
    //-------------------------------------------------------------
    void HumanInput::SetAssist(int mode, const std::string& characterId, std::function<void(const std::string&)> say) {
        m_assist    = mode;
        m_adviserId = characterId;
        m_say       = std::move(say);
    }

    Soft HumanInput::MakeRiskyMark(const hlslpp::float2& center, Tsukino::ECS::Entity parent, int sortOrder) {
        const Soft mark = MakeSoft(*m_scene, Skin::Circle, center, kSafetySize, Theme::Ichigo(), parent, sortOrder);
        MakeLabel(*m_scene, "!", hlslpp::float2(0, -1), kSafetySize, 0.5f, mark.body, sortOrder + 2);
        return mark;
    }

    void HumanInput::ShowAdvice(const Game::MatchDriver& driver) {
        const Round* round = driver.GetMatch().CurrentRoundPtr();
        if(round == nullptr || !m_advice) {
            return;
        }
        SetVisible(*m_scene, m_askButton.soft.node, false);
        const std::string text = Character::AdviceText(m_adviserId, *m_advice, m_adviceTurn++);
        m_adviceShown          = true;
        m_say(text);
        const bool win = m_advice->kind == AI::AdviceKind::Win;
        Tsukino::Core::Log::Info("UI: advice " + (m_advice->action.type == ActionType::Discard ? ToNotation(m_advice->action.tile) : std::string(ActionName(m_advice->action.type)) + " " + ToNotation(m_advice->action.tile)) + " / " + Character::AdviceFact(*m_advice));
        for(int i = 0; i < static_cast<int>(m_buttonActions.size()); ++i) {    // 押すとよいボタンに印を付けて弾ませる
            const Action& a = m_buttonActions[i];
            if(a.type == m_advice->action.type && (a.type == ActionType::Riichi || a.SameAs(m_advice->action))) {
                SetPosition(*m_scene, m_buttonMark.node, m_buttonCorner[i] + hlslpp::float2(14.0f, 4.0f));
                SetVisible(*m_scene, m_buttonMark.node, true);
                Motion::PopIn(m_scene->GetRegistry(), m_buttonMark.body);
                Motion::Bump(m_scene->GetRegistry(), m_buttons[i].soft.body, 0.2f);
                break;
            }
        }
        if(win || !m_selfTurn) {
            return;
        }
        auto& registry = m_scene->GetRegistry();
        Motion::PopIn(registry, m_adviceMark.body);
        // 危ない相手がいれば、ほかの牌の危なさも見せる
        const int seat = driver.HumanSeat();
        m_showSafety   = AI::HasThreat(*round, seat);
        if(m_showSafety) {
            for(int type = 0; type < kTileTypeCount; ++type) {
                m_safety[type] = AI::SafetyOf(*round, seat, static_cast<TileType>(type));
            }
            for(int i = 0; i < kMaxPickers; ++i) {
                Motion::PopIn(registry, m_safeMarks[i].body, 0.02f * static_cast<float>(i));
                Motion::PopIn(registry, m_riskyMarks[i].body, 0.02f * static_cast<float>(i));
            }
            HideNote();    // 説明の札と同じ所なので、手番の札は先に片づける
            SetVisible(*m_scene, m_legend.node, true);
            Motion::PopIn(registry, m_legend.body, 0.1f);
        }
    }

    void HumanInput::ClearAdvice() {
        SetVisible(*m_scene, m_askButton.soft.node, false);
        SetVisible(*m_scene, m_adviceMark.node, false);
        SetVisible(*m_scene, m_buttonMark.node, false);
        SetVisible(*m_scene, m_legend.node, false);
        for(int i = 0; i < kMaxPickers; ++i) {
            SetVisible(*m_scene, m_safeMarks[i].node, false);
            SetVisible(*m_scene, m_riskyMarks[i].node, false);
        }
        m_showSafety = false;
        if(m_adviceShown) {
            m_say("");
        }
        m_adviceShown = false;
        m_advice.reset();
    }

    //-------------------------------------------------------------
    // ボタン
    //-------------------------------------------------------------
    void HumanInput::StyleButton(int index, const Action& action) {
        SoftButton&          button = m_buttons[index];
        const hlslpp::float2 size   = ButtonSize(action);
        SetText(*m_scene, button.label, ButtonLabel(action));
        SetSoftColor(*m_scene, button.soft, ButtonColor(action.type));
        SetSoftSize(*m_scene, button.soft, size);
        SetSize(*m_scene, button.label, size);
        auto& font = m_scene->GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::FontComponent>(button.label);
        font.scale = IsWin(action.type) ? 0.95f : 0.66f;
        SetVisible(*m_scene, m_buttonSparkles[index], IsWin(action.type));
    }

    void HumanInput::LayoutButtons() {
        auto&     registry = m_scene->GetRegistry();
        const int count    = static_cast<int>(m_buttonActions.size());
        // 右下が最後のボタン（スキップ）。右から左へ並べ、2 つで上の段へ
        float x   = kButtonRight;
        int   row = 0;
        int   col = 0;
        for(int k = 0; k < count; ++k) {
            const int            i    = count - 1 - k;
            const hlslpp::float2 size = ButtonSize(m_buttonActions[i]);
            // 待ちの表示にかかる幅になったら、早めに次の段へ
            if(col == kPerRow || (col > 0 && m_waitVisible && x - float(size.x) < m_waitRight + kButtonGap)) {
                col = 0;
                ++row;
                x = kButtonRight;
            }
            // 段ごと・ボタンごとに少し高さを変える（きっちり並べない）
            const float jitter = (k % 2 == 0 ? 0.0f : -5.0f) + static_cast<float>(row) * 2.0f;
            const float cx     = x - float(size.x) * 0.5f;
            const float cy     = kButtonBottom - static_cast<float>(row) * kRowStep + jitter;
            SetPosition(*m_scene, m_buttons[i].soft.node, hlslpp::float2(cx, cy));
            m_buttonCorner[i] = hlslpp::float2(cx - float(size.x) * 0.5f, cy - float(size.y) * 0.5f);
            x -= float(size.x) + kButtonGap;
            ++col;

            Motion::IdleStyle style = Motion::Bouncy();
            style.tiltDeg           = (k % 2 == 0 ? 1.5f : -2.0f);
            if(IsWin(m_buttonActions[i].type)) {
                style.breathe = 0.05f;
                style.swayDeg = 2.5f;
            }
            Motion::Idle(registry, m_buttons[i].soft.body, style, 1400 + static_cast<std::uint32_t>(i));
            SetVisible(*m_scene, m_buttons[i].soft.node, true);
            Motion::PopIn(registry, m_buttons[i].soft.body, 0.07f * static_cast<float>(k));
        }
        m_buttonRows = count == 0 ? 0 : row + 1;
        for(int i = count; i < kMaxButtons; ++i) {
            SetVisible(*m_scene, m_buttons[i].soft.node, false);
        }
    }

    void HumanInput::Activate(Game::MatchDriver& driver, View::TableView& table) {
        const std::vector<Action> legal = driver.HumanLegalActions();
        m_legal      = legal;
        m_helpFrames = 0;
        m_active     = true;
        m_riichiMode = false;
        m_lastHover  = -1;
        m_keyHover   = -1;
        m_autoFrames = 0;
        m_autoHover  = -1;
        m_discards.clear();
        m_riichiDiscards.clear();
        m_buttonActions.clear();
        m_tenpaiDiscards.clear();

        const Game::HumanChoices choices = Game::MakeHumanChoices(legal, driver.HumanSeat());
        m_discards                       = choices.discards;
        m_riichiDiscards                 = choices.riichi;
        m_buttonActions                  = choices.buttons;
        m_selfTurn                       = !m_discards.empty();
        const bool hasRon                = choices.HasButton(ActionType::Ron);
        for(int i = 0; i < static_cast<int>(m_buttonActions.size()); ++i) {
            StyleButton(i, m_buttonActions[i]);
        }
        LayoutButtons();
        if(!m_buttonActions.empty()) {
            std::string names;
            for(const Action& a : m_buttonActions) {
                names += " " + ButtonLabel(a);
            }
            Tsukino::Core::Log::Info("UI: buttons" + names);
        }

        // 打つとテンパイになる牌
        if(m_selfTurn) {
            const Round* round = driver.GetMatch().CurrentRoundPtr();
            if(round != nullptr) {
                const Hand& hand   = round->Player(driver.HumanSeat()).hand;
                TileCounts  counts = hand.ConcealedCounts();
                for(const Tile& t : table.HandTiles(driver.HumanSeat())) {
                    if(FindByTile(m_discards, t) == nullptr || counts[t.type] == 0) {
                        continue;
                    }
                    --counts[t.type];
                    if(Shanten(counts, hand.MeldCount()) == 0) {
                        m_tenpaiDiscards.push_back(t.id);
                    }
                    ++counts[t.type];
                }
            }
        }

        // 小さな札
        const float noteY    = kButtonBottom - static_cast<float>(m_buttonRows) * kRowStep + 18.0f;
        const bool  hasTsumo = std::any_of(m_buttonActions.begin(), m_buttonActions.end(), [](const Action& a) { return a.type == ActionType::Tsumo; });
        if(hasTsumo) {
            ShowNote("ツモれるよ！", Theme::Ichigo(), hlslpp::float2(1150, noteY), 0.0f);
        } else if(m_selfTurn) {
            ShowNote("あなたの番", Theme::Hiyoko(), kNotePos, 0.9f);
        } else if(!m_buttonActions.empty()) {
            ShowNote(hasRon ? "ロンできるよ！" : "鳴けるよ", hasRon ? Theme::Ichigo() : Theme::Mint(), hlslpp::float2(1150, noteY), 0.0f);
        }
        RefreshDimming(driver, table);
        if(IsChoosingCall()) {
            table.FocusCall(m_buttonActions.front().tile);    // どの行動も、対象の牌を持っている
        }

        // 助言できる場面なら、「そうだん」を出す（いつも出す設定なら、すぐ話す）
        const Round* current = driver.GetMatch().CurrentRoundPtr();
        if(m_assist > 0 && m_say && current != nullptr) {
            m_advice = m_selfTurn ? AI::AdviseSelfTurn(*current, driver.HumanSeat(), legal) : AI::AdviseResponse(*current, driver.HumanSeat(), legal);
            if(m_advice && m_assist == 2) {
                ShowAdvice(driver);
            } else if(m_advice) {
                SetVisible(*m_scene, m_askButton.soft.node, true);
                Motion::PopIn(m_scene->GetRegistry(), m_askButton.soft.body);
            }
        }
    }

    void HumanInput::Deactivate(View::TableView& table, int pressedButton) {
        ClearAdvice();
        auto& registry = m_scene->GetRegistry();
        m_active       = false;
        m_selfTurn     = false;
        m_riichiMode   = false;
        for(auto& picker : m_pickers) {
            SetVisible(*m_scene, picker, false);
        }
        for(auto& mark : m_marks) {
            SetVisible(*m_scene, mark.node, false);
        }
        // 押したボタンは弾んでから、他はすぐに縮んで消える
        for(int i = 0; i < static_cast<int>(m_buttonActions.size()) && i < kMaxButtons; ++i) {
            Motion::PopOut(registry, m_buttons[i].soft.body, i == pressedButton ? 0.28f : 0.0f);
        }
        HideNote();
        table.ClearFocus();
        table.MarkSameType(-1);
        for(const Tile& t : m_dimmed) {
            table.SetDimmed(t, false);
        }
        m_dimmed.clear();
        m_tenpaiDiscards.clear();
    }

    void HumanInput::RefreshDimming(Game::MatchDriver& driver, View::TableView& table) {
        for(const Tile& t : m_dimmed) {
            table.SetDimmed(t, false);
        }
        m_dimmed.clear();
        if(!m_selfTurn) {
            return;
        }
        for(const Tile& t : table.HandTiles(driver.HumanSeat())) {
            if(!IsSelectable(t)) {
                table.SetDimmed(t, true);
                m_dimmed.push_back(t);
            }
        }
    }

    void HumanInput::PlacePickers(Game::MatchDriver& driver, View::TableView& table) {
        const int   seat     = driver.HumanSeat();
        const auto& hand     = table.HandTiles(seat);
        auto&       registry = m_scene->GetRegistry();
        const auto& camera   = registry.GetComponent<CameraComponent>(m_camera);

        int hover   = -1;
        int advised = -1;
        for(int i = 0; i < kMaxPickers; ++i) {
            const Tsukino::ECS::Entity picker = m_pickers[i];
            const bool selectable = i < static_cast<int>(hand.size()) && IsSelectable(hand[i]);
            if(!selectable) {
                SetVisible(*m_scene, picker, false);
                SetVisible(*m_scene, m_marks[i].node, false);
                SetVisible(*m_scene, m_safeMarks[i].node, false);
                SetVisible(*m_scene, m_riskyMarks[i].node, false);
                continue;
            }
            // 牌の表の面（少し寝ている）の四隅を画面へ写す。上は浮かせた分だけ余らせる
            const View::Pose     pose     = table.HandTilePose(seat, i);
            const float          hw       = View::Dim::TileWidth * 0.5f;
            const float          hh       = View::Dim::TileHeight * 0.5f;
            const float          ht       = View::Dim::TileThickness * 0.5f;
            const hlslpp::float3 topLeft  = pose.position + View::Rotate(pose.rotation, hlslpp::float3(-hw, ht, hh + 0.012f));
            const hlslpp::float3 botRight = pose.position + View::Rotate(pose.rotation, hlslpp::float3(hw, ht, -hh));
            const hlslpp::float3 above    = pose.position + View::Rotate(pose.rotation, hlslpp::float3(0.0f, ht, hh));
            hlslpp::float2       a, b, top;
            if(!Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, topLeft, kScreen, a) ||
               !Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, botRight, kScreen, b) ||
               !Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, above, kScreen, top)) {
                SetVisible(*m_scene, picker, false);
                continue;
            }
            SetPosition(*m_scene, picker, a);
            SetSize(*m_scene, picker, b - a);
            SetVisible(*m_scene, picker, true);
            if(Hovered(*m_scene, picker)) {
                hover = i;
            }

            // 危ない相手がいるときの、安全・あぶないの印
            const AI::TileSafety safety = m_showSafety ? m_safety[hand[i].type] : AI::TileSafety::Unclear;
            SetVisible(*m_scene, m_safeMarks[i].node, safety == AI::TileSafety::Safe);
            SetVisible(*m_scene, m_riskyMarks[i].node, safety == AI::TileSafety::Risky);
            SetPosition(*m_scene, m_safeMarks[i].node, top + kSafetyOffset);
            SetPosition(*m_scene, m_riskyMarks[i].node, top + kSafetyOffset);

            // 打つとテンパイになる牌に星（リーチできる牌はひよこ色）
            const bool isAdvised = m_adviceShown && m_advice->kind != AI::AdviceKind::Win && hand[i].id == m_advice->action.tile.id;
            if(isAdvised) {
                advised = i;
                SetPosition(*m_scene, m_adviceMark.node, top - hlslpp::float2(0.0f, 30.0f));
            }
            const bool tenpai = !isAdvised && std::find(m_tenpaiDiscards.begin(), m_tenpaiDiscards.end(), hand[i].id) != m_tenpaiDiscards.end();
            SetVisible(*m_scene, m_marks[i].node, tenpai);
            if(tenpai) {
                SetPosition(*m_scene, m_marks[i].node, top - hlslpp::float2(0.0f, 20.0f));
                SetSoftColor(*m_scene, m_marks[i], FindByTile(m_riichiDiscards, hand[i]) != nullptr ? Theme::Hiyoko() : Theme::Mint());
            }
        }
        // キーで選んでいる間はそれを優先し、マウスを別の牌へ動かしたらマウスに戻す
        if(hover != m_mouseHover) {
            m_mouseHover = hover;
            if(hover >= 0) {
                m_keyHover = -1;
            }
        }
        if(m_keyHover >= static_cast<int>(hand.size()) || (m_keyHover >= 0 && !IsSelectable(hand[m_keyHover]))) {
            m_keyHover = -1;
        }
        if(m_keyHover >= 0) {
            hover = m_keyHover;
        }
        if(hover < 0 && m_autoHover >= 0) {
            hover = m_autoHover;    // おまかせで選ぶ牌
        }
        SetVisible(*m_scene, m_adviceMark.node, advised >= 0);
        table.SetHover(seat, hover >= 0 ? hover : advised);    // カーソルが牌に無ければ、すすめる牌を持ち上げておく
        table.MarkSameType(hover >= 0 ? static_cast<int>(hand[hover].type) : -1);
        m_lastHover = hover;
    }

    //-------------------------------------------------------------
    // 待ち
    //-------------------------------------------------------------
    HumanInput::WaitView HumanInput::ComputeWaits(const Game::MatchDriver& driver, const Tile* discard) const {
        WaitView     view;
        const Round* round = driver.GetMatch().CurrentRoundPtr();
        if(round == nullptr) {
            return view;
        }
        const int          seat   = driver.HumanSeat();
        const PlayerState& player = round->Player(seat);
        view.waits                = AI::CheckWaits(*round, seat, discard);
        view.preview              = discard != nullptr;
        view.canRiichi            = player.hand.IsClosed() && !player.riichi && round->Score(seat) >= 1000 && round->GetWall().LiveRemaining() >= round->PlayerCount();
        return view;
    }

    void HumanInput::ShowWaits(const WaitView& view) {
        if(view == m_waitShown && m_waitVisible == !view.waits.types.empty()) {
            return;
        }
        m_waitShown = view;
        auto& registry = m_scene->GetRegistry();
        if(view.waits.types.empty()) {
            if(m_waitVisible) {
                SetVisible(*m_scene, m_waitPanel.node, false);
                m_waitVisible = false;
            }
            return;
        }
        const int   count = std::min(static_cast<int>(view.waits.types.size()), kMaxWaits);
        const auto [title, warn] = WaitTitle(view.waits.limit, view.preview, view.canRiichi);
        const float titleWidth   = 14.5f * static_cast<float>(CountLetters(title));
        const int   rows         = std::max(1, (count + kWaitPerRow - 1) / kWaitPerRow);
        const int   perRow       = (count + rows - 1) / rows;
        const float extra        = static_cast<float>(rows - 1) * kWaitRowH;    // 上へ伸ばす分
        const float width        = std::max({view.preview ? 132.0f : 96.0f, 30.0f + kWaitStep * static_cast<float>(perRow), 26.0f + titleWidth});
        m_waitRight       = kWaitLeft + width;
        SetSoftSize(*m_scene, m_waitPanel, hlslpp::float2(width, kWaitHeight + extra));
        SetPosition(*m_scene, m_waitPanel.node, hlslpp::float2(kWaitLeft + width * 0.5f, kWaitY - extra * 0.5f));
        SetSoftColor(*m_scene, m_waitPanel, warn ? Theme::Hex(0xFFD9DC) : view.preview ? Theme::Hex(0xFFF1C9) : Theme::Milk());
        SetText(*m_scene, m_waitTitle, title);
        SetSize(*m_scene, m_waitTitle, hlslpp::float2(width, 28.0f));
        SetPosition(*m_scene, m_waitTitle, hlslpp::float2(0.0f, -40.0f - extra * 0.5f));
        for(int i = 0; i < kMaxWaits; ++i) {
            const bool shown = i < count;
            SetVisible(*m_scene, m_waitChips[i].soft.node, shown);
            SetVisible(*m_scene, m_waitLeft[i], shown);
            if(!shown) {
                continue;
            }
            const int   row   = i / perRow;
            const int   inRow = std::min(perRow, count - row * perRow);
            const float x     = kWaitStep * (static_cast<float>(i % perRow) - static_cast<float>(inRow - 1) * 0.5f);
            const float y     = static_cast<float>(row) * kWaitRowH - extra * 0.5f;
            Tile        tile;
            tile.type = view.waits.types[i];
            SetTileChip(*m_scene, m_waitChips[i], tile);
            // 一部の待ちだけ役が無いときは、その牌をうすくする
            const bool faded = view.waits.limit == AI::WaitLimit::Part && !view.waits.yaku[i];
            SetSoftColor(*m_scene, m_waitChips[i].soft, faded ? Theme::Hex(0xE3DACA) : Theme::Hex(0xFFFDF6));
            registry.GetComponent<Tsukino::BuiltIn::ECS::SpriteComponent>(m_waitChips[i].face).tintColor = hlslpp::float4(1, 1, 1, faded ? 0.4f : 1.0f);
            SetPosition(*m_scene, m_waitChips[i].soft.node, hlslpp::float2(x, y - 4.0f));
            SetPosition(*m_scene, m_waitLeft[i], hlslpp::float2(x, y + 36.0f));
            SetText(*m_scene, m_waitLeft[i], "残" + std::to_string(view.waits.left[i]));
            SetTextColor(*m_scene, m_waitLeft[i], view.waits.left[i] == 0 ? Theme::Ichigo() : Theme::Choco());
            Motion::PopIn(registry, m_waitChips[i].soft.body, 0.05f * static_cast<float>(i));
        }
        SetVisible(*m_scene, m_waitPanel.node, true);
        Tsukino::Core::Log::Info(std::string("UI: waits ") + (view.preview ? "preview " : "") + std::to_string(count) + " " + title);
        if(!m_waitVisible) {
            Motion::PopIn(registry, m_waitPanel.body);
        } else {
            Motion::Bump(registry, m_waitPanel.body, 0.06f);
        }
        m_waitVisible = true;
    }

    void HumanInput::UpdateWaits(const Game::MatchDriver& driver, const View::TableView& table, int hoverIndex) {
        const Round* round = driver.GetMatch().CurrentRoundPtr();
        if(round == nullptr) {
            return;
        }
        const int   seat = driver.HumanSeat();
        const auto& hand = table.HandTiles(seat);

        // 手と、カーソルを乗せた牌が変わったときだけ数え直す
        std::string key;
        for(const Tile& t : round->Player(seat).hand.concealed) {
            key += static_cast<char>(t.id);
        }
        key += static_cast<char>(round->Player(seat).hand.MeldCount());
        // 見逃しやリーチで、同じ手でも和了できるかが変わる
        key += round->Player(seat).tempFuriten ? 'f' : '-';
        key += round->Player(seat).riichiFuriten ? 'F' : '-';
        key += round->Player(seat).riichi ? 'r' : '-';
        const Tile* hovered = nullptr;
        if(m_active && m_selfTurn && hoverIndex >= 0 && hoverIndex < static_cast<int>(hand.size()) &&
           std::find(m_tenpaiDiscards.begin(), m_tenpaiDiscards.end(), hand[hoverIndex].id) != m_tenpaiDiscards.end()) {
            hovered = &hand[hoverIndex];
            key += '#';
            key += static_cast<char>(hovered->id);
        }
        if(key == m_waitKey) {
            return;
        }
        m_waitKey = key;
        if(driver.GetMatch().RoundsPlayed() != m_waitRound) {    // 前の局の待ちを持ち越さない（親は14枚から始まる）
            m_waitRound   = driver.GetMatch().RoundsPlayed();
            m_waitCurrent = WaitView{};
        }

        if(hovered != nullptr) {
            ShowWaits(ComputeWaits(driver, hovered));
            return;
        }
        const WaitView current = ComputeWaits(driver, nullptr);
        if(Total(round->Player(seat).hand.ConcealedCounts()) % 3 == 1) {
            m_waitCurrent = current;
            ShowWaits(current);
        } else {
            // 14 枚のとき（ツモった後）は、ツモる前の待ちをそのまま見せる
            ShowWaits(m_waitCurrent);
        }
    }

    bool HumanInput::HelpStep(Game::MatchDriver& driver, View::TableView& table) {
        const Round* round = driver.GetMatch().CurrentRoundPtr();
        const auto   pick  = round != nullptr ? Game::PickAutoHelp(m_help, m_legal, round->DrawnTile()) : std::nullopt;
        if(!pick) {
            m_helpFrames = 0;
            return false;
        }
        if(++m_helpFrames < kHelpFrames) {
            return false;
        }
        Tsukino::Core::Log::Info(std::string("UI: help did ") + ActionName(pick->type));
        const Action action = *pick;
        Submit(driver, table, action, Game::HumanChoices{m_discards, m_riichiDiscards, m_buttonActions}.ButtonOf(action));
        return true;
    }

    bool HumanInput::AutoStep(Game::MatchDriver& driver, View::TableView& table) {
        if(!m_autoPlay) {
            return false;
        }
        if(m_autoFrames == 0) {
            m_autoAction = driver.SuggestForHuman();
        }
        ++m_autoFrames;
        const bool discardLike = m_autoAction.type == ActionType::Discard || m_autoAction.type == ActionType::Riichi;
        const int  button      = Game::HumanChoices{m_discards, m_riichiDiscards, m_buttonActions}.ButtonOf(m_autoAction);
        if(m_autoAction.type == ActionType::Riichi && !m_riichiMode && m_autoFrames == 30) {
            if(button >= 0) {
                m_riichiMode = true;
                SetText(*m_scene, m_buttons[button].label, "リーチ取消");
                Motion::Bump(m_scene->GetRegistry(), m_buttons[button].soft.body, 0.15f);
                ShowNote("切る牌をえらんでね", Theme::Hiyoko(), kNotePos, 1.6f);
                RefreshDimming(driver, table);
            }
        }
        if(discardLike && m_autoFrames == 45) {
            const auto& hand = table.HandTiles(driver.HumanSeat());
            for(int i = 0; i < static_cast<int>(hand.size()); ++i) {
                if(hand[i].id == m_autoAction.tile.id) {
                    m_autoHover = i;
                }
            }
        }
        if(m_autoFrames < 80) {
            return false;
        }
        Tsukino::Core::Log::Info("UI: auto " + std::string(discardLike ? "discard" : ButtonLabel(m_autoAction)));
        // 人が押したときと同じ行動（牌やボタンが持つもの）を渡す。CPU の行動をそのまま渡すと、ボタンの不具合に気づけない
        const Action* pressed = discardLike ? FindByTile(m_riichiMode ? m_riichiDiscards : m_discards, m_autoAction.tile) : button >= 0 ? &m_buttonActions[button] : nullptr;
        if(pressed == nullptr) {
            Tsukino::Core::Log::Warn(std::string("UI: no button for ") + ActionName(m_autoAction.type));
            pressed = &m_autoAction;
        }
        const Action chosen = *pressed;
        Submit(driver, table, chosen, discardLike ? -1 : button);
        return true;
    }

    void HumanInput::MoveKeyHover(const std::vector<Tile>& hand) {
        const int step = (Pressed(*m_scene, KeyCode::Right) ? 1 : 0) - (Pressed(*m_scene, KeyCode::Left) ? 1 : 0);
        const int size = std::min(static_cast<int>(hand.size()), kMaxPickers);
        if(!m_keysEnabled || step == 0 || size == 0) {
            return;
        }
        // 何も選んでいなければ、右端（ツモった牌）から始める
        int index = m_keyHover >= 0 ? m_keyHover + step : m_lastHover >= 0 && m_lastHover < size ? m_lastHover + step : size - 1;
        for(int tried = 0; tried < size; ++tried, index += step) {
            index = (index + size) % size;
            if(IsSelectable(hand[index])) {
                m_keyHover = index;
                return;
            }
        }
    }

    void HumanInput::Submit(Game::MatchDriver& driver, View::TableView& table, const Action& action, int pressedButton) {
        Deactivate(table, pressedButton);
        if(!driver.SubmitHuman(action)) {
            Tsukino::Core::Log::Warn(std::string("UI: the round refused ") + ActionName(action.type));    // ボタンが出直すだけに見えるので、必ず残す
        }
    }

    void HumanInput::Update(Game::MatchDriver& driver, View::TableView& table) {
        if(driver.HumanSeat() < 0) {
            return;
        }
        if(!driver.IsWaitingForHuman()) {
            if(m_active) {
                Deactivate(table);
            }
            UpdateWaits(driver, table, -1);
            return;
        }
        if(!m_active) {
            // 鳴かないなら、ボタンを出さずにスキップする
            const auto pick = Game::PickAutoHelp(m_help, driver.HumanLegalActions(), Tile{});
            if(pick && pick->type == ActionType::Pass) {
                if(!driver.SubmitHuman(*pick)) {
                    Tsukino::Core::Log::Warn("UI: the round refused a skip");
                }
                return;
            }
            Activate(driver, table);
            // リーチ中などで、ツモ切りしか選べないなら自動で打つ
            if(m_buttonActions.empty() && m_discards.size() == 1) {
                const std::vector<Action> legal = driver.HumanLegalActions();
                if(legal.size() == 1) {
                    Submit(driver, table, m_discards.front());
                    return;
                }
            }
        }

        if(m_advice && !m_adviceShown && Clicked(*m_scene, m_askButton.soft.body)) {
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Button, 0.6f);
            }
            ShowAdvice(driver);
        }
        if(HelpStep(driver, table) || AutoStep(driver, table)) {
            return;
        }

        // ボタン
        auto keyed = [&](int i) {
            const bool digit = i < 9 && Pressed(*m_scene, static_cast<KeyCode>(static_cast<int>(KeyCode::D1) + i));
            return m_keysEnabled && (digit || (m_buttonActions[i].type == ActionType::Pass && Pressed(*m_scene, KeyCode::Space)));
        };
        for(int i = 0; i < static_cast<int>(m_buttonActions.size()); ++i) {
            if(!Clicked(*m_scene, m_buttons[i].soft.body) && !keyed(i)) {
                continue;
            }
            const Action& a = m_buttonActions[i];
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Button, 0.6f);
            }
            if(a.type == ActionType::Riichi) {
                m_riichiMode = !m_riichiMode;
                SetText(*m_scene, m_buttons[i].label, m_riichiMode ? "リーチ取消" : "リーチ");
                Motion::Wiggle(m_scene->GetRegistry(), m_buttons[i].soft.body, 10.0f);
                if(m_riichiMode) {
                    ShowNote("切る牌をえらんでね", Theme::Hiyoko(), kNotePos, 1.6f);
                }
                RefreshDimming(driver, table);
                return;
            }
            Submit(driver, table, a, i);
            return;
        }

        if(!m_selfTurn) {
            UpdateWaits(driver, table, -1);
            return;
        }
        // 手牌
        const auto& hand = table.HandTiles(driver.HumanSeat());
        MoveKeyHover(hand);
        const bool enter = m_keysEnabled && Pressed(*m_scene, KeyCode::Enter);
        for(int i = 0; i < static_cast<int>(hand.size()) && i < kMaxPickers; ++i) {
            if((!Clicked(*m_scene, m_pickers[i]) && !(enter && i == m_keyHover)) || !IsSelectable(hand[i])) {
                continue;
            }
            const Action* a = FindByTile(m_riichiMode ? m_riichiDiscards : m_discards, hand[i]);
            if(a != nullptr) {
                Action chosen = *a;
                Submit(driver, table, chosen);
                return;
            }
        }
        PlacePickers(driver, table);
        UpdateWaits(driver, table, m_lastHover);
    }
}    // namespace Mahjong::UI
