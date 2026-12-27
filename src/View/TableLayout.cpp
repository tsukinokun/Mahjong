//-------------------------------------------------------------
//! @file    TableLayout.cpp
//! @brief   卓の上の置き場所の計算
//-------------------------------------------------------------
#include "View/TableLayout.hpp"

#include <cmath>

namespace Mahjong::View {
    namespace {
        constexpr float kPi = 3.14159265358979f;

        constexpr float kHandZ      = -0.40f;
        constexpr float kHandStartX = -0.19f;
        constexpr float kDrawnGap   = 0.01f;
        // 河の1行目の奥の端。横向きの牌が1枚入った行が、隣の席の河に当たらない所
        constexpr float kRiverZ     = -(3.0f * Dim::TileWidth + Dim::TileHeight - Dim::TileWidth) * TableLayout::RiverScale - 0.001f;
        // 山の列の真ん中。河の3行目のすぐ外（相手の手牌との間に収まる）
        constexpr float kWallZ      = kRiverZ - 3.0f * Dim::TileHeight * TableLayout::RiverScale - Dim::TileHeight * 0.5f - 0.004f;
        constexpr float kRiverTile  = TableLayout::RiverScale * 0.96f;    // 河の牌そのものの大きさ。並べる間隔より少し小さくして、隣との境目を見せる
        constexpr float kMeldZ      = -0.4295f;
        constexpr float kMeldShift  = 0.24f;      // 相手の副露を手牌のほうへ寄せる幅（卓の角だと、名札や自家の手牌の陰に入って見えない）

        // 自家の手牌と副露（画面の px。1280x720）
        constexpr float kNearHandLeft   = 170.0f;
        constexpr float kNearHandTile   = 63.0f;      // 牌の幅
        constexpr float kNearHandStep   = 66.0f;      // 牌の間隔（すき間で1枚ずつ見分けやすくする）
        constexpr float kNearMeldRight  = 1244.0f;
        constexpr float kNearMeldTile   = 46.0f;
        constexpr float kNearKitaLeft   = 10.0f;
        constexpr float kNearKitaTile   = 38.0f;
        constexpr float kNearBottom     = 708.0f;     // 牌の下の端
        constexpr float kFocal          = Eye::Focal;

        hlslpp::quaternion FacingRotation(TileFacing facing) {
            switch(facing) {
                case TileFacing::FaceDown: return hlslpp::quaternion::rotation_z(kPi);
                case TileFacing::Standing: return hlslpp::quaternion::rotation_x(-kPi * 0.5f);
                case TileFacing::Sideways: return hlslpp::quaternion::rotation_y(kPi * 0.5f);
                default: return hlslpp::quaternion(0, 0, 0, 1);
            }
        }

        float FacingHeight(TileFacing facing) {
            return facing == TileFacing::Standing ? Dim::TileHeight * 0.5f : Dim::TileThickness * 0.5f;
        }
    }    // namespace

    // hlslpp の quaternion と float3 の掛け算は向きの約束が読み取りにくいので、成分から直接計算する
    // （ハミルトン積。描画は rotation_x などを標準の向きで回すことを画面で確かめてある）
    hlslpp::quaternion Compose(const hlslpp::quaternion& outer, const hlslpp::quaternion& inner) {
        const float aw = float(outer.w), ax = float(outer.x), ay = float(outer.y), az = float(outer.z);
        const float bw = float(inner.w), bx = float(inner.x), by = float(inner.y), bz = float(inner.z);
        return hlslpp::quaternion(aw * bx + ax * bw + ay * bz - az * by,
                                  aw * by - ax * bz + ay * bw + az * bx,
                                  aw * bz + ax * by - ay * bx + az * bw,
                                  aw * bw - ax * bx - ay * by - az * bz);
    }

    hlslpp::float3 Rotate(const hlslpp::quaternion& q, const hlslpp::float3& v) {
        const float w = float(q.w), qx = float(q.x), qy = float(q.y), qz = float(q.z);
        const float vx = float(v.x), vy = float(v.y), vz = float(v.z);
        // t = 2 * (u × v)、v' = v + w * t + u × t
        const float tx = 2.0f * (qy * vz - qz * vy);
        const float ty = 2.0f * (qz * vx - qx * vz);
        const float tz = 2.0f * (qx * vy - qy * vx);
        return hlslpp::float3(vx + w * tx + (qy * tz - qz * ty), vy + w * ty + (qz * tx - qx * tz), vz + w * tz + (qx * ty - qy * tx));
    }

    hlslpp::quaternion Nlerp(const hlslpp::quaternion& a, const hlslpp::quaternion& b, float t) {
        float ax = float(a.x), ay = float(a.y), az = float(a.z), aw = float(a.w);
        float bx = float(b.x), by = float(b.y), bz = float(b.z), bw = float(b.w);
        if(ax * bx + ay * by + az * bz + aw * bw < 0.0f) {
            bx = -bx, by = -by, bz = -bz, bw = -bw;
        }
        float x = ax + (bx - ax) * t, y = ay + (by - ay) * t, z = az + (bz - az) * t, w = aw + (bw - aw) * t;
        const float len = std::sqrt(x * x + y * y + z * z + w * w);
        if(len < 1.0e-6f) {
            return b;
        }
        return hlslpp::quaternion(x / len, y / len, z / len, w / len);
    }

    TableLayout::TableLayout(int playerCount)
        : m_playerCount(playerCount) {}

    Pose TableLayout::ToWorld(int seat, const hlslpp::float3& local, TileFacing facing) const {
        const hlslpp::quaternion yaw = hlslpp::quaternion::rotation_y(-kPi * 0.5f * static_cast<float>(SideOf(seat, m_playerCount)));
        Pose                     pose;
        pose.position = Rotate(yaw, local) + hlslpp::float3(0.0f, Dim::TableTop, 0.0f);
        pose.rotation = Compose(yaw, FacingRotation(facing));
        return pose;
    }

    Pose TableLayout::WallPose(int index, int tileCount, int dealer, bool faceUp) const {
        const int   n         = m_playerCount;
        const int   perSide   = tileCount / (2 * n);
        const int   stack     = index / 2;
        const bool  top       = index % 2 == 0;
        const int   side      = stack / perSide;
        const int   j         = stack % perSide;
        const int   seat      = ((dealer - side) % n + n) % n;
        const float halfWidth = perSide * Dim::TileWidth * 0.5f;
        const float z         = kWallZ;
        const float x         = halfWidth - Dim::TileWidth * (static_cast<float>(j) + 0.5f);
        const float y         = Dim::TileThickness * 0.5f + (top ? Dim::TileThickness : 0.0f);
        return ToWorld(seat, hlslpp::float3(x, y, z), faceUp ? TileFacing::FaceUp : TileFacing::FaceDown);
    }

    Pose TableLayout::NearPose(float screenX, float screenY, float tileWidth, TileFacing facing) const {
        const float dy = Eye::TargetY - Eye::Y, dz = -Eye::Z;
        const float len = std::sqrt(dy * dy + dz * dz);
        const hlslpp::float3 forward(0.0f, dy / len, dz / len);
        const hlslpp::float3 up(0.0f, dz / len, -dy / len);
        const float depth = Dim::TileWidth * kFocal / tileWidth;    // 牌の表の面までの距離
        const float unit  = depth / kFocal;                         // その距離での 1px の長さ
        Pose        pose;
        pose.position = hlslpp::float3(0.0f, Eye::Y, Eye::Z) + forward * (depth + Dim::TileThickness * 0.5f) +
                        up * ((360.0f - screenY) * unit) + hlslpp::float3((screenX - 640.0f) * unit, 0.0f, 0.0f);
        // 牌の表（+y）をカメラへ、絵柄の上（+z）を画面の上へ向ける
        pose.rotation = Compose(hlslpp::quaternion::rotation_x(-std::acos(-dy / len)), FacingRotation(facing));
        return pose;
    }

    Pose TableLayout::HandPose(int seat, int index, int count, bool drawn, int meldCount, bool open) const {
        (void)meldCount;
        if(seat == 0) {
            const float scale = kNearHandTile / Dim::TileWidth;
            const float gap   = drawn && index == count - 1 ? kDrawnGap * scale : 0.0f;
            return NearPose(kNearHandLeft + kNearHandStep * (static_cast<float>(index) + 0.5f) + gap,
                            kNearBottom - Dim::TileHeight * 0.5f * scale, kNearHandTile, TileFacing::FaceUp);
        }
        float x = kHandStartX + Dim::TileWidth * (static_cast<float>(index) + 0.5f);
        if(drawn && index == count - 1) {
            x += kDrawnGap;
        }
        const TileFacing facing = open ? TileFacing::FaceUp : TileFacing::Standing;
        const float      z      = open ? kHandZ - Dim::TileHeight * 0.25f : kHandZ;
        return ToWorld(seat, hlslpp::float3(x, FacingHeight(facing), z), facing);
    }

    Pose TableLayout::RiverPose(int seat, int index, int sidewaysBefore, bool sideways) const {
        const int   row   = index < 6 ? 0 : index < 12 ? 1 : 2;
        const int   col   = index - row * 6;
        constexpr float kWidth  = Dim::TileWidth * RiverScale;
        constexpr float kHeight = Dim::TileHeight * RiverScale;
        const float width  = sideways ? kHeight : kWidth;
        const float left   = -3.0f * kWidth + static_cast<float>(col) * kWidth + static_cast<float>(sidewaysBefore) * (kHeight - kWidth);
        const float rowFar = kRiverZ - static_cast<float>(row) * kHeight;    // この行の奥の端
        const float depth  = sideways ? kWidth : kHeight;
        const float z      = rowFar - kHeight + depth * 0.5f;                  // 手前の端をそろえる
        const TileFacing facing = sideways ? TileFacing::Sideways : TileFacing::FaceUp;
        Pose             pose   = ToWorld(seat, hlslpp::float3(left + width * 0.5f, FacingHeight(facing) * kRiverTile, z), facing);
        pose.scale              = kRiverTile;
        return pose;
    }

    Pose TableLayout::MeldTilePose(int seat, float leftX, bool sideways, bool faceDown, bool stacked) const {
        const float near  = kMeldZ - Dim::TileHeight * 0.5f;    // 手前の端
        const float width = sideways ? Dim::TileHeight : Dim::TileWidth;
        const float depth = sideways ? Dim::TileWidth : Dim::TileHeight;
        float       z     = near + depth * 0.5f;
        if(stacked) {
            z += Dim::TileWidth;
        }
        const TileFacing facing = sideways ? TileFacing::Sideways : faceDown ? TileFacing::FaceDown : TileFacing::FaceUp;
        if(seat == 0) {
            const float scale = kNearMeldTile / Dim::TileWidth;
            return NearPose(kNearMeldRight + (leftX + width * 0.5f - MeldRightEdge) * scale, kNearBottom - (z - near) * scale, kNearMeldTile, facing);
        }
        return ToWorld(seat, hlslpp::float3(leftX + width * 0.5f - kMeldShift, FacingHeight(facing), z), facing);
    }

    Pose TableLayout::KitaPose(int seat, int index) const {
        if(seat == 0) {
            const float at    = static_cast<float>(index) + 0.5f;
            const float scale = kNearKitaTile / Dim::TileWidth;
            return NearPose(kNearKitaLeft + (kNearKitaTile + 1.0f) * at, kNearBottom - Dim::TileHeight * 0.5f * scale, kNearKitaTile, TileFacing::FaceUp);
        }
        // 横向きの牌が入った河にも、隣の席の河にも当たらない所
        constexpr float kStepX = Dim::TileWidth * RiverScale, kStepZ = Dim::TileHeight * RiverScale;
        const float     x      = 3.0f * kStepX + 0.033f + kStepX * (static_cast<float>(index % 2) + 0.5f);
        const float     z      = kRiverZ - kStepZ * (static_cast<float>(index / 2) + 0.5f);
        Pose            pose   = ToWorld(seat, hlslpp::float3(x, FacingHeight(TileFacing::FaceUp) * kRiverTile, z), TileFacing::FaceUp);
        pose.scale             = kRiverTile;
        return pose;
    }

    Pose TableLayout::RiichiStickPose(int seat) const {
        return ToWorld(seat, hlslpp::float3(0.0f, 0.003f, kRiverZ + 0.02f), TileFacing::FaceUp);
    }
}    // namespace Mahjong::View
