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
            case Spot::Wallpaper: return Place::Wallpaper;
            case Spot::Flooring: return Place::Flooring;
            default: return Place::Cloth;
        }
    }

    const char* SpotName(Spot spot) {
        static constexpr const char* kNames[] = {"左のかべ", "右のかべ", "左のたな", "右のたな", "左のゆか", "右のゆか", "しきもの", "卓のぬの", "かべがみ", "ゆか"};
        return kNames[static_cast<int>(spot)];
    }

    const char* SpotId(Spot spot) {
        static constexpr const char* kIds[] = {"WallLeft", "WallRight", "ShelfLeft", "ShelfRight", "FloorLeft", "FloorRight", "Rug", "Cloth", "Wallpaper", "Flooring"};
        return kIds[static_cast<int>(spot)];
    }

    const char* ThemeName(Theme theme) {
        static constexpr const char* kNames[] = {"和室", "海辺", "星空", "森", "お菓子", "図書室", ""};
        return kNames[static_cast<int>(theme)];
    }

    const char* ThemeId(Theme theme) {
        static constexpr const char* kIds[] = {"Japanese", "Sea", "Sky", "Forest", "Sweets", "Library", "None"};
        return kIds[static_cast<int>(theme)];
    }

    const std::vector<Furniture>& AllFurniture() {
        // 材料は 毛糸・木の実・リボン・ガラス玉・星のかけら・古いボタン の順。合わせて 4〜9 個
        static const std::vector<Furniture> kAll = {
            {"Wreath", "木の実のリース", Place::Wall, {0, 4, 1, 0, 0, 0}, "Haru", "木の実のリース、\nかわいいねっ", Theme::Forest},
            {"Abacus", "大きなそろばん", Place::Wall, {0, 2, 0, 0, 0, 3}, "Luka", "このそろばん、\n美しい……", Theme::Japanese},
            {"Clock", "まんまる時計", Place::Wall, {0, 0, 0, 1, 2, 2}, "", "", Theme::Library},
            {"Garland", "三角のはた", Place::Wall, {2, 0, 2, 0, 0, 0}, "", ""},

            {"Bonito", "かつおぶし箱", Place::Shelf, {0, 3, 0, 0, 2, 0}, "Minato", "かつおぶしの\nいいにおいだぜ！", Theme::Japanese},
            {"Trophy", "かけっこの杯", Place::Shelf, {0, 0, 2, 0, 4, 0}, "Minato", "この杯、\nオレにぴったりだろ！"},
            {"Honey", "はちみつのつぼ", Place::Shelf, {0, 3, 0, 1, 0, 0}, "Shion", "はちみつ、\nひとくちだけ……", Theme::Forest},
            {"TeaSet", "お茶のどうぐ", Place::Shelf, {0, 0, 1, 2, 0, 2}, "Shion", "お茶が\nおいしいですねえ", Theme::Japanese},

            {"Perch", "おしゃべりの木", Place::Floor, {0, 4, 0, 0, 1, 0}, "Haru", "この枝、\nおしゃべりに最高っ", Theme::Forest},
            {"YarnBasket", "毛糸のかご", Place::Floor, {5, 0, 1, 0, 0, 0}, "Tsumugi", "この毛糸で\n何を編もうかな"},
            {"IceMachine", "かき氷のきかい", Place::Floor, {0, 0, 0, 3, 2, 0}, "Luka", "かき氷！\n……いや、うれしくは", Theme::Sweets},
            {"Cushions", "おひるねの山", Place::Floor, {5, 0, 0, 0, 0, 2}, "Moko", "ふかふかのお山だぁ\n……むにゃ"},
            {"StarLamp", "お星さまランプ", Place::Floor, {0, 0, 0, 1, 4, 0}, "", "", Theme::Sky},
            {"Plant", "のっぽの木", Place::Floor, {0, 3, 0, 0, 0, 1}, "", "", Theme::Forest},

            {"KnitRug", "手編みのラグ", Place::Rug, {6, 0, 0, 0, 0, 1}, "Tsumugi", "手編みのラグ、\nあったかいね"},
            {"FlowerRug", "お花のラグ", Place::Rug, {3, 0, 3, 0, 0, 0}, "", "", Theme::Forest},

            {"WoolCloth", "ふかふかの布", Place::Cloth, {5, 0, 0, 0, 1, 0}, "Moko", "この布、\nもふもふだよぉ"},
            {"NightCloth", "夜空の布", Place::Cloth, {2, 0, 0, 2, 3, 0}, "", "", Theme::Sky},

            // ここから下は、あとから増えた家具
            {"Kakejiku", "掛け軸", Place::Wall, {0, 4, 1, 0, 0, 2}, "", "", Theme::Japanese},
            {"MoonWall", "三日月のかざり", Place::Wall, {0, 0, 1, 0, 6, 0}, "Kohaku", "お月さま、\n化けるのがお上手ね", Theme::Sky},
            {"StarWindow", "星の小窓", Place::Wall, {0, 0, 0, 1, 6, 0}, "", "", Theme::Sky},
            {"Donut", "大きなドーナツ", Place::Wall, {4, 0, 4, 0, 0, 0}, "", "", Theme::Sweets},
            {"BookWall", "かべの本だな", Place::Wall, {0, 4, 0, 0, 0, 4}, "", "", Theme::Library},
            {"FishWall", "およぐさかな", Place::Wall, {0, 0, 3, 3, 0, 0}, "", "", Theme::Sea},
            {"Wheel", "船のかじ", Place::Wall, {0, 6, 0, 1, 0, 1}, "", "", Theme::Sea},

            {"Bonsai", "ちいさな盆栽", Place::Shelf, {0, 7, 0, 0, 0, 1}, "Rin", "よい枝ぶりの\n盆栽じゃのう", Theme::Japanese},
            {"Planet", "わっかの星", Place::Shelf, {0, 0, 1, 1, 6, 0}, "", "", Theme::Sky},
            {"Cake", "いちごケーキ", Place::Shelf, {4, 0, 4, 0, 0, 0}, "", "", Theme::Sweets},
            {"CandyJar", "あめのびん", Place::Shelf, {2, 0, 3, 2, 0, 0}, "Ame", "アメのびんケロ！\nおそろいケロ！", Theme::Sweets},
            {"Globe", "くるくる地球儀", Place::Shelf, {0, 3, 0, 1, 0, 4}, "", "", Theme::Library},
            {"Books", "つんだ本", Place::Shelf, {4, 0, 1, 0, 0, 3}, "", "", Theme::Library},
            {"Shell", "大きな貝がら", Place::Shelf, {0, 0, 3, 2, 3, 0}, "", "", Theme::Sea},
            {"SailShip", "ほかけ船", Place::Shelf, {0, 5, 0, 2, 0, 1}, "", "", Theme::Sea},

            {"Andon", "和紙のあんどん", Place::Floor, {0, 4, 0, 0, 5, 0}, "Kohaku", "いい灯りね。\n化けたくなるわ", Theme::Japanese},
            {"Telescope", "のぞき望遠鏡", Place::Floor, {0, 0, 0, 1, 6, 2}, "", "", Theme::Sky},
            {"Mushroom", "きのこのいす", Place::Floor, {5, 4, 0, 0, 0, 0}, "Togemaru", "き、きのこの下は\n落ちつきます……", Theme::Forest},
            {"SoftCream", "ソフトクリーム", Place::Floor, {6, 0, 2, 0, 1, 0}, "", "", Theme::Sweets},
            {"ReadingLamp", "読書のランプ", Place::Floor, {0, 0, 0, 1, 5, 3}, "Togemaru", "あかるくて、\nほっとします……", Theme::Library},
            {"Lighthouse", "ちいさな灯台", Place::Floor, {0, 0, 0, 3, 6, 0}, "", "", Theme::Sea},

            {"TatamiRug", "たたみのラグ", Place::Rug, {6, 3, 0, 0, 0, 0}, "Rin", "たたみは\n落ちつくのう", Theme::Japanese},
            {"MoonRug", "お月さまラグ", Place::Rug, {5, 0, 0, 0, 4, 0}, "", "", Theme::Sky},
            {"CookieRug", "クッキーラグ", Place::Rug, {6, 2, 1, 0, 0, 0}, "", "", Theme::Sweets},
            {"PaperRug", "しおりのラグ", Place::Rug, {7, 0, 0, 0, 0, 2}, "", "", Theme::Library},
            {"WaveRug", "波のラグ", Place::Rug, {6, 0, 0, 2, 0, 0}, "Ame", "波のうえで\nはねるケロ！", Theme::Sea},

            {"LeafCloth", "木の葉の布", Place::Cloth, {5, 4, 0, 0, 0, 0}, "", "", Theme::Forest},
            {"BerryCloth", "いちごの布", Place::Cloth, {5, 0, 3, 0, 0, 0}, "", "", Theme::Sweets},
            {"CheckCloth", "チェックの布", Place::Cloth, {5, 0, 0, 0, 0, 3}, "", "", Theme::Library},
            {"SeaCloth", "海の布", Place::Cloth, {6, 0, 0, 2, 0, 0}, "", "", Theme::Sea},

            {"WashiPaper", "しょうじの壁紙", Place::Wallpaper, {4, 3, 0, 0, 0, 0}, "", "", Theme::Japanese},
            {"SeaPaper", "あわの壁紙", Place::Wallpaper, {4, 0, 0, 2, 0, 0}, "", "", Theme::Sea},
            {"SkyPaper", "星空の壁紙", Place::Wallpaper, {4, 0, 0, 0, 5, 0}, "", "", Theme::Sky},
            {"ForestPaper", "木立の壁紙", Place::Wallpaper, {4, 4, 0, 0, 0, 0}, "", "", Theme::Forest},
            {"SweetsPaper", "しましまの壁紙", Place::Wallpaper, {4, 0, 3, 0, 0, 0}, "", "", Theme::Sweets},
            {"LibraryPaper", "図書室の壁紙", Place::Wallpaper, {4, 0, 0, 0, 0, 3}, "", "", Theme::Library},

            {"TatamiFloor", "たたみの床", Place::Flooring, {4, 3, 0, 0, 0, 0}, "", "", Theme::Japanese},
            {"SandFloor", "すなはまの床", Place::Flooring, {4, 0, 0, 2, 0, 0}, "", "", Theme::Sea},
            {"NightFloor", "夜空の床", Place::Flooring, {4, 0, 0, 0, 5, 0}, "", "", Theme::Sky},
            {"GrassFloor", "草むらの床", Place::Flooring, {4, 4, 0, 0, 0, 0}, "", "", Theme::Forest},
            {"BiscuitFloor", "ビスケットの床", Place::Flooring, {4, 0, 3, 0, 0, 0}, "", "", Theme::Sweets},
            {"WoodFloor", "木の床", Place::Flooring, {4, 1, 0, 0, 0, 3}, "", "", Theme::Library},

            // 挑戦状の賞品（Game/Challenge.cpp）
            {"GoldBonito", "金のかつお像", Place::Shelf, {}, "Minato", "金のかつお！\nまぶしいぜ！", Theme::Japanese, true},
            {"HoneyFall", "はちみつの滝", Place::Floor, {}, "Shion", "はちみつの滝……\n夢のようです", Theme::Sweets, true},
            {"MusicBox", "森のオルゴール", Place::Shelf, {}, "Haru", "ハルのうたが\n聞こえるのっ！", Theme::Forest, true},
            {"Treasure", "海ぞくの宝箱", Place::Floor, {}, "", "", Theme::Sea, true},
            {"Tapestry", "みんなの編みもの", Place::Wall, {}, "Tsumugi", "このでこぼこが、\nたからものなの", Theme::Library, true},
            {"IceCastle", "氷のお城", Place::Shelf, {}, "Luka", "氷の結晶……\n計算され尽くした美", Theme::Sea, true},
            {"CloudBed", "雲のベッド", Place::Floor, {}, "Moko", "雲にのって\nねちゃおうよぉ", Theme::Sky, true},
            {"Carousel", "回る木馬", Place::Shelf, {}, "", "", Theme::Sweets, true},
            {"FoxMask", "きつねのお面", Place::Wall, {}, "Kohaku", "あら、あたしに\nそっくりじゃない", Theme::Japanese, true},
            {"Bamboo", "百年の竹", Place::Floor, {}, "Rin", "百年さきまで\n育つとよいのう", Theme::Forest, true},
            {"Rainbow", "にじの橋", Place::Wall, {}, "Ame", "池までつながる\nにじだケロ！", Theme::Sky, true},
            {"GroupPhoto", "まんなかの写真", Place::Wall, {}, "Togemaru", "ぼ、ボクが\nまんなかに……！", Theme::Library, true},
        };
        return kAll;
    }

    const Furniture* FindFurniture(const std::string& id) {
        const auto& all = AllFurniture();
        const auto  it  = std::find_if(all.begin(), all.end(), [&](const Furniture& f) { return f.id == id; });
        return it == all.end() ? nullptr : &*it;
    }
}    // namespace Mahjong::Game
