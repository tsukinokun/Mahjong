//-------------------------------------------------------------
//! @file    AlbumScene.cpp
//! @brief   アルバムの画面の実装
//-------------------------------------------------------------
#include "Scenes/AlbumScene.hpp"

#include "Character/Characters.hpp"
#include "Game/Settings.hpp"
#include "Scenes/ReplayScene.hpp"
#include "Scenes/TitleScene.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/Core/Log.hpp>
#include <Tsukino/EngineIntegration/EngineAPI.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cstdio>
#include <memory>
#include <sstream>

using namespace Tsukino::EngineIntegration;
using hlslpp::float2;

namespace Mahjong::Scenes {
    namespace {
        constexpr int   kColumns  = 7;    // 役の札の並び
        const float2    kYakuSize(164.0f, 68.0f);
        const float2    kGoalSize(566.0f, 104.0f);
        constexpr float kTileHeight = 58.0f;

        hlslpp::float4 White() { return hlslpp::float4(1, 1, 1, 1); }
        std::string    IconName(int material) { return std::string("Mat_") + Game::MaterialId(static_cast<Game::Material>(material)); }

        UI::Motion::IdleStyle Tilted(UI::Motion::IdleStyle style, float degrees) {
            style.tiltDeg = degrees;
            return style;
        }

        std::string Percent(int part, int whole) {
            if(whole <= 0) {
                return "－";
            }
            char text[16];
            std::snprintf(text, sizeof(text), "%.1f%%", 100.0 * part / whole);
            return text;
        }
    }    // namespace

    void AlbumScene::OnInitialize(EngineAPI&) {
        AddDefaultSystems(m_scene);
        AddDefaultUISystems(m_scene);
        AddUICamera(m_scene, float2(1280, 720));
        m_sounds.Load(m_scene);
        m_club    = Game::Clubhouse::Load();
        m_friends = Game::FriendshipBook::Load();
        m_records = Game::Records::Load();
        m_records.Adopt(m_club.Keepsakes());

        CreateUIPanel(m_scene, float2(0, 0), float2(1280, 720), UI::Theme::Cream(), entt::null, 0);
        auto&                registry  = m_scene.GetRegistry();
        const float2         spots[]   = {float2(90, 200), float2(1210, 330), float2(170, 640), float2(1130, 660)};
        const hlslpp::float4 colors[]  = {UI::Theme::Hex(0xFDE3E6), UI::Theme::Hex(0xDDF3EA), UI::Theme::Hex(0xEDE6FB), UI::Theme::Hex(0xFFF0CC)};
        const float          sizes[]   = {240, 280, 200, 190};
        for(int i = 0; i < 4; ++i) {
            const auto bubble = UI::MakeDecor(m_scene, "Disc", spots[i], float2(sizes[i], sizes[i]), colors[i], entt::null, 1);
            UI::Motion::IdleStyle style = UI::Motion::Floaty();
            style.floatPx               = 10.0f;
            style.period                = 5.0f;
            UI::Motion::Idle(registry, bubble, style, 7000 + static_cast<std::uint32_t>(i));
        }
        for(auto& page : m_pages) {
            page = UI::MakeNode(m_scene, float2(640, 0));
        }
        BuildTop();
        BuildYaku();
        BuildRecord();
        BuildGoals();
        BuildKifu();
        ShowGoals(0);
        RefreshBadge();
        Show(m_openKifu ? KifuList : Yaku);
        Tsukino::Core::Log::Info("AlbumScene: initialized");
    }

    void AlbumScene::BuildTop() {
        auto&          registry = m_scene.GetRegistry();
        const UI::Soft title    = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(138, 52), float2(232, 70), UI::Theme::Sakura(), entt::null, 20);
        UI::MakeLabel(m_scene, "アルバム", float2(0, -3), float2(230, 68), 0.84f, title.body, 23);
        UI::Motion::Idle(registry, title.body, Tilted(UI::Motion::Bouncy(), -2.0f), 7010);

        const char* names[] = {"役の図鑑", "きろく", "じっせき", "牌譜"};
        for(int i = 0; i < TabCount; ++i) {
            const float x = 370.0f + 190.0f * static_cast<float>(i);
            m_tabs[i]     = UI::MakeSoftButton(m_scene, UI::Skin::Pill, names[i], float2(x, 54), float2(178, 60), UI::Theme::Milk(), entt::null, 20, 0.64f);
            UI::Motion::Idle(registry, m_tabs[i].soft.body, Tilted(UI::Motion::Bouncy(), i == 1 ? 1.0f : -1.0f), 7011 + static_cast<std::uint32_t>(i));
        }
        m_badge     = UI::MakeSoft(m_scene, UI::Skin::Circle, float2(84, -24), float2(42, 45), UI::Theme::Ichigo(), m_tabs[Goal].soft.body, 24);
        m_badgeText = UI::MakeLabel(m_scene, "", float2(0, -2), float2(42, 42), 0.5f, m_badge.body, 27);
        UI::Motion::Idle(registry, m_badge.body, UI::Motion::Floaty(), 7015);
        m_back = UI::MakeSoftButton(m_scene, UI::Skin::Pill, "もどる", float2(1184, 52), float2(140, 58), UI::Theme::Lavender(), entt::null, 20, 0.62f);
        UI::Motion::Idle(registry, m_back.soft.body, Tilted(UI::Motion::Bouncy(), 2.0f), 7016);

        // 下の帯。いっしょに打っている子が教えてくれる
        m_strip = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(640, 656), float2(1010, 92), UI::Theme::Milk(), entt::null, 20);
        UI::Motion::Idle(registry, m_strip.body, UI::Motion::Gentle(), 7017);
        const auto& self = Character::AllCharacters().at(Game::LoadSettings().cast[0]);
        const auto  face = UI::MakeDecor(m_scene, "Face_" + self.id + "_Happy", float2(-440, -14), float2(104, 104), White(), m_strip.body, 25);
        UI::Motion::Idle(registry, face, Tilted(UI::Motion::Bouncy(), -4.0f), 7018);
        m_stripTitle = UI::MakeLabel(m_scene, "", float2(40, -20), float2(860, 40), 0.62f, m_strip.body, 23);
        m_stripText  = UI::MakeLabel(m_scene, "", float2(40, 17), float2(860, 36), 0.52f, m_strip.body, 23);
    }

    void AlbumScene::BuildYaku() {
        for(int i = 0; i < Game::kYakuCount; ++i) {
            const auto   yaku  = static_cast<Mahjong::Yaku>(i);
            const int    count = m_records.yakuWins[i];
            const float2 at(171.0f * static_cast<float>(i % kColumns - kColumns / 2), 140.0f + 80.0f * static_cast<float>(i / kColumns));
            // 和了った役は色がつき、まだの役はうすい影のまま
            const auto color = count == 0 ? UI::Theme::Hex(0xE7DFD6) : IsYakuman(yaku) ? UI::Theme::Hiyoko() : UI::Theme::Mint();
            m_yaku[i]        = UI::MakeSoftButton(m_scene, UI::Skin::Panel, "", at, kYakuSize, color, m_pages[Yaku], 10, 0.5f);
            const auto body  = m_yaku[i].soft.body;
            const auto name  = UI::MakeLabel(m_scene, YakuName(yaku), float2(0, count > 0 ? -12.0f : -3.0f), float2(156, 32), 0.48f, body, 13);
            if(count == 0) {
                UI::SetTextColor(m_scene, name, UI::Theme::Hex(0xA99C92));
            } else {
                UI::MakeLabel(m_scene, std::to_string(count) + "回", float2(0, 14), float2(150, 26), 0.42f, body, 13);
            }
            UI::Motion::Idle(m_scene.GetRegistry(), body, UI::Motion::Gentle(), 7100 + static_cast<std::uint32_t>(i));
        }
    }

    void AlbumScene::BuildRecord() {
        auto&          registry = m_scene.GetRegistry();
        const auto&    r        = m_records;
        char           average[16];
        std::snprintf(average, sizeof(average), "%.2f位", r.AverageRank());
        // 三人打ちを打っていれば、見出しに添える
        std::string sanmaMatches, sanmaAverage;
        if(r.SanmaMatches() > 0) {
            char text[32];
            std::snprintf(text, sizeof(text), "（三人 %.2f位）", r.SanmaAverageRank());
            sanmaMatches = "（三人 " + std::to_string(r.SanmaMatches()) + "回）";
            sanmaAverage = text;
        }
        const bool                                yonma    = r.matches > r.SanmaMatches();
        const std::pair<std::string, std::string> values[] = {
            {"打った半荘" + sanmaMatches, std::to_string(r.matches) + "回"},
            {"平均の順位" + sanmaAverage, yonma ? average : "－"},
            {"続けて1位", std::to_string(r.bestStreak) + "回"},
            {"最高の持ち点", yonma ? std::to_string(r.topPoints) : "－"},
            {"和了の率", Percent(r.wins, r.rounds)},
            {"放銃の率", Percent(r.dealIns, r.rounds)},
            {"リーチの率", Percent(r.riichis, r.rounds)},
            {"かなえたお願い", std::to_string(r.requests) + "こ"},
        };
        const hlslpp::float4 colors[] = {UI::Theme::Sakura(), UI::Theme::Hiyoko(), UI::Theme::Mint(), UI::Theme::Lavender()};
        for(int i = 0; i < 8; ++i) {
            const float2   at(-435.0f + 290.0f * static_cast<float>(i % 4), 164.0f + 112.0f * static_cast<float>(i / 4));
            const UI::Soft card = UI::MakeSoft(m_scene, UI::Skin::Panel, at, float2(272, 100), colors[(i + i / 4) % 4], m_pages[Record], 10);
            UI::MakeLabel(m_scene, values[i].first, float2(0, -25), float2(260, 32), 0.48f, card.body, 13);
            UI::MakeLabel(m_scene, values[i].second, float2(0, 13), float2(260, 48), 0.86f, card.body, 13);
            UI::Motion::Idle(registry, card.body, UI::Motion::Gentle(), 7200 + static_cast<std::uint32_t>(i));
        }

        // 順位ごとの回数。長さは、いちばん多い順位にくらべた割合
        const UI::Soft ranks = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(-385, 474), float2(372, 244), UI::Theme::Milk(), m_pages[Record], 10);
        UI::Motion::Idle(registry, ranks.body, UI::Motion::Gentle(), 7210);
        const int most = std::max(1, *std::max_element(r.ranks.begin(), r.ranks.end()));
        for(int i = 0; i < 4; ++i) {
            const float y     = -78.0f + 51.0f * static_cast<float>(i);
            const float width = 46.0f + 150.0f * static_cast<float>(r.ranks[i]) / static_cast<float>(most);
            UI::MakeLabel(m_scene, std::to_string(i + 1) + "位", float2(-140, y), float2(70, 36), 0.56f, ranks.body, 13);
            if(r.ranks[i] > 0) {
                UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-100.0f + width * 0.5f, y + 1.0f), float2(width, 38), colors[i], ranks.body, 13);
            }
            UI::MakeLabel(m_scene, std::to_string(r.ranks[i]) + "回", float2(140, y), float2(80, 36), 0.52f, ranks.body, 16);
        }

        const UI::Soft best = UI::MakeSoft(m_scene, UI::Skin::Panel, float2(195, 474), float2(752, 244), UI::Theme::Milk(), m_pages[Record], 10);
        UI::Motion::Idle(registry, best.body, UI::Motion::Gentle(), 7211);
        const UI::Soft ribbon = UI::MakeSoft(m_scene, UI::Skin::Pill, float2(-196, -92), float2(300, 52), UI::Theme::Hiyoko(), best.body, 13);
        UI::MakeLabel(m_scene, "いちばん高かった手", float2(0, -3), float2(296, 50), 0.54f, ribbon.body, 16);
        if(r.bestTiles.empty()) {
            UI::MakeLabel(m_scene, "和了ると、ここにのこるよ", float2(0, 10), float2(700, 50), 0.6f, best.body, 13);
            return;
        }
        UI::MakeLabel(m_scene, std::to_string(r.bestPoints) + "点", float2(190, -78), float2(300, 60), 0.96f, best.body, 13);
        // 空白のところで少しあけて並べる（門前の牌・和了牌・副露）
        std::istringstream groups(r.bestTiles);
        std::string        group;
        const float        step  = UI::TileChipWidth(kTileHeight) + 1.0f;
        std::vector<std::pair<Tile, float>> row;
        float                               x = 0.0f;
        while(groups >> group) {
            x += row.empty() ? 0.0f : 9.0f;
            for(const Tile& tile : ParseTiles(group)) {
                row.emplace_back(tile, x);
                x += step;
            }
        }
        // カンが多くて入りきらないときは、縮めて並べる
        const float fit = std::min(1.0f, 704.0f / x);
        for(const auto& [tile, left] : row) {
            UI::MakeTileChip(m_scene, tile, float2((left + step * 0.5f - x * 0.5f) * fit, 28.0f), kTileHeight * fit, best.body, 14);
        }
    }

    void AlbumScene::BuildGoals() {
        auto& registry = m_scene.GetRegistry();
        for(int i = 0; i < kGoalsPerPage; ++i) {
            GoalCard&    card = m_goals[i];
            const float2 at(i % 2 == 0 ? -292.0f : 292.0f, 154.0f + 112.0f * static_cast<float>(i / 2));
            card.button     = UI::MakeSoftButton(m_scene, UI::Skin::Panel, "", at, kGoalSize, UI::Theme::Milk(), m_pages[Goal], 10, 0.62f);
            const auto body = card.button.soft.body;
            UI::SetPosition(m_scene, card.button.label, float2(-70, -24));
            card.goal  = UI::MakeLabel(m_scene, "", float2(-70, 14), float2(400, 34), 0.5f, body, 13);
            card.state = UI::MakeLabel(m_scene, "", float2(196, 24), float2(160, 32), 0.48f, body, 13);
            for(int m = 0; m < Game::kMaterialCount; ++m) {
                card.icons[m] = UI::MakeNode(m_scene, float2(170, -16), body);
                UI::MakeDecor(m_scene, IconName(m), float2(0, 0), float2(44, 44), White(), card.icons[m], 13);
            }
            card.count = UI::MakeLabel(m_scene, "", float2(218, -16), float2(70, 36), 0.6f, body, 13);
            UI::Motion::Idle(registry, body, UI::Motion::Gentle(), 7300 + static_cast<std::uint32_t>(i));
        }
        // ページ送りは、下の帯の両わき
        m_previous = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＜", float2(-572, 656), float2(72, 76), UI::Theme::Hiyoko(), m_pages[Goal], 20, 0.8f);
        m_next     = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＞", float2(572, 656), float2(72, 76), UI::Theme::Hiyoko(), m_pages[Goal], 20, 0.8f);
        UI::Motion::Idle(registry, m_previous.soft.body, UI::Motion::Bouncy(), 7320);
        UI::Motion::Idle(registry, m_next.soft.body, UI::Motion::Bouncy(), 7321);
        m_pageText = UI::MakeLabel(m_scene, "", float2(572, 606), float2(80, 28), 0.44f, m_pages[Goal], 20);
        m_sparkle.Initialize(m_scene, m_strip.body, 12, 30);
    }

    void AlbumScene::BuildKifu() {
        auto& registry = m_scene.GetRegistry();
        m_kifu         = Game::ListKifu();
        for(int i = 0; i < kKifuPerPage; ++i) {
            KifuCard&    card = m_kifuCards[i];
            const float2 at(i % 2 == 0 ? -292.0f : 292.0f, 154.0f + 112.0f * static_cast<float>(i / 2));
            card.button     = UI::MakeSoftButton(m_scene, UI::Skin::Panel, "", at, kGoalSize, UI::Theme::Milk(), m_pages[KifuList], 10, 0.9f);
            const auto body = card.button.soft.body;
            UI::SetPosition(m_scene, card.button.label, float2(-128, -2));
            for(const auto& c : Character::AllCharacters()) {
                card.faces.push_back(UI::MakeNode(m_scene, float2(-222, -4), body));
                UI::MakeDecor(m_scene, "Face_" + c.id + "_Calm", float2(0, 0), float2(88, 88), White(), card.faces.back(), 13);
            }
            card.date   = UI::MakeLabel(m_scene, "", float2(50, -27), float2(300, 30), 0.44f, body, 13);
            card.points = UI::MakeLabel(m_scene, "", float2(50, 1), float2(300, 34), 0.6f, body, 13);
            card.rivals = UI::MakeLabel(m_scene, "", float2(50, 28), float2(330, 28), 0.42f, body, 13);
            card.star   = UI::MakeSoftButton(m_scene, UI::Skin::Star, "", float2(238, -2), float2(62, 65), UI::Theme::Milk(), body, 16);
            UI::Motion::Idle(registry, body, UI::Motion::Gentle(), 7400 + static_cast<std::uint32_t>(i));
        }
        m_kifuPrevious = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＜", float2(-572, 656), float2(72, 76), UI::Theme::Hiyoko(), m_pages[KifuList], 20, 0.8f);
        m_kifuNext     = UI::MakeSoftButton(m_scene, UI::Skin::Circle, "＞", float2(572, 656), float2(72, 76), UI::Theme::Hiyoko(), m_pages[KifuList], 20, 0.8f);
        UI::Motion::Idle(registry, m_kifuPrevious.soft.body, UI::Motion::Bouncy(), 7420);
        UI::Motion::Idle(registry, m_kifuNext.soft.body, UI::Motion::Bouncy(), 7421);
        m_kifuPageText = UI::MakeLabel(m_scene, "", float2(572, 606), float2(80, 28), 0.44f, m_pages[KifuList], 20);
    }

    void AlbumScene::ShowKifu(int page) {
        const int total = static_cast<int>(m_kifu.size());
        const int pages = std::max(1, (total + kKifuPerPage - 1) / kKifuPerPage);
        m_kifuPage      = (page + pages) % pages;
        const auto& all = Character::AllCharacters();
        for(int i = 0; i < kKifuPerPage; ++i) {
            const KifuCard& card  = m_kifuCards[i];
            const int       index = m_kifuPage * kKifuPerPage + i;
            UI::SetVisible(m_scene, card.button.soft.node, index < total);
            if(index >= total) {
                continue;
            }
            const Game::Kifu& kifu = m_kifu[static_cast<std::size_t>(index)].kifu;
            const int         self = kifu.cast[kifu.humanSeat];
            for(int c = 0; c < static_cast<int>(card.faces.size()); ++c) {
                UI::SetVisible(m_scene, card.faces[c], c == self);
            }
            std::string rivals;
            for(int seat = 0; seat < kifu.rules.playerCount; ++seat) {
                if(seat != kifu.humanSeat && kifu.cast[seat] < static_cast<int>(all.size())) {
                    rivals += (rivals.empty() ? "" : "・") + all[kifu.cast[seat]].name;
                }
            }
            const char* format = kifu.rules.singleRound ? "一局戦" : kifu.rules.roundWindCount == 1 ? "東風戦" : "半荘戦";
            UI::SetText(m_scene, card.button.label, std::to_string(kifu.rank) + "位");
            UI::SetText(m_scene, card.date, kifu.date + "　" + (kifu.rules.playerCount == 3 ? "三人 " : "") + (kifu.challenge.empty() ? format : "挑戦状"));
            UI::SetText(m_scene, card.points, std::to_string(kifu.points[kifu.humanSeat]) + "点");
            UI::SetText(m_scene, card.rivals, rivals);
            UI::SetSoftColor(m_scene, card.button.soft, kifu.rank == 1 ? UI::Theme::Hex(0xFFF0C2) : UI::Theme::Milk());
            UI::SetSoftColor(m_scene, card.star.soft, kifu.favorite ? UI::Theme::Hiyoko() : UI::Theme::Hex(0xEDE5DA));
        }
        UI::SetText(m_scene, m_kifuPageText, std::to_string(m_kifuPage + 1) + " / " + std::to_string(pages));
        Say(total > 0 ? "牌譜　" + std::to_string(total) + "こ" : "まだ、なにもないよ",
            total > 0 ? "札をおすと、ふりかえれるよ。星をつけた対局は、古くなっても消えないよ" : "対局を打ちおえると、ここにのこるよ");
    }

    void AlbumScene::UpdateKifu(EngineAPI& api) {
        const int turn = (UI::Clicked(m_scene, m_kifuNext.soft.body) ? 1 : 0) - (UI::Clicked(m_scene, m_kifuPrevious.soft.body) ? 1 : 0);
        if(turn != 0) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            ShowKifu(m_kifuPage + turn);
            return;
        }
        for(int i = 0; i < kKifuPerPage; ++i) {
            const std::size_t index = static_cast<std::size_t>(m_kifuPage * kKifuPerPage + i);
            if(index >= m_kifu.size()) {
                return;
            }
            Game::KifuEntry& entry = m_kifu[index];
            if(UI::Clicked(m_scene, m_kifuCards[i].star.soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                const bool ok = Game::SetFavorite(entry, !entry.kifu.favorite);
                ShowKifu(m_kifuPage);
                Say(!ok ? "星は " + std::to_string(Game::kKifuFavorites) + "こまでだよ" : entry.kifu.favorite ? "お気に入りにしたよ" : "お気に入りをはずしたよ",
                    !ok ? "どれかの星をはずしてから、つけてね" : entry.kifu.favorite ? "この対局は、古くなっても消えないよ" : "新しい対局がふえると、古い物から消えるよ");
                UI::Motion::Bump(m_scene.GetRegistry(), m_kifuCards[i].star.soft.body, 0.25f);
                return;
            }
            if(UI::Clicked(m_scene, m_kifuCards[i].button.soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                if(auto review = Game::MakeReview(entry.kifu)) {
                    api.ChangeScene(std::make_unique<ReplayScene>(std::move(entry), std::move(*review), true));
                } else {
                    Tsukino::Core::Log::Warn("Album: cannot replay " + entry.path);
                    Say("読めない牌譜", "ルールの直しなどで、同じように打ち直せなくなったみたい");
                    UI::Motion::Wiggle(m_scene.GetRegistry(), m_kifuCards[i].button.soft.body, 1.5f);
                }
                return;
            }
        }
    }

    void AlbumScene::Show(Tab tab) {
        m_tab = tab;
        for(int i = 0; i < TabCount; ++i) {
            UI::SetVisible(m_scene, m_pages[i], i == tab);
            UI::SetSoftColor(m_scene, m_tabs[i].soft, i == tab ? UI::Theme::Hiyoko() : UI::Theme::Milk());
        }
        m_explained = -1;
        if(tab == Yaku) {
            Say("あつめた役　" + std::to_string(m_records.FoundYaku()) + " / " + std::to_string(Game::kYakuCount), "札にさわると、作り方がわかるよ");
        } else if(tab == Record) {
            Say(m_records.matches > 0 ? "いっぱい打ったね" : "まだ、なにもないよ", m_records.matches > 0 ? "半荘を打ちおえるたびに、ここにのこるよ" : "半荘を打ちおえると、ここにのこるよ");
        } else if(tab == Goal) {
            ShowGoals(m_page);
        } else {
            ShowKifu(m_kifuPage);
        }
    }

    void AlbumScene::Say(const std::string& title, const std::string& text) {
        UI::SetText(m_scene, m_stripTitle, title);
        UI::SetText(m_scene, m_stripText, text);
    }

    void AlbumScene::ExplainYaku(int index) {
        if(m_explained == index) {
            return;
        }
        m_explained      = index;
        const auto  yaku = static_cast<Mahjong::Yaku>(index);
        const auto  kind = Game::MaterialOf(yaku);
        Say(YakuName(yaku) + std::string("　（おみやげは") + Game::MaterialName(kind) + " " + std::to_string(Game::SouvenirCount(yaku)) + "こ）", Game::YakuHint(yaku));
        UI::Motion::Bump(m_scene.GetRegistry(), m_strip.body, 0.03f);
    }

    void AlbumScene::ShowGoals(int page) {
        const auto& all   = Game::AllAchievements();
        const int   pages = (static_cast<int>(all.size()) + kGoalsPerPage - 1) / kGoalsPerPage;
        m_page            = (page + pages) % pages;
        const Game::Progress progress{m_records, m_club, m_friends};
        for(int i = 0; i < kGoalsPerPage; ++i) {
            GoalCard&  card  = m_goals[i];
            const int  index = m_page * kGoalsPerPage + i;
            const bool shown = index < static_cast<int>(all.size());
            UI::SetVisible(m_scene, card.button.soft.node, shown);
            if(!shown) {
                continue;
            }
            const Game::Achievement& a       = all[index];
            const bool               claimed = m_records.claimed.contains(a.id);
            const bool               met     = a.IsMet(progress);
            UI::SetText(m_scene, card.button.label, a.name);
            UI::SetText(m_scene, card.goal, a.goal);
            UI::SetText(m_scene, card.state, claimed ? "もらったよ" : met ? "うけとる！" : std::to_string(a.value(progress)) + " / " + std::to_string(a.target));
            UI::SetText(m_scene, card.count, "×" + std::to_string(a.count));
            UI::SetSoftColor(m_scene, card.button.soft, claimed ? UI::Theme::Mint() : met ? UI::Theme::Sakura() : UI::Theme::Milk());
            for(int m = 0; m < Game::kMaterialCount; ++m) {
                UI::SetVisible(m_scene, card.icons[m], m == static_cast<int>(a.reward));
            }
        }
        UI::SetText(m_scene, m_pageText, std::to_string(m_page + 1) + " / " + std::to_string(pages));
        const int waiting = Game::CountClaimable(progress);
        if(m_tab == Goal) {
            Say("たっせい　" + std::to_string(m_records.claimed.size()) + " / " + std::to_string(all.size()),
                waiting > 0 ? "ももいろの札をおすと、お礼がもらえるよ" : "目標までとどくと、お礼がもらえるよ");
        }
    }

    void AlbumScene::RefreshBadge() {
        const int count = Game::CountClaimable({m_records, m_club, m_friends});
        UI::SetVisible(m_scene, m_badge.node, count > 0);
        UI::SetText(m_scene, m_badgeText, std::to_string(count));
    }

    void AlbumScene::ClaimGoal(int index, const GoalCard& card) {
        const Game::Achievement& a = Game::AllAchievements()[index];
        if(!Game::Claim(a, m_records, m_club, m_friends)) {
            UI::Motion::Wiggle(m_scene.GetRegistry(), card.button.soft.body, 1.5f);
            return;
        }
        // 先に「受け取った」を残す（途中で落ちても、二重にもらえないように）
        if(!m_records.Save() || !m_club.Save()) {
            Tsukino::Core::Log::Warn("AlbumScene: could not save the reward");
        }
        m_sounds.Play(View::Sfx::Riichi, 0.6f);
        ShowGoals(m_page);
        RefreshBadge();
        Say("「" + a.name + "」おめでとう！", std::string(Game::MaterialName(a.reward)) + "を " + std::to_string(a.count) + "こ もらったよ");
        UI::Motion::Bump(m_scene.GetRegistry(), card.button.soft.body, 0.08f);
        m_sparkle.Play(260.0f);
        Tsukino::Core::Log::Info("Album: claimed " + a.id);
    }

    void AlbumScene::OnUpdate(EngineAPI& api, float deltaTime) {
        m_scene.Update(deltaTime);
        if(UI::Clicked(m_scene, m_back.soft.body)) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            api.ChangeScene(std::make_unique<TitleScene>());
            return;
        }
        for(int i = 0; i < TabCount; ++i) {
            if(UI::Clicked(m_scene, m_tabs[i].soft.body)) {
                m_sounds.Play(View::Sfx::Button, 0.6f);
                Show(static_cast<Tab>(i));
                return;
            }
        }
        if(m_tab == Yaku) {
            for(int i = 0; i < Game::kYakuCount; ++i) {
                if(UI::Hovered(m_scene, m_yaku[i].soft.body) || UI::Clicked(m_scene, m_yaku[i].soft.body)) {
                    ExplainYaku(i);
                    return;
                }
            }
            return;
        }
        if(m_tab == KifuList) {
            UpdateKifu(api);
            return;
        }
        if(m_tab != Goal) {
            return;
        }
        const int turn = (UI::Clicked(m_scene, m_next.soft.body) ? 1 : 0) - (UI::Clicked(m_scene, m_previous.soft.body) ? 1 : 0);
        if(turn != 0) {
            m_sounds.Play(View::Sfx::Button, 0.6f);
            ShowGoals(m_page + turn);
            return;
        }
        for(int i = 0; i < kGoalsPerPage; ++i) {
            if(UI::Clicked(m_scene, m_goals[i].button.soft.body)) {
                ClaimGoal(m_page * kGoalsPerPage + i, m_goals[i]);
                return;
            }
        }
    }
}    // namespace Mahjong::Scenes
