//-------------------------------------------------------------
//! @file    Hud.hpp
//! @brief   対局中の表示
//!
//! - 卓の中央: 局名と残り枚数（丸いゲージ）の「おだんご」
//! - 左上: 本場・供託と、ドラ表示牌（牌の絵）
//! - 各席: 名札（風・名前・点数・リーチの星）。手番の人の名札は弾み、きらきらが付く
//! 点数は数え上げ、変わったときは増減の数字が浮かぶ。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Match.hpp"
#include "UI/Widgets.hpp"

#include <array>
#include <string>
#include <vector>

namespace Mahjong::UI {
    class Hud {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount);
        void SetNames(const std::vector<std::string>& names);
        //! 手前の席の子の顔（卓では体が見えないので、名札の横に出す）
        void SetOwnFace(const std::string& characterId);
        enum class Face { Normal, Happy, Sad };
        //! seconds の間その表情にして、終わったらふだんの顔に戻す
        void ShowOwnFace(Face face, float seconds);
        //! activeSeat = 今動いている席（-1 なら無し）
        void Refresh(const Match& match, const Round& round, int activeSeat);
        //! 次の Refresh では、数字の数え上げなどの動きを付けない（場面を飛んだとき）
        void SkipMotion() { m_first = true; }
        //! 毎フレーム呼ぶ（数字の数え上げ）
        void Update(float deltaTime);

    private:
        static constexpr int kMaxDora = 5;

        struct SeatTag {
            Soft                 tag;
            Soft                 wind;
            Tsukino::ECS::Entity windText{entt::null};
            Tsukino::ECS::Entity nameText{entt::null};
            Tsukino::ECS::Entity scoreText{entt::null};
            Soft                 star;           // リーチ
            Soft                 wareme;         // 割れ目
            Tsukino::ECS::Entity turnMark{entt::null};    // 手番のきらきら（node）
            Tsukino::ECS::Entity delta{entt::null};       // 増減の数字
            CountUp              score;
            bool                 riichi = false;
            bool                 active = false;
            int                  lastScore = 0;
            int                  windIndex = -1;
        };

        void SetActive(int seat, bool active);
        void SwitchFace(Face face);

        Tsukino::ECS::Entity m_face{entt::null};         // 顔3枚の親（動かす）
        Tsukino::ECS::Entity m_faces[3]{entt::null, entt::null, entt::null};
        float                m_faceLeft = 0.0f;

        Tsukino::ECS::Scene* m_scene       = nullptr;
        int                  m_playerCount = 4;
        bool                 m_first       = true;

        // 中央
        Soft                 m_center;
        Tsukino::ECS::Entity m_gauge{entt::null};
        Tsukino::ECS::Entity m_roundText{entt::null};
        Tsukino::ECS::Entity m_wallText{entt::null};
        int                  m_wall      = -1;
        std::string          m_roundName;

        // 左上
        Soft                              m_info;
        Tsukino::ECS::Entity              m_honbaText{entt::null};
        Tsukino::ECS::Entity              m_depositText{entt::null};
        std::array<TileChip, kMaxDora>    m_dora{};
        int                               m_doraShown = 0;
        std::uint8_t                      m_doraFirstId = 0xFF;

        std::array<SeatTag, kMaxPlayers> m_seats;
    };
}    // namespace Mahjong::UI
