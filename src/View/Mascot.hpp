//-------------------------------------------------------------
//! @file    Mascot.hpp
//! @brief   卓に座る動物のマスコット（基本図形を組んで作り、コードで動かす）
//!
//! 座標は席の座標系（TableLayout と同じ。+x が右、+z が卓の中心）で、原点は体の真ん中・天板の高さ。
//! 本番の3Dモデルに替えるときは、React・PlayDiscard・LookToward の口を残して中身を差し替える。
//-------------------------------------------------------------
#pragma once
#include "Character/Tell.hpp"

#include <Tsukino/Core/ECS/Entity/Entity.hpp>
#include <hlsl++.h>

#include <cstdint>
#include <vector>

namespace Tsukino::ECS {
    class Scene;
}

namespace Mahjong::View {
    enum class Mood {
        Neutral,
        Thinking,     //!< 首をかしげて考える
        Excited,      //!< 前のめり（リーチ・鳴き）
        Happy,        //!< 目を細めて、手を上げて跳ねる
        Sad,          //!< うつむく
        Surprised,    //!< 目を丸くして跳ぶ
        Relaxed,      //!< 目を細めて、ゆっくり左右に揺れる
    };

    class Mascot {
    public:
        //! accent はスカーフの色（sRGB）
        void Initialize(Tsukino::ECS::Scene& scene, const Character::CharacterInfo& info, std::uint32_t accent);
        //! 卓の席に座らせる
        void SitAt(int seat);
        //! 好きな場所に置く（position は体の真ん中。yaw = 0 で +Z を向く）
        void PlaceAt(const hlslpp::float3& position, float yaw);
        //! 画面の外へ片づける
        void PutAway();
        void Update(float deltaTime);

        //! seconds の間その気分になり、終わったらふだんに戻る
        void React(Mood mood, float seconds);
        void ResetMood();
        Mood CurrentMood() const { return m_mood; }
        //! 右手を伸ばして牌を河へ置く
        void PlayDiscard();
        //! 口を動かして話す
        void Talk(float seconds) { m_talk = seconds; }
        //! くせを見せる（打牌の手が戻るころに始まる。話している途中なら話をやめる）
        void ShowTell(Character::TellKind kind, float seconds);
        //! その席の人のほうを見る（自分か -1 なら卓の真ん中）
        void LookToward(int seat);
        //! 首の向きを直接決める（ラジアン。正で本人の右）
        void LookAngle(float radians) { m_lookTarget = radians; }

    private:
        struct Part {
            Tsukino::ECS::Entity entity{entt::null};
            hlslpp::float3       position = hlslpp::float3(0, 0, 0);
            hlslpp::float3       scale    = hlslpp::float3(1, 1, 1);
        };

        Tsukino::ECS::Entity MakeJoint(Tsukino::ECS::Entity parent);
        Part MakeBall(Tsukino::ECS::Entity parent, const hlslpp::float3& position, const hlslpp::float3& size, std::uint32_t color, bool cube = false);
        void Set(Tsukino::ECS::Entity entity, const hlslpp::float3& position, const hlslpp::quaternion& rotation, const hlslpp::float3& scale);
        //! あとから来た子だけの形（しっぽ・のど・針）
        void MakeSpecial(const Character::CharacterInfo& info);
        void MoveSpecial(float t, float amount);
        void PlaceArm(int side, const hlslpp::float3& paw, float bodyY);

        Tsukino::ECS::Scene* m_scene = nullptr;
        int                  m_seat  = 0;
        Character::Species   m_species = Character::Species::Rabbit;

        Tsukino::ECS::Entity m_root{entt::null};
        Tsukino::ECS::Entity m_torso{entt::null};    // 体ごとの上下と傾き
        Tsukino::ECS::Entity m_head{entt::null};
        Tsukino::ECS::Entity m_ears[2]{entt::null, entt::null};
        float                m_tailSide = 1.0f;    // しっぽを出す側（1 = その子の右、-1 = 左）
        Tsukino::ECS::Entity m_special{entt::null};    // しっぽ（きつね）・のど（かえる）・針（はりねずみ）
        Part                 m_body;
        Part                 m_eyes[2];
        Part                 m_glints[2];
        Part                 m_mouth;
        Part                 m_paws[2];
        Part                 m_arms[2];

        float m_time       = 0.0f;
        float m_phase      = 0.0f;
        float m_blink      = 2.0f;     // 次のまばたきまで
        float m_discard    = -1.0f;    // 打牌の動きの経過（負なら止まっている）
        float m_talk       = 0.0f;     // 話し終わるまで
        Mood  m_mood       = Mood::Neutral;
        float m_moodTime   = 0.0f;     // 今の気分になってから
        float m_moodLeft   = 0.0f;
        Character::TellKind m_tell = Character::TellKind::EarTwitch;
        float m_tellTime   = 0.0f;     // くせが始まってから（負なら始まる前）
        float m_tellLength = 0.0f;     // 0 なら出していない
        float m_lookTarget = 0.0f;     // 首の向き（ラジアン）
        // 気分が変わっても急に飛ばないよう、なめらかに追う値
        float m_look  = 0.0f;
        float m_pitch = 0.0f;
        float m_tilt  = 0.0f;
        float m_lean  = 0.0f;
        float m_raise = 0.0f;
        float m_eye   = 1.0f;
        float m_open  = 0.0f;
        float m_droop = 0.0f;
    };
}    // namespace Mahjong::View
