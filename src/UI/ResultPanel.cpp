//-------------------------------------------------------------
//! @file    ResultPanel.cpp
//! @brief   局の結果と最終順位の画面の実装
//-------------------------------------------------------------
#include "UI/ResultPanel.hpp"

#include "Mahjong/Score.hpp"
#include "Mahjong/Yaku.hpp"
#include "UI/Motion.hpp"
#include "UI/Theme.hpp"

#include <Tsukino/BuiltIn/ECS/Component/FontComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cstdio>

using namespace Tsukino::EngineIntegration;

namespace Mahjong::UI {
    namespace {
        const hlslpp::float2 kPanelPos(640.0f, 356.0f);
        const hlslpp::float2 kPanelSize(940.0f, 620.0f);
        constexpr int        kSort = 60;

        constexpr float kHandChipH = 58.0f;
        constexpr float kHandStep  = 50.0f;
        constexpr float kDoraChipH = 40.0f;

        const hlslpp::float2 kCardSize(206.0f, 104.0f);
        const hlslpp::float2 kPodiumSize(206.0f, 236.0f);

        float CardX(int index, int count) { return 220.0f * (static_cast<float>(index) - static_cast<float>(count - 1) * 0.5f); }

        hlslpp::float4 PlusColor() { return Theme::Hex(0x2E9C73); }
        hlslpp::float4 MinusColor() { return Theme::Hex(0xD9475F); }

        void SetScale(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, float scale) {
            scene.GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::FontComponent>(text).scale = scale;
        }

        std::string LimitText(const WinResult& r) {
            if(r.limit == LimitKind::Yakuman) {
                return r.yakuman > 1 ? std::to_string(r.yakuman) + "倍\n役満" : "役満";
            }
            return r.limit == LimitKind::None ? "" : LimitName(r.limit);
        }
    }    // namespace

    void ResultPanel::Initialize(Tsukino::ECS::Scene& scene, const View::SoundBank* sounds) {
        m_scene        = &scene;
        m_sounds       = sounds;
        auto& registry = scene.GetRegistry();

        m_root     = MakeNode(scene, hlslpp::float2(0, 0));
        m_backdrop = CreateUIPanel(scene, hlslpp::float2(0, 0), hlslpp::float2(1280, 720), Theme::Hex(0x5A3A35, 0.28f), m_root, kSort - 2, true);
        m_panel    = MakeSoft(scene, Skin::Panel, kPanelPos, kPanelSize, Theme::Cream(), m_root, kSort, true);
        Motion::IdleStyle panelIdle = Motion::Gentle();
        panelIdle.tiltDeg           = -0.5f;
        panelIdle.breathe           = 0.003f;
        Motion::Idle(registry, m_panel.body, panelIdle, 2000);
        const auto body = m_panel.body;

        m_header     = MakeSoft(scene, Skin::Pill, hlslpp::float2(0, -262), hlslpp::float2(460, 76), Theme::Sakura(), body, kSort + 4);
        m_headerText = MakeLabel(scene, "", hlslpp::float2(0, -3), hlslpp::float2(440, 70), 0.95f, m_header.body, kSort + 6);
        SetOutline(scene, m_headerText, Theme::Milk(), 5.0f);
        Motion::IdleStyle headerIdle = Motion::Bouncy();
        headerIdle.tiltDeg           = -1.5f;
        Motion::Idle(registry, m_header.body, headerIdle, 2001);
        m_quote.Initialize(scene, hlslpp::float2(236, -240), SpeechBubble::Anchor::Left, Theme::Milk(), body, kSort + 12, 777);
        m_subText = MakeLabel(scene, "", hlslpp::float2(0, -208), hlslpp::float2(700, 34), 0.5f, body, kSort + 4);

        m_handRow = MakeNode(scene, hlslpp::float2(0, -146), body);
        for(auto& chip : m_hand) {
            chip = MakeTileChip(scene, Tile{}, hlslpp::float2(0, 0), kHandChipH, m_handRow, kSort + 4);
        }
        m_doraRow   = MakeNode(scene, hlslpp::float2(0, -80), body);
        m_doraLabel = MakeLabel(scene, "ドラ", hlslpp::float2(0, 0), hlslpp::float2(60, 34), 0.46f, m_doraRow, kSort + 6);
        m_uraLabel  = MakeLabel(scene, "裏ドラ", hlslpp::float2(0, 0), hlslpp::float2(80, 34), 0.46f, m_doraRow, kSort + 6);
        for(int i = 0; i < kMaxDora; ++i) {
            m_dora[i] = MakeTileChip(scene, Tile{}, hlslpp::float2(0, 0), kDoraChipH, m_doraRow, kSort + 4);
            m_ura[i]  = MakeTileChip(scene, Tile{}, hlslpp::float2(0, 0), kDoraChipH, m_doraRow, kSort + 4);
        }

        for(auto& row : m_yaku) {
            row.node = MakeNode(scene, hlslpp::float2(0, 0), body);
            row.name = MakeLabel(scene, "", hlslpp::float2(-30, 0), hlslpp::float2(160, 32), 0.52f, row.node, kSort + 6);
            row.han  = MakeLabel(scene, "", hlslpp::float2(80, 0), hlslpp::float2(70, 32), 0.52f, row.node, kSort + 6);
        }
        m_fuHan  = MakeLabel(scene, "", hlslpp::float2(170, -10), hlslpp::float2(280, 40), 0.62f, body, kSort + 6);
        m_points = MakeLabel(scene, "", hlslpp::float2(170, 58), hlslpp::float2(320, 70), 1.2f, body, kSort + 6);
        SetOutline(scene, m_points, Theme::Milk(), 5.0f);
        m_pointsCount.Bind(scene, m_points, "", "点");
        m_stamp     = MakeSoft(scene, Skin::Circle, hlslpp::float2(372, -58), hlslpp::float2(116, 123), Theme::Ichigo(), body, kSort + 8);
        m_stampText = MakeLabel(scene, "", hlslpp::float2(0, -4), hlslpp::float2(110, 100), 0.72f, m_stamp.body, kSort + 10);
        Motion::IdleStyle stampIdle = Motion::Bouncy();
        stampIdle.tiltDeg           = -12.0f;
        Motion::Idle(registry, m_stamp.body, stampIdle, 2002);
        m_message = MakeLabel(scene, "", hlslpp::float2(0, 10), hlslpp::float2(820, 150), 0.66f, body, kSort + 6);

        for(int i = 0; i < kMaxPlayers; ++i) {
            Card& card = m_cards[i];
            card.soft  = MakeSoft(scene, Skin::Panel, hlslpp::float2(CardX(i, kMaxPlayers), 192), kCardSize, Theme::SeatColor(i), body, kSort + 4);
            card.rank  = MakeLabel(scene, "", hlslpp::float2(0, -80), hlslpp::float2(180, 60), 1.0f, card.soft.body, kSort + 7);
            card.name  = MakeLabel(scene, "", hlslpp::float2(0, -26), hlslpp::float2(190, 32), 0.54f, card.soft.body, kSort + 7);
            card.score = MakeLabel(scene, "", hlslpp::float2(0, 4), hlslpp::float2(190, 36), 0.62f, card.soft.body, kSort + 7);
            card.delta = MakeLabel(scene, "", hlslpp::float2(0, 32), hlslpp::float2(190, 30), 0.52f, card.soft.body, kSort + 7);
            card.count.Bind(scene, card.score);
            card.crown = MakeSoft(scene, Skin::Star, hlslpp::float2(74, -112), hlslpp::float2(64, 68), Theme::Hiyoko(), card.soft.body, kSort + 9);
            Motion::IdleStyle crownIdle = Motion::Bouncy();
            crownIdle.tiltDeg           = 14.0f;
            crownIdle.swayDeg           = 6.0f;
            Motion::Idle(registry, card.crown.body, crownIdle, 2010 + static_cast<std::uint32_t>(i));
            Motion::IdleStyle cardIdle = Motion::Gentle();
            cardIdle.tiltDeg           = i % 2 == 0 ? 1.0f : -1.2f;
            Motion::Idle(registry, card.soft.body, cardIdle, 2020 + static_cast<std::uint32_t>(i));
        }
        m_burst.Initialize(scene, m_panel.node, 16, kSort + 12);

        m_button = MakeSoftButton(scene, Skin::Pill, "次へ", hlslpp::float2(0, 272), hlslpp::float2(210, 62), Theme::Mint(), body, kSort + 14, 0.75f);
        Motion::Idle(registry, m_button.soft.body, Motion::Bouncy(), 2030);

        m_review = MakeSoftButton(scene, Skin::Pill, "ふりかえる", hlslpp::float2(-372, -240), hlslpp::float2(186, 56), Theme::Lavender(), body, kSort + 14, 0.6f);
        Motion::Idle(registry, m_review.soft.body, Motion::Bouncy(), 2036);

        m_friend     = MakeSoft(scene, Skin::Pill, hlslpp::float2(-290, 272), hlslpp::float2(336, 58), Theme::Sakura(), body, kSort + 4);
        m_friendText = MakeLabel(scene, "", hlslpp::float2(28, -2), hlslpp::float2(270, 54), 0.5f, m_friend.body, kSort + 7);
        Motion::Idle(registry, m_friend.body, Motion::Bouncy(), 2031);

        m_news     = MakeSoft(scene, Skin::Pill, hlslpp::float2(0, -327), hlslpp::float2(560, 58), Theme::Hiyoko(), body, kSort + 16);
        m_newsText = MakeLabel(scene, "", hlslpp::float2(0, -3), hlslpp::float2(550, 56), 0.62f, m_news.body, kSort + 19);
        Motion::Idle(registry, m_news.body, Motion::Bouncy(), 2033);

        // 1位のひとことと4位の札の間（右上）に、上から並べる
        m_goalTitle = MakeSoft(scene, Skin::Pill, hlslpp::float2(372, -236), hlslpp::float2(250, 48), Theme::Hiyoko(), body, kSort + 12);
        MakeLabel(scene, "じっせき達成！", hlslpp::float2(0, -2), hlslpp::float2(240, 46), 0.54f, m_goalTitle.body, kSort + 15);
        Motion::IdleStyle goalIdle = Motion::Bouncy();
        goalIdle.tiltDeg           = 1.5f;
        Motion::Idle(registry, m_goalTitle.body, goalIdle, 2034);
        for(int i = 0; i < kMaxGoals; ++i) {
            m_goals[i]     = MakeSoft(scene, Skin::Pill, hlslpp::float2(378.0f - 6.0f * static_cast<float>(i % 2), -191.0f + 42.0f * static_cast<float>(i)), hlslpp::float2(244, 40), Theme::Milk(), body, kSort + 8);
            m_goalNames[i] = MakeLabel(scene, "", hlslpp::float2(12, -2), hlslpp::float2(210, 38), 0.46f, m_goals[i].body, kSort + 11);
            MakeSoft(scene, Skin::Star, hlslpp::float2(-106, -2), hlslpp::float2(32, 34), Theme::Hiyoko(), m_goals[i].body, kSort + 10);
            Motion::Idle(registry, m_goals[i].body, Motion::Gentle(), 2035 + static_cast<std::uint32_t>(i));
        }

        m_souvenir      = MakeSoft(scene, Skin::Pill, hlslpp::float2(286, 276), hlslpp::float2(340, 52), Theme::Milk(), body, kSort + 4);
        const Soft tag  = MakeSoft(scene, Skin::Pill, hlslpp::float2(0, -28), hlslpp::float2(190, 30), Theme::Hiyoko(), m_souvenir.body, kSort + 9);
        m_souvenirTitle = MakeLabel(scene, "", hlslpp::float2(0, -1), hlslpp::float2(186, 28), 0.38f, tag.body, kSort + 12);
        for(auto& slot : m_souvenirSlots) {
            slot.node = MakeNode(scene, hlslpp::float2(0, 0), m_souvenir.body);
            for(int i = 0; i < Game::kMaterialCount; ++i) {
                slot.icons[i] = MakeNode(scene, hlslpp::float2(-12, 3), slot.node);
                MakeDecor(scene, std::string("Mat_") + Game::MaterialId(static_cast<Game::Material>(i)), hlslpp::float2(0, 0), hlslpp::float2(32, 32), hlslpp::float4(1, 1, 1, 1),
                          slot.icons[i], kSort + 7);
            }
            slot.count = MakeLabel(scene, "", hlslpp::float2(14, 4), hlslpp::float2(36, 30), 0.48f, slot.node, kSort + 8);
        }
        Motion::Idle(registry, m_souvenir.body, Motion::Bouncy(), 2032);
        m_request     = MakeSoft(scene, Skin::Pill, hlslpp::float2(0, 212), hlslpp::float2(640, 44), Theme::Milk(), body, kSort + 4);
        m_requestText = MakeLabel(scene, "", hlslpp::float2(0, -2), hlslpp::float2(630, 42), 0.5f, m_request.body, kSort + 7);
        Motion::Idle(registry, m_request.body, Motion::Gentle(), 2033);

        HideContents();
        SetVisible(scene, m_root, false);
    }

    //-------------------------------------------------------------
    // 順に出す仕組み
    //-------------------------------------------------------------
    void ResultPanel::Begin() {
        m_steps.clear();
        m_next = 0;
        m_time = 0.0f;
        HideContents();
        SetVisible(*m_scene, m_root, true);
        Motion::PopIn(m_scene->GetRegistry(), m_panel.body);
    }

    void ResultPanel::At(float seconds, std::function<void()> run) {
        // 時刻の順に並べておく（同じ時刻なら頼んだ順）
        const auto it = std::upper_bound(m_steps.begin() + static_cast<std::ptrdiff_t>(m_next), m_steps.end(), seconds,
                                         [](float value, const Step& step) { return value < step.at; });
        m_steps.insert(it, Step{seconds, std::move(run)});
    }

    void ResultPanel::FinishAll() {
        while(m_next < m_steps.size()) {
            m_steps[m_next++].run();
        }
        m_pointsCount.Set(m_pointsCount.Target(), true);
        for(Card& card : m_cards) {
            card.count.Set(card.count.Target(), true);
        }
    }

    void ResultPanel::Update(float deltaTime) {
        if(m_scene == nullptr || !IsVisible(*m_scene, m_root)) {
            return;
        }
        // 画面を押したら演出を飛ばす
        if(m_next < m_steps.size() && (Clicked(*m_scene, m_panel.body) || Clicked(*m_scene, m_backdrop))) {
            FinishAll();
        }
        m_time += deltaTime;
        while(m_next < m_steps.size() && m_steps[m_next].at <= m_time) {
            m_steps[m_next++].run();
        }
        m_pointsCount.Update(deltaTime);
        for(Card& card : m_cards) {
            card.count.Update(deltaTime);
        }
    }

    void ResultPanel::HideContents() {
        auto& registry = m_scene->GetRegistry();
        Motion::Hide(registry, m_header.body);
        Motion::Hide(registry, m_subText);
        Motion::Hide(registry, m_friend.body);
        Motion::Hide(registry, m_news.body);
        Motion::Hide(registry, m_goalTitle.body);
        for(const Soft& goal : m_goals) {
            Motion::Hide(registry, goal.body);
        }
        Motion::Hide(registry, m_souvenir.body);
        Motion::Hide(registry, m_request.body);
        m_quote.Hide();
        for(auto& chip : m_hand) {
            Motion::Hide(registry, chip.soft.body);
        }
        Motion::Hide(registry, m_doraRow);
        for(int i = 0; i < kMaxDora; ++i) {
            Motion::Hide(registry, m_dora[i].soft.body);
            Motion::Hide(registry, m_ura[i].soft.body);
        }
        for(auto& row : m_yaku) {
            Motion::Hide(registry, row.node);
        }
        Motion::Hide(registry, m_fuHan);
        Motion::Hide(registry, m_points);
        Motion::Hide(registry, m_stamp.body);
        Motion::Hide(registry, m_message);
        for(Card& card : m_cards) {
            Motion::Hide(registry, card.soft.body);
            Motion::Hide(registry, card.crown.body);
        }
        Motion::Hide(registry, m_button.soft.body);
        Motion::Hide(registry, m_review.soft.body);
        m_showReview = false;
    }

    void ResultPanel::Pop(Tsukino::ECS::Entity node, Tsukino::ECS::Entity body, float bump) {
        (void)node;
        auto& registry = m_scene->GetRegistry();
        Motion::PopIn(registry, body);
        if(bump > 0.0f) {
            Motion::Bump(registry, body, bump);
        }
    }

    //-------------------------------------------------------------
    // 並べ方
    //-------------------------------------------------------------
    void ResultPanel::PlaceTileRow(const std::vector<Tile>& tiles, const std::vector<bool>& sideways, const std::vector<float>& gapsBefore,
                                   int glowIndex) {
        const int count = std::min(static_cast<int>(tiles.size()), kMaxHand);
        // 全体の幅を出して真ん中にそろえる
        std::vector<float> widths(count);
        float              total = 0.0f;
        for(int i = 0; i < count; ++i) {
            widths[i] = sideways[i] ? kHandChipH + 4.0f : kHandStep;
            total += widths[i] + gapsBefore[i];
        }
        float x = -total * 0.5f;
        for(int i = 0; i < kMaxHand; ++i) {
            if(i >= count) {
                continue;
            }
            x += gapsBefore[i];
            const TileChip& chip = m_hand[i];
            SetTileChip(*m_scene, chip, tiles[i]);
            SetTileChipSideways(*m_scene, chip, kHandChipH, sideways[i]);
            SetPosition(*m_scene, chip.soft.node, hlslpp::float2(x + widths[i] * 0.5f, sideways[i] ? 8.0f : 0.0f));
            SetSoftColor(*m_scene, chip.soft, i == glowIndex ? Theme::Hex(0xFFE08A) : Theme::Hex(0xFBF6EA));
            x += widths[i];
        }
    }

    void ResultPanel::PlaceDoraRow(const std::vector<Tile>& dora, const std::vector<Tile>& ura) {
        const float step  = TileChipWidth(kDoraChipH) + 8.0f;
        const int   nd    = std::min(static_cast<int>(dora.size()), kMaxDora);
        const int   nu    = std::min(static_cast<int>(ura.size()), kMaxDora);
        const float width = 60.0f + step * static_cast<float>(nd) + (nu > 0 ? 40.0f + 80.0f + step * static_cast<float>(nu) : 0.0f);
        float       x     = -width * 0.5f;
        SetPosition(*m_scene, m_doraLabel, hlslpp::float2(x + 30.0f, 0.0f));
        x += 60.0f;
        for(int i = 0; i < nd; ++i) {
            SetTileChip(*m_scene, m_dora[i], dora[i]);
            SetPosition(*m_scene, m_dora[i].soft.node, hlslpp::float2(x + step * 0.5f, 0.0f));
            x += step;
        }
        SetVisible(*m_scene, m_uraLabel, nu > 0);
        if(nu > 0) {
            x += 40.0f;
            SetPosition(*m_scene, m_uraLabel, hlslpp::float2(x + 40.0f, 0.0f));
            x += 80.0f;
            for(int i = 0; i < nu; ++i) {
                SetTileChip(*m_scene, m_ura[i], ura[i]);
                SetPosition(*m_scene, m_ura[i].soft.node, hlslpp::float2(x + step * 0.5f, 0.0f));
                x += step;
            }
        }
    }

    void ResultPanel::SetupCard(int index, int count, int seat, const std::string& name, int before, int after, const std::string& note, float delay) {
        Card& card = m_cards[index];
        SetSoftSize(*m_scene, card.soft, kCardSize);
        SetSoftColor(*m_scene, card.soft, Theme::SeatColor(seat));
        SetPosition(*m_scene, card.soft.node, hlslpp::float2(CardX(index, count), 192.0f));
        SetText(*m_scene, card.rank, "");
        SetText(*m_scene, card.name, name);
        SetPosition(*m_scene, card.name, hlslpp::float2(0, -26));
        SetPosition(*m_scene, card.score, hlslpp::float2(0, 4));
        SetScale(*m_scene, card.score, 0.62f);
        SetPosition(*m_scene, card.delta, hlslpp::float2(0, 32));
        const int delta = after - before;
        SetText(*m_scene, card.delta, (delta != 0 ? Signed(delta) : std::string("±0")) + note);
        SetTextColor(*m_scene, card.delta, delta > 0 ? PlusColor() : delta < 0 ? MinusColor() : Theme::Choco());
        card.count.Set(before, true);
        At(delay, [this, index, after, delta]() {
            Card& c = m_cards[index];
            Pop(c.soft.node, c.soft.body);
            c.count.Set(after);
            if(delta != 0) {
                Motion::Bump(m_scene->GetRegistry(), c.soft.body, 0.08f);
            }
        });
    }

    //-------------------------------------------------------------
    // 局の結果
    //-------------------------------------------------------------
    void ResultPanel::ShowRound(const Match& match, const Round& round, const std::vector<std::string>& names, bool showButton, const std::string& quote, int winIndex) {
        Begin();
        m_showButton       = showButton;
        auto&              registry = m_scene->GetRegistry();
        const RoundResult& r        = round.Result();
        const bool         win      = r.kind == RoundEndKind::Ron || r.kind == RoundEndKind::Tsumo;
        float              t        = 0.15f;

        if(win && winIndex < static_cast<int>(r.wins.size())) {
            const WinRecord& w = r.wins[static_cast<std::size_t>(winIndex)];
            SetText(*m_scene, m_headerText, names[w.seat] + (r.kind == RoundEndKind::Tsumo ? "  ツモ！" : "  ロン！"));
            SetSoftColor(*m_scene, m_header, Theme::SeatColor(w.seat));
            SetText(*m_scene, m_subText, match.RoundName() + (r.kind == RoundEndKind::Ron ? "    " + names[w.fromSeat] + " から" : "") +
                                            (r.wins.size() > 1 ? "    " + std::to_string(winIndex + 1) + "人目" : "") + (w.liable >= 0 ? "    責任払い " + names[w.liable] : ""));
            At(t, [this]() {
                Pop(m_header.node, m_header.body);
                Pop(entt::null, m_subText);
                m_burst.Play(260.0f);
                if(m_sounds != nullptr) {
                    m_sounds->Play(View::Sfx::Win, 0.5f);
                }
            });
            if(!quote.empty()) {
                At(t + 0.35f, [this, quote]() {
                    m_quote.SetEdge(hlslpp::float2(236, -240));    // 見出しの右
                    m_quote.Show(quote, 0.0f);
                });
            }

            // 手牌: 和了牌を除いて並べ、少し離して和了牌、そのあと副露
            std::vector<Tile>  tiles;
            std::vector<bool>  sideways;
            std::vector<float> gaps;
            std::vector<Tile>  concealed = w.hand.concealed;
            const auto         it        = std::find(concealed.begin(), concealed.end(), w.winTile);
            if(it != concealed.end()) {
                concealed.erase(it);
            }
            std::sort(concealed.begin(), concealed.end(), [](const Tile& a, const Tile& b) { return a.type != b.type ? a.type < b.type : a.red > b.red; });
            for(const Tile& tile : concealed) {
                tiles.push_back(tile);
                sideways.push_back(false);
                gaps.push_back(0.0f);
            }
            const int glow = static_cast<int>(tiles.size());
            tiles.push_back(w.winTile);
            sideways.push_back(false);
            gaps.push_back(16.0f);
            for(const Meld& meld : w.hand.melds) {
                bool first = true;
                for(const Tile& tile : meld.tiles) {
                    tiles.push_back(tile);
                    sideways.push_back(meld.fromSeat >= 0 && tile == meld.calledTile);
                    gaps.push_back(first ? 22.0f : 0.0f);
                    first = false;
                }
            }
            PlaceTileRow(tiles, sideways, gaps, glow);
            const int count = std::min(static_cast<int>(tiles.size()), kMaxHand);
            t += 0.3f;
            At(t, [this, count, glow]() {
                for(int i = 0; i < count; ++i) {
                    Motion::PopIn(m_scene->GetRegistry(), m_hand[i].soft.body, 0.025f * static_cast<float>(i) + (i == glow ? 0.25f : 0.0f));
                }
            });
            At(t + 0.6f, [this, glow]() { Motion::Bump(m_scene->GetRegistry(), m_hand[glow].soft.body, 0.3f); });

            // ドラ（リーチの人は裏ドラも）
            const auto dora = round.GetWall().DoraIndicators();
            const auto ura  = round.Player(w.seat).riichi ? round.GetWall().UraIndicators() : std::vector<Tile>{};
            PlaceDoraRow(dora, ura);
            t += 0.45f;
            At(t, [this, nd = static_cast<int>(dora.size()), nu = static_cast<int>(ura.size())]() {
                auto& reg = m_scene->GetRegistry();
                Motion::PopIn(reg, m_doraRow);
                for(int i = 0; i < std::min(nd, kMaxDora); ++i) {
                    Motion::PopIn(reg, m_dora[i].soft.body, 0.06f * static_cast<float>(i));
                }
                for(int i = 0; i < std::min(nu, kMaxDora); ++i) {
                    Motion::PopIn(reg, m_ura[i].soft.body, 0.2f + 0.06f * static_cast<float>(i));
                }
            });

            // 役を1つずつ
            std::vector<std::pair<std::string, std::string>> rows;
            for(const YakuEntry& y : w.result.yaku) {
                rows.emplace_back(YakuName(y.yaku), w.result.yakuman > 0 ? "役満" : std::to_string(y.han) + "翻");
            }
            if(w.result.yakuman == 0) {
                if(w.result.dora > 0) rows.emplace_back("ドラ", std::to_string(w.result.dora) + "翻");
                if(w.result.aka > 0) rows.emplace_back("赤ドラ", std::to_string(w.result.aka) + "翻");
                if(w.result.ura > 0) rows.emplace_back("裏ドラ", std::to_string(w.result.ura) + "翻");
                if(w.result.nuki > 0) rows.emplace_back("抜きドラ", std::to_string(w.result.nuki) + "翻");
            }
            const int  n       = std::min(static_cast<int>(rows.size()), kMaxYaku);
            const bool twoCols = n > 6;
            t += 0.35f;
            for(int i = 0; i < n; ++i) {
                const int   col = twoCols ? i / 7 : 0;
                const int   row = twoCols ? i % 7 : i;
                const float x   = twoCols ? -360.0f + 230.0f * static_cast<float>(col) : -250.0f;
                SetPosition(*m_scene, m_yaku[i].node, hlslpp::float2(x, -38.0f + (twoCols ? 27.0f : 32.0f) * static_cast<float>(row)));
                SetText(*m_scene, m_yaku[i].name, rows[i].first);
                SetText(*m_scene, m_yaku[i].han, rows[i].second);
                At(t, [this, i]() {
                    Motion::PopIn(m_scene->GetRegistry(), m_yaku[i].node);
                    Motion::Wiggle(m_scene->GetRegistry(), m_yaku[i].node, 4.0f);
                    if(m_sounds != nullptr) {
                        m_sounds->Play(View::Sfx::Button, 0.35f);
                    }
                });
                t += 0.22f;
            }

            // 符・翻 → 判子 → 点数
            const WinResult& res = w.result;
            SetText(*m_scene, m_fuHan,
                    res.limit == LimitKind::Yakuman ? std::string("役満") : std::to_string(res.han) + "翻 " + std::to_string(res.fu) + "符");
            t += 0.15f;
            At(t, [this]() { Pop(entt::null, m_fuHan, 0.15f); });
            const std::string limit = LimitText(res);
            if(!limit.empty()) {
                SetText(*m_scene, m_stampText, limit);
                SetSoftColor(*m_scene, m_stamp, static_cast<int>(res.limit) >= static_cast<int>(LimitKind::Baiman) ? Theme::Ichigo() : Theme::Hex(0xF59A6B));
                t += 0.3f;
                At(t, [this]() {
                    Pop(m_stamp.node, m_stamp.body, 0.35f);
                    if(m_sounds != nullptr) {
                        m_sounds->Play(View::Sfx::Call, 0.6f);
                    }
                });
            }
            m_pointsCount.Set(0, true);
            t += 0.3f;
            At(t, [this, received = w.received]() {
                Pop(entt::null, m_points);
                m_pointsCount.Set(received);
            });
            t += 0.5f;
        } else {
            const bool exhaustive = r.kind == RoundEndKind::ExhaustiveDraw;
            SetText(*m_scene, m_headerText, exhaustive ? "流局" : AbortName(r.abort));
            SetSoftColor(*m_scene, m_header, Theme::Lavender());
            SetText(*m_scene, m_subText, match.RoundName());
            std::string message;
            if(exhaustive) {
                std::string tenpai;
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    if(r.tenpai[seat]) {
                        tenpai += (tenpai.empty() ? "" : "、") + names[seat];
                    }
                }
                std::string nagashi;
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    nagashi += r.nagashi[seat] ? (nagashi.empty() ? "" : "、") + names[seat] : "";
                }
                message = !nagashi.empty() ? "流し満貫: " + nagashi : tenpai.empty() ? "みんなノーテン" : "テンパイ: " + tenpai;
            } else {
                message = "途中流局（この局は打ち直し）";
            }
            SetText(*m_scene, m_message, message);
            At(t, [this]() {
                Pop(m_header.node, m_header.body);
                Pop(entt::null, m_subText);
            });
            t += 0.4f;
            At(t, [this]() { Pop(entt::null, m_message, 0.1f); });
            t += 0.4f;
        }

        // 全員の点数の増減
        for(int seat = 0; seat < round.PlayerCount(); ++seat) {
            const int   before = round.Setup().scores[seat];
            const int   after  = before + r.deltas[seat];
            std::string note;
            if(r.kind == RoundEndKind::ExhaustiveDraw) {
                note = r.tenpai[seat] ? "  テンパイ" : "  ノーテン";
            }
            SetupCard(seat, round.PlayerCount(), seat, names[seat], before, after, note, t + 0.08f * static_cast<float>(seat));
        }
        t += 0.6f;
        if(showButton) {
            SetText(*m_scene, m_button.label, "次へ");
            At(t, [this]() { Pop(m_button.soft.node, m_button.soft.body); });
        }
        (void)registry;
    }

    //-------------------------------------------------------------
    // 最終順位
    //-------------------------------------------------------------
    void ResultPanel::ShowStandings(const Match& match, const std::vector<std::string>& names, const std::string& quote) {
        Begin();
        m_showButton = true;
        SetText(*m_scene, m_headerText, "終局！");
        SetSoftColor(*m_scene, m_header, Theme::Hiyoko());
        SetText(*m_scene, m_subText, quote.empty() ? "おつかれさまでした" : "");
        At(0.15f, [this]() {
            Pop(m_header.node, m_header.body);
            Pop(entt::null, m_subText);
        });

        // 表彰台の並び（左から 2位・1位・3位・4位）と高さ
        static constexpr int   kOrder[]  = {1, 0, 2, 3};
        static constexpr float kRaise[]  = {-36.0f, 0.0f, 14.0f, 26.0f};    // 順位ごとの上げ下げ
        const auto&            standings = match.Standings();
        const int              count     = static_cast<int>(standings.size());
        for(int slot = 0; slot < count && slot < kMaxPlayers; ++slot) {
            const int rankIndex = kOrder[slot];
            if(rankIndex >= count) {
                continue;
            }
            const Standing& s    = standings[rankIndex];
            Card&           card = m_cards[slot];
            SetSoftSize(*m_scene, card.soft, kPodiumSize);
            SetSoftColor(*m_scene, card.soft, Theme::SeatColor(s.seat));
            SetPosition(*m_scene, card.soft.node, hlslpp::float2(CardX(slot, count), 40.0f + kRaise[rankIndex]));
            SetText(*m_scene, card.rank, std::to_string(s.rank) + "位");
            SetText(*m_scene, card.name, names[s.seat]);
            SetPosition(*m_scene, card.name, hlslpp::float2(0, -22));
            SetPosition(*m_scene, card.score, hlslpp::float2(0, 22));
            SetScale(*m_scene, card.score, 0.74f);
            SetPosition(*m_scene, card.delta, hlslpp::float2(0, 66));
            char text[32];
            std::snprintf(text, sizeof(text), "%+.1f", s.score);
            SetText(*m_scene, card.delta, text);
            SetTextColor(*m_scene, card.delta, s.score >= 0.0 ? PlusColor() : MinusColor());
            card.count.Set(0, true);
            // 下の順位から出す
            const float at = 0.6f + 0.55f * static_cast<float>(count - 1 - rankIndex);
            At(at, [this, slot, points = s.points, first = s.rank == 1]() {
                Card& c = m_cards[slot];
                Pop(c.soft.node, c.soft.body, first ? 0.2f : 0.0f);
                c.count.Set(points);
                if(first) {
                    Pop(c.crown.node, c.crown.body, 0.3f);
                    m_burst.Play(320.0f, 0.1f);
                    if(m_sounds != nullptr) {
                        m_sounds->Play(View::Sfx::Win, 0.6f);
                    }
                } else if(m_sounds != nullptr) {
                    m_sounds->Play(View::Sfx::Button, 0.4f);
                }
            });
        }
        if(!quote.empty()) {
            At(0.6f + 0.55f * static_cast<float>(count), [this, quote]() {
                m_quote.SetEdge(hlslpp::float2(-100, -160));    // 1位の札の上
                m_quote.Show(quote, 0.0f);
            });
        }
        SetText(*m_scene, m_button.label, m_exitLabel);
        At(0.6f + 0.55f * static_cast<float>(count) + 0.4f, [this]() { Pop(m_button.soft.node, m_button.soft.body); });
    }

    void ResultPanel::ShowFriendship(const std::string& characterId, const std::string& text, bool levelUp) {
        // 顔は対局ごとに1度だけ作る（半荘の終わりにしか呼ばれない）
        if(m_friendFace == entt::null) {
            m_friendFace = MakeDecor(*m_scene, "Face_" + characterId + "_Happy", hlslpp::float2(-134, -8), hlslpp::float2(78, 78), hlslpp::float4(1, 1, 1, 1), m_friend.body, kSort + 7);
        }
        SetText(*m_scene, m_friendText, text);
        SetSoftColor(*m_scene, m_friend, levelUp ? Theme::Hiyoko() : Theme::Sakura());
        Motion::Hide(m_scene->GetRegistry(), m_friend.body);
        At(m_steps.empty() ? 0.0f : m_steps.back().at, [this, levelUp]() {
            Pop(m_friend.node, m_friend.body, 0.2f);
            if(levelUp && m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Riichi, 0.6f);
            }
        });
    }

    void ResultPanel::ShowNews(const std::string& text) {
        SetText(*m_scene, m_newsText, text);
        At(m_steps.empty() ? 0.0f : m_steps.back().at + 0.5f, [this]() {
            Pop(m_news.node, m_news.body, 0.25f);
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Win, 0.6f);
            }
        });
    }

    void ResultPanel::ShowAchievements(const std::vector<std::string>& names) {
        const int total = static_cast<int>(names.size());
        if(total == 0) {
            return;
        }
        const int shown = std::min(total, kMaxGoals);
        for(int i = 0; i < shown; ++i) {
            const bool rest = i == kMaxGoals - 1 && total > kMaxGoals;    // 最後の1つは「ほか」にまとめる
            SetText(*m_scene, m_goalNames[i], rest ? "ほか " + std::to_string(total - i) + "こ" : names[i]);
        }
        const float start = m_steps.empty() ? 0.0f : m_steps.back().at + 0.4f;
        for(int i = 0; i < shown; ++i) {
            At(start + 0.15f * static_cast<float>(i + 1), [this, i]() { Pop(m_goals[i].node, m_goals[i].body, 0.1f); });
        }
        At(start, [this]() {
            Pop(m_goalTitle.node, m_goalTitle.body, 0.2f);
            if(m_sounds != nullptr) {
                m_sounds->Play(View::Sfx::Riichi, 0.6f);
            }
        });
    }

    void ResultPanel::ShowSouvenir(const Game::Materials& materials, const std::string& title) {
        std::vector<int> kinds;
        for(int i = 0; i < Game::kMaterialCount; ++i) {
            if(materials[i] > 0) {
                kinds.push_back(i);
            }
        }
        if(kinds.empty()) {
            return;
        }
        const float step = 54.0f;
        for(int s = 0; s < Game::kMaterialCount; ++s) {
            const SouvenirSlot& slot  = m_souvenirSlots[s];
            const bool          shown = s < static_cast<int>(kinds.size());
            SetVisible(*m_scene, slot.node, shown);
            if(!shown) {
                continue;
            }
            SetPosition(*m_scene, slot.node, hlslpp::float2(step * (static_cast<float>(s) - static_cast<float>(kinds.size() - 1) * 0.5f), 0.0f));
            for(int i = 0; i < Game::kMaterialCount; ++i) {
                SetVisible(*m_scene, slot.icons[i], i == kinds[s]);
            }
            SetText(*m_scene, slot.count, "+" + std::to_string(materials[kinds[s]]));
        }
        SetText(*m_scene, m_souvenirTitle, title);
        At(m_steps.empty() ? 0.0f : m_steps.back().at, [this]() { Pop(m_souvenir.node, m_souvenir.body, 0.2f); });
    }

    void ResultPanel::ShowRequest(const Game::Request& request, bool met) {
        ShowChallenge("お願い「" + request.goal + "」　" + (met ? "かなった！ ありがとう！" : "また、こんどね"), met);
    }

    void ResultPanel::ShowChallenge(const std::string& text, bool met) {
        SetText(*m_scene, m_requestText, text);
        SetSoftColor(*m_scene, m_request, met ? Theme::Mint() : Theme::Milk());
        At(m_steps.empty() ? 0.0f : m_steps.back().at, [this, met]() { Pop(m_request.node, m_request.body, met ? 0.2f : 0.0f); });
    }

    void ResultPanel::ShowReviewButton() {
        m_showReview = true;
        At(m_steps.empty() ? 0.0f : m_steps.back().at, [this]() { Pop(m_review.soft.node, m_review.soft.body); });
    }

    bool ResultPanel::ReviewClicked() const { return m_showReview && ButtonReady() && Clicked(*m_scene, m_review.soft.body); }

    void ResultPanel::Hide() {
        if(m_scene == nullptr) {
            return;
        }
        m_steps.clear();
        m_next = 0;
        SetVisible(*m_scene, m_root, false);
    }

    bool ResultPanel::ButtonClicked() const {
        return ButtonReady() && Clicked(*m_scene, m_button.soft.body);
    }

    bool ResultPanel::ButtonReady() const { return m_showButton && IsVisible(*m_scene, m_root) && m_next >= m_steps.size(); }

    void ResultPanel::Skip() {
        if(IsVisible(*m_scene, m_root) && m_next < m_steps.size()) {
            FinishAll();
        }
    }
}    // namespace Mahjong::UI
