//-------------------------------------------------------------
//! @file    Hand.cpp
//! @brief   手牌の実装
//-------------------------------------------------------------
#include "Mahjong/Hand.hpp"

#include <algorithm>

namespace Mahjong {
    bool Hand::IsClosed() const {
        return std::all_of(melds.begin(), melds.end(), [](const Meld& m) { return !m.IsOpen(); });
    }

    void Hand::Sort() {
        std::sort(concealed.begin(), concealed.end(), [](const Tile& a, const Tile& b) {
            if(a.type != b.type) {
                return a.type < b.type;
            }
            if(a.red != b.red) {
                return a.red;
            }
            return a.id < b.id;
        });
    }

    bool Hand::Remove(const Tile& tile) {
        auto it = std::find(concealed.begin(), concealed.end(), tile);
        if(it == concealed.end()) {
            return false;
        }
        concealed.erase(it);
        return true;
    }

    Tile Hand::FindType(TileType type, bool preferRed) const {
        Tile found;
        for(const Tile& tile : concealed) {
            if(tile.type != type) {
                continue;
            }
            if(!found.IsValid() || tile.red == preferRed) {
                found = tile;
                if(tile.red == preferRed) {
                    break;
                }
            }
        }
        return found;
    }

    std::vector<Tile> Hand::AllTiles() const {
        std::vector<Tile> tiles = concealed;
        for(const Meld& meld : melds) {
            tiles.insert(tiles.end(), meld.tiles.begin(), meld.tiles.end());
        }
        return tiles;
    }
}    // namespace Mahjong
