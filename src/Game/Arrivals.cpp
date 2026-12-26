//-------------------------------------------------------------
//! @file    Arrivals.cpp
//! @brief   あとからやって来る子たちの条件
//-------------------------------------------------------------
#include "Game/Arrivals.hpp"

#include "Character/Characters.hpp"

#include <algorithm>

namespace Mahjong::Game {
    const std::vector<Arrival>& AllArrivals() {
        static const std::vector<Arrival> kAll = {
            {"Kohaku", "役の図鑑を15種類 集めると会えるよ", 15, [](const Progress& p) { return p.records.FoundYaku(); }},
            {"Rin", "家具を20こ 作ると会えるよ", 20, [](const Progress& p) {
                 const auto& all = AllFurniture();
                 return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const Furniture& f) { return p.club.Owns(f.id); }));
             }},
            {"Ame", "2匹と仲良しレベル3になると会えるよ", 2, [](const Progress& p) {
                 const auto& all = Character::AllCharacters();
                 return static_cast<int>(std::count_if(all.begin(), all.end(), [&](const auto& c) { return p.friends.Level(c.id) >= 3; }));
             }},
            {"Togemaru", "お部屋のテーマを1つ そろえると会えるよ", 1, [](const Progress& p) { return static_cast<int>(p.club.FinishedThemes().size()); }},
        };
        return kAll;
    }

    const Arrival* FindArrival(const std::string& characterId) {
        const auto& all = AllArrivals();
        const auto  it  = std::find_if(all.begin(), all.end(), [&](const Arrival& a) { return a.id == characterId; });
        return it == all.end() ? nullptr : &*it;
    }

    bool HasArrived(const std::string& characterId, const Progress& progress) {
        const Arrival* arrival = FindArrival(characterId);
        return arrival == nullptr || arrival->value(progress) >= arrival->target;
    }

    std::set<std::string> AwayCharacters(const Progress& progress) {
        std::set<std::string> away;
        for(const Arrival& a : AllArrivals()) {
            if(a.value(progress) < a.target) {
                away.insert(a.id);
            }
        }
        return away;
    }
}    // namespace Mahjong::Game
