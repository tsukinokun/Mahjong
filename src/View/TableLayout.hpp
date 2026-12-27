//-------------------------------------------------------------
//! @file    TableLayout.hpp
//! @brief   卓の上の置き場所の計算（山・手牌・河・副露・リーチ棒）
//!
//! 1ユニット = 1m。卓の中心が原点（高さは天板の上面）。
//! 席の座標系: 席の人から見て +x が右、+z が卓の中心（奥）、+y が上。席0 は世界の -Z 側に座る。
//! 辺 d の座標系は席0 の座標系を Y 軸まわりに -90°*d 回したもの（手番の順に反時計回り）。席と辺の対応は SideOf。
//! 牌の座標系（表向きに寝かせたとき）: 幅が x、絵柄の縦が z（絵柄の上が +z）、厚みが y（表が +y）。
//-------------------------------------------------------------
#pragma once
#include <hlsl++.h>

namespace Mahjong::View {
    namespace Dim {
        inline constexpr float TileWidth     = 0.026f;    // x
        inline constexpr float TileHeight    = 0.035f;    // z（絵柄の縦）
        inline constexpr float TileThickness = 0.020f;    // y
        inline constexpr float TableTop      = 0.72f;     // 天板の高さ
        inline constexpr float TableHalf     = 0.45f;     // 天板の半分の幅
    }    // namespace Dim

    //! 対局のカメラ（自家の目線。向かいと左右のキャラの頭まで入る）。手前の手牌はこの画面に合わせて置く
    //! 高く遠い所から狭い画角で見る。河の牌の縦がつぶれず、奥の席の牌も手前とあまり変わらない大きさに見える
    namespace Eye {
        inline constexpr float Y       = Dim::TableTop + 1.853f;
        inline constexpr float Z       = -1.093f;
        inline constexpr float TargetY = Dim::TableTop + 0.171f;    // 見る先（x = z = 0）。見おろす角度は 57 度
        inline constexpr float Fov     = 30.0f;                     // 縦の画角（度）
        inline constexpr float Focal   = 1343.538f;                 // 画面の px での焦点距離: 360 / tan(Fov / 2)
    }    // namespace Eye

    //! 席が卓のどの辺か（0 = 手前、1 = 右、2 = 奥、3 = 左）。三人打ちは奥を空け、下家を右、上家を左に置く
    constexpr int SideOf(int seat, int playerCount) { return playerCount == 3 && seat == 2 ? 3 : seat; }

    //! 位置と向きと大きさ
    struct Pose {
        hlslpp::float3     position = hlslpp::float3(0, 0, 0);
        hlslpp::quaternion rotation = hlslpp::quaternion(0, 0, 0, 1);
        float              scale    = 1.0f;
    };

    //! inner を回してから outer で回す向き
    hlslpp::quaternion Compose(const hlslpp::quaternion& outer, const hlslpp::quaternion& inner);
    //! ベクトルを q で回す
    hlslpp::float3 Rotate(const hlslpp::quaternion& q, const hlslpp::float3& v);
    //! 2つの向きの間（t = 0〜1）
    hlslpp::quaternion Nlerp(const hlslpp::quaternion& a, const hlslpp::quaternion& b, float t);

    //! 牌の置き方
    enum class TileFacing { FaceUp, FaceDown, Standing, Sideways };

    class TableLayout {
    public:
        explicit TableLayout(int playerCount);

        //! 席の座標系の位置・置き方を世界の Pose へ
        Pose ToWorld(int seat, const hlslpp::float3& local, TileFacing facing) const;

        //! 山の i 枚目（Wall::AllTiles の添字）。dealer の山の右端から時計回りに並ぶ
        Pose WallPose(int index, int tileCount, int dealer, bool faceUp) const;
        //! 手牌の i 枚目（count 枚中）。drawn なら最後の1枚を少し離す。open なら倒して見せる
        //! 席0（自家）は卓に置かず、カメラのすぐ前に大きく並べる（open でも同じ場所）
        Pose HandPose(int seat, int index, int count, bool drawn, int meldCount, bool open) const;
        //! 河の牌の大きさ（ほかの牌に対する倍率）。遠くの席の河も読めるように、河だけ大きくする
        static constexpr float RiverScale = 1.7f;
        //! 河の i 枚目。sidewaysBefore = それより前の同じ行にある横向きの牌の数、sideways = この牌が横向きか
        Pose RiverPose(int seat, int index, int sidewaysBefore, bool sideways) const;
        //! 席0 の副露は手牌の右に、手牌より少し小さく並べる
        //! 副露の牌1枚。leftX = 席の座標系での牌の左端。stacked = 加槓で横向きの牌の上に重ねる
        Pose MeldTilePose(int seat, float leftX, bool sideways, bool faceDown, bool stacked) const;
        //! 副露を並べ始める右端（席の座標系の x）
        static constexpr float MeldRightEdge = 0.43f;
        //! 抜いた北の index 枚目。相手は河の右の空いた角に2枚ずつ2段、席0 は手牌の左に並べる
        Pose KitaPose(int seat, int index) const;
        //! リーチ棒
        Pose RiichiStickPose(int seat) const;

        int PlayerCount() const { return m_playerCount; }

    private:
        //! カメラのすぐ前に、こちらを向けて置く。screen = 牌の中心の画面の位置（1280x720）、tileWidth = 画面での牌の幅
        Pose NearPose(float screenX, float screenY, float tileWidth, TileFacing facing) const;

        int m_playerCount;
    };
}    // namespace Mahjong::View
