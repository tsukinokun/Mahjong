//-------------------------------------------------------------
//! @file    Tile.cpp
//! @brief   牌の補助関数
//-------------------------------------------------------------
#include "Mahjong/Tile.hpp"

namespace Mahjong {
    TileType DoraFromIndicator(TileType indicator, int playerCount) {
        if(IsSuited(indicator)) {
            const Suit suit   = SuitOf(indicator);
            const int  number = NumberOf(indicator);
            if(playerCount == 3 && suit == Suit::Man) {
                // 三人打ちは萬子が 1 と 9 だけ
                return MakeType(Suit::Man, number == 1 ? 9 : 1);
            }
            return MakeType(suit, number == 9 ? 1 : number + 1);
        }
        if(IsWind(indicator)) {
            return static_cast<TileType>(Types::East + (indicator - Types::East + 1) % 4);
        }
        return static_cast<TileType>(Types::White + (indicator - Types::White + 1) % 3);
    }

    TileCounts CountTypes(const std::vector<Tile>& tiles) {
        TileCounts counts{};
        for(const Tile& tile : tiles) {
            ++counts[tile.type];
        }
        return counts;
    }

    std::string ToNotation(TileType type) {
        static constexpr char kSuitChar[] = {'m', 'p', 's', 'z'};
        std::string           text;
        text += static_cast<char>('0' + NumberOf(type));
        text += kSuitChar[static_cast<int>(SuitOf(type))];
        return text;
    }

    std::string ToNotation(const Tile& tile) {
        std::string text = ToNotation(tile.type);
        if(tile.red) {
            text[0] = '0';
        }
        return text;
    }

    std::string ToNotation(const std::vector<Tile>& tiles) {
        std::string text;
        for(const Tile& tile : tiles) {
            text += ToNotation(tile);
        }
        return text;
    }

    std::string ToJapanese(TileType type) {
        static constexpr const char* kNumbers[] = {"一", "二", "三", "四", "五", "六", "七", "八", "九"};
        static constexpr const char* kHonors[]  = {"東", "南", "西", "北", "白", "發", "中"};
        switch(SuitOf(type)) {
            case Suit::Man: return std::string(kNumbers[NumberOf(type) - 1]) + "萬";
            case Suit::Pin: return std::string(kNumbers[NumberOf(type) - 1]) + "筒";
            case Suit::Sou: return std::string(kNumbers[NumberOf(type) - 1]) + "索";
            default: return kHonors[NumberOf(type) - 1];
        }
    }

    std::vector<Tile> ParseTiles(std::string_view text) {
        std::vector<Tile> tiles;
        std::array<int, kTileTypeCount> used{};    // 種類ごとに使った「何枚目」の数
        std::string                     pending;    // スートの文字を待っている数字
        for(char ch : text) {
            if(ch >= '0' && ch <= '9') {
                pending += ch;
                continue;
            }
            Suit suit;
            switch(ch) {
                case 'm': suit = Suit::Man; break;
                case 'p': suit = Suit::Pin; break;
                case 's': suit = Suit::Sou; break;
                case 'z': suit = Suit::Honor; break;
                default: pending.clear(); continue;
            }
            for(char digit : pending) {
                const bool     red  = digit == '0';
                const TileType type = MakeType(suit, red ? 5 : digit - '0');
                // 赤は「何枚目」0、それ以外は 1,2,3,0 の順に振る
                int copy = 0;
                if(!red) {
                    copy = (used[type] % kCopiesPerType + 1) % kCopiesPerType;
                    ++used[type];
                }
                tiles.push_back(MakeTile(static_cast<std::uint8_t>(type * kCopiesPerType + copy), red));
            }
            pending.clear();
        }
        return tiles;
    }

    TileCounts ParseCounts(std::string_view text) { return CountTypes(ParseTiles(text)); }
}    // namespace Mahjong
