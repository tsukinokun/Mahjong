//-------------------------------------------------------------
//! @file    Clubhouse.cpp
//! @brief   「もふもふ荘」の記録の実装
//-------------------------------------------------------------
#include "Game/Clubhouse.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace Mahjong::Game {
    namespace {
        constexpr int       kCountMax = 999;
        constexpr Materials kWelcome  = {5, 4, 3, 0, 0, 2};
    }    // namespace

    Clubhouse::Clubhouse()
        : m_materials(kWelcome) {}

    void Clubhouse::Add(Material material, int count) {
        int& have = m_materials[static_cast<int>(material)];
        have      = std::clamp(have + count, 0, kCountMax);
    }

    bool Clubhouse::CanMake(const Furniture& furniture) const {
        if(Owns(furniture.id) || furniture.prize) {
            return false;
        }
        for(int i = 0; i < kMaterialCount; ++i) {
            if(m_materials[i] < furniture.cost[i]) {
                return false;
            }
        }
        return true;
    }

    bool Clubhouse::Make(const std::string& id) {
        const Furniture* furniture = FindFurniture(id);
        if(furniture == nullptr || !CanMake(*furniture)) {
            return false;
        }
        for(int i = 0; i < kMaterialCount; ++i) {
            m_materials[i] -= furniture->cost[i];
        }
        m_owned.insert(id);
        return true;
    }

    bool Clubhouse::Win(const std::string& id) {
        const Furniture* furniture = FindFurniture(id);
        return furniture != nullptr && furniture->prize && m_owned.insert(id).second;
    }

    bool Clubhouse::Put(Spot spot, const std::string& id) {
        if(!id.empty()) {
            const Furniture* furniture = FindFurniture(id);
            if(furniture == nullptr || !Owns(id) || furniture->place != PlaceOf(spot)) {
                return false;
            }
            std::replace(m_spots.begin(), m_spots.end(), id, std::string());
        }
        m_spots[static_cast<int>(spot)] = id;
        NoteTheme();
        return true;
    }

    int Clubhouse::ThemeCount(Theme theme) const {
        int count = 0;
        for(int i = 0; i < kSpotCount; ++i) {
            const Furniture* furniture = FindFurniture(m_spots[i]);
            count += furniture != nullptr && furniture->theme == theme ? 1 : 0;
        }
        return count;
    }

    Theme Clubhouse::CurrentTheme() const {
        for(int i = 0; i < kThemeCount; ++i) {
            if(ThemeCount(static_cast<Theme>(i)) >= kThemeNeeds) {
                return static_cast<Theme>(i);
            }
        }
        return Theme::None;
    }

    void Clubhouse::NoteTheme() {
        for(int i = 0; i < kThemeCount; ++i) {
            if(ThemeCount(static_cast<Theme>(i)) >= kThemeNeeds) {
                m_finishedThemes.insert(static_cast<Theme>(i));
            }
        }
    }

    int Clubhouse::LayoutSize(int slot) const {
        const Layout& layout = m_layouts.at(slot);
        return static_cast<int>(std::count_if(layout.begin(), layout.end(), [](const std::string& id) { return !id.empty(); }));
    }

    bool Clubhouse::UseLayout(int slot) {
        if(!HasLayout(slot)) {
            return false;
        }
        m_spots = m_layouts[slot];
        NoteTheme();
        return true;
    }

    bool Clubhouse::CanAsk(const Request& request) const {
        if(request.room == Theme::None) {
            return true;
        }
        // 持っている数でなく、いちどに飾れる数で数える（たなの家具が3つあっても、たなは2か所）
        std::array<int, kSpotCount> free{};
        for(int i = 0; i < kSpotCount; ++i) {
            ++free[static_cast<int>(PlaceOf(static_cast<Spot>(i)))];
        }
        int count = 0;
        for(const Furniture& f : AllFurniture()) {
            if(f.theme == request.room && Owns(f.id) && free[static_cast<int>(f.place)] > 0) {
                --free[static_cast<int>(f.place)];
                ++count;
            }
        }
        return count >= kRoomRequestNeeds;
    }

    std::vector<Spot> Clubhouse::FavoriteSpots(const std::string& characterId) const {
        std::vector<Spot> spots;
        for(int i = 0; i < kSpotCount; ++i) {
            const Furniture* furniture = FindFurniture(m_spots[i]);
            if(furniture != nullptr && !characterId.empty() && furniture->likedBy == characterId) {
                spots.push_back(static_cast<Spot>(i));
            }
        }
        return spots;
    }

    MatchReward Clubhouse::Receive(const MatchTally& tally, std::uint64_t seed, const std::set<std::string>& away) {
        const MatchReward reward = SettleMatch(tally, CurrentRequest());
        for(int i = 0; i < kMaterialCount; ++i) {
            Add(static_cast<Material>(i), reward.materials[i]);
        }
        m_keepsakes.insert(tally.Keepsakes().begin(), tally.Keepsakes().end());
        m_request = NextRequest(m_request, seed, [&](const Request& r) { return !away.contains(r.from) && CanAsk(r); }).id;
        return reward;
    }

    MatchReward Clubhouse::ReceiveChallenge(const MatchTally& tally) {
        MatchReward reward;
        reward.materials = tally.Earned();
        for(int i = 0; i < kMaterialCount; ++i) {
            Add(static_cast<Material>(i), reward.materials[i]);
        }
        m_keepsakes.insert(tally.Keepsakes().begin(), tally.Keepsakes().end());
        return reward;
    }

    Clubhouse Clubhouse::Load(const std::string& path) {
        Clubhouse     club;
        std::ifstream file(path);
        std::string   line;
        while(std::getline(file, line)) {    // 例: Material.Yarn=5 / Own=Clock / Spot.WallLeft=Clock（Own は Spot より前）
            const auto eq = line.find('=');
            if(eq == std::string::npos) {
                continue;
            }
            const std::string  key = line.substr(0, eq);
            std::istringstream text(line.substr(eq + 1));
            if(key == "Own") {
                std::string id;
                if(text >> id && FindFurniture(id) != nullptr) {
                    club.m_owned.insert(id);
                }
                continue;
            }
            if(key == "Request") {
                std::string id;
                if(text >> id && FindRequest(id) != nullptr) {
                    club.m_request = id;
                }
                continue;
            }
            if(key == "Keepsake") {
                std::string name;
                text >> name;
                for(int y = 0; y < static_cast<int>(Yaku::Count); ++y) {
                    if(IsYakuman(static_cast<Yaku>(y)) && name == YakuName(static_cast<Yaku>(y))) {
                        club.m_keepsakes.insert(name);
                    }
                }
                continue;
            }
            if(key == "Theme") {
                for(int i = 0; i < kThemeCount; ++i) {
                    if(text.str() == ThemeId(static_cast<Theme>(i))) {
                        club.m_finishedThemes.insert(static_cast<Theme>(i));
                    }
                }
                continue;
            }
            for(int slot = 0; slot < kLayoutCount; ++slot) {    // 例: Layout.0.WallLeft=Clock
                for(int i = 0; i < kSpotCount; ++i) {
                    std::string id;
                    if(key == "Layout." + std::to_string(slot) + "." + SpotId(static_cast<Spot>(i)) && text >> id) {
                        const Furniture* furniture = FindFurniture(id);
                        if(furniture != nullptr && club.Owns(id) && furniture->place == PlaceOf(static_cast<Spot>(i))) {
                            club.m_layouts[slot][i] = id;
                        }
                    }
                }
            }
            for(int i = 0; i < kMaterialCount; ++i) {
                int count = 0;
                if(key == std::string("Material.") + MaterialId(static_cast<Material>(i)) && text >> count) {
                    club.m_materials[i] = std::clamp(count, 0, kCountMax);
                }
            }
            for(int i = 0; i < kSpotCount; ++i) {
                std::string id;
                if(key == std::string("Spot.") + SpotId(static_cast<Spot>(i)) && text >> id) {
                    club.Put(static_cast<Spot>(i), id);
                }
            }
        }
        return club;
    }

    bool Clubhouse::Save(const std::string& path) const {
        namespace fs = std::filesystem;
        std::error_code error;
        fs::create_directories(fs::path(path).parent_path(), error);
        const std::string temporary = path + ".tmp";
        {
            std::ofstream file(temporary, std::ios::trunc);
            for(int i = 0; i < kMaterialCount; ++i) {
                file << "Material." << MaterialId(static_cast<Material>(i)) << "=" << m_materials[i] << "\n";
            }
            file << "Request=" << m_request << "\n";
            for(const std::string& name : m_keepsakes) {
                file << "Keepsake=" << name << "\n";
            }
            for(const std::string& id : m_owned) {
                file << "Own=" << id << "\n";
            }
            for(int i = 0; i < kSpotCount; ++i) {
                if(!m_spots[i].empty()) {
                    file << "Spot." << SpotId(static_cast<Spot>(i)) << "=" << m_spots[i] << "\n";
                }
            }
            for(int slot = 0; slot < kLayoutCount; ++slot) {
                for(int i = 0; i < kSpotCount; ++i) {
                    if(!m_layouts[slot][i].empty()) {
                        file << "Layout." << slot << "." << SpotId(static_cast<Spot>(i)) << "=" << m_layouts[slot][i] << "\n";
                    }
                }
            }
            for(const Theme theme : m_finishedThemes) {
                file << "Theme=" << ThemeId(theme) << "\n";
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
