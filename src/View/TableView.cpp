//-------------------------------------------------------------
//! @file    TableView.cpp
//! @brief   卓の上の牌の表示の実装
//-------------------------------------------------------------
#include "View/TableView.hpp"

#include "View/TileMotion.hpp"

#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/ModelComponent.hpp>
#include <Tsukino/Engine/ECS/Scene.hpp>

#include <algorithm>
#include <cmath>

namespace Mahjong::View {
    namespace {
        // 演出の長さ（秒）
        constexpr float kDealTime    = 0.3f;
        constexpr float kDrawTime    = 0.2f;
        constexpr float kDiscardTime = 0.25f;
        constexpr float kCallTime    = 0.35f;
        constexpr float kMeldGap     = 0.006f;
        constexpr float kHoverLift   = 0.009f;
        constexpr float kHoverTime   = 0.06f;

        // 鳴くか選ぶ間の、対象の牌の見せ方
        constexpr float kFocusLift   = 0.016f;
        constexpr float kFocusScale  = 1.25f;
        constexpr float kFocusTime   = 0.16f;
        constexpr float kFocusPeriod = 1.1f;     // 明滅の1周（秒）
        constexpr float kRiverDim    = 0.1f;    // ほかの河の牌の明るさ。字は読めるようにしておく

        constexpr float kSameDim     = 0.04f;     // カーソルの牌と同じ種類の牌の明るさ

        // 光らせる色（linear。表の明るさに掛ける色合い。0 なら光らせない）
        const hlslpp::float3 kNoGlow(0.0f, 0.0f, 0.0f);
        const hlslpp::float3 kDoraGlow(1.0f, 0.72f, 0.22f);
        const hlslpp::float3 kLastDiscardGlow(0.42f, 0.72f, 1.0f);
        const hlslpp::float3 kFocusGlowLow(1.0f, 0.72f, 0.24f);
        const hlslpp::float3 kFocusGlowHigh(1.2f, 0.62f, 0.02f);
        const hlslpp::float3 kWinGlow(1.0f, 0.45f, 0.35f);

        void SortHand(std::vector<Tile>& tiles) {
            std::sort(tiles.begin(), tiles.end(), [](const Tile& a, const Tile& b) {
                if(a.type != b.type) return a.type < b.type;
                if(a.red != b.red) return a.red;
                return a.id < b.id;
            });
        }

        bool RemoveTile(std::vector<Tile>& tiles, const Tile& tile) {
            auto it = std::find(tiles.begin(), tiles.end(), tile);
            if(it == tiles.end()) {
                return false;
            }
            tiles.erase(it);
            return true;
        }

        //! 置き場の外（卓の下）。使わない牌を隠す
        Pose Hidden() { return Pose{hlslpp::float3(0.0f, -1.0f, 0.0f), hlslpp::quaternion(0, 0, 0, 1)}; }
    }    // namespace

    void TableView::Initialize(Tsukino::ECS::Scene& scene, int playerCount) {
        m_scene  = &scene;
        m_layout = TableLayout(playerCount);
        m_factory.Build(scene);
        scene.AddSystem(std::make_shared<TileMotionSystem>(), -1);
    }

    Tsukino::ECS::Entity TableView::TileEntity(const Tile& tile) const {
        auto it = m_tiles.find(tile.id);
        return it == m_tiles.end() ? Tsukino::ECS::Entity{entt::null} : it->second;
    }

    void TableView::Move(const Tile& tile, const Pose& pose, float duration, float delay, float arc) {
        auto it = m_tiles.find(tile.id);
        if(it != m_tiles.end()) {
            MoveTo(*m_scene, it->second, pose, duration, delay, arc);
        }
    }

    void TableView::SetShadow(const Tile& tile, bool cast) {
        auto  it       = m_tiles.find(tile.id);
        auto& registry = m_scene->GetRegistry();
        if(it != m_tiles.end() && registry.HasComponent<Tsukino::BuiltIn::ECS::ModelComponent>(it->second)) {
            registry.GetComponent<Tsukino::BuiltIn::ECS::ModelComponent>(it->second).castShadow = cast;
        }
    }

    void TableView::BeginRound(const Round& round) {
        const auto& tiles = round.GetWall().AllTiles();
        m_wallSize        = static_cast<int>(tiles.size());
        m_dealer          = round.Setup().dealer;
        m_wallIndex.clear();
        m_hover.fill(-1);

        for(auto& seat : m_seats) {
            if(seat.hasStick) {
                MoveTo(*m_scene, seat.riichiStick, Hidden(), 0.0f);
            }
            seat.hand.clear();
            seat.melds.clear();
            seat.kita.clear();
            seat.river.clear();
            seat.drawn = false;
            seat.open  = false;
        }
        for(int i = 0; i < m_wallSize; ++i) {
            const Tile& tile = tiles[i];
            if(m_tiles.find(tile.id) == m_tiles.end()) {
                m_tiles[tile.id] = m_factory.CreateTile(*m_scene, tile);
            }
            m_wallIndex[tile.id] = i;
            SetShadow(tile, true);
            MoveTo(*m_scene, m_tiles[tile.id], m_layout.WallPose(i, m_wallSize, m_dealer, false), 0.0f);
        }
        for(const Tile& tile : tiles) {
            SetGlow(tile, kNoGlow);
            SetDimmed(tile, false);
        }
        m_lastDiscard = Tile{};
        m_focus       = Tile{};
        m_sameType    = -1;
        for(const Tile& indicator : round.GetWall().DoraIndicators()) {
            Move(indicator, m_layout.WallPose(m_wallIndex[indicator.id], m_wallSize, m_dealer, true), 0.0f);
            SetGlow(indicator, kDoraGlow);
        }
    }

    Pose TableView::HandTilePose(int seat, int index) const {
        const SeatView& s = m_seats[seat];
        return m_layout.HandPose(seat, index, static_cast<int>(s.hand.size()), s.drawn, static_cast<int>(s.melds.size()), s.open || (m_showAll && seat != 0));
    }

    void TableView::Lift(Pose& pose, int seat) {
        // 手前の手牌はカメラを向いているので、画面の上（絵柄の上の向き）へ。ほかの席は真上へ
        const hlslpp::float3 up(0.0f, kHoverLift, 0.0f), faceUp(0.0f, 0.0f, kHoverLift);
        pose.position += seat == 0 ? Rotate(pose.rotation, faceUp) : up;
    }

    void TableView::LayoutHand(int seat, float duration, float delay) {
        SeatView& s     = m_seats[seat];
        const int count = static_cast<int>(s.hand.size());
        for(int i = 0; i < count; ++i) {
            Pose pose = HandTilePose(seat, i);
            if(i == m_hover[seat]) {
                Lift(pose, seat);
            }
            SetShadow(s.hand[i], seat != 0);    // 手前の手牌はカメラの前に浮いているので、卓に影を落とさない
            Move(s.hand[i], pose, duration, delay);
        }
    }

    void TableView::SetHover(int seat, int index) {
        if(m_hover[seat] == index) {
            return;
        }
        const int old  = m_hover[seat];
        m_hover[seat]  = index;
        const auto& hand = m_seats[seat].hand;
        for(int i : {old, index}) {
            if(i >= 0 && i < static_cast<int>(hand.size())) {
                Pose pose = HandTilePose(seat, i);
                if(i == index) {
                    Lift(pose, seat);
                }
                Move(hand[i], pose, kHoverTime);
            }
        }
    }

    void TableView::SetGlow(const Tile& tile, const hlslpp::float3& glow) {
        auto it = m_tiles.find(tile.id);
        if(it == m_tiles.end()) {
            return;
        }
        auto& registry = m_scene->GetRegistry();
        if(!registry.HasComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(it->second)) {
            registry.AddComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(it->second);
        }
        auto& block = registry.GetComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(it->second);
        if(float(hlslpp::dot(glow, glow)) > 0.0f) {
            block.emissive = glow * kFaceLight;
        } else {
            block.emissive.reset();
        }
    }

    void TableView::SetDimmed(const Tile& tile, bool dimmed) {
        auto it = m_tiles.find(tile.id);
        if(it == m_tiles.end()) {
            return;
        }
        auto& registry = m_scene->GetRegistry();
        if(!registry.HasComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(it->second)) {
            registry.AddComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(it->second);
        }
        auto& block = registry.GetComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(it->second);
        if(dimmed) {
            block.baseColor = hlslpp::float4(0.6f, 0.6f, 0.6f, 1.0f);
            block.emissive  = hlslpp::float3(0.5f, 0.5f, 0.5f);
        } else {
            block.baseColor.reset();
            block.emissive.reset();
        }
    }

    void TableView::SetLight(const Tile& tile, const hlslpp::float4& baseColor, const hlslpp::float3& emissive) {
        SetDimmed(tile, true);    // 部品が無ければ、ここで付く
        auto& block     = m_scene->GetRegistry().GetComponent<Tsukino::BuiltIn::ECS::MaterialPropertyBlockComponent>(m_tiles.at(tile.id));
        block.baseColor = baseColor;
        block.emissive  = emissive;
    }

    void TableView::FocusCall(const Tile& tile) {
        ClearFocus();
        if(m_tiles.find(tile.id) == m_tiles.end()) {
            return;
        }
        m_focus     = tile;
        m_focusTime = 0.0f;
        PaintRivers();
        for(int seat = 0; seat < m_layout.PlayerCount(); ++seat) {
            LayoutRiver(seat, kFocusTime);
        }
        Update(0.0f);
    }

    void TableView::ClearFocus() {
        if(!m_focus.IsValid()) {
            return;
        }
        SetDimmed(m_focus, false);
        m_focus = Tile{};
        PaintRivers();
        for(int seat = 0; seat < m_layout.PlayerCount(); ++seat) {
            LayoutRiver(seat, kFocusTime);
        }
    }

    void TableView::MarkSameType(int type) {
        if(m_sameType != type) {
            m_sameType = type;
            PaintRivers();
        }
    }

    void TableView::PaintRivers() {
        const auto gray = [](float value) { return hlslpp::float3(value, value, value) * kFaceLight; };
        for(int seat = 0; seat < m_layout.PlayerCount(); ++seat) {
            for(const RiverTile& r : m_seats[seat].river) {
                if(m_focus.IsValid() && r.tile == m_focus) {
                    continue;    // Update が明滅させる
                }
                if(m_sameType >= 0 && static_cast<int>(r.tile.type) == m_sameType) {
                    SetLight(r.tile, hlslpp::float4(0.36f, 0.36f, 0.36f, 1.0f), gray(kSameDim));
                } else if(m_focus.IsValid()) {
                    SetLight(r.tile, hlslpp::float4(0.6f, 0.6f, 0.6f, 1.0f), gray(kRiverDim));
                } else {
                    SetDimmed(r.tile, false);
                    if(r.tile == m_lastDiscard) {
                        SetGlow(r.tile, kLastDiscardGlow);
                    }
                }
            }
        }
    }

    void TableView::Update(float deltaTime) {
        if(!m_focus.IsValid()) {
            return;
        }
        m_focusTime += deltaTime;
        const float wave = 0.5f - 0.5f * std::cos(6.2831853f * m_focusTime / kFocusPeriod);
        SetGlow(m_focus, kFocusGlowLow + (kFocusGlowHigh - kFocusGlowLow) * wave);
    }

    void TableView::LayoutRiver(int seat, float duration, float lastArc) {
        SeatView& s        = m_seats[seat];
        const int count    = static_cast<int>(s.river.size());
        int       row      = -1;
        int       sideways = 0;
        for(int i = 0; i < count; ++i) {
            const int thisRow = i < 6 ? 0 : i < 12 ? 1 : 2;
            if(thisRow != row) {
                row      = thisRow;
                sideways = 0;
            }
            const bool side = s.river[i].riichi;
            SetShadow(s.river[i].tile, true);
            Pose pose = m_layout.RiverPose(seat, i, sideways, side);
            if(m_focus.IsValid() && s.river[i].tile == m_focus) {
                pose.position += hlslpp::float3(0.0f, kFocusLift, 0.0f);
                pose.scale *= kFocusScale;
            }
            Move(s.river[i].tile, pose, duration, 0.0f, i == count - 1 ? lastArc : 0.0f);
            sideways += side ? 1 : 0;
        }
    }

    void TableView::LayoutMelds(int seat, float duration) {
        SeatView& s      = m_seats[seat];
        const int n      = m_layout.PlayerCount();
        float     cursor = TableLayout::MeldRightEdge;

        struct Slot {
            Tile tile;
            bool sideways = false, faceDown = false, stacked = false;
        };
        for(const ViewMeld& vm : s.melds) {
            const Meld&       meld = vm.meld;
            std::vector<Slot> slots;
            if(meld.type == MeldType::Ankan) {
                for(int i = 0; i < static_cast<int>(meld.tiles.size()); ++i) {
                    slots.push_back(Slot{meld.tiles[i], false, i == 0 || i == 3, false});
                }
            } else {
                // 鳴いた相手の向きの位置に、鳴いた牌を横にして置く（上家 = 左、対面 = 中、下家 = 右）
                std::vector<Tile> others;
                for(const Tile& t : meld.tiles) {
                    if(!(t == meld.calledTile) && !(vm.added.IsValid() && t == vm.added)) {
                        others.push_back(t);
                    }
                }
                const int relative = (meld.fromSeat - seat + n) % n;
                int       sideAt   = 0;
                if(meld.type != MeldType::Chi) {
                    sideAt = relative == 1 ? static_cast<int>(others.size()) : relative == n - 1 ? 0 : 1;
                }
                for(const Tile& t : others) {
                    slots.push_back(Slot{t});
                }
                slots.insert(slots.begin() + std::min<int>(sideAt, static_cast<int>(slots.size())), Slot{meld.calledTile, true});
                if(vm.added.IsValid()) {
                    slots.push_back(Slot{vm.added, true, false, true});
                }
            }

            float width = 0.0f;
            for(const Slot& slot : slots) {
                SetShadow(slot.tile, seat != 0);
                if(!slot.stacked) {
                    width += slot.sideways ? Dim::TileHeight : Dim::TileWidth;
                }
            }
            float left      = cursor - width;
            float x         = left;
            float sideLeftX = left;
            for(const Slot& slot : slots) {
                if(slot.stacked) {
                    Move(slot.tile, m_layout.MeldTilePose(seat, sideLeftX, true, false, true), duration);
                    continue;
                }
                if(slot.sideways) {
                    sideLeftX = x;
                }
                Move(slot.tile, m_layout.MeldTilePose(seat, x, slot.sideways, slot.faceDown, false), duration);
                x += slot.sideways ? Dim::TileHeight : Dim::TileWidth;
            }
            cursor = left - kMeldGap;
        }
    }

    void TableView::RevealHand(int seat, float duration) {
        m_seats[seat].open = true;
        LayoutHand(seat, duration);
    }

    void TableView::SetShowAll(bool on) {
        m_showAll = on;
        for(int seat = 1; seat < m_layout.PlayerCount(); ++seat) {
            LayoutHand(seat, 0.3f);
        }
    }

    float TableView::Animate(const Event& e, const Round& round) {
        ClearFocus();
        if(e.seat >= 0 && e.seat < kMaxPlayers) {
            m_hover[e.seat] = -1;
        }
        switch(e.type) {
            case EventType::Deal: {
                SeatView& s = m_seats[e.seat];
                s.hand      = e.tiles;
                SortHand(s.hand);
                s.drawn = false;
                LayoutHand(e.seat, kDealTime);
                return kDealTime * 0.6f;
            }
            case EventType::Draw: {
                SeatView& s = m_seats[e.seat];
                s.hand.push_back(e.tile);
                s.drawn = true;
                LayoutHand(e.seat, kDrawTime);
                return kDrawTime;
            }
            case EventType::Discard: {
                SeatView& s = m_seats[e.seat];
                RemoveTile(s.hand, e.tile);
                SortHand(s.hand);
                s.drawn = false;
                RiverTile river;
                river.tile      = e.tile;
                river.tsumogiri = e.tsumogiri;
                river.riichi    = e.riichi;
                s.river.push_back(river);
                LayoutRiver(e.seat, kDiscardTime, 0.03f);
                if(m_lastDiscard.IsValid()) {
                    SetGlow(m_lastDiscard, kNoGlow);
                }
                m_lastDiscard = e.tile;
                SetGlow(e.tile, kLastDiscardGlow);
                LayoutHand(e.seat, kDiscardTime * 0.8f, kDiscardTime * 0.4f);
                return kDiscardTime;
            }
            case EventType::RiichiAccepted: {
                SeatView& s = m_seats[e.seat];
                if(!s.hasStick) {
                    s.riichiStick = m_factory.CreateRiichiStick(*m_scene);
                    s.hasStick    = true;
                }
                MoveTo(*m_scene, s.riichiStick, m_layout.RiichiStickPose(e.seat), 0.15f);
                return 0.2f;
            }
            case EventType::Call: {
                if(m_lastDiscard.IsValid()) {
                    SetGlow(m_lastDiscard, kNoGlow);
                    m_lastDiscard = Tile{};
                }
                SeatView& s = m_seats[e.seat];
                if(e.meld.type == MeldType::Kakan) {
                    RemoveTile(s.hand, e.tile);
                    for(ViewMeld& vm : s.melds) {
                        if(vm.meld.type == MeldType::Pon && vm.meld.BaseType() == e.meld.BaseType()) {
                            vm.meld  = e.meld;
                            vm.added = e.tile;
                        }
                    }
                } else if(e.meld.type == MeldType::Ankan) {
                    for(const Tile& t : e.meld.tiles) {
                        RemoveTile(s.hand, t);
                    }
                    s.melds.push_back(ViewMeld{e.meld, Tile{}});
                } else {
                    for(const Tile& t : e.meld.tiles) {
                        if(!(t == e.meld.calledTile)) {
                            RemoveTile(s.hand, t);
                        }
                    }
                    auto& river = m_seats[e.fromSeat].river;
                    river.erase(std::remove_if(river.begin(), river.end(), [&](const RiverTile& r) { return r.tile == e.meld.calledTile; }), river.end());
                    LayoutRiver(e.fromSeat, 0.2f);
                    s.melds.push_back(ViewMeld{e.meld, Tile{}});
                }
                SortHand(s.hand);
                s.drawn = false;
                LayoutMelds(e.seat, kCallTime);
                LayoutHand(e.seat, kCallTime * 0.8f);
                return kCallTime + 0.1f;
            }
            case EventType::Kita: {
                SeatView& s = m_seats[e.seat];
                RemoveTile(s.hand, e.tile);
                SortHand(s.hand);
                s.drawn = false;
                SetShadow(e.tile, e.seat != 0);
                Move(e.tile, m_layout.KitaPose(e.seat, static_cast<int>(s.kita.size())), kCallTime, 0.0f, 0.03f);
                s.kita.push_back(e.tile);
                LayoutHand(e.seat, kCallTime * 0.8f);
                return kCallTime;
            }
            case EventType::DoraRevealed: {
                auto it = m_wallIndex.find(e.tile.id);
                if(it != m_wallIndex.end()) {
                    Move(e.tile, m_layout.WallPose(it->second, m_wallSize, m_dealer, true), 0.3f, 0.0f, 0.02f);
                    SetGlow(e.tile, kDoraGlow);
                }
                return 0.3f;
            }
            case EventType::Win: {
                SeatView& s = m_seats[e.seat];
                if(e.fromSeat >= 0 && round.Result().wins.front().seat == e.seat) {
                    // ロン牌を河から手の横へ（ダブロンでは、打った人に近い人へ）
                    auto& river = m_seats[e.fromSeat].river;
                    river.erase(std::remove_if(river.begin(), river.end(), [&](const RiverTile& r) { return r.tile == e.tile; }), river.end());
                    RemoveTile(m_seats[e.fromSeat].kita, e.tile);    // 抜いた北へのロン
                    s.hand.push_back(e.tile);
                    s.drawn = true;
                }
                RevealHand(e.seat, 0.5f);
                SetGlow(e.tile, kWinGlow);
                return 1.2f;
            }
            case EventType::ExhaustiveDraw: {
                const RoundResult& result = round.Result();
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    if(result.tenpai[seat]) {
                        RevealHand(seat, 0.5f);
                    }
                }
                return 1.2f;
            }
            case EventType::AbortiveDraw: {
                // 九種九牌は宣言した人、四家立直は全員の手を見せる
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    const AbortReason reason = round.Result().abort;
                    if(reason == AbortReason::FourRiichi || (reason == AbortReason::NineTerminals && seat == e.seat)) {
                        RevealHand(seat, 0.5f);
                    }
                }
                return 1.0f;
            }
        }
        return 0.0f;
    }
}    // namespace Mahjong::View
