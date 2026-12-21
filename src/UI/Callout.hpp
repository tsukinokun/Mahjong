//-------------------------------------------------------------
//! @file    Callout.hpp
//! @brief   席の前に出る掛け声（ポン・チー・カン・リーチ・ロン・ツモ）
//!
//! 席の色の吹き出しがぽよんと出て、少しして縮んで消える。
//! リーチは星、和了はきらきらが飛び散る。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Action.hpp"
#include "UI/Widgets.hpp"

#include <array>
#include <string>

namespace Mahjong::UI {
    enum class CalloutKind { Call, Riichi, Win };

    class Callout {
    public:
        void Initialize(Tsukino::ECS::Scene& scene, int playerCount);
        //! seat の前に text を弾むように出し、少しして消す
        void Show(int seat, const std::string& text, CalloutKind kind);

    private:
        struct Slot {
            Soft                 bubble;
            Tsukino::ECS::Entity text{entt::null};
            Soft                 star;
            SparkleBurst         burst;
        };

        Tsukino::ECS::Scene*         m_scene = nullptr;
        std::array<Slot, kMaxPlayers> m_slots{};
        int                          m_playerCount = 0;
    };
}    // namespace Mahjong::UI
