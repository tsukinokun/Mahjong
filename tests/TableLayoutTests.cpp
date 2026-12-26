//-------------------------------------------------------------
//! @file    TableLayoutTests.cpp
//! @brief   卓の上の牌が重ならないことのテスト
//-------------------------------------------------------------
#include "View/TableLayout.hpp"

#include <Tsukino/Core/Testing/UnitTest.hpp>

#include <cmath>
#include <vector>

using namespace Mahjong::View;

namespace {
    //! 真上から見た牌の四角（どの席の牌も 90 度単位でしか回らない）
    struct Box {
        float minX, maxX, minZ, maxZ;
    };

    Box ToBox(const Pose& pose) {
        const hlslpp::float3 half = hlslpp::float3(Dim::TileWidth, Dim::TileThickness, Dim::TileHeight) * (0.5f * pose.scale);
        float                x = 0.0f, z = 0.0f;
        for(const hlslpp::float3& axis : {hlslpp::float3(half.x, 0, 0), hlslpp::float3(0, half.y, 0), hlslpp::float3(0, 0, half.z)}) {
            const hlslpp::float3 v = Rotate(pose.rotation, axis);
            x += std::abs(float(v.x));
            z += std::abs(float(v.z));
        }
        const float px = float(pose.position.x), pz = float(pose.position.z);
        return Box{px - x, px + x, pz - z, pz + z};
    }

    bool Overlaps(const Box& a, const Box& b) {
        constexpr float kEps = 0.0002f;
        return a.minX + kEps < b.maxX && b.minX + kEps < a.maxX && a.minZ + kEps < b.maxZ && b.minZ + kEps < a.maxZ;
    }

    bool AnyOverlap(const std::vector<Box>& a, const std::vector<Box>& b) {
        for(const Box& x : a) {
            for(const Box& y : b) {
                if(Overlaps(x, y)) {
                    return true;
                }
            }
        }
        return false;
    }

    //! count 枚の河。riichi 枚目を横向きにする（-1 で無し）
    std::vector<Box> River(const TableLayout& layout, int seat, int count, int riichi) {
        std::vector<Box> boxes;
        for(int i = 0; i < count; ++i) {
            const auto row = [](int n) { return n < 6 ? 0 : n < 12 ? 1 : 2; };
            boxes.push_back(ToBox(layout.RiverPose(seat, i, riichi >= 0 && riichi < i && row(riichi) == row(i) ? 1 : 0, i == riichi)));
        }
        return boxes;
    }

    std::vector<Box> Walls(const TableLayout& layout) {
        std::vector<Box> boxes;
        for(int i = 0; i < 136; i += 2) {
            boxes.push_back(ToBox(layout.WallPose(i, 136, 0, false)));
        }
        return boxes;
    }

    std::vector<Box> Hand(const TableLayout& layout, int seat, bool open) {
        std::vector<Box> boxes;
        for(int i = 0; i < 14; ++i) {
            boxes.push_back(ToBox(layout.HandPose(seat, i, 14, true, 0, open)));
        }
        return boxes;
    }
}    // namespace

TEST(TableLayout_RiversDoNotOverlap) {
    const TableLayout layout(4);
    // 流局までに1人が捨てる枚数は多くても 21 枚ほど
    for(int riichi = -1; riichi < 21; ++riichi) {
        std::vector<Box> rivers[4];
        for(int seat = 0; seat < 4; ++seat) {
            rivers[seat] = River(layout, seat, 21, riichi);
            for(std::size_t i = 0; i < rivers[seat].size(); ++i) {
                for(std::size_t j = i + 1; j < rivers[seat].size(); ++j) {
                    CHECK(!Overlaps(rivers[seat][i], rivers[seat][j]));
                }
            }
        }
        for(int seat = 0; seat < 4; ++seat) {
            CHECK(!AnyOverlap(rivers[seat], rivers[(seat + 1) % 4]));
            CHECK(!AnyOverlap(rivers[seat], Walls(layout)));
        }
    }
}

TEST(TableLayout_WallsFitInsideTheHands) {
    const TableLayout      layout(4);
    const std::vector<Box> walls = Walls(layout);
    for(std::size_t i = 0; i < walls.size(); ++i) {
        for(std::size_t j = i + 1; j < walls.size(); ++j) {
            CHECK(!Overlaps(walls[i], walls[j]));
        }
    }
    for(int seat = 1; seat < 4; ++seat) {    // 席0 の手牌は卓に置かない
        CHECK(!AnyOverlap(walls, Hand(layout, seat, false)));
        CHECK(!AnyOverlap(walls, Hand(layout, seat, true)));
        // 副露（4つ鳴いて横に長く伸びても。加槓の重ねた牌も含む）
        std::vector<Box> melds;
        for(float x = TableLayout::MeldRightEdge - 0.38f; x < TableLayout::MeldRightEdge - Dim::TileHeight; x += Dim::TileHeight) {
            melds.push_back(ToBox(layout.MeldTilePose(seat, x, true, false, false)));
            melds.push_back(ToBox(layout.MeldTilePose(seat, x, true, false, true)));
        }
        CHECK(!AnyOverlap(walls, melds));
    }
}
