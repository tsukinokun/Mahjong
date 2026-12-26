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

        //! 押すか降りるか。true なら降りる
        bool ShouldFold(const Round& round, int seat, int shanten) const;
        //! 鳴いた後の手に役が見込めるか
        bool CallHasYakuPath(const Round& round, int seat, const Action& call) const;

        CpuProfile                  m_profile;
        Tsukino::Core::Math::Random m_random;
    };

    //! その牌をリーチ者たちへ切る危険度（0 = 現物 … 大きいほど危ない）。リーチ者がいなければ 0
    int DangerOf(const Round& round, int seat, TileType type);
}    // namespace Mahjong::AI
