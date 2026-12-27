//-------------------------------------------------------------
//! @file    CpuPlayer.hpp
//! @brief   CPU の思考
//!
//! 打牌: 向聴数 → 有効牌の枚数 → 牌の価値（字牌・端牌を先に切り、ドラ・赤は残す）の順で選ぶ。
//! 押し引き: リーチ者がいて手が遠ければ、安全な牌（現物 → 字牌 → 筋）から切る。
//! 鳴き: 鳴いた後に役（役牌・断幺九・染め手）が見込め、向聴数が下がるときだけ。
//! 打ち方の個性は CpuProfile にまとめ、後でキャラクターと結び付ける。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Action.hpp"
#include "Mahjong/Round.hpp"

#include <Tsukino/Core/Math/Random.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace Mahjong::AI {
    //-------------------------------------------------------------
    //! @struct  CpuProfile
    //! @brief   CPU の打ち方の個性
    //-------------------------------------------------------------
    struct CpuProfile {
        std::string name           = "CPU";
        float       aggression     = 0.5f;    // 0 = すぐ降りる、1 = ほとんど降りない
        float       callTendency   = 0.5f;    // 鳴ける条件がそろったときに鳴く割合
        float       riichiTendency = 0.9f;    // 聴牌したときにリーチする割合
    };

    //! キャラクターごとの打ち方（並びは Character::AllCharacters() と同じ）
    std::vector<CpuProfile> DefaultProfiles();

    class CpuPlayer {
    public:
        CpuPlayer(CpuProfile profile, std::uint64_t seed);

        //! legal から1つ選ぶ（legal は Round::LegalActions(seat) の結果。空でないこと）
        Action Decide(const Round& round, int seat, const std::vector<Action>& legal);

        const CpuProfile& Profile() const { return m_profile; }

    private:
        Action DecideSelfTurn(const Round& round, int seat, const std::vector<Action>& legal);
        Action DecideResponse(const Round& round, int seat, const std::vector<Action>& legal);

        CpuProfile                  m_profile;
        Tsukino::Core::Math::Random m_random;
    };

    //! その牌をリーチ者たちへ切る危険度（0 = 現物 … 大きいほど危ない）。リーチ者がいなければ 0
    //! countPassed なら、リーチの後にほかの人が切って通った牌も現物に数える（助言で使う。CPU は数えない）
    int DangerOf(const Round& round, int seat, TileType type, bool countPassed = false);
    //! 危ない相手（リーチ者、または3副露以上）がいるか
    bool HasThreat(const Round& round, int seat);

    //-------------------------------------------------------------
    // 打牌の評価（CPU と、人への助言 Adviser で同じものを使う）。見えている牌だけで決める
    //-------------------------------------------------------------
    struct DiscardOption {
        Action action;
        int    shanten = 99;    // 切った後の向聴数
        int    ukeire  = 0;     // 有効牌の残り枚数（向聴数が最小のものだけ数える。テンパイなら待ちの枚数）
        int    value   = 0;     // 手に残したい度合い
        int    danger  = 0;     // DangerOf の値
    };
    //! legal の打牌をすべて調べる
    std::vector<DiscardOption> EvaluateDiscards(const Round& round, int seat, const std::vector<Action>& legal, bool countPassed = false);
    //! 一番進んだ形の向聴数（空なら 99）
    int BestShanten(const std::vector<DiscardOption>& options);
    //! 切る牌を選ぶ（空なら nullptr）。fold なら一番安全な牌
    const DiscardOption* PickDiscard(const std::vector<DiscardOption>& options, bool fold);
    //! 鳴き（ポン・チー）の評価
    struct CallOption {
        Action action;
        int    shanten  = 99;       // 鳴いて1枚切った後の向聴数
        bool   yakuPath = false;    // 役（役牌・断幺九・染め手）が見込めるか
        bool   yakuhai  = false;    // 役牌のポンか
    };
    std::vector<CallOption> EvaluateCalls(const Round& round, int seat, const std::vector<Action>& legal);

    //! 北を抜くなら、その行動（抜けない・抜かない方がよいなら nullptr）。bestShanten は切った後の一番進んだ向聴数、fold は降りているか
    const Action* PickKita(const Round& round, int seat, const std::vector<Action>& legal, int bestShanten, bool fold);

    //! 押すか降りるか。true なら降りる（aggression は CpuProfile と同じ 0〜1）
    bool ShouldFold(const Round& round, int seat, int shanten, float aggression);
}    // namespace Mahjong::AI
