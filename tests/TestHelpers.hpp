//-------------------------------------------------------------
//! @file    TestHelpers.hpp
//! @brief   テスト共通の補助（山の積み込みなど）
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Round.hpp"

#include <algorithm>
#include <array>
#include <string>
#include <vector>

namespace TestHelpers {
    using namespace Mahjong;

    //! 指定した配牌（席0 = 親から）とツモ順になる山を作る。空文字の席は残りの牌で埋める
    //! players が 3 なら三人打ちの牌だけを使う。kan は、カンや北抜きの後に引く牌（引く順に4枚まで）
    inline std::vector<Tile> StackWall(const std::array<std::string, 4>& hands, const std::string& draws, int players = 4, const std::string& kan = "") {
        std::vector<Tile> pool;
        for(int type = 0; type < kTileTypeCount; ++type) {
            if(players == 3 && type >= MakeType(Suit::Man, 2) && type <= MakeType(Suit::Man, 8)) {
                continue;
            }
            for(int copy = 0; copy < kCopiesPerType; ++copy) {
                pool.push_back(MakeTile(static_cast<std::uint8_t>(type * 4 + copy), IsFive(static_cast<TileType>(type)) && copy == 0));
            }
        }
        auto take = [&](const Tile& want) {
            auto it = std::find_if(pool.begin(), pool.end(), [&](const Tile& t) { return t.type == want.type && t.red == want.red; });
            const Tile tile = *it;
            pool.erase(it);
            return tile;
        };
        std::array<std::vector<Tile>, 4> dealt;
        for(int s = 0; s < players; ++s) {
            for(const Tile& t : ParseTiles(hands[s])) {
                dealt[s].push_back(take(t));
            }
        }
        std::vector<Tile> drawTiles;
        for(const Tile& t : ParseTiles(draws)) {
            drawTiles.push_back(take(t));
        }
        std::vector<Tile> kanTiles;
        for(const Tile& t : ParseTiles(kan)) {
            kanTiles.push_back(take(t));
        }
        for(int s = 0; s < players; ++s) {
            while(dealt[s].size() < 13) {
                dealt[s].push_back(pool.front());
                pool.erase(pool.begin());
            }
        }
        std::vector<Tile> wall;
        for(int r = 0; r < 3; ++r) {
            for(int s = 0; s < players; ++s) {
                wall.insert(wall.end(), dealt[s].begin() + r * 4, dealt[s].begin() + r * 4 + 4);
            }
        }
        for(int s = 0; s < players; ++s) {
            wall.push_back(dealt[s][12]);
        }
        wall.insert(wall.end(), drawTiles.begin(), drawTiles.end());
        wall.insert(wall.end(), pool.begin(), pool.end());
        // 指定した嶺上牌を、残りの牌と入れ替えて王牌の先頭へ置く
        wall.insert(wall.end() - (Wall::kDeadWallSize - static_cast<int>(kanTiles.size())), kanTiles.begin(), kanTiles.end());
        return wall;
    }

    inline RoundSetup MakeSetup(std::vector<Tile> tiles) {
        RoundSetup setup;
        setup.scores.fill(25000);
        setup.presetTiles = std::move(tiles);
        return setup;
    }

    inline const Action* FindAction(const std::vector<Action>& actions, ActionType type) {
        auto it = std::find_if(actions.begin(), actions.end(), [type](const Action& a) { return a.type == type; });
        return it == actions.end() ? nullptr : &*it;
    }

    //! 返事待ちの全員に見送りさせる
    inline void PassAll(Round& round) {
        for(int seat : round.PendingSeats()) {
            if(round.CurrentSeat() != seat) {
                const auto legal = round.LegalActions(seat);
                if(const Action* pass = FindAction(legal, ActionType::Pass)) {
                    round.Submit(*pass);
                }
            }
        }
    }

    // 席1: 白の暗刻で 1s 単騎 / 席2: 發の暗刻で 1s・9m のシャンポン
    inline const std::array<std::string, 4> kTwoWaiting = {"2468m2468p2468s7z", "123m456p789s555z1s", "234m567p11s666z99m", ""};
}    // namespace TestHelpers
