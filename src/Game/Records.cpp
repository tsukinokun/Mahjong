//-------------------------------------------------------------
//! @file    Records.cpp
//! @brief   これまでの対局の記録の実装
//-------------------------------------------------------------
#include "Game/Records.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <utility>

namespace Mahjong::Game {
    namespace {
        // 保存する数。名前を変えると前の記録が読めなくなる
        constexpr std::pair<const char*, int Records::*> kNumbers[] = {
            {"matches", &Records::matches},
            {"topStreak", &Records::topStreak},
            {"bestStreak", &Records::bestStreak},
            {"rounds", &Records::rounds},
            {"wins", &Records::wins},
            {"dealIns", &Records::dealIns},
            {"riichis", &Records::riichis},
            {"openWins", &Records::openWins},
            {"tsumoWins", &Records::tsumoWins},
            {"manganWins", &Records::manganWins},
            {"hanemanWins", &Records::hanemanWins},
            {"baimanWins", &Records::baimanWins},
            {"safeMatches", &Records::safeMatches},
            {"requests", &Records::requests},
            {"topPoints", &Records::topPoints},
            {"bestPoints", &Records::bestPoints},
        };
    }    // namespace

    const char* YakuHint(Yaku yaku) {
        // 並びは Yaku と同じ
        static constexpr std::array<const char*, kYakuCount> kHints = {
            "門前で聴牌して、リーチをかける",
            "リーチから1巡のうちに和了る",
            "門前のまま、自分でツモる",
            "順子4つと、両面待ち",
            "2から8の数牌だけで作る",
            "同じ順子を2組そろえる",
            "白を3枚そろえる",
            "發を3枚そろえる",
            "中を3枚そろえる",
            "自分の席の風を3枚そろえる",
            "場の風を3枚そろえる",
            "いちばん最後のツモで和了る",
            "いちばん最後の捨て牌で和了る",
            "カンのあとに引いた牌で和了る",
            "相手が加えたカンの牌で和了る",
            "最初の捨て牌でリーチする",
            "3つの色で同じ数の順子",
            "同じ色で123と456と789",
            "どの組にも1・9か字牌を入れる",
            "2枚ずつの組を7つ集める",
            "刻子を4つそろえる",
            "鳴かずに刻子を3つ作る",
            "3つの色で同じ数の刻子",
            "カンを3回する",
            "三元牌の刻子2つと、残りの雀頭",
            "1・9と字牌だけで作る",
            "一盃口を2つ作る",
            "1つの色と字牌だけで作る",
            "どの組にも1か9を入れる",
            "1つの色だけで作る",
            "1・9と字牌を全種類集める",
            "鳴かずに刻子を4つ作る",
            "白・發・中をすべて刻子に",
            "字牌だけで作る",
            "緑色だけの牌で作る",
            "1と9だけで作る",
            "風牌の刻子3つと、残りの雀頭",
            "東南西北をすべて刻子に",
            "1つの色で1112345678999",
            "カンを4回する",
            "親で、配られた牌で和了る",
            "子で、最初のツモで和了る",
        };
        return kHints[static_cast<int>(yaku)];
    }

    void Records::Add(const MatchTally& tally, bool requestMet) {
        ++matches;
        if(tally.Rank() >= 1 && tally.Rank() <= 4) {
            ++ranks[tally.Rank() - 1];
        }
        topStreak  = tally.Rank() == 1 ? topStreak + 1 : 0;
        bestStreak = std::max(bestStreak, topStreak);
        rounds += tally.Rounds();
        riichis += tally.Riichis();
        dealIns += tally.DealIns();
        safeMatches += tally.DealIns() == 0 ? 1 : 0;
        requests += requestMet ? 1 : 0;
        topPoints = std::max(topPoints, tally.Points());
        for(const MatchTally::Win& win : tally.Wins()) {
            if(!win.mine) {
                continue;
            }
            ++wins;
            openWins += win.open ? 1 : 0;
            tsumoWins += win.tsumo ? 1 : 0;
            manganWins += win.limit >= LimitKind::Mangan ? 1 : 0;
            hanemanWins += win.limit >= LimitKind::Haneman ? 1 : 0;
            baimanWins += win.limit >= LimitKind::Baiman ? 1 : 0;
            for(Yaku yaku : win.yaku) {
                ++yakuWins[static_cast<int>(yaku)];
            }
            if(win.points > bestPoints) {
                bestPoints = win.points;
                bestTiles  = win.tiles;
            }
        }
    }

    void Records::Adopt(const std::set<std::string>& keepsakes) {
        for(int i = 0; i < kYakuCount; ++i) {
            if(yakuWins[i] == 0 && keepsakes.contains(YakuName(static_cast<Yaku>(i)))) {
                yakuWins[i] = 1;
            }
        }
    }

    int Records::FoundYaku() const {
        return static_cast<int>(std::count_if(yakuWins.begin(), yakuWins.end(), [](int n) { return n > 0; }));
    }

    double Records::AverageRank() const {
        int count = 0, sum = 0;
        for(int i = 0; i < 4; ++i) {
            count += ranks[i];
            sum += ranks[i] * (i + 1);
        }
        return count > 0 ? static_cast<double>(sum) / count : 0.0;
    }

    Records Records::Load(const std::string& path) {
        Records       r;
        std::ifstream file(path);
        std::string   line;
        while(std::getline(file, line)) {    // 例: wins=12 / Yaku.3=5（番号は Yaku の順） / Claimed=FirstWin
            if(!line.empty() && line.back() == '\r') {
                line.pop_back();
            }
            const auto eq = line.find('=');
            if(eq == std::string::npos) {
                continue;
            }
            const std::string  key   = line.substr(0, eq);
            const std::string  value = line.substr(eq + 1);
            std::istringstream text(value);
            if(key == "Claimed" || key == "Cleared") {
                if(!value.empty()) {
                    (key == "Claimed" ? r.claimed : r.cleared).insert(value);
                }
            } else if(key == "bestTiles") {
                r.bestTiles = value;
            } else if(key == "ranks") {
                std::array<int, 4> ranks{};
                for(int& n : ranks) {
                    text >> n;
                }
                if(text && std::all_of(ranks.begin(), ranks.end(), [](int n) { return n >= 0; })) {
                    r.ranks = ranks;
                }
            } else if(int count = 0; text >> count && count >= 0) {
                for(int i = 0; i < kYakuCount; ++i) {
                    if(key == "Yaku." + std::to_string(i)) {
                        r.yakuWins[i] = count;
                    }
                }
                for(const auto& [name, member] : kNumbers) {
                    if(key == name) {
                        r.*member = count;
                    }
                }
            }
        }
        return r;
    }

    bool Records::Save(const std::string& path) const {
        namespace fs = std::filesystem;
        std::error_code error;
        fs::create_directories(fs::path(path).parent_path(), error);
        const std::string temporary = path + ".tmp";
        {
            std::ofstream file(temporary, std::ios::trunc);
            for(const auto& [name, member] : kNumbers) {
                file << name << "=" << this->*member << "\n";
            }
            file << "ranks=" << ranks[0] << " " << ranks[1] << " " << ranks[2] << " " << ranks[3] << "\n";
            file << "bestTiles=" << bestTiles << "\n";
            for(int i = 0; i < kYakuCount; ++i) {
                if(yakuWins[i] > 0) {
                    file << "Yaku." << i << "=" << yakuWins[i] << "\n";
                }
            }
            for(const std::string& id : claimed) {
                file << "Claimed=" << id << "\n";
            }
            for(const std::string& id : cleared) {
                file << "Cleared=" << id << "\n";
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
