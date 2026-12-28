//-------------------------------------------------------------
//! @file    Widgets.hpp
//! @brief   いくつかの画面で使う部品（牌の絵・数え上げる数字・飛び散るきらきら）
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Tile.hpp"
#include "UI/UiKit.hpp"

#include <string>
#include <vector>

namespace Mahjong::UI {
    //-------------------------------------------------------------
    //! 牌の絵（牌のアトラスから1枚切り出し、白い小さな板に乗せる）
    //-------------------------------------------------------------
    struct TileChip {
        Soft                 soft;
        Tsukino::ECS::Entity face{entt::null};
    };

    //! height は牌の高さ（幅は牌の縦横比から決める）。sideways なら横向き
    TileChip MakeTileChip(Tsukino::ECS::Scene& scene, const Tile& tile, const hlslpp::float2& center, float height,
                          Tsukino::ECS::Entity parent = entt::null, int sortOrder = 14, bool sideways = false);
    void     SetTileChip(Tsukino::ECS::Scene& scene, const TileChip& chip, const Tile& tile);
    //! 縦向き・横向きを切り替える（height は作ったときの牌の高さ）
    void SetTileChipSideways(Tsukino::ECS::Scene& scene, const TileChip& chip, float height, bool sideways);
    //! 牌の幅（高さから）
    float TileChipWidth(float height);

    //-------------------------------------------------------------
    //! 数え上げる数字（目標の値へ少しずつ近づく）
    //-------------------------------------------------------------
    class CountUp {
    public:
        void Bind(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity text, std::string prefix = "", std::string suffix = "");
        //! 目標の値。instant なら数え上げずにすぐ変える
        void Set(int target, bool instant = false);
        //! 毎フレーム呼ぶ。数え終わったフレームに true
        bool Update(float deltaTime);
        int  Target() const { return m_target; }
        bool Counting() const { return m_shown != static_cast<float>(m_target); }

    private:
        void Write();

        Tsukino::ECS::Scene* m_scene = nullptr;
        Tsukino::ECS::Entity m_text{entt::null};
        std::string          m_prefix;
        std::string          m_suffix;
        float                m_shown  = 0.0f;
        float                m_speed  = 0.0f;    // 1秒あたりに進む量
        int                  m_target = 0;
        int                  m_written = -1;
    };

    //-------------------------------------------------------------
    //! 飛び散るきらきら（和了・リーチ・1位の祝いなど）
    //-------------------------------------------------------------
    class SparkleBurst {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, Tsukino::ECS::Entity parent, int count, int sortOrder);
        //! 親の中心から飛び散らせる
        void Play(float radius, float delay = 0.0f);

    private:
        Tsukino::ECS::Scene*              m_scene = nullptr;
        std::vector<Tsukino::ECS::Entity> m_pieces;
        unsigned                          m_round = 0;
    };

    //! 2点を結ぶまっすぐな線（グラフなど。親の中心からの位置）
    Tsukino::ECS::Entity MakeLine(Tsukino::ECS::Scene& scene, const hlslpp::float2& from, const hlslpp::float2& to, float width, const hlslpp::float4& color,
                                  Tsukino::ECS::Entity parent, int sortOrder);

    //! 符号付きの数（+8000 / -1000）
    std::string Signed(int value);
}    // namespace Mahjong::UI
