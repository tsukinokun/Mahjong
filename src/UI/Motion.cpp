//-------------------------------------------------------------
//! @file    Motion.cpp
//! @brief   画面 UI の動きの実装
//-------------------------------------------------------------
#include "UI/Motion.hpp"

#include <Tsukino/BuiltIn/ECS/UI/UITweenUtility.hpp>

#include <algorithm>

using namespace Tsukino::BuiltIn::ECS;
using Tsukino::Core::Math::Easing::EaseType;
using Tsukino::ECS::Entity;
using Tsukino::ECS::Registry;

namespace Mahjong::UI::Motion {
    namespace {
        constexpr float kDegToRad = 3.14159265f / 180.0f;

        constexpr std::uint32_t kTagBreathe = 0x4D4F'0001;
        constexpr std::uint32_t kTagFloat   = 0x4D4F'0002;
        constexpr std::uint32_t kTagSway    = 0x4D4F'0003;
        constexpr std::uint32_t kTagPop     = 0x4D4F'0004;
        constexpr std::uint32_t kTagFade    = 0x4D4F'0005;
        constexpr std::uint32_t kTagBump    = 0x4D4F'0006;
        constexpr std::uint32_t kTagWiggle  = 0x4D4F'0007;
        constexpr std::uint32_t kTagTwinkle = 0x4D4F'0008;
        constexpr std::uint32_t kTagFlyX    = 0x4D4F'0009;
        constexpr std::uint32_t kTagFlyY    = 0x4D4F'000A;
        // 消える動き（PopOut・Hide）は出る動きと別の tag にする。
        // 同じ tag だと「出てから少しして消える」を続けて頼んだとき、出る動きが置き換わってしまうため
        constexpr std::uint32_t kTagOutScale = 0x4D4F'000B;
        constexpr std::uint32_t kTagOutFade  = 0x4D4F'000C;

        //! 消えたままの状態を外す（出る動きの前に呼ぶ）
        void ClearOut(Registry& registry, Entity entity) {
            UITweenUtility::Stop(registry, entity, kTagOutScale);
            UITweenUtility::Stop(registry, entity, kTagOutFade);
        }

        float g_amount = 1.0f;

        //! seed から 0〜1 の数を作る（何本目かで別の値にする）
        float Hash01(std::uint32_t seed, std::uint32_t salt) {
            std::uint32_t x = seed * 0x9E37'79B9u + salt * 0x85EB'CA6Bu + 0x1234'5678u;
            x ^= x >> 16;
            x *= 0x7FEB'352Du;
            x ^= x >> 15;
            x *= 0x846C'A68Bu;
            x ^= x >> 16;
            return static_cast<float>(x & 0xFFFFFF) / static_cast<float>(0x1000000);
        }

        void PingPong(Registry& registry, Entity entity, UITweenProperty property, float from, float to, float period, float phase, std::uint32_t tag) {
            UITween tween;
            tween.property = property;
            tween.from     = from;
            tween.to       = to;
            tween.duration = period * 0.5f;
            tween.delay    = phase;    // 待ちの間は from を当てるので、始まりのずれになる
            tween.ease     = EaseType::InOutSine;
            tween.loop     = UITweenLoop::PingPong;
            tween.tag      = tag;
            UITweenUtility::Play(registry, entity, tween);
        }
    }    // namespace

    IdleStyle Gentle() { return IdleStyle{0.006f, 1.0f, 0.3f, 0.0f, 3.4f}; }
    IdleStyle Bouncy() { return IdleStyle{0.025f, 2.0f, 1.2f, 0.0f, 2.2f}; }
    IdleStyle Floaty() { return IdleStyle{0.035f, 6.0f, 3.0f, 0.0f, 3.0f}; }

    void Idle(Registry& registry, Entity entity, const IdleStyle& style, std::uint32_t seed) {
        const float a = g_amount;
        // 周期は 3 つの動きで少しずつ変え（割り切れない比にして、同じ形の繰り返しに見えないように）、部品ごとにもずらす
        const float base = style.period * (0.85f + 0.3f * Hash01(seed, 1));
        if(style.breathe > 0.0f && a > 0.0f) {
            PingPong(registry, entity, UITweenProperty::Scale, 1.0f - style.breathe * a, 1.0f + style.breathe * a, base, base * Hash01(seed, 2), kTagBreathe);
        }
        if(style.floatPx > 0.0f && a > 0.0f) {
            const float period = base * 1.37f;
            PingPong(registry, entity, UITweenProperty::OffsetY, -style.floatPx * a, style.floatPx * a, period, period * Hash01(seed, 3), kTagFloat);
        }
        const float tilt = style.tiltDeg * kDegToRad;
        const float sway = style.swayDeg * kDegToRad * a;
        if(sway > 0.0f || tilt != 0.0f) {
            const float period = base * 1.71f;
            PingPong(registry, entity, UITweenProperty::Rotation, tilt - sway, tilt + sway, period, period * Hash01(seed, 4), kTagSway);
        }
    }

    void StopIdle(Registry& registry, Entity entity) {
        UITweenUtility::Stop(registry, entity, kTagBreathe);
        UITweenUtility::Stop(registry, entity, kTagFloat);
        UITweenUtility::Stop(registry, entity, kTagSway);
    }

    void PopIn(Registry& registry, Entity entity, float delay) {
        ClearOut(registry, entity);
        UITween pop;
        pop.property = UITweenProperty::Scale;
        pop.from     = 0.25f;
        pop.to       = 1.0f;
        pop.duration = 0.42f;
        pop.delay    = delay;
        pop.ease     = EaseType::OutBack;
        pop.tag      = kTagPop;
        UITweenUtility::Play(registry, entity, pop);

        UITween fade;
        fade.property = UITweenProperty::Alpha;
        fade.from     = 0.0f;
        fade.to       = 1.0f;
        fade.duration = 0.16f;
        fade.delay    = delay;
        fade.tag      = kTagFade;
        UITweenUtility::Play(registry, entity, fade);
    }

    void PopOut(Registry& registry, Entity entity, float delay) {
        UITween shrink;
        shrink.property  = UITweenProperty::Scale;
        shrink.from      = 1.0f;
        shrink.to        = 0.6f;
        shrink.duration  = 0.2f;
        shrink.delay     = delay;
        shrink.ease      = EaseType::InQuad;
        shrink.holdAtEnd = true;
        shrink.tag       = kTagOutScale;
        UITweenUtility::Play(registry, entity, shrink);

        UITween fade;
        fade.property  = UITweenProperty::Alpha;
        fade.from      = 1.0f;
        fade.to        = 0.0f;
        fade.duration  = 0.2f;
        fade.delay     = delay;
        fade.holdAtEnd = true;
        fade.tag       = kTagOutFade;
        UITweenUtility::Play(registry, entity, fade);
    }

    void Bump(Registry& registry, Entity entity, float strength) {
        UITween bump;
        bump.property = UITweenProperty::Scale;
        bump.from     = 1.0f;
        bump.to       = 1.0f + strength * std::max(g_amount, 0.4f);
        bump.duration = 0.45f;
        bump.ease     = EaseType::Punch;
        bump.tag      = kTagBump;
        UITweenUtility::Play(registry, entity, bump);
    }

    void Wiggle(Registry& registry, Entity entity, float degrees) {
        UITween wiggle;
        wiggle.property = UITweenProperty::Rotation;
        wiggle.from     = 0.0f;
        wiggle.to       = degrees * kDegToRad * std::max(g_amount, 0.4f);
        wiggle.duration = 0.5f;
        wiggle.ease     = EaseType::Punch;
        wiggle.tag      = kTagWiggle;
        UITweenUtility::Play(registry, entity, wiggle);
    }

    void Twinkle(Registry& registry, Entity entity, std::uint32_t seed) {
        const float period = 1.4f + 1.2f * Hash01(seed, 5);
        PingPong(registry, entity, UITweenProperty::Alpha, 0.25f, 1.0f, period, period * Hash01(seed, 6), kTagTwinkle);
        PingPong(registry, entity, UITweenProperty::Scale, 0.7f, 1.1f, period, period * Hash01(seed, 6), kTagBreathe);
    }

    void Hide(Registry& registry, Entity entity) {
        UITween hide;
        hide.property  = UITweenProperty::Alpha;
        hide.from      = 0.0f;
        hide.to        = 0.0f;
        hide.duration  = 0.01f;
        hide.holdAtEnd = true;
        hide.tag       = kTagOutFade;
        UITweenUtility::Play(registry, entity, hide);
    }

    void FlyAway(Registry& registry, Entity entity, float dx, float dy, float seconds, float delay) {
        ClearOut(registry, entity);
        UITween x;
        x.property = UITweenProperty::OffsetX;
        x.from     = 0.0f;
        x.to       = dx;
        x.duration = seconds;
        x.delay    = delay;
        x.ease     = EaseType::OutCubic;
        x.tag      = kTagFlyX;
        UITweenUtility::Play(registry, entity, x);
        UITween y = x;
        y.property = UITweenProperty::OffsetY;
        y.to       = dy;
        y.tag      = kTagFlyY;
        UITweenUtility::Play(registry, entity, y);

        UITween pop;
        pop.property = UITweenProperty::Scale;
        pop.from     = 0.3f;
        pop.to       = 1.0f;
        pop.duration = seconds * 0.5f;
        pop.delay    = delay;
        pop.ease     = EaseType::OutBack;
        pop.tag      = kTagPop;
        UITweenUtility::Play(registry, entity, pop);

        UITween fade;
        fade.property  = UITweenProperty::Alpha;
        fade.from      = 1.0f;
        fade.to        = 0.0f;
        fade.duration  = seconds * 0.3f;    // 薄い時間が長いと、暗い卓の上で濁って見えるので短く
        fade.delay     = delay + seconds * 0.7f;
        fade.holdAtEnd = true;
        fade.tag       = kTagFade;
        UITweenUtility::Play(registry, entity, fade);
    }

    void RiseAndFade(Registry& registry, Entity entity, float risePx, float holdSeconds) {
        ClearOut(registry, entity);
        UITween rise;
        rise.property  = UITweenProperty::OffsetY;
        rise.from      = 0.0f;
        rise.to        = -risePx;
        rise.duration  = holdSeconds + 0.4f;
        rise.ease      = EaseType::OutCubic;
        rise.holdAtEnd = true;
        rise.tag       = kTagFlyY;
        UITweenUtility::Play(registry, entity, rise);

        UITween pop;
        pop.property = UITweenProperty::Scale;
        pop.from     = 0.4f;
        pop.to       = 1.0f;
        pop.duration = 0.35f;
        pop.ease     = EaseType::OutBack;
        pop.tag      = kTagPop;
        UITweenUtility::Play(registry, entity, pop);

        UITween fade;
        fade.property  = UITweenProperty::Alpha;
        fade.from      = 1.0f;
        fade.to        = 0.0f;
        fade.duration  = 0.4f;
        fade.delay     = holdSeconds;
        fade.holdAtEnd = true;
        fade.tag       = kTagFade;
        UITweenUtility::Play(registry, entity, fade);
    }

    void Fall(Registry& registry, Entity entity, float fromY, float toY, float seconds, float delay, float swayDeg) {
        UITween fall;
        fall.property = UITweenProperty::OffsetY;
        fall.from     = fromY;
        fall.to       = toY;
        fall.duration = seconds;
        fall.delay    = delay;
        fall.ease     = EaseType::Linear;
        fall.loop     = UITweenLoop::Loop;
        fall.tag      = kTagFlyY;
        UITweenUtility::Play(registry, entity, fall);
        if(swayDeg > 0.0f) {
            PingPong(registry, entity, UITweenProperty::Rotation, -swayDeg * kDegToRad, swayDeg * kDegToRad, seconds * 0.45f, delay, kTagSway);
        }
    }

    void  SetAmount(float amount) { g_amount = std::clamp(amount, 0.0f, 1.0f); }
    float Amount() { return g_amount; }
}    // namespace Mahjong::UI::Motion
