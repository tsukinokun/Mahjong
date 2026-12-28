//-------------------------------------------------------------
//! @file    TableView.hpp
//! @brief   卓の上の牌の表示
//!
//! ルール層の Event を受けて牌の実体を動かす。手牌・河・副露の並びは Event から自分で組み立てる
//! （Round の状態は演出より先に進んでいることがあるので、それを直接は見ない）。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Round.hpp"
#include "View/TableLayout.hpp"
#include "View/TileFactory.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>

#include <array>
#include <unordered_map>
#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    class TableView {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount);

        //! 局の始め。全ての牌を山に積み直す
        void BeginRound(const Round& round);
        //! 出来事を演出し、次へ進むまで待つ秒数を返す
        float Animate(const Event& e, const Round& round);
        //! 手牌を倒して見せる（和了・聴牌）
        void RevealHand(int seat, float duration);
        //! 手前のほかの席の手牌も、倒して見せておく（牌譜の再生）
        void SetShowAll(bool on);

        const TableLayout& Layout() const { return m_layout; }
        //! 牌の実体（牌のクリック判定などに使う）
        Tsukino::ECS::Entity TileEntity(const Tile& tile) const;
        //! 席の手牌の並び（表示している順）
        const std::vector<Tile>& HandTiles(int seat) const { return m_seats[seat].hand; }
        //! 席の河（表示している順。鳴かれた牌は入らない）
        const std::vector<RiverTile>& River(int seat) const { return m_seats[seat].river; }
        //! いちばん新しい捨て牌（鳴かれたら無効な牌）
        const Tile& LastDiscard() const { return m_lastDiscard; }
        //! 手牌の index 枚目の置き場所（浮かせる前）
        Pose HandTilePose(int seat, int index) const;
        //! カーソルの下の手牌を少し持ち上げる（-1 で無し）
        void SetHover(int seat, int index);
        //! 牌を暗くする（選べない牌の表示）
        void SetDimmed(const Tile& tile, bool dimmed);
        //! 牌をほのかに光らせる（ドラ表示・最後の打牌・和了牌）。glow が 0 なら消す
        void SetGlow(const Tile& tile, const hlslpp::float3& glow);

    private:
        struct ViewMeld {
            Meld meld;
            Tile added;    // 加槓で足した牌
        };
        struct SeatView {
            std::vector<Tile>      hand;
            bool                   drawn = false;
            bool                   open  = false;
            std::vector<ViewMeld>  melds;
            std::vector<Tile>      kita;    // 抜いた北
            std::vector<RiverTile> river;
            Tsukino::ECS::Entity   riichiStick{};
            bool                   hasStick = false;
        };

        //! 牌が影を落とすかを変える
        void SetShadow(const Tile& tile, bool cast);
        //! 選んでいる手牌を少し持ち上げる
        static void Lift(Pose& pose, int seat);
        void LayoutHand(int seat, float duration, float delay = 0.0f);
        void LayoutRiver(int seat, float duration, float lastArc = 0.0f);
        void LayoutMelds(int seat, float duration);
        void Move(const Tile& tile, const Pose& pose, float duration, float delay = 0.0f, float arc = 0.0f);

        Tsukino::ECS::Scene* m_scene = nullptr;
        TableLayout          m_layout{4};
        TileFactory          m_factory;
        std::unordered_map<std::uint8_t, Tsukino::ECS::Entity> m_tiles;
        std::unordered_map<std::uint8_t, int>                  m_wallIndex;    // 牌の id → 山の位置
        int                                                    m_wallSize = 0;
        int                                                    m_dealer   = 0;
        std::array<SeatView, kMaxPlayers>                      m_seats;
        std::array<int, kMaxPlayers>                           m_hover{-1, -1, -1, -1};
        bool                                                   m_showAll = false;
        Tile                                                   m_lastDiscard{};
    };
}    // namespace Mahjong::View
