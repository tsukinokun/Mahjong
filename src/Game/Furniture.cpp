//-------------------------------------------------------------
//! @file    Furniture.cpp
//! @brief   家具の一覧
//-------------------------------------------------------------
#include "Game/Furniture.hpp"

#include <algorithm>

namespace Mahjong::Game {
    const char* MaterialName(Material material) {
        static constexpr const char* kNames[] = {"毛糸", "木の実", "リボン", "ガラス玉", "星のかけら", "古いボタン"};
        return kNames[static_cast<int>(material)];
    }

    const char* MaterialId(Material material) {
        static constexpr const char* kIds[] = {"Yarn", "Nut", "Ribbon", "Glass", "Star", "Button"};
        return kIds[static_cast<int>(material)];
    }

    Place PlaceOf(Spot spot) {
        switch(spot) {
            case Spot::WallLeft:
            case Spot::WallRight: return Place::Wall;
            case Spot::ShelfLeft:
            case Spot::ShelfRight: return Place::Shelf;
            case Spot::FloorLeft:
            case Spot::FloorRight: return Place::Floor;
            case Spot::Rug: return Place::Rug;
            default: return Place::Cloth;
        }
    }

    const char* SpotName(Spot spot) {
        static constexpr const char* kNames[] = {"左のかべ", "右のかべ", "左のたな", "右のたな", "左のゆか", "右のゆか", "しきもの", "卓のぬの"};
        return kNames[static_cast<int>(spot)];
    }

    const char* SpotId(Spot spot) {
        static constexpr const char* kIds[] = {"WallLeft", "WallRight", "ShelfLeft", "ShelfRight", "FloorLeft", "FloorRight", "Rug", "Cloth"};
        return kIds[static_cast<int>(spot)];
    }

    const std::vector<Furniture>& AllFurniture() {
        // 材料は 毛糸・木の実・リボン・ガラス玉・星のかけら・古いボタン の順。合わせて 4〜7 個
        static const std::vector<Furniture> kAll = {
            {"Wreath", "木の実のリース", Place::Wall, {0, 4, 1, 0, 0, 0}, "Haru", "木の実のリース、\nかわいいねっ"},
            {"Abacus", "大きなそろばん", Place::Wall, {0, 2, 0, 0, 0, 3}, "Luka", "このそろばん、\n美しい……"},
            {"Clock", "まんまる時計", Place::Wall, {0, 0, 0, 1, 2, 2}, "", ""},
            {"Garland", "三角のはた", Place::Wall, {2, 0, 2, 0, 0, 0}, "", ""},

            {"Bonito", "かつおぶし箱", Place::Shelf, {0, 3, 0, 0, 2, 0}, "Minato", "かつおぶしの\nいいにおいだぜ！"},
            {"Trophy", "かけっこの杯", Place::Shelf, {0, 0, 2, 0, 4, 0}, "Minato", "この杯、\nオレにぴったりだろ！"},
            {"Honey", "はちみつのつぼ", Place::Shelf, {0, 3, 0, 1, 0, 0}, "Shion", "はちみつ、\nひとくちだけ……"},
            {"TeaSet", "お茶のどうぐ", Place::Shelf, {0, 0, 1, 2, 0, 2}, "Shion", "お茶が\nおいしいですねえ"},

            {"Perch", "おしゃべりの木", Place::Floor, {0, 4, 0, 0, 1, 0}, "Haru", "この枝、\nおしゃべりに最高っ"},
            {"YarnBasket", "毛糸のかご", Place::Floor, {5, 0, 1, 0, 0, 0}, "Tsumugi", "この毛糸で\n何を編もうかな"},
            {"IceMachine", "かき氷のきかい", Place::Floor, {0, 0, 0, 3, 2, 0}, "Luka", "かき氷！\n……いや、うれしくは"},
            {"Cushions", "おひるねの山", Place::Floor, {5, 0, 0, 0, 0, 2}, "Moko", "ふかふかのお山だぁ\n……むにゃ"},
            {"StarLamp", "お星さまランプ", Place::Floor, {0, 0, 0, 1, 4, 0}, "", ""},
            {"Plant", "のっぽの木", Place::Floor, {0, 3, 0, 0, 0, 1}, "", ""},

            {"KnitRug", "手編みのラグ", Place::Rug, {6, 0, 0, 0, 0, 1}, "Tsumugi", "手編みのラグ、\nあったかいね"},
            {"FlowerRug", "お花のラグ", Place::Rug, {3, 0, 3, 0, 0, 0}, "", ""},

            {"WoolCloth", "ふかふかの布", Place::Cloth, {5, 0, 0, 0, 1, 0}, "Moko", "この布、\nもふもふだよぉ"},
            {"NightCloth", "夜空の布", Place::Cloth, {2, 0, 0, 2, 3, 0}, "", ""},
        };
        return kAll;
    }

    const Furniture* FindFurniture(const std::string& id) {
        const auto& all = AllFurniture();
        const auto  it  = std::find_if(all.begin(), all.end(), [&](const Furniture& f) { return f.id == id; });
        return it == all.end() ? nullptr : &*it;
    }
}    // namespace Mahjong::Game
