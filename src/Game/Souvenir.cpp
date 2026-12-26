//-------------------------------------------------------------
//! @file    Souvenir.cpp
//! @brief   おみやげとお願いの実装
//-------------------------------------------------------------
#include "Game/Souvenir.hpp"

#include <Tsukino/Core/Math/Random.hpp>

#include <algorithm>
#include <initializer_list>

namespace Mahjong::Game {
    namespace {
        using Win   = MatchTally::Win;
        using Tally = MatchTally;

        bool Has(const Win& win, std::initializer_list<Yaku> any) {
            return std::any_of(win.yaku.begin(), win.yaku.end(), [&](Yaku y) { return std::find(any.begin(), any.end(), y) != any.end(); });
        }

        //! だれかがその役で和了った
        std::function<bool(const Tally&)> Anyone(std::initializer_list<Yaku> any) {
            return [yaku = std::vector<Yaku>(any)](const Tally& tally) {
                return tally.CountWins([&](const Win& win) {
                    return std::any_of(win.yaku.begin(), win.yaku.end(), [&](Yaku y) { return std::find(yaku.begin(), yaku.end(), y) != yaku.end(); });
                }) > 0;
            };
        }

        //! 自分が条件に合う和了をした
        std::function<bool(const Tally&)> Mine(std::function<bool(const Win&)> match, int times = 1) {
            return [match = std::move(match), times](const Tally& tally) {
                return tally.CountWins([&](const Win& win) { return win.mine && match(win); }) >= times;
            };
        }
    }    // namespace

    Material MaterialOf(Yaku yaku) {
        switch(yaku) {
            case Yaku::Pinfu:
            case Yaku::Tanyao: return Material::Yarn;
            // 刻子の役
            case Yaku::Haku:
            case Yaku::Hatsu:
            case Yaku::Chun:
            case Yaku::SeatWind:
            case Yaku::RoundWind:
            case Yaku::Toitoi:
            case Yaku::Sanankou:
            case Yaku::SanshokuDoukou:
            case Yaku::Sankantsu:
            case Yaku::Shousangen:
            case Yaku::Suuankou:
            case Yaku::Daisangen:
            case Yaku::Shousuushii:
            case Yaku::Daisuushii:
            case Yaku::Suukantsu: return Material::Nut;
            // 順子の役
            case Yaku::Iipeikou:
            case Yaku::Ryanpeikou:
            case Yaku::Sanshoku:
            case Yaku::Ittsu: return Material::Ribbon;
            // 色の役
            case Yaku::Honitsu:
            case Yaku::Chinitsu:
            case Yaku::Tsuuiisou:
            case Yaku::Ryuuiisou:
            case Yaku::Chuuren: return Material::Glass;
            // 門前と、めぐり合わせの役
            case Yaku::Riichi:
            case Yaku::DoubleRiichi:
            case Yaku::Ippatsu:
            case Yaku::MenzenTsumo:
            case Yaku::Tenhou:
            case Yaku::Chiihou: return Material::Star;
            default: return Material::Button;
        }
    }

    int SouvenirCount(Yaku yaku) {
        if(IsYakuman(yaku)) {
            return 6;
        }
        switch(MaterialOf(yaku)) {    // 出にくい役の材料ほど多い
            case Material::Yarn:
            case Material::Star: return 1;
            case Material::Nut: return 2;
            case Material::Glass: return 4;
            default: return 3;
        }
    }

    Materials SouvenirOf(const WinResult& result) {
        Materials gained{};
        for(const YakuEntry& y : result.yaku) {
            gained[static_cast<int>(MaterialOf(y.yaku))] += SouvenirCount(y.yaku);
        }
        // 種類が多すぎるときは、数の多いものを残す
        std::array<int, kMaterialCount> order{};
        for(int i = 0; i < kMaterialCount; ++i) {
            order[i] = i;
        }
        std::stable_sort(order.begin(), order.end(), [&](int a, int b) { return gained[a] > gained[b]; });
        for(int i = kSouvenirKinds; i < kMaterialCount; ++i) {
            gained[order[i]] = 0;
        }
        return gained;
    }

    int RankYarn(int rank) { return std::clamp(4 - rank, 1, 3); }

    void MatchTally::AddRound(const RoundResult& result, int seat) {
        for(const WinRecord& w : result.wins) {
            Win win;
            win.mine  = w.seat == seat;
            win.tsumo = w.fromSeat < 0;
            win.open  = std::any_of(w.hand.melds.begin(), w.hand.melds.end(), [](const Meld& m) { return m.fromSeat >= 0; });
            win.dora  = w.result.dora + w.result.aka + w.result.ura;
            win.limit = w.result.limit;
            for(const YakuEntry& y : w.result.yaku) {
                win.yaku.push_back(y.yaku);
                if(win.mine && IsYakuman(y.yaku)) {
                    m_keepsakes.insert(YakuName(y.yaku));
                }
            }
            if(win.mine) {
                const Materials gained = SouvenirOf(w.result);
                for(int i = 0; i < kMaterialCount; ++i) {
                    m_earned[i] += gained[i];
                }
            }
            m_dealIns += w.fromSeat == seat ? 1 : 0;
            m_wins.push_back(std::move(win));
        }
    }

    void MatchTally::Finish(int rank) {
        m_rank = rank;
        m_earned[static_cast<int>(Material::Yarn)] += RankYarn(rank);
    }

    int MatchTally::CountWins(const std::function<bool(const Win&)>& match) const {
        return static_cast<int>(std::count_if(m_wins.begin(), m_wins.end(), match));
    }

    MatchReward SettleMatch(const MatchTally& tally, const Request& request) {
        MatchReward reward{tally.Earned(), request.met(tally)};
        if(reward.requestMet) {
            reward.materials[static_cast<int>(request.reward)] += request.RewardCount();
        }
        return reward;
    }

    const std::vector<Request>& AllRequests() {
        static const auto                 any = [](const Win&) { return true; };
        static const std::vector<Request> kAll = {
            // 難しさは、CPU どうしの半荘でかなう割合から決めた（1 = 45%以上、2 = 25〜45%、3 = 25%未満）。
            // お礼は、和了だけでは集まりにくい4種類にする
            {"Ippatsu", "Minato", "だれかの一発", "一発が見たいんだぜ！", 1, Material::Glass, Anyone({Yaku::Ippatsu})},
            {"ThreeWins", "Minato", "3回 和了る", "オレより勝ってみろよ！", 2, Material::Nut, Mine(any, 3)},
            {"Mangan", "Minato", "満貫いじょうで和了る", "でかいの、たのむぜ！", 1, Material::Ribbon, Mine([](const Win& w) { return w.limit != LimitKind::None; })},

            {"Yakuhai", "Shion", "役牌で和了る", "役牌、おいしいですよねえ", 1, Material::Nut,
             Mine([](const Win& w) { return Has(w, {Yaku::Haku, Yaku::Hatsu, Yaku::Chun, Yaku::SeatWind, Yaku::RoundWind}); })},
            {"NoDealIn", "Shion", "一度も振り込まない", "のんびり守りましょうねえ", 2, Material::Glass, [](const Tally& t) { return t.Rank() > 0 && t.DealIns() == 0; }},
            {"Toitoi", "Shion", "だれかの対々和", "おだんごみたいな役ですねえ", 3, Material::Nut, Anyone({Yaku::Toitoi})},

            {"OpenWin", "Haru", "鳴いて和了る", "いっぱい鳴いてほしいなっ", 1, Material::Nut, Mine([](const Win& w) { return w.open; })},
            {"Honitsu", "Haru", "だれかの混一色", "ひとつの色って、きれいっ", 3, Material::Glass, Anyone({Yaku::Honitsu, Yaku::Chinitsu})},
            {"Sanshoku", "Haru", "だれかの三色同順", "三つの色で、おそろいっ", 3, Material::Ribbon, Anyone({Yaku::Sanshoku})},

            {"Tanyao", "Tsumugi", "断幺九で和了る", "まんなかの牌、好きなんだ", 2, Material::Ribbon, Mine([](const Win& w) { return Has(w, {Yaku::Tanyao}); })},
            {"Iipeikou", "Tsumugi", "だれかの一盃口", "同じ形がならぶの、いいよね", 2, Material::Ribbon, Anyone({Yaku::Iipeikou, Yaku::Ryanpeikou})},
            {"TopTwo", "Tsumugi", "2位いじょうになる", "きみなら、できるんじゃないかな", 1, Material::Glass, [](const Tally& t) { return t.Rank() == 1 || t.Rank() == 2; }},

            {"Pinfu", "Luka", "平和で和了る", "平和は、いちばん合理的だ", 2, Material::Button, Mine([](const Win& w) { return Has(w, {Yaku::Pinfu}); })},
            {"RiichiWin", "Luka", "リーチして和了る", "リーチの期待値は高いんだ", 1, Material::Button, Mine([](const Win& w) { return Has(w, {Yaku::Riichi, Yaku::DoubleRiichi}); })},
            {"Ittsu", "Luka", "だれかの一気通貫", "1から9。整っていて美しい", 3, Material::Glass, Anyone({Yaku::Ittsu})},

            {"Tsumo", "Moko", "ツモで和了る", "自分でひくの、すごいよぉ", 1, Material::Button, Mine([](const Win& w) { return w.tsumo; })},
            {"Chiitoitsu", "Moko", "だれかの七対子", "ふたつずつ、なかよしだよぉ", 2, Material::Button, Anyone({Yaku::Chiitoitsu})},
            {"DoraTwo", "Moko", "ドラ2枚で和了る", "ドラって、ふかふかだよぉ", 1, Material::Button, Mine([](const Win& w) { return w.dora >= 2; })},
        };
        return kAll;
    }

    const Request* FindRequest(const std::string& id) {
        const auto& all = AllRequests();
        const auto  it  = std::find_if(all.begin(), all.end(), [&](const Request& r) { return r.id == id; });
        return it != all.end() ? &*it : nullptr;
    }

    const Request& NextRequest(const std::string& current, std::uint64_t seed) {
        const Request*              now = FindRequest(current);
        std::vector<const Request*> choices;
        for(const Request& r : AllRequests()) {
            if(now == nullptr || r.from != now->from) {
                choices.push_back(&r);
            }
        }
        Tsukino::Core::Math::Random random(seed, 77);
        random.Shuffle(choices);
        return *choices.front();
    }
}    // namespace Mahjong::Game
