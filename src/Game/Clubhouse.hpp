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

        //! 挑戦状の賞品をもらう。もう持っている・賞品でないなら false
        bool Win(const std::string& id);

        //! その場所に置いてある家具の id（何も無ければ空）
        const std::string& At(Spot spot) const { return m_spots[static_cast<int>(spot)]; }
        //! 置く。同じ家具が別の場所にあれば移す。id が空なら片づける。持っていない・種類が合わないなら false
        bool Put(Spot spot, const std::string& id);
        //! その子の大好きな家具が飾ってある場所（部屋の8か所の順）
        std::vector<Spot> FavoriteSpots(const std::string& characterId) const;
        //! その子の大好きな家具が飾ってあるか
        bool HasFavoriteOf(const std::string& characterId) const { return !FavoriteSpots(characterId).empty(); }

        //! そのテーマの家具を、いくつ飾っているか（壁紙と床も数える）
        int ThemeCount(Theme theme) const;
        //! kThemeNeeds 個そろっているテーマ（無ければ None。2つそろっていれば先のもの）
        Theme CurrentTheme() const;
        //! これまでに一度でもそろえたテーマ
        const std::set<Theme>& FinishedThemes() const { return m_finishedThemes; }
        //! いまの部屋でかなえられるお願いか（家具を持っていないテーマのお願いは出さない）
        bool CanAsk(const Request& request) const;

        //! 飾り付けの控え（0〜kLayoutCount-1）
        static constexpr int kLayoutCount = 3;
        void SaveLayout(int slot) { m_layouts.at(slot) = m_spots; }
        bool HasLayout(int slot) const { return LayoutSize(slot) > 0; }
        int  LayoutSize(int slot) const;    // 飾ってある数
        //! 控えのとおりに飾る。空の控えなら何も変えずに false
        bool UseLayout(int slot);

        //! いまのお願い
        const Request& CurrentRequest() const { return *FindRequest(m_request); }
        //! 半荘のおみやげを受け取り、お願いを新しくする
        //! away は、まだ来ていない子（その子のお願いは出さない）
        MatchReward Receive(const MatchTally& tally, std::uint64_t seed, const std::set<std::string>& away = {});
        //! 挑戦状の半荘と、一局戦のおみやげを受け取る（お願いは、そのまま残る）
        MatchReward ReceiveChallenge(const MatchTally& tally);
        //! これまでに和了った役満の名前
        const std::set<std::string>& Keepsakes() const { return m_keepsakes; }

        //! 読み込む（無ければ始めたばかりの部屋。読めない行は飛ばす）
        static Clubhouse Load(const std::string& path = "Saved/Clubhouse.ini");
        //! 保存する（途中で落ちても前の記録が残るよう、別名で書いてから入れ替える）
        bool Save(const std::string& path = "Saved/Clubhouse.ini") const;

    private:
        //! 飾り付けが変わった。そろったテーマを記録する
        void NoteTheme();

        using Layout = std::array<std::string, kSpotCount>;
        Materials                           m_materials{};
        std::set<std::string>               m_owned;
        Layout                              m_spots;
        std::array<Layout, kLayoutCount>    m_layouts;
        std::set<Theme>                     m_finishedThemes;
        std::string                         m_request = kFirstRequest;    // 必ず一覧にある id
        std::set<std::string>               m_keepsakes;
    };
}    // namespace Mahjong::Game
