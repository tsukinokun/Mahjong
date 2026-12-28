//-------------------------------------------------------------
//! @file    Kifu.cpp
//! @brief   牌譜の読み書きと打ち直しの実装
//-------------------------------------------------------------
#include "Game/Kifu.hpp"

#include "Game/SaveFile.hpp"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace Mahjong::Game {
    namespace {
        constexpr int kVersion    = 1;
        constexpr int kMaxActions = 20000;    // これより長い対局は無い（こわれたファイルで読み続けないため）

        //! ルールの全部の項目を、同じ順で書く・読む
        template<class Rules, class Visit>
        void VisitRules(Rules& r, Visit&& visit) {
            visit(r.playerCount), visit(r.redFivesPerSuit), visit(r.openTanyao), visit(r.doubleRon), visit(r.roundWindCount), visit(r.startingPoints);
            for(auto& v : r.startingBonus) {
                visit(v);
            }
            visit(r.returnPoints);
            for(auto& v : r.uma) {
                visit(v);
            }
            visit(r.bustEnds), visit(r.abortiveNineTerminals), visit(r.abortiveDraws), visit(r.nagashiMangan), visit(r.yakumanLiability), visit(r.extraWind);
            visit(r.singleRound), visit(r.initialDora), visit(r.wareme), visit(r.notenPenaltyTotal), visit(r.riichiDeposit), visit(r.honbaRonBonus);
            visit(r.kazoeYakuman), visit(r.doubleYakuman);
        }

        bool ReadNumbers(std::istream& in, std::array<int, kMaxPlayers>& out) {
            for(int& v : out) {
                in >> v;
            }
            return !in.fail();
        }

        Tile TileOf(int id) { return id >= 0 && id < kTileTypeCount * kCopiesPerType ? MakeTile(static_cast<std::uint8_t>(id), false) : Tile{}; }

        std::string ReadAll(const std::string& path) {
            std::ifstream     file(path);
            std::stringstream text;
            text << file.rdbuf();
            return text.str();
        }
    }    // namespace

    std::string WriteKifu(const Kifu& kifu) {
        std::ostringstream out;
        out << "kifu " << kVersion << "\nrules";
        VisitRules(kifu.rules, [&out](const auto& v) { out << ' ' << static_cast<int>(v); });
        out << "\nseed " << kifu.seed << "\ncast";
        for(int v : kifu.cast) {
            out << ' ' << v;
        }
        out << "\nhuman " << kifu.humanSeat << "\ndate " << kifu.date;
        if(!kifu.challenge.empty()) {
            out << "\nchallenge " << kifu.challenge;
        }
        out << "\nfavorite " << (kifu.favorite ? 1 : 0) << "\npoints";
        for(int v : kifu.points) {
            out << ' ' << v;
        }
        out << "\nrank " << kifu.rank << "\nactions " << kifu.actions.size() << '\n';
        // 1手1行: 種類 席 牌（無ければ -1） 手から出す牌…
        for(const Action& a : kifu.actions) {
            out << static_cast<int>(a.type) << ' ' << a.seat << ' ' << (a.tile.IsValid() ? static_cast<int>(a.tile.id) : -1);
            for(const Tile& t : a.tiles) {
                out << ' ' << static_cast<int>(t.id);
            }
            out << '\n';
        }
        return out.str();
    }

    std::optional<Kifu> ReadKifu(const std::string& text) {
        std::istringstream in(text);
        std::string        line, key;
        Kifu               kifu;
        int                version = 0, count = -1;
        bool               hasRules = false, hasPoints = false;
        while(count < 0 && std::getline(in, line)) {
            std::istringstream row(line);
            row >> key;
            if(key == "kifu") {
                row >> version;
            } else if(key == "rules") {
                VisitRules(kifu.rules, [&row](auto& v) {
                    int number = 0;
                    row >> number;
                    v = static_cast<std::remove_reference_t<decltype(v)>>(number);
                });
                hasRules = !row.fail();
            } else if(key == "seed") {
                row >> kifu.seed;
            } else if(key == "cast") {
                ReadNumbers(row, kifu.cast);
            } else if(key == "human") {
                row >> kifu.humanSeat;
            } else if(key == "date") {
                std::getline(row >> std::ws, kifu.date);
            } else if(key == "challenge") {
                row >> kifu.challenge;
            } else if(key == "favorite") {
                row >> kifu.favorite;
            } else if(key == "points") {
                hasPoints = ReadNumbers(row, kifu.points);
            } else if(key == "rank") {
                row >> kifu.rank;
            } else if(key == "actions") {
                row >> count;
                if(row.fail()) {
                    return std::nullopt;
                }
            }
        }
        const int players = kifu.rules.playerCount;
        if(version != kVersion || !hasRules || !hasPoints || count < 0 || count > kMaxActions || (players != 3 && players != 4) || kifu.humanSeat < 0 || kifu.humanSeat >= players ||
           kifu.rules.initialDora < 1 || kifu.rules.initialDora > 2 || kifu.rules.redFivesPerSuit < 0 || kifu.rules.redFivesPerSuit > kCopiesPerType ||
           std::any_of(kifu.cast.begin(), kifu.cast.end(), [](int c) { return c < 0; })) {
            return std::nullopt;
        }
        kifu.actions.reserve(static_cast<std::size_t>(count));
        for(int i = 0; i < count; ++i) {
            if(!std::getline(in, line)) {
                return std::nullopt;
            }
            std::istringstream row(line);
            Action             a;
            int                type = -1, tile = -1;
            row >> type >> a.seat >> tile;
            if(row.fail() || type < 0 || type > static_cast<int>(ActionType::Pass) || a.seat < 0 || a.seat >= players) {
                return std::nullopt;
            }
            a.type = static_cast<ActionType>(type);
            a.tile = TileOf(tile);
            for(int id = 0; a.tiles.size() < 4 && row >> id;) {
                a.tiles.push_back(TileOf(id));
            }
            kifu.actions.push_back(std::move(a));
        }
        return kifu;
    }

    //-------------------------------------------------------------
    // 打ち直し
    //-------------------------------------------------------------
    KifuPlayer::KifuPlayer(const Kifu& kifu)
        : m_kifu(&kifu)
        , m_match(std::make_unique<Match>(kifu.rules, kifu.seed)) {
        m_match->StartNextRound();
    }

    const Action* KifuPlayer::Next() const {
        const bool done = m_match->IsFinished() || m_match->CurrentRoundPtr()->IsFinished() || m_position >= static_cast<int>(m_kifu->actions.size());
        return done ? nullptr : &m_kifu->actions[static_cast<std::size_t>(m_position)];
    }

    bool KifuPlayer::Step() {
        const Action* action = Next();
        if(action == nullptr || !CurrentRound().Submit(*action)) {
            return false;
        }
        ++m_position;
        return true;
    }

    bool KifuPlayer::NextRound() {
        if(m_match->IsFinished() || !CurrentRound().IsFinished()) {
            return false;
        }
        m_match->FinishRound();
        if(m_match->IsFinished()) {
            return false;
        }
        m_match->StartNextRound();
        return true;
    }

    bool CanReplay(const Kifu& kifu) {
        KifuPlayer player(kifu);
        do {
            while(!player.CurrentRound().IsFinished()) {
                if(!player.Step()) {
                    return false;
                }
            }
        } while(player.NextRound());
        if(player.Position() != static_cast<int>(kifu.actions.size())) {
            return false;
        }
        const auto standings = player.GetMatch().Standings();
        return std::all_of(standings.begin(), standings.end(), [&kifu](const Standing& s) { return s.points == kifu.points[s.seat]; });
    }

    //-------------------------------------------------------------
    // 保存
    //-------------------------------------------------------------
    std::vector<KifuEntry> ListKifu(const std::string& folder) {
        namespace fs = std::filesystem;
        std::vector<KifuEntry> entries;
        std::error_code        error;
        for(fs::directory_iterator it(folder, error), end; !error && it != end; it.increment(error)) {
            if(it->path().extension() != ".txt") {
                continue;
            }
            const std::string path = it->path().generic_string();
            if(auto kifu = ReadKifu(ReadAll(path))) {
                entries.push_back({path, std::move(*kifu)});
            }
        }
        // 名前は日付と時刻から付けてある
        std::sort(entries.begin(), entries.end(), [](const KifuEntry& a, const KifuEntry& b) { return a.path > b.path; });
        return entries;
    }

    std::string StoreKifu(const Kifu& kifu, const std::string& folder) {
        // "2026-12-28 21:05" → "20261228-2105"。同じ分に2つ終わっても重ならないように番号を足す
        std::string name;
        for(char c : kifu.date) {
            if(c >= '0' && c <= '9') {
                name += c;
            } else if(c == ' ') {
                name += '-';
            }
        }
        std::string path;
        for(int i = 0; i < 100; ++i) {
            path = folder + "/" + name + "-" + (i < 10 ? "0" : "") + std::to_string(i) + ".txt";
            if(!std::filesystem::exists(path)) {
                break;
            }
        }
        if(!WriteSaveFile(path, WriteKifu(kifu))) {
            return {};
        }
        int recent = 0;
        for(const KifuEntry& entry : ListKifu(folder)) {
            if(!entry.kifu.favorite && ++recent > kKifuRecent) {
                std::error_code error;
                std::filesystem::remove(entry.path, error);
            }
        }
        return path;
    }

    bool SetFavorite(KifuEntry& entry, bool favorite, const std::string& folder) {
        if(entry.kifu.favorite == favorite) {
            return true;
        }
        if(favorite) {
            const auto all = ListKifu(folder);
            if(std::count_if(all.begin(), all.end(), [](const KifuEntry& e) { return e.kifu.favorite; }) >= kKifuFavorites) {
                return false;
            }
        }
        entry.kifu.favorite = favorite;
        if(!WriteSaveFile(entry.path, WriteKifu(entry.kifu))) {
            entry.kifu.favorite = !favorite;
            return false;
        }
        return true;
    }
}    // namespace Mahjong::Game
