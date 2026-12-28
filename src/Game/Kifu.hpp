//-------------------------------------------------------------
//! @file    Kifu.hpp
//! @brief   牌譜（1つの対局を、始めから終わりまで打ち直すための記録）
//!
//! 山はルールと種だけで決まるので、選ばれた行動の列を残せば、全部の局を同じように打ち直せる。
//! エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Match.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace Mahjong::Game {
    struct Kifu {
        RuleConfig                   rules;
        std::uint64_t                seed      = 0;
        std::array<int, kMaxPlayers> cast{};             // 席の順のキャラの番号
        int                          humanSeat = 0;
        std::string                  date;               // "2026-12-28 21:05"
        std::string                  challenge;          // 挑戦状の id（ふつうの対局は空）
        bool                         favorite  = false;
        std::array<int, kMaxPlayers> points{};           // 最終の持ち点
        int                          rank      = 0;      // 人の順位
        std::vector<Action>          actions;            // 受け付けた順（見送りも含む）
    };

    std::string         WriteKifu(const Kifu& kifu);
    //! 形がこわれていれば無し（打ち直せるかは CanReplay で確かめる）
    std::optional<Kifu> ReadKifu(const std::string& text);

    //-------------------------------------------------------------
    //! @class   KifuPlayer
    //! @brief   牌譜のとおりに、1手ずつ打ち直す
    //-------------------------------------------------------------
    class KifuPlayer {
    public:
        //! kifu は、使い終わるまで残しておくこと。始めの局の配牌まで進む
        explicit KifuPlayer(const Kifu& kifu);

        const Match& GetMatch() const { return *m_match; }
        Round&       CurrentRound() { return m_match->CurrentRound(); }
        //! 打ち終わった行動の数
        int          Position() const { return m_position; }
        //! 次の行動。局が終わっているか、もう無ければ nullptr
        const Action* Next() const;
        //! 次の行動を打つ。打てなければ false（牌譜がこわれている）
        bool         Step();
        //! 終わった局の点を入れて、次の局の配牌まで進める。対局が終わったら false
        bool         NextRound();

    private:
        const Kifu*            m_kifu;
        std::unique_ptr<Match> m_match;
        int                    m_position = 0;
    };

    //! 最後まで打ち直して、最終の点が記録と合うか
    bool CanReplay(const Kifu& kifu);

    //-------------------------------------------------------------
    // 保存（Saved/Kifu/ に1対局1ファイル）
    //-------------------------------------------------------------
    inline constexpr int kKifuRecent    = 30;    // お気に入りでない物は、新しい順にここまで残す
    inline constexpr int kKifuFavorites = 30;    // お気に入りにできる数

    struct KifuEntry {
        std::string path;
        Kifu        kifu;
    };
    //! 残っている牌譜（新しい順）
    std::vector<KifuEntry> ListKifu(const std::string& folder = "Saved/Kifu");
    //! 新しく残して、古い物を片づける。残した場所を返す（書けなければ空）
    std::string            StoreKifu(const Kifu& kifu, const std::string& folder = "Saved/Kifu");
    //! お気に入りを付け外しする。いっぱいで付けられないか、書けなければ false
    bool                   SetFavorite(KifuEntry& entry, bool favorite, const std::string& folder = "Saved/Kifu");
}    // namespace Mahjong::Game
