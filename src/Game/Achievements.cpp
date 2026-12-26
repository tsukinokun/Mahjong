//-------------------------------------------------------------
//! @file    Achievements.cpp
//! @brief   実績の一覧と、お礼の受け取り
//-------------------------------------------------------------
#include "Game/Achievements.hpp"

#include "Game/Arrivals.hpp"

#include "Character/Characters.hpp"

#include <algorithm>

namespace Mahjong::Game {
    namespace {
        int Owned(const Progress& p) {
            const auto& all = AllFurniture();
            return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const Furniture& f) { return p.club.Owns(f.id); }));
        }

        int Decorated(const Progress& p) {
            int count = 0;
            for(int i = 0; i < kFurnitureSpots; ++i) {
                count += p.club.At(static_cast<Spot>(i)).empty() ? 0 : 1;
            }
            return count;
        }

        //! いま部屋に遊びに来ている子の数
        int Visitors(const Progress& p) {
            const auto& all = Character::AllCharacters();
            return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const auto& c) { return p.club.HasFavoriteOf(c.id) && HasArrived(c.id, p); }));
        }

        template <int Level>
        int FriendsAt(const Progress& p) {
            const auto& all = Character::AllCharacters();
            return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const auto& c) { return p.friends.Level(c.id) >= Level; }));
        }

        int StoriesRead(const Progress& p) {
            int count = 0;
            for(const auto& c : Character::AllCharacters()) {
                for(int episode = 0; episode < kMaxFriendLevel; ++episode) {
                    count += p.friends.IsRead(c.id, episode) ? 1 : 0;
                }
            }
            return count;
        }
    }    // namespace

    const std::vector<Achievement>& AllAchievements() {
        static const std::vector<Achievement> kAll = {
            {"Match1", "はじめの半荘", "半荘を1回打つ", 1, Material::Yarn, 5, [](const Progress& p) { return p.records.matches; }},
            {"Match10", "すっかり常連", "半荘を10回打つ", 10, Material::Yarn, 8, [](const Progress& p) { return p.records.matches; }},
            {"Match30", "もふもふ荘の顔", "半荘を30回打つ", 30, Material::Button, 8, [](const Progress& p) { return p.records.matches; }},
            {"Match100", "もふもふ荘の主", "半荘を100回打つ", 100, Material::Star, 12, [](const Progress& p) { return p.records.matches; }},
            {"Win1", "はじめての和了", "1回 和了る", 1, Material::Nut, 4, [](const Progress& p) { return p.records.wins; }},
            {"Win50", "和了じょうず", "50回 和了る", 50, Material::Ribbon, 6, [](const Progress& p) { return p.records.wins; }},
            {"Win200", "和了の名人", "200回 和了る", 200, Material::Glass, 10, [](const Progress& p) { return p.records.wins; }},
            {"Top1", "はじめての1位", "1位になる", 1, Material::Ribbon, 4, [](const Progress& p) { return p.records.ranks[0]; }},
            {"Top10", "てっぺん大好き", "10回 1位になる", 10, Material::Glass, 8, [](const Progress& p) { return p.records.ranks[0]; }},
            {"Streak2", "波にのってる", "2回つづけて1位になる", 2, Material::Glass, 5, [](const Progress& p) { return p.records.bestStreak; }},
            {"Streak3", "だれも止めない", "3回つづけて1位になる", 3, Material::Star, 8, [](const Progress& p) { return p.records.bestStreak; }},
            {"Riichi30", "棒をならべて", "30回 リーチする", 30, Material::Star, 5, [](const Progress& p) { return p.records.riichis; }},
            {"Riichi100", "リーチざんまい", "100回 リーチする", 100, Material::Star, 10, [](const Progress& p) { return p.records.riichis; }},
            {"Ippatsu5", "いっぱつ屋さん", "一発で5回 和了る", 5, Material::Star, 6, [](const Progress& p) { return p.records.yakuWins[static_cast<int>(Yaku::Ippatsu)]; }},
            {"Open20", "にぎやかな手", "鳴いて20回 和了る", 20, Material::Nut, 6, [](const Progress& p) { return p.records.openWins; }},
            {"Tsumo20", "自分でひくもん", "ツモで20回 和了る", 20, Material::Button, 6, [](const Progress& p) { return p.records.tsumoWins; }},
            {"Mangan10", "まんぷく満貫", "満貫いじょうで10回", 10, Material::Ribbon, 6, [](const Progress& p) { return p.records.manganWins; }},
            {"Haneman5", "ぴょんと跳満", "跳満いじょうで5回", 5, Material::Glass, 6, [](const Progress& p) { return p.records.hanemanWins; }},
            {"Baiman1", "ふかふか倍満", "倍満いじょうで1回", 1, Material::Button, 8, [](const Progress& p) { return p.records.baimanWins; }},
            {"Yakuman1", "でんせつの夜", "役満を和了る", 1, Material::Star, 15, [](const Progress& p) {
                 int count = 0;
                 for(int i = 0; i < kYakuCount; ++i) {
                     count += IsYakuman(static_cast<Yaku>(i)) ? p.records.yakuWins[i] : 0;
                 }
                 return count;
             }},
            {"Yaku10", "図鑑のはじまり", "役を10種類 集める", 10, Material::Ribbon, 5, [](const Progress& p) { return p.records.FoundYaku(); }},
            {"Yaku15", "図鑑のなかほど", "役を15種類 集める", 15, Material::Button, 6, [](const Progress& p) { return p.records.FoundYaku(); }},
            {"Yaku20", "役ものしり", "役を20種類 集める", 20, Material::Glass, 8, [](const Progress& p) { return p.records.FoundYaku(); }},
            {"Yaku25", "役はかせ", "役を25種類 集める", 25, Material::Star, 12, [](const Progress& p) { return p.records.FoundYaku(); }},
            {"Safe1", "とおせんぼ", "振り込まずに終わる", 1, Material::Glass, 4, [](const Progress& p) { return p.records.safeMatches; }},
            {"Safe10", "てっぺきの守り", "振り込まずに10回終わる", 10, Material::Glass, 8, [](const Progress& p) { return p.records.safeMatches; }},
            {"Points40", "ほくほくの点棒", "40000点いじょうで終わる", 40000, Material::Button, 4, [](const Progress& p) { return p.records.topPoints; }},
            {"Points60", "点棒のおふとん", "60000点いじょうで終わる", 60000, Material::Button, 10, [](const Progress& p) { return p.records.topPoints; }},
            {"Request3", "おねがい聞くよ", "お願いを3つかなえる", 3, Material::Nut, 5, [](const Progress& p) { return p.records.requests; }},
            {"Request10", "たよれるひと", "お願いを10こかなえる", 10, Material::Ribbon, 8, [](const Progress& p) { return p.records.requests; }},
            {"Request30", "みんなの味方", "お願いを30こかなえる", 30, Material::Glass, 12, [](const Progress& p) { return p.records.requests; }},
            {"Own3", "お部屋づくり", "家具を3つ作る", 3, Material::Yarn, 6, Owned},
            {"Own10", "こだわりの部屋", "家具を10こ作る", 10, Material::Nut, 8, Owned},
            {"Own18", "家具やさん", "家具を18こ作る", 18, Material::Button, 10, Owned},
            {"Spots8", "ぜんぶかざった", "8か所すべてに飾る", 8, Material::Ribbon, 6, Decorated},
            {"Visitors3", "お客さまいっぱい", "3匹が遊びに来る", 3, Material::Yarn, 10, Visitors},
            {"Friend2", "なかよしの芽", "1匹と仲良しレベル2", 1, Material::Yarn, 5, FriendsAt<2>},
            {"FriendMax", "いちばんの相棒", "1匹と仲良しレベル4", 1, Material::Star, 10, FriendsAt<4>},
            {"FriendAll", "みんなともだち", "6匹と仲良しレベル2", 6, Material::Nut, 10, FriendsAt<2>},
            {"Story10", "おはなし好き", "おはなしを10話 読む", 10, Material::Ribbon, 8, StoriesRead},
        };
        return kAll;
    }

    int CountClaimable(const Progress& progress) {
        const auto& all = AllAchievements();
        return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const Achievement& a) { return !progress.records.claimed.contains(a.id) && a.IsMet(progress); }));
    }

    bool Claim(const Achievement& achievement, Records& records, Clubhouse& club, const FriendshipBook& friends) {
        if(records.claimed.contains(achievement.id) || !achievement.IsMet(Progress{records, club, friends})) {
            return false;
        }
        records.claimed.insert(achievement.id);
        club.Add(achievement.reward, achievement.count);
        return true;
    }
}    // namespace Mahjong::Game
