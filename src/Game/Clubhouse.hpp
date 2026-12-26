//-------------------------------------------------------------
//! @file    Clubhouse.hpp
//! @brief   「もふもふ荘」の記録（材料・持っている家具・飾り付け）。Saved/Clubhouse.ini に保存する
//!
//! エンジンには依存しない。
//-------------------------------------------------------------
#pragma once
#include "Game/Souvenir.hpp"

#include <array>
#include <set>
#include <string>

namespace Mahjong::Game {
    class Clubhouse {
    public:
        //! 始めたばかりの部屋。家具を2つほど作れる材料を持っている
        Clubhouse();

        int  Count(Material material) const { return m_materials[static_cast<int>(material)]; }
        void Add(Material material, int count);

        bool Owns(const std::string& id) const { return m_owned.contains(id); }
        //! 材料が足りて、まだ持っていないか
        bool CanMake(const Furniture& furniture) const;
        //! 材料を使って作る。作れなければ何も変えずに false
        bool Make(const std::string& id);

        //! その場所に置いてある家具の id（何も無ければ空）
        const std::string& At(Spot spot) const { return m_spots[static_cast<int>(spot)]; }
        //! 置く。同じ家具が別の場所にあれば移す。id が空なら片づける。持っていない・種類が合わないなら false
        bool Put(Spot spot, const std::string& id);
        //! その子の大好きな家具が飾ってある場所（部屋の8か所の順）
        std::vector<Spot> FavoriteSpots(const std::string& characterId) const;
        //! その子の大好きな家具が飾ってあるか
        bool HasFavoriteOf(const std::string& characterId) const { return !FavoriteSpots(characterId).empty(); }

        //! いまのお願い
        const Request& CurrentRequest() const { return *FindRequest(m_request); }
        //! 半荘のおみやげを受け取り、お願いを新しくする
        MatchReward Receive(const MatchTally& tally, std::uint64_t seed);
        //! これまでに和了った役満の名前
        const std::set<std::string>& Keepsakes() const { return m_keepsakes; }

        //! 読み込む（無ければ始めたばかりの部屋。読めない行は飛ばす）
        static Clubhouse Load(const std::string& path = "Saved/Clubhouse.ini");
        //! 保存する（途中で落ちても前の記録が残るよう、別名で書いてから入れ替える）
        bool Save(const std::string& path = "Saved/Clubhouse.ini") const;

    private:
        Materials                           m_materials{};
        std::set<std::string>               m_owned;
        std::array<std::string, kSpotCount> m_spots;
        std::string                         m_request = kFirstRequest;    // 必ず一覧にある id
        std::set<std::string>               m_keepsakes;
    };
}    // namespace Mahjong::Game
