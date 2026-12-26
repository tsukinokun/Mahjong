//-------------------------------------------------------------
//! @file    Friendship.cpp
//! @brief   キャラクターとの仲良し度の実装
//-------------------------------------------------------------
#include "Game/Friendship.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace Mahjong::Game {
    namespace {
        // 1位なら 18、4位でも 10 増える。2話目は約2回、4話目は約9回、最後の6話目は約23回の半荘でひらく
        constexpr int kLevelNeeds[kMaxFriendLevel] = {0, 20, 60, 120, 200, 300};
        constexpr int kPointsMax                   = 9999;
        constexpr int kRankBonus[]                 = {10, 6, 4, 2};
    }    // namespace

    int FriendLevel(int points) {
        int level = 1;
        while(level < kMaxFriendLevel && points >= kLevelNeeds[level]) {
            ++level;
        }
        return level;
    }

    int PointsToNextLevel(int points) {
        const int level = FriendLevel(points);
        return level >= kMaxFriendLevel ? 0 : kLevelNeeds[level] - points;
    }

    int PartnerGain(int rank) { return 8 + kRankBonus[std::clamp(rank, 1, 4) - 1]; }
    int RivalGain() { return 3; }

    const Bond& FriendshipBook::Of(const std::string& characterId) const {
        static const Bond kNone;
        const auto        it = m_bonds.find(characterId);
        return it == m_bonds.end() ? kNone : it->second;
    }

    bool FriendshipBook::Add(const std::string& characterId, int points) {
        Bond&     bond   = m_bonds[characterId];
        const int before = FriendLevel(bond.points);
        bond.points      = std::clamp(bond.points + points, 0, kPointsMax);
        return FriendLevel(bond.points) > before;
    }

    bool FriendshipBook::HasNewStory(const std::string& characterId) const {
        for(int episode = 0; episode < Level(characterId); ++episode) {
            if(!IsRead(characterId, episode)) {
                return true;
            }
        }
        return false;
    }

    FriendshipBook FriendshipBook::Load(const std::string& path) {
        FriendshipBook book;
        std::ifstream  file(path);
        std::string    line;
        while(std::getline(file, line)) {    // 例: Luka=34 1
            const auto eq = line.find('=');
            if(eq == std::string::npos || eq == 0) {
                continue;
            }
            std::istringstream values(line.substr(eq + 1));
            int                points = 0, read = 0;
            if(values >> points >> read) {
                Bond& bond  = book.m_bonds[line.substr(0, eq)];
                bond.points = std::clamp(points, 0, kPointsMax);
                bond.read   = static_cast<unsigned>(read) & ((1u << kMaxFriendLevel) - 1u);
            }
        }
        return book;
    }

    bool FriendshipBook::Save(const std::string& path) const {
        namespace fs = std::filesystem;
        std::error_code error;
        fs::create_directories(fs::path(path).parent_path(), error);
        const std::string temporary = path + ".tmp";
        {
            std::ofstream file(temporary, std::ios::trunc);
            for(const auto& [id, bond] : m_bonds) {
                file << id << "=" << bond.points << " " << bond.read << "\n";
            }
            file.flush();
            if(!file) {
                return false;
            }
        }
        fs::rename(temporary, path, error);
        return !error;
    }
}    // namespace Mahjong::Game
