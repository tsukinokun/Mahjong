//-------------------------------------------------------------
//! @file    FurnitureView.hpp
//! @brief   家具の形（球と箱を組んで作る）
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Yaku.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    //! root の子として家具を組み、作ったものを返す（id は Game::AllFurniture の id。知らない id なら空）
    //! 原点は、壁のものは壁の面の真ん中、棚・床のものは底、敷物と卓の布は上の面の真ん中、
    //! 壁紙は壁の面の y=0、床は部屋の真ん中。手前は -Z
    std::vector<Tsukino::ECS::Entity> BuildFurniture(Tsukino::ECS::Scene& scene, const std::string& id, Tsukino::ECS::Entity root);
    //! 壁紙・床の地の色（0xRRGGBB）。知らない id なら fallback
    std::uint32_t RoomColor(const std::string& id, std::uint32_t fallback);
    //! 役満の記念品（底が原点。幅 0.06、高さ 0.09 まで）
    void BuildKeepsake(Tsukino::ECS::Scene& scene, Yaku yakuman, Tsukino::ECS::Entity root);
}    // namespace Mahjong::View
