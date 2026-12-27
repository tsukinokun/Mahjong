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

TEST(TableLayout_CameraNumbersAgree) {
    CHECK(std::abs(Eye::Focal - 360.0f / std::tan(Eye::Fov * 0.5f * 3.14159265f / 180.0f)) < 0.5f);
}

TEST(TableLayout_RiversLieFlatAndReadable) {
    const TableLayout layout(4);
    const float       dy = Eye::TargetY - Eye::Y, dz = -Eye::Z;
    const float       len = std::sqrt(dy * dy + dz * dz);
    for(int seat = 0; seat < 4; ++seat) {
        for(int i = 0; i < 18; ++i) {
            const Pose pose = layout.RiverPose(seat, i, 0, false);
            // 絵柄は真上を向き、牌の底は天板に着いている
            CHECK(float(Rotate(pose.rotation, hlslpp::float3(0, 1, 0)).y) > 0.999f);
            CHECK(std::abs(float(pose.position.y) - Dim::TileThickness * 0.5f * pose.scale - Dim::TableTop) < 0.0005f);
            // 画面で見える大きさ（奥の席のいちばん奥でも、つぶれずに読める）と、手前の手牌に隠れないこと
            const float vy = float(pose.position.y) - Eye::Y, vz = float(pose.position.z) - Eye::Z;
            const float depth = (vy * dy + vz * dz) / len;
            const float px    = Eye::Focal * pose.scale / depth;
            CHECK(px * Dim::TileWidth > 24.5f);
            CHECK(px * Dim::TileHeight * -dy / len > 26.5f);
            const float bottom = 360.0f - Eye::Focal * ((vy * dz - vz * dy) / len) / depth + px * Dim::TileHeight * 0.5f * -dy / len;
            CHECK(bottom < 609.0f);
        }
    }
}
