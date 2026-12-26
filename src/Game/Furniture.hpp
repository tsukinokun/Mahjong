//-------------------------------------------------------------
//! @file    Furniture.hpp
//! @brief   「もふもふ荘」に飾る家具の一覧と、作るための材料
//!
//! 形（3D）は View/FurnitureView が id で作り分ける。エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include <array>
#include <string>
#include <vector>

namespace Mahjong::Game {
    //! 対局で集める材料（和了った役で決まる）
    enum class Material { Yarn, Nut, Ribbon, Glass, Star, Button, Count };
    inline constexpr int kMaterialCount = static_cast<int>(Material::Count);
    using Materials = std::array<int, kMaterialCount>;

    const char* MaterialName(Material material);
    //! 画像と保存に使う英字（Mat_<id>.png）
    const char* MaterialId(Material material);

    //! 家具の種類。同じ種類の場所にだけ置ける
    enum class Place { Wall, Shelf, Floor, Rug, Cloth };

    //! 部屋の8か所
    enum class Spot { WallLeft, WallRight, ShelfLeft, ShelfRight, FloorLeft, FloorRight, Rug, Cloth, Count };
    inline constexpr int kSpotCount = static_cast<int>(Spot::Count);

    Place       PlaceOf(Spot spot);
    const char* SpotName(Spot spot);
    const char* SpotId(Spot spot);

    struct Furniture {
        std::string id;
        std::string name;       // 9文字まで
        Place       place = Place::Shelf;
        Materials   cost{};     // Material の順
        std::string likedBy;    // これが大好きな子の id（だれでも喜ぶものは空）
        std::string praise;     // その子が部屋で言うひとこと（likedBy が空なら空）
    };

    const std::vector<Furniture>& AllFurniture();
    //! 無ければ nullptr
    const Furniture* FindFurniture(const std::string& id);
}    // namespace Mahjong::Game
