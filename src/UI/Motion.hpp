//-------------------------------------------------------------
//! @file    Motion.hpp
//! @brief   画面 UI の動き（待機のふわふわ・ぽよんと出る・跳ねる）
//!
//! 止まっている UI を無くすため、部品には待機の動き（Idle）を付ける。
//! 周期と始まりを部品ごとにずらし、全部が揃って動かないようにする（揃うと機械的に見える）。
//!
//! 注意: トゥイーンを付けた部品は、エンジンが毎フレーム不透明度を 1 に戻す。
//!       表示・非表示（SetVisible）は動かさない親の側で切り替えること。
//-------------------------------------------------------------
#pragma once
#include <Tsukino/Core/ECS/Entity/Entity.hpp>

#include <cstdint>

namespace Tsukino::ECS {
    class Registry;
}

namespace Mahjong::UI::Motion {
    //! 待機の動きの強さ
    struct IdleStyle {
        float breathe = 0.02f;    //!< 伸び縮みの幅（1 ± この値）
        float floatPx = 2.0f;     //!< 上下のふわふわの幅（px）
        float swayDeg = 1.0f;     //!< 左右の揺れの幅（度）
        float tiltDeg = 0.0f;     //!< ふだんの傾き（度）。手で置いたような小さな傾きに使う
        float period  = 2.6f;     //!< 動きの周期のおおよそ（秒）。実際は部品ごとに少しずらす
    };

    //! よく使う強さ
    IdleStyle Gentle();    //!< 文字の多い板など。ほとんど揺らさない
    IdleStyle Bouncy();    //!< ボタン・バッジ
    IdleStyle Floaty();    //!< 飾り・ロゴ。大きくふわふわ

    //! 待機の動きを付ける（seed で周期と始まりを変える。同じ seed なら同じ動き）
    void Idle(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, const IdleStyle& style, std::uint32_t seed);
    void StopIdle(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity);

    //! 縮んだ状態から弾んで出る
    void PopIn(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, float delay = 0.0f);
    //! 少し縮んで消える（消えたまま。PopIn で戻る）
    void PopOut(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, float delay = 0.0f);
    //! ぴょんと跳ねる（数字が変わったときなど）
    void Bump(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, float strength = 0.18f);
    //! ぷるっと首を振る
    void Wiggle(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, float degrees = 6.0f);
    //! きらきら（明るさと大きさを繰り返し変える。飾りの小物向け）
    void Twinkle(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, std::uint32_t seed);

    //! 見えなくする（PopIn で戻る）
    void Hide(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity);
    //! 今の位置から (dx, dy) へ飛んで、終わりに薄れて消える（きらきらの飛び散りなど）
    void FlyAway(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, float dx, float dy, float seconds, float delay = 0.0f);
    //! 上へ浮かびながら消える（点数の増減の数字など）
    void RiseAndFade(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, float risePx, float holdSeconds);

    //! 上から下へゆっくり落ち続ける（fromY → toY を繰り返す。タイトルの降る牌など）
    void Fall(Tsukino::ECS::Registry& registry, Tsukino::ECS::Entity entity, float fromY, float toY, float seconds, float delay, float swayDeg);

    //! 動きの強さ全体の倍率（設定の「動きを控えめに」で下げる。0〜1）
    void  SetAmount(float amount);
    float Amount();
}    // namespace Mahjong::UI::Motion
