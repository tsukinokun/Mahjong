//-------------------------------------------------------------
//! @file    Tell.hpp
//! @brief   くせ（読みのヒント）を出すかどうかを決める
//!
//! リーチせずにテンパイしている子は、打牌のあとに自分だけのくせが出ることがある。
//! 手の内が漏れるのは、このくせだけ（セリフは漏らさない）。テンパイでなくてもたまに出るので、必ず当たる
//! 情報にはならず、待ち牌は決して示さない。対局を見るだけで、山・CPU の判断・CPU の乱数には触れない。
//-------------------------------------------------------------
#pragma once
#include "Character/Characters.hpp"
#include "Mahjong/Round.hpp"

#include <Tsukino/Core/Math/Random.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Mahjong::Character {
    enum class TellKind {
        EarTwitch,     //!< 耳がぴくぴくする
        Freeze,        //!< まばたきせずに、ぴたっと止まる
        BodyBounce,    //!< 体が左右にはずむ
        EarFold,       //!< 片方の耳だけ折れる
        LookAway,      //!< 目線を卓からそらす
        Munch,         //!< 口がもぐもぐする
        TailSway,      //!< しっぽが大きくゆれる
        CheekPaw,      //!< ほおに手を当てる
        ThroatPuff,    //!< のどがふくらむ
        QuillRaise,    //!< 針が逆立つ
    };

    inline constexpr float kTellChance        = 0.50f;    // テンパイしていて、打牌ごとに出る割合
    inline constexpr float kTellChanceRelaxed = 0.80f;    // 部屋に好きな家具があるとき
    inline constexpr float kTellChanceFalse   = 0.05f;    // テンパイでなくても出る割合
    inline constexpr int   kTellNoteLevel     = 2;        // 「くせノート」に載る仲良しレベル

    TellKind TellOf(Species species);
    //! くせノートの文
    std::string TellNote(Species species);

    //! リーチせずにテンパイしているか（鳴いた手も含む）。打牌のあとの手で見る
    bool IsHiddenTenpai(const Round& round, int seat);

    class TellDice {
    public:
        //! relaxed は席の順で、その子の好きな家具が部屋にあるか
        void Reset(std::uint64_t seed, const std::vector<bool>& relaxed);
        //! 確かめる用。打牌のたびに必ず出す
        void SetAlways(bool always) { m_always = always; }

        bool Roll(int seat, bool hiddenTenpai);
        //! 打牌のあとに呼ぶ。くせを出すなら true。リーチしている子は出さない
        bool RollAfterDiscard(const Round& round, int seat);

    private:
        Tsukino::Core::Math::Random m_random;
        std::vector<bool>           m_relaxed;
        bool                        m_always = false;
    };
}    // namespace Mahjong::Character
