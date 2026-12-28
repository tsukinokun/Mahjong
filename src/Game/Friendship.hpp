//-------------------------------------------------------------
//! @file    Friendship.hpp
//! @brief   キャラクターとの仲良し度（半荘を打つと増え、レベルが上がるとおはなしがひらく）
//!
//! エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include <map>
#include <string>

namespace Mahjong::Game {
    inline constexpr int kMaxFriendLevel = 6;    //!< おはなしの数と同じ（レベル n で n 話目がひらく）

    //! 仲良し度 → レベル（1〜kMaxFriendLevel）
    int FriendLevel(int points);
    //! 次のレベルまでに要る仲良し度（最大なら 0）
    int PointsToNextLevel(int points);
    //! いっしょに半荘を打った自分のキャラが増える量（順位は 1〜4）
    int PartnerGain(int rank);
    //! 同じ卓で打った相手が増える量
    int RivalGain();
    //! 一局戦で増える量（自分のキャラ、相手）
    inline constexpr int kSingleRoundGain      = 2;
    inline constexpr int kSingleRoundRivalGain = 1;

    struct Bond {
        int      points = 0;
        unsigned read   = 0;    // 読んだおはなし（下の桁から 1話目）
    };

    class FriendshipBook {
    public:
        const Bond& Of(const std::string& characterId) const;
        int         Level(const std::string& characterId) const { return FriendLevel(Of(characterId).points); }
        //! 増やす。レベルが上がったら true
        bool Add(const std::string& characterId, int points);

        bool IsUnlocked(const std::string& characterId, int episode) const { return episode < Level(characterId); }
        bool IsRead(const std::string& characterId, int episode) const { return (Of(characterId).read >> episode & 1u) != 0; }
        void MarkRead(const std::string& characterId, int episode) { m_bonds[characterId].read |= 1u << episode; }
        //! ひらいているのに、まだ読んでいないおはなしがあるか
        bool HasNewStory(const std::string& characterId) const;

        //! 読み込む（無ければ空。読めない行は飛ばす）
        static FriendshipBook Load(const std::string& path = "Saved/Friendship.ini");
        //! 保存する（フォルダが無ければ作る。途中で落ちても前の記録が残るよう、別名で書いてから入れ替える）
        bool Save(const std::string& path = "Saved/Friendship.ini") const;

    private:
        std::map<std::string, Bond> m_bonds;
    };
}    // namespace Mahjong::Game
