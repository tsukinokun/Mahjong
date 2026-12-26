//-------------------------------------------------------------
//! @file    Mascot.cpp
//! @brief   動物のマスコットの組み立てと動き
//-------------------------------------------------------------
#include "View/Mascot.hpp"

#include "UI/Motion.hpp"
#include "UI/Theme.hpp"
#include "View/TableLayout.hpp"

#include <Tsukino/BuiltIn/ECS/Component/MaterialPropertyBlockComponent.hpp>
#include <Tsukino/BuiltIn/ECS/Component/TransformComponent.hpp>
#include <Tsukino/EngineIntegration/Scene/SceneHelpers.hpp>

#include <algorithm>
#include <cmath>

using namespace Tsukino::EngineIntegration;
using namespace Tsukino::BuiltIn::ECS;
using hlslpp::float3;
using hlslpp::quaternion;

namespace Mahjong::View {
    namespace {
        constexpr float         kPi       = 3.14159265358979f;
        constexpr float         kSeatZ    = -0.62f;    // 体の真ん中（卓の縁のすぐ外）
        constexpr float         kHeadY    = 0.10f;
        constexpr float         kDiscard  = 0.60f;     // 打牌の動きの長さ
        constexpr float         kTellDelay = 0.45f;    // 打牌からくせが始まるまで
        constexpr std::uint32_t kInk      = 0x4A302C;
        constexpr std::uint32_t kCheek    = 0xF79AA8;
        const quaternion        kIdentity = quaternion(0, 0, 0, 1);

        float Smooth(float t) {
            t = std::clamp(t, 0.0f, 1.0f);
            return t * t * (3.0f - 2.0f * t);
        }
        float3 Mix(const float3& a, const float3& b, float t) { return a + (b - a) * t; }
    }    // namespace

    Tsukino::ECS::Entity Mascot::MakeJoint(Tsukino::ECS::Entity parent) {
        auto&      registry = m_scene->GetRegistry();
        const auto e        = registry.CreateEntity();
        auto&      t        = registry.AddComponent<TransformComponent>(e);
        t.parent            = parent;
        return e;
    }

    Mascot::Part Mascot::MakeBall(Tsukino::ECS::Entity parent, const float3& position, const float3& size, std::uint32_t color, bool cube) {
        auto& registry = m_scene->GetRegistry();
        Part  part;
        part.position = position;
        part.scale    = size;
        part.entity   = CreatePrimitive(*m_scene, cube ? PrimitiveShape::Cube : PrimitiveShape::Sphere, position, size);
        registry.GetComponent<TransformComponent>(part.entity).parent = parent;
        auto& block          = registry.AddComponent<MaterialPropertyBlockComponent>(part.entity);
        block.baseColor      = UI::Theme::Hex(color);
        block.emissive       = UI::Theme::Hex(color).xyz * 0.18f;    // 白や淡い色が灰色に沈まないように
        block.shadingModel   = Tsukino::GraphicsCommon::ShadingModel::Toon;
        block.toonThreshold  = 0.35f;
        block.toonSmoothness = 0.12f;
        block.toonShadeColor = float3(0.80f, 0.62f, 0.62f);    // 影は黒でなく、あたたかい色に寄せる
        return part;
    }

    void Mascot::Set(Tsukino::ECS::Entity entity, const float3& position, const quaternion& rotation, const float3& scale) {
        auto& t    = m_scene->GetRegistry().GetComponent<TransformComponent>(entity);
        t.position = position;
        t.rotation = rotation;
        t.scale    = scale;
        t.dirty    = true;
    }

    void Mascot::Initialize(Tsukino::ECS::Scene& scene, const Character::CharacterInfo& info, std::uint32_t accent) {
        using Character::Species;
        m_scene   = &scene;
        m_species = info.species;
        // 種類ごとに動きの始まりをずらす（みんなが揃って動かないように）
        m_phase = static_cast<float>(info.species) * 1.7f;
        m_blink = 1.5f + static_cast<float>(info.species) * 0.5f;
        m_root  = MakeJoint(entt::null);

        const bool          sheep = info.species == Species::Sheep;
        const std::uint32_t coat  = sheep ? info.light : info.fur;    // ひつじの体は毛の色、顔と手は肌の色

        // 椅子（丸いクッションと脚）
        MakeBall(m_root, float3(0, -0.15f, 0), float3(0.32f, 0.10f, 0.30f), accent);
        MakeBall(m_root, float3(0, -0.45f, 0), float3(0.08f, 0.54f, 0.08f), 0xD9A77C, true);

        // 体
        m_torso = MakeJoint(m_root);
        m_body  = MakeBall(m_torso, float3(0, 0, 0), float3(0.23f, 0.25f, 0.21f), coat);
        MakeBall(m_torso, float3(0, -0.005f, 0.028f), float3(0.17f, 0.20f, 0.17f), info.light);
        MakeBall(m_torso, float3(0, 0.085f, 0.004f), float3(0.200f, 0.050f, 0.190f), accent);     // スカーフ
        MakeBall(m_torso, float3(0.045f, 0.060f, 0.092f), float3(0.034f, 0.060f, 0.022f), accent);

        // 頭（鳥は体に近い丸さ、くまは少し横に広い）
        m_head = MakeJoint(m_torso);
        const bool   penguin = info.species == Species::Penguin;
        const bool   bird    = info.species == Species::Bird || penguin;    // くちばしと羽のある子
        const float3 headSize(info.species == Species::Bear ? 0.255f : 0.24f, 0.21f, 0.22f);
        MakeBall(m_head, float3(0, 0.07f, 0), headSize, info.fur);
        for(int i = 0; i < 2; ++i) {
            const float s = i == 0 ? -1.0f : 1.0f;
            if(penguin) {    // 顔の白いところ
                MakeBall(m_head, float3(s * 0.043f, 0.066f, 0.046f), float3(0.106f, 0.132f, 0.128f), info.light);
            }
            m_eyes[i]     = MakeBall(m_head, float3(s * 0.052f, 0.078f, penguin ? 0.107f : 0.098f), float3(0.027f, 0.035f, 0.018f), kInk);
            m_glints[i]   = MakeBall(m_head, float3(s * 0.052f + 0.005f, 0.087f, penguin ? 0.116f : 0.107f), float3(0.010f, 0.011f, 0.006f), 0xFFFFFF);
            MakeBall(m_head, float3(s * 0.078f, 0.046f, penguin ? 0.086f : 0.078f), float3(0.036f, 0.022f, 0.016f), kCheek);
        }
        if(bird) {
            MakeBall(m_head, float3(0, 0.058f, 0.112f), float3(0.034f, 0.022f, 0.036f), 0xF2A33C);
            m_mouth = MakeBall(m_head, float3(0, 0.044f, 0.108f), float3(0.022f, 0.006f, 0.018f), 0xD9822B);
            if(!penguin) {    // シマエナガの、目の上の黒っぽい帯
                MakeBall(m_head, float3(-0.055f, 0.130f, -0.005f), float3(0.050f, 0.070f, 0.130f), 0x8A7A78);
                MakeBall(m_head, float3(0.055f, 0.130f, -0.005f), float3(0.050f, 0.070f, 0.130f), 0x8A7A78);
            }
        } else {
            MakeBall(m_head, float3(0, 0.044f, 0.092f), float3(0.076f, 0.052f, 0.044f), info.light);
            MakeBall(m_head, float3(0, 0.058f, 0.115f), float3(0.020f, 0.013f, 0.010f), info.species == Species::Rabbit ? kCheek : kInk);
            m_mouth = MakeBall(m_head, float3(0, 0.038f, 0.1125f), float3(0.018f, 0.005f, 0.008f), kInk);
        }

        if(sheep) {
            // もこもこの毛。頭の上から左右へ丸を並べる
            const float3 wool[] = {float3(0, 0.158f, 0.040f), float3(-0.055f, 0.148f, 0.034f), float3(0.055f, 0.148f, 0.034f), float3(-0.098f, 0.112f, 0.012f),
                                   float3(0.098f, 0.112f, 0.012f), float3(-0.040f, 0.175f, -0.010f), float3(0.040f, 0.175f, -0.010f), float3(0, 0.120f, -0.050f)};
            const float  size[] = {0.078f, 0.074f, 0.074f, 0.070f, 0.070f, 0.080f, 0.080f, 0.200f};
            for(int i = 0; i < 8; ++i) {
                MakeBall(m_head, wool[i], float3(size[i], size[i], size[i]), info.light);
            }
        }

        // 耳（鳥は頭の羽）。根もとを関節にして揺らす
        for(int i = 0; i < 2; ++i) {
            const float s = i == 0 ? -1.0f : 1.0f;
            m_ears[i]     = MakeJoint(m_head);
            switch(info.species) {
                case Species::Rabbit:
                    MakeBall(m_ears[i], float3(0, 0.065f, 0), float3(0.052f, 0.165f, 0.032f), info.fur);
                    MakeBall(m_ears[i], float3(0, 0.068f, 0.010f), float3(0.030f, 0.120f, 0.020f), info.light);
                    break;
                case Species::Cat: {
                    // 立方体を45度回し、下半分を頭に埋めて三角の耳にする
                    const Part outer = MakeBall(m_ears[i], float3(0, 0, 0), float3(0.066f, 0.066f, 0.030f), info.fur, true);
                    const Part inner = MakeBall(m_ears[i], float3(0, 0.002f, 0.010f), float3(0.040f, 0.040f, 0.016f), kCheek, true);
                    Set(outer.entity, outer.position, quaternion::rotation_z(kPi * 0.25f), outer.scale);
                    Set(inner.entity, inner.position, quaternion::rotation_z(kPi * 0.25f), inner.scale);
                    MakeBall(m_head, float3(s * 0.028f, 0.164f, 0.036f), float3(0.012f, 0.012f, 0.050f), 0xD98B50);    // 額のしま
                    break;
                }
                case Species::Bear:
                    MakeBall(m_ears[i], float3(0, 0.012f, 0), float3(0.078f, 0.076f, 0.040f), info.fur);
                    MakeBall(m_ears[i], float3(0, 0.012f, 0.014f), float3(0.046f, 0.044f, 0.020f), info.light);
                    break;
                case Species::Sheep:
                    MakeBall(m_ears[i], float3(0, 0.036f, 0), float3(0.042f, 0.090f, 0.026f), info.fur);
                    MakeBall(m_ears[i], float3(0, 0.038f, 0.008f), float3(0.024f, 0.060f, 0.016f), kCheek);
                    break;
                case Species::Penguin:
                case Species::Bird: MakeBall(m_ears[i], float3(0, 0.022f, 0), float3(0.016f, 0.050f, 0.016f), info.fur); break;
            }
        }

        // 手（鳥は羽）
        const std::uint32_t wing = penguin ? info.fur : 0x8A7A78;
        for(int i = 0; i < 2; ++i) {
            m_paws[i] = MakeBall(m_root, float3(0, 0, 0), bird ? float3(0.050f, 0.034f, 0.060f) : float3(0.056f, 0.046f, 0.056f), bird ? wing : info.fur);
            m_arms[i] = MakeBall(m_root, float3(0, 0, 0), float3(0.046f, 0.046f, 0.1f), bird ? wing : coat);
        }
        PutAway();
        Update(0.0f);
    }

    void Mascot::SitAt(int seat) {
        m_seat = seat;
        const float yaw = -kPi * 0.5f * static_cast<float>(seat);
        PlaceAt(Rotate(quaternion::rotation_y(yaw), float3(0, 0, kSeatZ)) + float3(0, Dim::TableTop, 0), yaw);
    }

    void Mascot::PlaceAt(const float3& position, float yaw) { Set(m_root, position, quaternion::rotation_y(yaw), float3(1, 1, 1)); }

    void Mascot::PutAway() { PlaceAt(float3(0, -50.0f, 0), 0.0f); }

    void Mascot::React(Mood mood, float seconds) {
        m_mood     = mood;
        m_moodTime = 0.0f;
        m_moodLeft = seconds;
    }

    void Mascot::ResetMood() { React(Mood::Neutral, 0.0f); }

    void Mascot::ShowTell(Character::TellKind kind, float seconds) {
        m_tell       = kind;
        m_tellTime   = -kTellDelay;
        m_tellLength = seconds;
        m_talk       = 0.0f;
    }

    void Mascot::PlayDiscard() { m_discard = 0.0f; }

    void Mascot::LookToward(int seat) {
        const int relative = seat < 0 ? 0 : ((seat - m_seat) % 4 + 4) % 4;
        // 次の手番の人は右隣、前の人は左隣
        m_lookTarget = relative == 1 ? 0.55f : relative == 3 ? -0.55f : 0.0f;
    }

    void Mascot::PlaceArm(int side, const float3& paw, float bodyY) {
        const float  s = side == 0 ? -1.0f : 1.0f;
        const float3 shoulder(s * 0.095f, 0.045f + bodyY, 0.03f);
        const float3 d   = paw - shoulder;
        const float  dx = float(d.x), dy = float(d.y), dz = float(d.z);
        const float  flat   = std::sqrt(dx * dx + dz * dz);
        const float  length = std::sqrt(flat * flat + dy * dy);
        const quaternion aim = Compose(quaternion::rotation_y(std::atan2(dx, dz)), quaternion::rotation_x(-std::atan2(dy, flat)));
        Set(m_paws[side].entity, paw, kIdentity, m_paws[side].scale);
        Set(m_arms[side].entity, Mix(shoulder, paw, 0.5f), aim, float3(m_arms[side].scale.x, m_arms[side].scale.y, length + 0.02f));
    }

    void Mascot::Update(float deltaTime) {
        if(m_scene == nullptr) {
            return;
        }
        m_time += deltaTime;
        m_moodTime += deltaTime;
        if(m_mood != Mood::Neutral && (m_moodLeft -= deltaTime) <= 0.0f) {
            m_mood = Mood::Neutral;
        }
        // くせ：ふだんの動きに重ねる強さ（0〜1）。設定の「動き」を控えめにしても、読めるように弱めない
        float tell = 0.0f;
        if(m_tellLength > 0.0f) {
            m_tellTime += deltaTime;
            tell = Smooth(m_tellTime / 0.2f) * Smooth((m_tellLength - m_tellTime) / 0.3f);
            if(m_tellTime >= m_tellLength) {
                m_tellLength = 0.0f;
            }
        }
        using Character::TellKind;
        auto        showing = [&](TellKind kind) { return m_tell == kind ? tell : 0.0f; };
        const float freeze  = showing(TellKind::Freeze);
        const float bounce  = showing(TellKind::BodyBounce);
        const float away    = showing(TellKind::LookAway);
        const float munch   = showing(TellKind::Munch);
        m_time -= deltaTime * freeze;    // 呼吸や揺れも止める
        const float amount = UI::Motion::Amount();
        const float t      = m_time + m_phase;

        // 気分ごとの目標の姿勢
        float pitch = 0.10f, tilt = 0.0f, lean = 0.0f, raise = 0.0f, eye = 1.0f, open = 0.0f, droop = 0.0f, hop = 0.0f, shake = 0.0f;
        switch(m_mood) {
            case Mood::Thinking: tilt = 0.20f, pitch = 0.20f; break;
            case Mood::Excited:
                lean = 0.20f, pitch = -0.05f, eye = 1.12f, open = 0.7f;
                shake = std::sin(m_moodTime * 34.0f) * 0.004f * std::max(0.0f, 1.0f - m_moodTime * 1.5f);
                break;
            case Mood::Happy:
                pitch = -0.12f, raise = 1.0f, eye = 0.22f, open = 1.0f;
                tilt  = std::sin(m_moodTime * 9.0f) * 0.12f;
                hop   = std::abs(std::sin(m_moodTime * 9.0f)) * 0.045f;
                break;
            case Mood::Sad: pitch = 0.45f, eye = 0.45f, droop = 1.0f, lean = 0.08f; break;
            case Mood::Surprised:
                pitch = -0.15f, eye = 1.35f, open = 1.3f, raise = 0.35f, lean = -0.08f;
                hop   = m_moodTime < 0.35f ? std::sin(m_moodTime / 0.35f * kPi) * 0.06f : 0.0f;
                break;
            case Mood::Relaxed: pitch = 0.02f, eye = 0.25f, lean = -0.05f, droop = 0.25f, tilt = std::sin(m_moodTime * 1.4f) * 0.13f; break;
            default: break;
        }
        if(m_talk > 0.0f) {
            m_talk -= deltaTime;
            open = std::max(open * 0.4f, std::abs(std::sin(m_time * 11.0f)) * 1.1f);
        }
        hop *= 0.4f + 0.6f * amount;
        hop += std::abs(std::sin(m_tellTime * 8.0f)) * 0.022f * bounce;
        pitch += -0.22f * away;
        eye += 0.18f * freeze;

        const float follow = 1.0f - std::exp(-deltaTime * 9.0f);
        auto        chase  = [follow](float& value, float target) { value += (target - value) * follow; };
        chase(m_look, m_lookTarget + (m_lookTarget > 0.0f ? -0.75f : 0.75f) * away);
        chase(m_pitch, pitch);
        chase(m_tilt, tilt);
        chase(m_raise, raise);
        chase(m_eye, eye);
        m_open += (open - m_open) * (1.0f - std::exp(-deltaTime * 22.0f));    // 口は話す速さに付いていけるよう早めに
        chase(m_droop, droop);

        // 打牌：手を河へ伸ばして戻す
        float reach = 0.0f;
        if(m_discard >= 0.0f) {
            m_discard += deltaTime;
            const float p = m_discard / kDiscard;
            reach         = p < 0.45f ? Smooth(p / 0.45f) : 1.0f - Smooth((p - 0.45f) / 0.55f);
            if(p >= 1.0f) {
                m_discard = -1.0f;
            }
        }
        chase(m_lean, lean + reach * 0.22f);

        // 体：呼吸でふくらみ、ゆっくり左右に揺れる
        const float breath = std::sin(t * 2.1f) * amount;
        const float sway   = std::sin(t * 0.9f) * 0.025f * amount + std::sin(m_tellTime * 8.0f) * 0.16f * bounce;
        Set(m_torso, float3(shake, hop, 0), Compose(quaternion::rotation_z(sway), quaternion::rotation_x(m_lean)), float3(1, 1, 1));
        Set(m_body.entity, m_body.position, kIdentity, float3(m_body.scale.x * (1.0f + breath * 0.012f), m_body.scale.y * (1.0f + breath * 0.02f), m_body.scale.z));

        const quaternion headTurn = Compose(quaternion::rotation_y(m_look + std::sin(t * 0.55f) * 0.06f * amount),
                                            Compose(quaternion::rotation_x(m_pitch), quaternion::rotation_z(m_tilt + std::sin(t * 1.3f) * 0.03f * amount)));
        Set(m_head, float3(0, kHeadY + breath * 0.003f, 0.012f), headTurn, float3(1, 1, 1));

        // 目：まばたき
        m_blink = freeze > 0.0f ? std::max(m_blink, 0.8f) : m_blink - deltaTime;    // 止まっているあいだは、まばたきもしない
        float blink = 1.0f;
        if(m_blink < 0.14f) {
            blink = std::abs(m_blink - 0.07f) / 0.07f;
            if(m_blink <= 0.0f) {
                m_blink = 2.4f + std::fmod(m_time * 7.3f + m_phase, 2.6f);
            }
        }
        const float eyeY = std::max(0.12f, m_eye * std::min(1.0f, blink));
        for(int i = 0; i < 2; ++i) {
            const float wide = m_eye < 0.4f ? 1.25f : 1.0f;    // 笑って細めた目は横に広い
            const float3 aside((m_lookTarget > 0.0f ? -0.012f : 0.012f) * away, 0.006f * away, 0);
            Set(m_eyes[i].entity, m_eyes[i].position + aside, kIdentity, float3(m_eyes[i].scale.x * wide, m_eyes[i].scale.y * eyeY, m_eyes[i].scale.z));
            const float glint = eyeY > 0.4f ? 1.0f : 0.0001f;
            Set(m_glints[i].entity, m_glints[i].position + aside * 1.3f, kIdentity, m_glints[i].scale * glint);
        }
        // もぐもぐ：口を閉じたり開いたりしながら、左右にも動かす
        const float chew = m_open + (0.35f + 0.65f * std::abs(std::sin(m_tellTime * 7.0f))) * munch;
        Set(m_mouth.entity, m_mouth.position + float3(std::sin(m_tellTime * 7.0f) * 0.010f * munch, -0.006f * chew, 0.002f * munch), kIdentity,
            float3(m_mouth.scale.x * (1.0f + 0.3f * chew + 0.5f * munch), m_mouth.scale.y + 0.017f * chew, m_mouth.scale.z));

        // 耳：根もとから揺れ、落ち込むと垂れる
        for(int i = 0; i < 2; ++i) {
            const float s = i == 0 ? -1.0f : 1.0f;
            float3      root(s * 0.045f, 0.155f, 0.0f);
            float       spread = 0.12f, fall = 1.1f;
            if(m_species == Character::Species::Cat) {
                root = float3(s * 0.070f, 0.148f, 0.0f), spread = 0.25f, fall = 0.35f;
            } else if(m_species == Character::Species::Bear) {
                root = float3(s * 0.088f, 0.145f, 0.0f), spread = 0.30f, fall = 0.25f;
            } else if(m_species == Character::Species::Sheep) {
                root = float3(s * 0.108f, 0.095f, 0.010f), spread = 1.75f, fall = 0.6f;
            } else if(m_species == Character::Species::Bird || m_species == Character::Species::Penguin) {
                root = float3(s * 0.010f, 0.165f, 0.0f), spread = 0.35f, fall = 0.5f;
            }
            const float flick = std::sin(t * 1.7f + s) * 0.05f * amount - hop * 3.0f;
            // くせ：2回ずつぴくぴくする／本人の右の耳だけ、ぱたんと折れる
            const float beat   = std::fmod(std::max(m_tellTime, 0.0f), 0.9f);
            const float twitch = beat < 0.45f ? std::abs(std::sin(beat / 0.45f * kPi * 2.0f)) * 0.75f * showing(TellKind::EarTwitch) : 0.0f;
            const float fold   = i == 1 ? 1.45f * showing(TellKind::EarFold) : 0.0f;
            Set(m_ears[i], root, quaternion::rotation_z(-s * (spread + m_droop * fall + flick + twitch + fold)), float3(1, 1, 1));
        }

        // 手：ふだんは卓の縁に置き、うれしいと上げる
        for(int i = 0; i < 2; ++i) {
            const float  s = i == 0 ? -1.0f : 1.0f;
            const float3 rest(s * 0.095f, 0.035f + std::max(0.0f, std::sin(t * 1.1f + s)) * 0.004f * amount, 0.135f);
            const float3 up(s * 0.165f, 0.190f + hop, 0.055f);
            float3       paw = Mix(rest, up, m_raise);
            if(i == 1 && reach > 0.0f) {
                const float3 river(0.02f, 0.060f + std::sin(reach * kPi) * 0.05f, 0.40f);
                paw = Mix(paw, river, reach);
            }
            PlaceArm(i, paw, hop);
        }
    }
}    // namespace Mahjong::View
