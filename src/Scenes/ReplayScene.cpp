//-------------------------------------------------------------
//! @file    ReplayScene.cpp
//! @brief   牌譜の再生と、ふりかえりの画面の実装
//-------------------------------------------------------------
#include "Scenes/ReplayScene.hpp"

#include "AI/CpuPlayer.hpp"
#include "Character/AdviceLines.hpp"
#include "Character/Characters.hpp"
#include "Scenes/AlbumScene.hpp"
#include "Scenes/GameScene.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/TableLayout.hpp"

#include <Tsukino/BuiltIn/ECS/Camera/CameraUtility.hpp>
#include <Tsukino/BuiltIn/ECS/Component/CameraComponent.hpp>
#include <Tsukino/Core/Input/InputSystem.hpp>
#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/EngineContext.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;
using hlslpp::float3;
using Tsukino::Input::KeyCode;

namespace Mahjong::Scenes {
    namespace {
        // 局の結果の札（60〜79）より手前に置き、結果を見ている間も押せるようにする
        constexpr int kControlSort = 90;
        constexpr int kSummarySort = 120;

        //! グラフの線の色（席の色を、明るい地でも見えるように濃くしたもの）
        hlslpp::float4 LineColor(int seat) {
            constexpr std::uint32_t kColors[] = {0xE0607C, 0x3AA583, 0xDB9A00, 0x8468CF};
            return UI::Theme::Hex(kColors[seat % 4]);
        }

        std::string TileName(const Tile& tile) { return (tile.red ? "赤" : "") + ToJapanese(tile.type); }

        std::string Describe(const Action& a) {
            switch(a.type) {
                case ActionType::Discard: return TileName(a.tile) + "を切る";
                case ActionType::Riichi: return TileName(a.tile) + "でリーチ";
                case ActionType::Pass: return "鳴かない";
                default: return ActionName(a.type);
            }
        }

        //! 選んだ行動が、おすすめとどう違うか
        std::string Difference(const Game::Judgement& j) {
            if(j.verdict == Game::Verdict::Same || j.shanten < 0) {
                return "";
            }
            if(j.danger >= AI::kRiskyDanger && j.danger > j.advice.danger) {
                return "あぶない牌だったかも";
            }
            if(j.advice.kind == AI::AdviceKind::Safe) {
                return "どちらも、大きくは変わらないよ";
            }
            if(j.shanten > j.advice.shanten) {
                return "手が1歩、とおくなったよ";
            }
            const std::string kind = j.shanten == 0 ? "待ち" : "進む牌";
            return kind + " " + std::to_string(j.left) + "枚（おすすめは " + std::to_string(j.advice.left) + "枚）";
        }

        UI::Motion::IdleStyle Tilted(UI::Motion::IdleStyle style, float degrees) {
            style.tiltDeg = degrees;
            return style;
        }
    }    // namespace

    void ReplayScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, float2(1280, 720));
        const Game::Kifu& kifu = m_entry.kifu;
        m_camera               = BuildMatchRoom(m_scene, Game::Clubhouse::Load(), m_room);

        const auto&                           all = Character::AllCharacters();
        std::vector<Character::CharacterInfo> seated;
        std::vector<std::string>              names;
        for(int seat = 0; seat < kifu.rules.playerCount; ++seat) {
            seated.push_back(all.at(static_cast<std::size_t>(kifu.cast[seat]) % all.size()));
            names.push_back(seated.back().name);
        }
        m_selfId = seated.at(kifu.humanSeat).id;
        m_presenter.Initialize(m_scene, kifu.rules.playerCount, kifu.humanSeat);
        m_presenter.SetReplay();
        m_presenter.SetNames(names);
        m_presenter.SetCharacters(seated, kifu.seed);

        FindStops();
        BuildControls();
        BuildNote();
        BuildSummary();
        JumpTo(0);
        ShowSummary(true);
        Tsukino::Core::Log::Info("ReplayScene: " + kifu.date + ", " + std::to_string(kifu.actions.size()) + " actions, " + std::to_string(m_stops.size()) + " stops, match " +
                                 std::to_string(m_review.MatchRate()) + "%");
    }

    void ReplayScene::FindStops() {
        Game::KifuPlayer player(m_entry.kifu);
        int              round = 0;
        do {
            player.CurrentRound().TakeEvents();
            m_stops.push_back({player.Position(), round});
            while(player.Step()) {
                // 見えることが起きたか、自分が選ぶ場面で止まる（ほかの子の見送りでは止まらない）
                const bool shown = !player.CurrentRound().TakeEvents().empty();
                if(shown || m_review.Find(player.Position()) != nullptr) {
                    m_stops.push_back({player.Position(), round});
                }
            }
            const int pages = std::max(1, static_cast<int>(player.CurrentRound().Result().wins.size()));
            for(int page = 0; page < pages; ++page) {
                m_stops.push_back({player.Position(), round, page});
            }
            ++round;
        } while(player.NextRound());
    }

    //-------------------------------------------------------------
    // 画面の部品
    //-------------------------------------------------------------
    void ReplayScene::BuildControls() {
        std::uint32_t seed = 8000;
        auto button = [&](UI::Skin skin, const char* text, const float2& at, const float2& size, const hlslpp::float4& color, float scale, float tilt) {
            const auto made = UI::MakeSoftButton(m_scene, skin, text, at, size, color, entt::null, kControlSort, scale);
            UI::Motion::Idle(m_scene.GetRegistry(), made.soft.body, Tilted(UI::Motion::Bouncy(), tilt), seed++);
            return made;
        };
        using UI::Skin;
        m_leave     = button(Skin::Pill, "もどる", float2(82, 172), float2(136, 48), UI::Theme::Lavender(), 0.54f, -1.5f);
        m_star      = button(Skin::Pill, "", float2(94, 230), float2(160, 46), UI::Theme::Milk(), 0.44f, 1.5f);
        m_highlight = button(Skin::Pill, "次の見どころ", float2(1186, 212), float2(168, 50), UI::Theme::Sakura(), 0.5f, 1.0f);
        m_open      = button(Skin::Pill, "全員の手", float2(1194, 266), float2(146, 46), UI::Theme::Milk(), 0.48f, -1.5f);
        m_flow      = button(Skin::Pill, "点の流れ", float2(1190, 318), float2(146, 46), UI::Theme::Milk(), 0.48f, 1.5f);
        m_back      = button(Skin::Circle, "＜", float2(1100, 488), float2(66, 70), UI::Theme::Mint(), 0.7f, -2.0f);
        m_play      = button(Skin::Pill, "", float2(1174, 488), float2(84, 60), UI::Theme::Hiyoko(), 0.46f, 0.0f);
        m_next      = button(Skin::Circle, "＞", float2(1246, 488), float2(66, 70), UI::Theme::Mint(), 0.7f, 2.0f);
        m_roundBack = button(Skin::Pill, "前の局", float2(1190, 594), float2(106, 46), UI::Theme::Milk(), 0.48f, 1.5f);
        m_roundNext = button(Skin::Pill, "次の局", float2(1190, 546), float2(106, 46), UI::Theme::Milk(), 0.48f, -1.5f);
    }

    void ReplayScene::BuildNote() {
        auto& registry = m_scene.GetRegistry();
        m_note         = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(1086, 90), float2(372, 168), UI::Theme::Cream(), entt::null, 40);
        UI::Motion::Idle(registry, m_note.body, UI::Motion::Gentle(), 8100);
        const auto body = m_note.body;
        m_placeText     = UI::MakeLabel(m_scene, "", float2(0, -62), float2(350, 26), 0.4f, body, 43);
        m_verdict       = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, -30), float2(238, 42), UI::Theme::Milk(), body, 43);
        m_verdictText   = UI::MakeLabel(m_scene, "", float2(0, -2), float2(236, 40), 0.54f, m_verdict.body, 46);
        UI::Motion::Idle(registry, m_verdict.body, UI::Motion::Bouncy(), 8101);
        m_mineText   = UI::MakeLabel(m_scene, "", float2(0, 5), float2(356, 28), 0.46f, body, 43);
        m_adviceText = UI::MakeLabel(m_scene, "", float2(0, 31), float2(356, 28), 0.46f, body, 43);
        m_reasonText = UI::MakeLabel(m_scene, "", float2(0, 57), float2(356, 26), 0.42f, body, 43);

        m_paw = UI::MakeSoft(m_scene, UI::Skin::Paw, float2(0, 0), float2(40, 42), UI::Theme::Sakura(), entt::null, 30);
        UI::Motion::Idle(registry, m_paw.body, UI::Motion::Bouncy(), 8102);
        m_mine = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, 0), float2(74, 30), UI::Theme::Hiyoko(), entt::null, 30);
        UI::MakeLabel(m_scene, "あなた", float2(0, -2), float2(74, 28), 0.36f, m_mine.body, 33);
        UI::Motion::Idle(registry, m_mine.body, UI::Motion::Bouncy(), 8103);
        UI::SetVisible(m_scene, m_paw.node, false);
        UI::SetVisible(m_scene, m_mine.node, false);
    }

    void ReplayScene::BuildSummary() {
        auto&             registry = m_scene.GetRegistry();
        const Game::Kifu& kifu     = m_entry.kifu;
        m_summary                  = UI::MakeNode(m_scene, float2(0, 0));
        CreateUIPanel(m_scene, float2(0, 0), float2(1280, 720), UI::Theme::Hex(0x5A3A35, 0.28f), m_summary, kSummarySort, true);
        m_summaryPanel = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(640, 360), float2(980, 620), UI::Theme::Cream(), m_summary, kSummarySort + 2, true);
        UI::Motion::Idle(registry, m_summaryPanel.body, UI::Motion::Gentle(), 8200);
        const auto body = m_summaryPanel.body;
        const int  sort = kSummarySort + 5;

        const auto header = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(0, -270), float2(360, 70), UI::Theme::Lavender(), body, sort);
        UI::MakeLabel(m_scene, "ふりかえり", float2(0, -3), float2(350, 66), 0.86f, header.body, sort + 3);
        UI::Motion::Idle(registry, header.body, Tilted(UI::Motion::Bouncy(), -1.5f), 8201);
        UI::MakeLabel(m_scene, kifu.date + "　" + std::to_string(kifu.rank) + "位　" + std::to_string(kifu.points[kifu.humanSeat]) + "点", float2(0, -218), float2(700, 32), 0.5f, body, sort);

        // 左: 一致の割合
        const bool judged = !m_review.entries.empty();
        const auto circle = UI::MakeSoft(m_scene, UI::Skin::Circle, float2(-338, -92), float2(196, 206), UI::Theme::Sakura(), body, sort);
        UI::Motion::Idle(registry, circle.body, UI::Motion::Bouncy(), 8202);
        UI::MakeLabel(m_scene, "おすすめと", float2(0, -44), float2(180, 30), 0.44f, circle.body, sort + 3);
        UI::MakeLabel(m_scene, judged ? std::to_string(m_review.MatchRate()) + "%" : "－", float2(0, 2), float2(190, 70), 1.2f, circle.body, sort + 3);
        UI::MakeLabel(m_scene, "いっち", float2(0, 46), float2(180, 30), 0.44f, circle.body, sort + 3);
        const char*          rows[]   = {"同じ", "ほぼ同じ", "もったいない"};
        const hlslpp::float4 colors[] = {UI::Theme::Mint(), UI::Theme::Hiyoko(), UI::Theme::Sakura()};
        for(int i = 0; i < 3; ++i) {
            const auto row = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-338, 46.0f + 50.0f * static_cast<float>(i)), float2(230, 44), colors[i], body, sort);
            UI::MakeLabel(m_scene, std::string(rows[i]) + "　" + std::to_string(m_review.Count(static_cast<Game::Verdict>(i))) + "回", float2(0, -2), float2(226, 42), 0.5f, row.body, sort + 3);
            UI::Motion::Idle(registry, row.body, UI::Motion::Gentle(), 8203 + static_cast<std::uint32_t>(i));
        }

        // 右: 点の流れ
        const auto chart = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(120, 6), float2(640, 380), UI::Theme::Milk(), body, sort);
        UI::MakeLabel(m_scene, "点の流れ", float2(-232, -164), float2(150, 30), 0.48f, chart.body, sort + 3);
        const int players = kifu.rules.playerCount;
        const int rounds  = static_cast<int>(m_review.scores.size()) - 1;
        int       low = m_review.scores.front()[0], high = low;
        for(const auto& scores : m_review.scores) {
            for(int seat = 0; seat < players; ++seat) {
                low  = std::min(low, scores[seat]);
                high = std::max(high, scores[seat]);
            }
        }
        // 目盛りは 1万点ごと。細かくなりすぎるときは 2万点ごと
        const int   unit   = high - low > 60000 ? 20000 : 10000;
        const auto  down   = [unit](int v) { return v >= 0 ? v / unit * unit : -((-v + unit - 1) / unit) * unit; };
        const int   bottom = down(low), top = std::max(down(high - 1) + unit, bottom + unit);
        const float left = -236.0f, right = 282.0f, up = -112.0f, floor = 142.0f;
        const auto  xOf = [&](int i) { return rounds > 0 ? left + (right - left) * static_cast<float>(i) / static_cast<float>(rounds) : left; };
        const auto  yOf = [&](int score) { return floor - (floor - up) * static_cast<float>(score - bottom) / static_cast<float>(top - bottom); };
        for(int v = bottom; v <= top; v += unit) {
            UI::MakeLine(m_scene, float2(left, yOf(v)), float2(right, yOf(v)), v == 0 ? 2.5f : 1.5f, UI::Theme::Hex(v == 0 ? 0xC9A79A : 0xEADFD2), chart.body, sort + 3);
            UI::MakeLabel(m_scene, std::to_string(v), float2(-276, yOf(v)), float2(80, 24), 0.36f, chart.body, sort + 3);
        }
        // 局の名前は、重ならない数だけ
        const int every = std::max(1, (rounds + 7) / 8);
        for(int i = 1; i <= rounds; i += every) {
            const std::string& name = m_review.roundNames[static_cast<std::size_t>(i - 1)];
            UI::MakeLabel(m_scene, name.substr(0, name.find("局")), float2(xOf(i), 160), float2(60, 24), 0.36f, chart.body, sort + 3);
        }
        for(int seat = players - 1; seat >= 0; --seat) {    // 自分の線を、いちばん手前に
            const bool self  = seat == kifu.humanSeat;
            const int  layer = sort + 4 + (self ? 2 : 0);
            for(int i = 0; i <= rounds; ++i) {
                const float2 at(xOf(i), yOf(m_review.scores[static_cast<std::size_t>(i)][seat]));
                if(i > 0) {
                    UI::MakeLine(m_scene, float2(xOf(i - 1), yOf(m_review.scores[static_cast<std::size_t>(i - 1)][seat])), at, self ? 6.0f : 3.0f, LineColor(seat), chart.body, layer);
                }
                UI::MakeDecor(m_scene, "Disc", at, self ? float2(15, 15) : float2(9, 9), LineColor(seat), chart.body, layer + 1);
            }
            const float x = -112.0f + 124.0f * static_cast<float>(seat);
            UI::MakeDecor(m_scene, "Disc", float2(x - 44.0f, -163), float2(18, 18), LineColor(seat), chart.body, sort + 3);
            UI::MakeLabel(m_scene, Character::AllCharacters().at(static_cast<std::size_t>(kifu.cast[seat]) % Character::AllCharacters().size()).name, float2(x + 12.0f, -164), float2(92, 28), 0.42f,
                          chart.body, sort + 3);
        }
        UI::MakeLabel(m_scene, "「そうだん」と同じ考え方と、くらべた結果だよ。正解が1つとはかぎらないから、参考にしてね", float2(0, 216), float2(900, 30), 0.44f, body, sort);

        m_start          = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "対局を見る", float2(-130, 266), float2(230, 60), UI::Theme::Mint(), body, sort + 6, 0.62f);
        m_startHighlight = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "見どころへ", float2(130, 266), float2(230, 60), UI::Theme::Hiyoko(), body, sort + 6, 0.62f);
        UI::Motion::Idle(registry, m_start.soft.body, UI::Motion::Bouncy(), 8210);
        UI::Motion::Idle(registry, m_startHighlight.soft.body, UI::Motion::Bouncy(), 8211);
    }

    void ReplayScene::ShowSummary(bool on) {
        UI::SetVisible(m_scene, m_summary, on);
        UI::SetVisible(m_scene, m_startHighlight.soft.node, on && m_review.Count(Game::Verdict::Waste) > 0);
        if(on) {
            m_auto = false;
            UI::Motion::PopIn(m_scene.GetRegistry(), m_summaryPanel.body);
        }
    }

    //-------------------------------------------------------------
    // 場面を動かす
    //-------------------------------------------------------------
    void ReplayScene::Flush() {
        if(m_events.empty()) {
            return;
        }
        m_presenter.SetQuiet(true);
        for(const Event& e : m_events) {
            m_presenter.Present(m_player->GetMatch(), m_player->CurrentRound(), e);
        }
        m_presenter.SetQuiet(false);
        m_events.clear();
        m_wait = 0.0f;
        m_presenter.Settle(m_player->GetMatch(), m_player->CurrentRound());
    }

    void ReplayScene::Forward() {
        Flush();
        if(AtEnd()) {
            ShowSummary(true);
            return;
        }
        const Stop& next = m_stops[static_cast<std::size_t>(++m_stop)];
        m_noteStale      = true;
        m_presenter.Advise("");
        m_presenter.Table().SetHover(0, -1);
        if(next.round != m_roundAt) {
            m_player->NextRound();
            m_roundAt = next.round;
            m_presenter.BeginRound(m_player->GetMatch(), m_player->CurrentRound());
        }
        while(m_player->Position() < next.position && m_player->Step()) {
        }
        for(Event& e : m_player->CurrentRound().TakeEvents()) {
            m_events.push_back(std::move(e));
        }
        if(next.page >= 0) {
            m_presenter.PresentRoundEnd(m_player->GetMatch(), m_player->CurrentRound(), next.page);
        }
    }

    void ReplayScene::JumpTo(int stop) {
        m_stop           = std::clamp(stop, 0, static_cast<int>(m_stops.size()) - 1);
        m_noteStale      = true;
        const Stop& goal = m_stops[static_cast<std::size_t>(m_stop)];
        m_events.clear();
        m_wait = 0.0f;
        m_presenter.Advise("");
        m_player = std::make_unique<Game::KifuPlayer>(m_entry.kifu);
        for(m_roundAt = 0; m_roundAt < goal.round; ++m_roundAt) {
            while(m_player->Step()) {
            }
            m_player->NextRound();
        }
        m_presenter.SetQuiet(true);
        m_presenter.BeginRound(m_player->GetMatch(), m_player->CurrentRound());
        do {
            // 和了の演出は結果を見るので、1手ごとに並べる
            for(const Event& e : m_player->CurrentRound().TakeEvents()) {
                m_presenter.Present(m_player->GetMatch(), m_player->CurrentRound(), e);
            }
        } while(m_player->Position() < goal.position && m_player->Step());
        for(const Event& e : m_player->CurrentRound().TakeEvents()) {
            m_presenter.Present(m_player->GetMatch(), m_player->CurrentRound(), e);
        }
        m_presenter.SetQuiet(false);
        m_presenter.Settle(m_player->GetMatch(), m_player->CurrentRound());
        if(goal.page >= 0) {
            m_presenter.PresentRoundEnd(m_player->GetMatch(), m_player->CurrentRound(), goal.page);
        }
    }

    void ReplayScene::JumpRound(int step) {
        const int now    = m_stops[static_cast<std::size_t>(m_stop)].round;
        const auto begin = [this](int round) {
            const auto it = std::find_if(m_stops.begin(), m_stops.end(), [round](const Stop& s) { return s.round == round; });
            return it == m_stops.end() ? -1 : static_cast<int>(it - m_stops.begin());
        };
        // 局の途中で「前の局」を押したら、まずその局の始めへ
        const int target = step > 0 ? begin(now + 1) : m_stop > begin(now) + 1 ? begin(now) : begin(std::max(now - 1, 0));
        if(target >= 0) {
            JumpTo(target);
        } else {
            ShowSummary(true);
        }
    }

    void ReplayScene::JumpToHighlight() {
        for(int i = m_stop + 1; i < static_cast<int>(m_stops.size()); ++i) {
            const Stop& s     = m_stops[static_cast<std::size_t>(i)];
            const auto* entry = s.page < 0 ? m_review.Find(s.position) : nullptr;
            if(entry != nullptr && entry->round == s.round && entry->judgement.verdict == Game::Verdict::Waste) {
                JumpTo(i);
                return;
            }
        }
        UI::Motion::Wiggle(m_scene.GetRegistry(), m_highlight.soft.body, 5.0f);
        UI::SetText(m_scene, m_highlight.label, "この先はないよ");
    }

    //-------------------------------------------------------------
    // 札と印
    //-------------------------------------------------------------
    const Game::ReviewEntry* ReplayScene::CurrentEntry() const {
        const Stop& s     = m_stops[static_cast<std::size_t>(m_stop)];
        const auto* entry = s.page < 0 ? m_review.Find(s.position) : nullptr;
        return entry != nullptr && entry->round == s.round ? entry : nullptr;
    }

    void ReplayScene::RefreshNote() {
        const Stop& s     = m_stops[static_cast<std::size_t>(m_stop)];
        const auto* entry = CurrentEntry();
        UI::SetText(m_scene, m_placeText,
                    m_review.roundNames[static_cast<std::size_t>(s.round)] + "　" + std::to_string(m_stop + 1) + " / " + std::to_string(m_stops.size()));
        UI::SetText(m_scene, m_highlight.label, "次の見どころ");
        UI::SetVisible(m_scene, m_verdict.node, entry != nullptr);
        std::string mine, advice, reason;
        if(entry != nullptr) {
            const Game::Judgement& j       = entry->judgement;
            const char*            names[] = {"おすすめと同じ", "ほぼ同じ", "もったいない"};
            const hlslpp::float4   back[]  = {UI::Theme::Mint(), UI::Theme::Hiyoko(), UI::Theme::Sakura()};
            const int              kind    = static_cast<int>(j.verdict);
            UI::SetText(m_scene, m_verdictText, names[kind]);
            UI::SetSoftColor(m_scene, m_verdict, back[kind]);
            UI::Motion::PopIn(m_scene.GetRegistry(), m_verdict.body);
            const Action& chosen = m_entry.kifu.actions[static_cast<std::size_t>(entry->position)];
            mine                 = "あなた：" + Describe(chosen);
            if(j.verdict != Game::Verdict::Same) {
                advice = "おすすめ：" + Describe(j.advice.action);
                reason = Difference(j);
            }
            m_presenter.Advise(Character::AdviceText(m_selfId, j.advice, entry->position));
        } else {
            mine = s.page >= 0 ? "この局はここまで" : "＞で進む・＜で戻る";
            m_presenter.Advise("");
        }
        UI::SetText(m_scene, m_mineText, mine);
        UI::SetText(m_scene, m_adviceText, advice);
        UI::SetText(m_scene, m_reasonText, reason);
        UI::SetText(m_scene, m_star.label, m_entry.kifu.favorite ? "お気に入り" : "お気に入りにする");
        UI::SetSoftColor(m_scene, m_star.soft, m_entry.kifu.favorite ? UI::Theme::Hiyoko() : UI::Theme::Milk());
        UI::SetSoftColor(m_scene, m_open.soft, m_showAll ? UI::Theme::Hiyoko() : UI::Theme::Milk());
    }

    void ReplayScene::PlaceMarks() {
        const auto* entry = m_events.empty() && m_wait <= 0.0f ? CurrentEntry() : nullptr;
        int         advised = -1, chosen = -1;
        const auto& hand = m_presenter.Table().HandTiles(m_entry.kifu.humanSeat);
        if(entry != nullptr && m_player->CurrentRound().CurrentSeat() == m_entry.kifu.humanSeat) {
            const auto indexOf = [&hand](const Tile& tile) {
                const auto it = std::find(hand.begin(), hand.end(), tile);
                return tile.IsValid() && it != hand.end() ? static_cast<int>(it - hand.begin()) : -1;
            };
            if(entry->judgement.advice.kind != AI::AdviceKind::Win) {
                advised = indexOf(entry->judgement.advice.action.tile);
                chosen  = indexOf(m_entry.kifu.actions[static_cast<std::size_t>(entry->position)].tile);
            }
        }
        m_presenter.Table().SetHover(m_entry.kifu.humanSeat, advised);
        const auto& camera = m_scene.GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::CameraComponent>(m_camera);
        const auto  place  = [&](const UI::Soft& mark, int index, float lift) {
            float2 at;
            bool   shown = index >= 0;
            if(shown) {
                const View::Pose pose = m_presenter.Table().HandTilePose(m_entry.kifu.humanSeat, index);
                const float3     top  = pose.position + View::Rotate(pose.rotation, float3(0.0f, View::Dim::TileThickness * 0.5f, View::Dim::TileHeight * 0.5f));
                shown                 = Tsukino::BuiltIn::ECS::CameraUtility::WorldToScreenPoint(camera, top, float2(1280, 720), at);
            }
            UI::SetVisible(m_scene, mark.node, shown);
            if(shown) {
                UI::SetPosition(m_scene, mark.node, at - float2(0, lift));
            }
        };
        place(m_paw, advised, 32.0f);
        place(m_mine, chosen == advised ? -1 : chosen, 16.0f);
    }

    void ReplayScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        m_presenter.Update(deltaTime);
        const auto* input   = GetEngineContext(m_scene).inputSystem;
        const auto  key     = [input](KeyCode code) { return input != nullptr && input->IsKeyPressed(code); };
        const auto  clicked = [this](const UI::SoftButton& button) {
            const bool hit = UI::Clicked(m_scene, button.soft.body);
            if(hit) {
                m_presenter.Sounds().Play(View::Sfx::Button, 0.6f);
            }
            return hit;
        };

        if(UI::IsVisible(m_scene, m_summary)) {
            if(clicked(m_start) || key(KeyCode::Space) || key(KeyCode::Enter)) {
                ShowSummary(false);
                if(AtEnd()) {
                    JumpTo(0);
                }
            } else if(clicked(m_startHighlight)) {
                ShowSummary(false);
                JumpTo(0);
                JumpToHighlight();
            }
            if(!key(KeyCode::Escape)) {
                return;
            }
        }
        if(clicked(m_leave) || key(KeyCode::Escape)) {
            if(m_fromAlbum) {
                api.ChangeScene(std::make_unique<AlbumScene>(true));
            } else {
                api.ChangeScene(std::make_unique<TitleScene>());
            }
            return;
        }

        const bool resultNext = m_presenter.Result().ButtonClicked();
        const bool next       = clicked(m_next) || resultNext || key(KeyCode::Right);
        if(next || clicked(m_back) || key(KeyCode::Left)) {
            m_auto = false;
            if(next) {
                Forward();
            } else if(m_stop > 0) {
                JumpTo(m_stop - 1);
            }
        } else if(clicked(m_roundNext) || key(KeyCode::Down)) {
            JumpRound(1);
        } else if(clicked(m_roundBack) || key(KeyCode::Up)) {
            JumpRound(-1);
        } else if(clicked(m_highlight) || key(KeyCode::N)) {
            m_auto = false;
            JumpToHighlight();
        } else if(clicked(m_play) || key(KeyCode::Space)) {
            m_auto     = !m_auto;
            m_autoWait = 0.0f;
        } else if(clicked(m_open)) {
            m_showAll = !m_showAll;
            m_presenter.Table().SetShowAll(m_showAll);
            m_noteStale = true;
        } else if(clicked(m_flow)) {
            ShowSummary(true);
        } else if(clicked(m_star)) {
            // 書けなかったとき（いっぱいなど）は、首を振って知らせる
            if(!Game::SetFavorite(m_entry, !m_entry.kifu.favorite)) {
                UI::Motion::Wiggle(m_scene.GetRegistry(), m_star.soft.body, 6.0f);
            }
            m_noteStale = true;
        }

        // 出来事を1つずつ見せる
        if(m_wait > 0.0f) {
            m_wait -= deltaTime;
        }
        while(m_wait <= 0.0f && !m_events.empty()) {
            const Event e = m_events.front();
            m_events.pop_front();
            m_wait = m_presenter.Present(m_player->GetMatch(), m_player->CurrentRound(), e);
        }
        const bool settled = m_events.empty() && m_wait <= 0.0f;
        if(settled && m_noteStale) {
            m_noteStale = false;
            m_autoWait  = 0.0f;
            RefreshNote();
        }
        PlaceMarks();
        UI::SetText(m_scene, m_play.label, m_auto ? "とめる" : "自動");
        if(m_auto && settled) {
            // 見どころと局の結果は、読めるだけ止まる
            const auto* entry = CurrentEntry();
            const float hold  = m_stops[static_cast<std::size_t>(m_stop)].page >= 0 ? 5.0f : entry != nullptr && entry->judgement.verdict == Game::Verdict::Waste ? 4.0f : entry != nullptr ? 1.4f : 0.25f;
            m_autoWait += deltaTime;
            if(m_autoWait >= hold) {
                m_autoWait = 0.0f;
                Forward();
            }
        }
    }
}    // namespace Mahjong::Scenes
