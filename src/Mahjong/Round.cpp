//-------------------------------------------------------------
//! @file    Round.cpp
//! @brief   1局の進行の実装
//-------------------------------------------------------------
#include "Mahjong/Round.hpp"

#include "Mahjong/Shanten.hpp"

#include <algorithm>

namespace Mahjong {
    // ---------------------------------------------------------------- Action

    const char* ActionName(ActionType type) {
        switch(type) {
            case ActionType::Discard: return "打牌";
            case ActionType::Riichi: return "リーチ";
            case ActionType::Tsumo: return "ツモ";
            case ActionType::Ankan: return "暗槓";
            case ActionType::Kakan: return "加槓";
            case ActionType::KyuushuKyuuhai: return "九種九牌";
            case ActionType::Kita: return "北抜き";
            case ActionType::Ron: return "ロン";
            case ActionType::Pon: return "ポン";
            case ActionType::Chi: return "チー";
            case ActionType::Daiminkan: return "カン";
            default: return "見送り";
        }
    }

    const char* AbortName(AbortReason reason) {
        switch(reason) {
            case AbortReason::FourWinds: return "四風連打";
            case AbortReason::FourRiichi: return "四家立直";
            case AbortReason::FourKans: return "四槓散了";
            default: return "九種九牌";
        }
    }

    bool Action::SameAs(const Action& other) const {
        // 見送りは1通りしかないので、どの牌への見送りかは比べない（画面のボタンは牌を持たない）
        if(type == ActionType::Pass && other.type == ActionType::Pass) {
            return seat == other.seat;
        }
        if(type != other.type || seat != other.seat || tile.id != other.tile.id || tiles.size() != other.tiles.size()) {
            return false;
        }
        std::vector<std::uint8_t> a, b;
        for(const Tile& t : tiles) a.push_back(t.id);
        for(const Tile& t : other.tiles) b.push_back(t.id);
        std::sort(a.begin(), a.end());
        std::sort(b.begin(), b.end());
        return a == b;
    }

    namespace {
        //! 同じ種類の牌のうち、赤とそれ以外を1枚ずつ選び分ける候補
        std::vector<Tile> DistinctChoices(const Hand& hand, TileType type) {
            std::vector<Tile> result;
            for(const Tile& t : hand.concealed) {
                if(t.type != type) {
                    continue;
                }
                const bool dup = std::any_of(result.begin(), result.end(), [&](const Tile& r) { return r.red == t.red; });
                if(!dup) {
                    result.push_back(t);
                }
            }
            return result;
        }

        //! 手からその種類の牌を n 枚選ぶ組み合わせ（赤を含むか含まないかの違いだけ挙げる）
        std::vector<std::vector<Tile>> PickSameType(const Hand& hand, TileType type, int n) {
            std::vector<Tile> normal, red;
            for(const Tile& t : hand.concealed) {
                if(t.type == type) {
                    (t.red ? red : normal).push_back(t);
                }
            }
            std::vector<std::vector<Tile>> result;
            if(static_cast<int>(normal.size()) >= n) {
                result.emplace_back(normal.begin(), normal.begin() + n);
            }
            if(!red.empty() && static_cast<int>(normal.size()) >= n - 1) {
                std::vector<Tile> pick(normal.begin(), normal.begin() + (n - 1));
                pick.insert(pick.begin(), red.front());
                result.push_back(pick);
            }
            return result;
        }

        int YaochuKinds(const Hand& hand) {
            const TileCounts c     = hand.ConcealedCounts();
            int              kinds = 0;
            for(int i = 0; i < kTileTypeCount; ++i) {
                kinds += (IsYaochu(static_cast<TileType>(i)) && c[i] > 0) ? 1 : 0;
            }
            return kinds;
        }

        std::vector<TileType> ToTypes(const std::vector<Tile>& tiles) {
            std::vector<TileType> types;
            for(const Tile& t : tiles) {
                types.push_back(t.type);
            }
            return types;
        }

        void SortTiles(std::vector<Tile>& tiles) {
            std::sort(tiles.begin(), tiles.end(), [](const Tile& a, const Tile& b) { return a.type != b.type ? a.type < b.type : a.id < b.id; });
        }
    }    // namespace

    // ---------------------------------------------------------------- 開始

    Round::Round(const RuleConfig& rules, const RoundSetup& setup)
        : m_rules(rules)
        , m_setup(setup)
        , m_wall(setup.presetTiles.empty() ? Wall(rules, setup.seed) : Wall(setup.presetTiles, rules.initialDora))
        , m_players(static_cast<std::size_t>(rules.playerCount))
        , m_scores(setup.scores)
        , m_deposits(setup.deposits) {}

    void Round::Start() {
        const int n = PlayerCount();
        // 4枚ずつ3回、最後に1枚ずつ（実際の配牌の順）
        for(int round = 0; round < 3; ++round) {
            for(int i = 0; i < n; ++i) {
                auto& hand = m_players[(m_setup.dealer + i) % n].hand;
                for(int k = 0; k < 4; ++k) {
                    hand.concealed.push_back(m_wall.Draw());
                }
            }
        }
        for(int i = 0; i < n; ++i) {
            m_players[(m_setup.dealer + i) % n].hand.concealed.push_back(m_wall.Draw());
        }
        for(int i = 0; i < n; ++i) {
            const int seat = (m_setup.dealer + i) % n;
            m_players[seat].hand.Sort();
            Event e;
            e.type  = EventType::Deal;
            e.seat  = seat;
            e.tiles = m_players[seat].hand.concealed;
            Emit(e);
        }
        DrawFor(m_setup.dealer, Draw::Wall);
    }

    void Round::DrawFor(int seat, Draw from) {
        const bool rinshan = from != Draw::Wall;
        const Tile tile    = rinshan ? m_wall.DrawRinshan(from == Draw::Kan) : m_wall.Draw();
        m_players[seat].hand.concealed.push_back(tile);
        m_current     = seat;
        m_drawn       = tile;
        m_afterCall   = false;
        m_rinshanTurn = rinshan;
        m_kuikaeForbidden.clear();
        m_phase = Phase::SelfTurn;

        Event e;
        e.type    = EventType::Draw;
        e.seat    = seat;
        e.tile    = tile;
        e.rinshan = rinshan;
        Emit(e);
    }

    // ---------------------------------------------------------------- 参照

    std::vector<int> Round::PendingSeats() const {
        switch(m_phase) {
            case Phase::SelfTurn: return {m_current};
            case Phase::Responses: {
                std::vector<int> seats;
                for(int seat : m_waitingSeats) {
                    if(!m_responses[seat].has_value()) {
                        seats.push_back(seat);
                    }
                }
                return seats;
            }
            default: return {};
        }
    }

    std::vector<Action> Round::LegalActions(int seat) const {
        if(m_phase == Phase::SelfTurn && seat == m_current) {
            return SelfActions(seat);
        }
        if(m_phase == Phase::Responses && std::find(m_waitingSeats.begin(), m_waitingSeats.end(), seat) != m_waitingSeats.end() &&
           !m_responses[seat].has_value()) {
            return ResponseActions(seat);
        }
        return {};
    }

    std::vector<Event> Round::TakeEvents() {
        std::vector<Event> events;
        events.swap(m_events);
        return events;
    }

    TileCounts Round::VisibleCounts(int seat) const {
        TileCounts counts = m_players[seat].hand.ConcealedCounts();
        for(const PlayerState& p : m_players) {
            for(const RiverTile& r : p.river) {
                if(!r.called) {
                    ++counts[r.tile.type];
                }
            }
            for(const Meld& m : p.hand.melds) {
                for(const Tile& t : m.tiles) {
                    ++counts[t.type];
                }
            }
            for(const Tile& t : p.hand.kita) {
                ++counts[t.type];
            }
        }
        for(const Tile& t : m_wall.DoraIndicators()) {
            ++counts[t.type];
        }
        if(PlayerCount() == 3) {    // 使わない牌は、もう残っていないものとして数える
            for(TileType t = MakeType(Suit::Man, 2); t <= MakeType(Suit::Man, 8); ++t) {
                counts[t] = kCopiesPerType;
            }
        }
        for(auto& c : counts) {
            c = std::min<std::uint8_t>(c, kCopiesPerType);
        }
        return counts;
    }

    bool Round::IsFirstTurn(int seat) const { return !m_anyCall && !m_players[seat].hasDiscarded; }

    bool Round::IsFuriten(int seat) const {
        const PlayerState& p = m_players[seat];
        if(p.tempFuriten || p.riichiFuriten) {
            return true;
        }
        for(TileType wait : WaitingTypes(p.hand.ConcealedCounts(), p.hand.MeldCount())) {
            if(p.discardedTypes[wait] > 0) {
                return true;
            }
        }
        return false;
    }

    WinContext Round::MakeContext(int seat, bool tsumo, bool chankan) const {
        const PlayerState& p = m_players[seat];
        WinContext         ctx;
        ctx.tsumo        = tsumo;
        ctx.seatWind     = SeatWind(seat);
        ctx.roundWind    = m_setup.roundWind;
        ctx.riichi       = p.riichi;
        ctx.doubleRiichi = p.doubleRiichi;
        ctx.ippatsu      = p.ippatsu;
        ctx.rinshan      = tsumo && m_rinshanTurn;
        ctx.chankan      = chankan;
        ctx.lastTile     = m_wall.LiveRemaining() == 0 && !ctx.rinshan && !chankan;
        ctx.tenhou       = tsumo && seat == m_setup.dealer && IsFirstTurn(seat);
        ctx.chiihou      = tsumo && seat != m_setup.dealer && IsFirstTurn(seat);
        ctx.playerCount  = PlayerCount();
        ctx.doraIndicators = ToTypes(m_wall.DoraIndicators());
        ctx.uraIndicators  = ToTypes(m_wall.UraIndicators());
        return ctx;
    }

    bool Round::CanWin(int seat, const Tile& tile, bool tsumo, bool chankan) const {
        const PlayerState& p    = m_players[seat];
        Hand               hand = p.hand;
        if(!tsumo) {
            hand.concealed.push_back(tile);
        }
        // 形の判定が一番安いので先に見る（フリテンは待ちを全部調べるので重い）
        if(Shanten(hand.ConcealedCounts(), hand.MeldCount()) != -1) {
            return false;
        }
        if(!tsumo && IsFuriten(seat)) {
            return false;
        }
        return EvaluateWin(hand, tile, MakeContext(seat, tsumo, chankan), m_rules).valid;
    }

    // ---------------------------------------------------------------- 選べる行動

    std::vector<Action> Round::SelfActions(int seat) const {
        const PlayerState&  p = m_players[seat];
        std::vector<Action> out;

        if(!m_afterCall) {
            if(CanWin(seat, m_drawn, true, false)) {
                out.push_back(Action{ActionType::Tsumo, seat, m_drawn, {}});
            }
            if(m_rules.abortiveNineTerminals && IsFirstTurn(seat) && YaochuKinds(p.hand) >= 9) {
                out.push_back(Action{ActionType::KyuushuKyuuhai, seat, {}, {}});
            }
            if(PlayerCount() == 3 && m_wall.CanKita()) {
                // リーチ後は、ツモった北だけ抜ける
                const Tile north = p.riichi ? (m_drawn.type == Types::North ? m_drawn : Tile{}) : p.hand.FindType(Types::North);
                if(north.IsValid()) {
                    out.push_back(Action{ActionType::Kita, seat, north, {}});
                }
            }
            if(m_wall.CanKan()) {
                const TileCounts counts = p.hand.ConcealedCounts();
                for(int t = 0; t < kTileTypeCount; ++t) {
                    if(counts[t] < 4) {
                        continue;
                    }
                    if(p.riichi) {
                        // リーチ後はツモった牌での暗槓だけ、待ちが変わらないときに限る
                        if(m_drawn.type != t) {
                            continue;
                        }
                        TileCounts before = counts;
                        --before[t];
                        TileCounts after = counts;
                        after[t]         = 0;
                        if(WaitingTypes(before, p.hand.MeldCount()) != WaitingTypes(after, p.hand.MeldCount() + 1)) {
                            continue;
                        }
                    }
                    Action a{ActionType::Ankan, seat, {}, {}};
                    for(const Tile& tile : p.hand.concealed) {
                        if(tile.type == t) {
                            a.tiles.push_back(tile);
                        }
                    }
                    a.tile = a.tiles.front();
                    out.push_back(a);
                }
                if(!p.riichi) {
                    for(const Meld& meld : p.hand.melds) {
                        if(meld.type != MeldType::Pon) {
                            continue;
                        }
                        const Tile fourth = p.hand.FindType(meld.BaseType());
                        if(fourth.IsValid()) {
                            out.push_back(Action{ActionType::Kakan, seat, fourth, {}});
                        }
                    }
                }
            }
        }

        if(p.riichi) {
            out.push_back(Action{ActionType::Discard, seat, m_drawn, {}});
            return out;
        }

        // 打牌の候補（同じ種類・同じ赤は1つにまとめる。ツモ切りは別に残す）
        std::vector<Tile> candidates;
        for(const Tile& tile : p.hand.concealed) {
            if(std::find(m_kuikaeForbidden.begin(), m_kuikaeForbidden.end(), tile.type) != m_kuikaeForbidden.end()) {
                continue;
            }
            const bool isDrawn = !m_afterCall && tile == m_drawn;
            const bool dup     = std::any_of(candidates.begin(), candidates.end(), [&](const Tile& c) {
                const bool cDrawn = !m_afterCall && c == m_drawn;
                return c.type == tile.type && c.red == tile.red && cDrawn == isDrawn;
            });
            if(!dup) {
                candidates.push_back(tile);
            }
        }
        if(candidates.empty()) {
            // 喰い替え禁止で捨てる牌が無いときは制限を外す（まず起きない）
            candidates = p.hand.concealed;
        }
        for(const Tile& tile : candidates) {
            out.push_back(Action{ActionType::Discard, seat, tile, {}});
        }

        const bool canRiichi = p.hand.IsClosed() && !m_afterCall && m_scores[seat] >= m_rules.riichiDeposit &&
                               m_wall.LiveRemaining() >= PlayerCount();
        if(canRiichi) {
            for(const Tile& tile : candidates) {
                TileCounts c = p.hand.ConcealedCounts();
                --c[tile.type];
                if(Shanten(c, p.hand.MeldCount()) == 0) {
                    out.push_back(Action{ActionType::Riichi, seat, tile, {}});
                }
            }
        }
        return out;
    }

    std::vector<Action> Round::ResponseActions(int seat) const {
        std::vector<Action> out;
        if(seat == m_discarder) {
            return out;
        }
        const PlayerState& p    = m_players[seat];
        const Tile&        tile = m_respondTile;

        if(CanWin(seat, tile, false, m_asking == Asking::Kakan)) {
            out.push_back(Action{ActionType::Ron, seat, tile, {}});
        }
        const bool lastTile = m_wall.LiveRemaining() == 0;
        if(m_asking == Asking::Discard && !lastTile && !p.riichi) {
            for(auto& pick : PickSameType(p.hand, tile.type, 2)) {
                out.push_back(Action{ActionType::Pon, seat, tile, pick});
            }
            if(m_wall.CanKan()) {
                for(auto& pick : PickSameType(p.hand, tile.type, 3)) {
                    out.push_back(Action{ActionType::Daiminkan, seat, tile, pick});
                }
            }
            if(PlayerCount() == 4 && seat == Next(m_discarder) && IsSuited(tile.type)) {
                const int n = NumberOf(tile.type);
                // 鳴く牌に対する残り2枚の位置: (-2,-1) (-1,+1) (+1,+2)
                static constexpr int kPairs[3][2] = {{-2, -1}, {-1, 1}, {1, 2}};
                for(const auto& pair : kPairs) {
                    const int na = n + pair[0], nb = n + pair[1];
                    if(na < 1 || nb > 9) {
                        continue;
                    }
                    const TileType ta = static_cast<TileType>(tile.type + pair[0]);
                    const TileType tb = static_cast<TileType>(tile.type + pair[1]);
                    for(const Tile& a : DistinctChoices(p.hand, ta)) {
                        for(const Tile& b : DistinctChoices(p.hand, tb)) {
                            out.push_back(Action{ActionType::Chi, seat, tile, {a, b}});
                        }
                    }
                }
            }
        }
        if(!out.empty()) {
            out.push_back(Action{ActionType::Pass, seat, tile, {}});
        }
        return out;
    }

    // ---------------------------------------------------------------- 行動の適用

    bool Round::Submit(const Action& action) {
        const std::vector<Action> legal = LegalActions(action.seat);
        auto it = std::find_if(legal.begin(), legal.end(), [&](const Action& a) { return a.SameAs(action); });
        if(it == legal.end()) {
            return false;
        }
        const Action chosen = *it;
        if(m_phase == Phase::SelfTurn) {
            ApplySelfAction(chosen);
            return true;
        }
        m_responses[chosen.seat] = chosen;
        if(PendingSeats().empty()) {
            ResolveResponses();
        }
        return true;
    }

    void Round::ApplySelfAction(const Action& action) {
        const int    seat = action.seat;
        PlayerState& p    = m_players[seat];

        switch(action.type) {
            case ActionType::Tsumo: FinishWins({seat}, true, -1, m_drawn, false); return;
            case ActionType::KyuushuKyuuhai: FinishAbortiveDraw(AbortReason::NineTerminals); return;
            case ActionType::Ankan: {
                Meld meld;
                meld.type = MeldType::Ankan;
                for(const Tile& t : action.tiles) {
                    p.hand.Remove(t);
                    meld.tiles.push_back(t);
                }
                SortTiles(meld.tiles);
                p.hand.melds.push_back(meld);
                m_anyCall = true;
                ClearIppatsu();
                Event e;
                e.type = EventType::Call;
                e.seat = seat;
                e.meld = meld;
                Emit(e);
                RevealDora();
                DrawFor(seat, Draw::Kan);
                return;
            }
            case ActionType::Kita: {
                p.hand.Remove(action.tile);
                p.hand.kita.push_back(action.tile);
                Event e;
                e.type = EventType::Kita;
                e.seat = seat;
                e.tile = action.tile;
                Emit(e);
                m_discarder   = seat;
                m_respondTile = action.tile;
                BeginResponses(Asking::Kita);
                return;
            }
            case ActionType::Kakan: {
                for(Meld& meld : p.hand.melds) {
                    if(meld.type == MeldType::Pon && meld.BaseType() == action.tile.type) {
                        p.hand.Remove(action.tile);
                        meld.type = MeldType::Kakan;
                        meld.tiles.push_back(action.tile);
                        SortTiles(meld.tiles);
                        m_pendingKakan = meld;
                        break;
                    }
                }
                Event e;
                e.type = EventType::Call;
                e.seat = seat;
                e.tile = action.tile;
                e.meld = m_pendingKakan;
                Emit(e);
                m_discarder   = seat;
                m_respondTile = action.tile;
                BeginResponses(Asking::Kakan);
                return;
            }
            case ActionType::Discard:
            case ActionType::Riichi: {
                const bool riichi = action.type == ActionType::Riichi;
                p.hand.Remove(action.tile);
                p.hand.Sort();
                if(p.riichi) {
                    p.ippatsu = false;    // リーチ後の自分の打牌で一発は消える
                }
                if(riichi) {
                    p.riichi       = true;
                    p.doubleRiichi = IsFirstTurn(seat);
                    p.ippatsu      = true;
                    m_pendingRiichiSeat = seat;
                }
                p.tempFuriten  = false;
                p.hasDiscarded = true;
                ++p.discardedTypes[action.tile.type];

                RiverTile river;
                river.tile      = action.tile;
                river.tsumogiri = !m_afterCall && action.tile == m_drawn;
                river.riichi    = riichi;
                p.river.push_back(river);

                Event e;
                e.type      = EventType::Discard;
                e.seat      = seat;
                e.tile      = action.tile;
                e.tsumogiri = river.tsumogiri;
                e.riichi    = riichi;
                Emit(e);

                m_rinshanTurn = false;
                m_afterCall   = false;
                m_discarder   = seat;
                m_respondTile = action.tile;
                BeginResponses(Asking::Discard);
                return;
            }
            default: return;
        }
    }

    void Round::BeginResponses(Asking asking) {
        m_asking = asking;
        m_waitingSeats.clear();
        m_responses.fill(std::nullopt);
        m_phase = Phase::Responses;
        for(int i = 1; i < PlayerCount(); ++i) {
            const int seat = (m_discarder + i) % PlayerCount();
            if(!ResponseActions(seat).empty()) {
                m_waitingSeats.push_back(seat);
            }
        }
        if(m_waitingSeats.empty()) {
            ResolveResponses();
        }
    }

    void Round::ResolveResponses() {
        // 打牌者から近い順に見る
        std::vector<Action> ordered;
        for(int i = 1; i < PlayerCount(); ++i) {
            const int seat = (m_discarder + i) % PlayerCount();
            if(m_responses[seat].has_value()) {
                ordered.push_back(*m_responses[seat]);
            }
        }

        // ロンを選ばなかった人は見逃し
        // （役が無くてロンできなかった人も、当たり牌の形なら同じ）
        for(int seat = 0; seat < PlayerCount(); ++seat) {
            if(seat == m_discarder || (m_responses[seat] && m_responses[seat]->type == ActionType::Ron)) {
                continue;
            }
            PlayerState& p      = m_players[seat];
            TileCounts   counts = p.hand.ConcealedCounts();
            ++counts[m_respondTile.type];
            if(Shanten(counts, p.hand.MeldCount()) == -1) {
                (p.riichi ? p.riichiFuriten : p.tempFuriten) = true;
            }
        }

        std::vector<int> winners;
        for(const Action& a : ordered) {
            if(a.type == ActionType::Ron) {
                winners.push_back(a.seat);
                if(!m_rules.doubleRon) {
                    break;
                }
            }
        }
        m_waitingSeats.clear();
        if(!winners.empty()) {
            if(m_asking == Asking::Kita) {
                m_players[m_discarder].hand.kita.pop_back();    // ロンされた北は、和了した人の手に入る
            }
            FinishWins(winners, false, m_discarder, m_respondTile, m_asking == Asking::Kakan);
            return;
        }

        // リーチ者がロンしなかった牌は、フリテンになるので、もうその人には当たらない
        for(int seat = 0; seat < PlayerCount(); ++seat) {
            if(seat != m_discarder && m_players[seat].riichi) {
                ++m_players[seat].passedTypes[m_respondTile.type];
            }
        }

        if(m_asking != Asking::Discard) {
            // 加槓・北抜きが通った
            const bool kan = m_asking == Asking::Kakan;
            m_anyCall      = true;
            ClearIppatsu();
            if(kan) {
                RevealDora();
            }
            DrawFor(m_discarder, kan ? Draw::Kan : Draw::Kita);
            return;
        }

        // 途中流局（鳴きより先。リーチはロンされなかったので成り立つ）
        if(const auto abort = CheckAbort()) {
            AcceptPendingRiichi();
            FinishAbortiveDraw(*abort);
            return;
        }

        // ポン・カン > チー
        const Action* call = nullptr;
        for(const Action& a : ordered) {
            if(a.type == ActionType::Pon || a.type == ActionType::Daiminkan) {
                call = &a;
                break;
            }
        }
        if(call == nullptr) {
            for(const Action& a : ordered) {
                if(a.type == ActionType::Chi) {
                    call = &a;
                    break;
                }
            }
        }
        if(call == nullptr) {
            AfterDiscardPassed();
            return;
        }

        const Action action = *call;
        AcceptPendingRiichi();
        m_players[m_discarder].river.back().called = true;
        m_anyCall = true;
        ClearIppatsu();

        PlayerState& p = m_players[action.seat];
        Meld         meld;
        meld.type       = action.type == ActionType::Chi ? MeldType::Chi : action.type == ActionType::Pon ? MeldType::Pon : MeldType::Daiminkan;
        meld.calledTile = action.tile;
        meld.fromSeat   = m_discarder;
        meld.tiles      = action.tiles;
        meld.tiles.push_back(action.tile);
        SortTiles(meld.tiles);
        for(const Tile& t : action.tiles) {
            p.hand.Remove(t);
        }
        p.hand.melds.push_back(meld);
        // 大三元・大四喜の最後の1組を鳴かせた人は、責任払いになる
        if(m_rules.yakumanLiability && meld.type != MeldType::Chi) {
            const auto sets = [&p](bool (*match)(TileType)) {
                return std::count_if(p.hand.melds.begin(), p.hand.melds.end(), [match](const Meld& m) { return !m.IsSequence() && match(m.BaseType()); });
            };
            if(IsDragon(action.tile.type) && sets(IsDragon) == 3) {
                p.liableDragons = m_discarder;
            } else if(IsWind(action.tile.type) && sets(IsWind) == 4) {
                p.liableWinds = m_discarder;
            }
        }

        Event e;
        e.type     = EventType::Call;
        e.seat     = action.seat;
        e.fromSeat = m_discarder;
        e.tile     = action.tile;
        e.meld     = meld;
        Emit(e);

        if(meld.type == MeldType::Daiminkan) {
            RevealDora();
            DrawFor(action.seat, Draw::Kan);
            return;
        }

        // 鳴いた人の打牌へ。喰い替えになる牌は捨てられない
        m_current   = action.seat;
        m_drawn     = Tile{};
        m_afterCall = true;
        m_kuikaeForbidden.clear();
        m_kuikaeForbidden.push_back(action.tile.type);
        if(meld.type == MeldType::Chi) {
            const TileType called = action.tile.type;
            const int      n      = NumberOf(called);
            if(meld.tiles.front().type == called && n <= 6) {
                m_kuikaeForbidden.push_back(static_cast<TileType>(called + 3));
            } else if(meld.tiles.back().type == called && n >= 4) {
                m_kuikaeForbidden.push_back(static_cast<TileType>(called - 3));
            }
        }
        m_phase = Phase::SelfTurn;
    }

    void Round::AfterDiscardPassed() {
        AcceptPendingRiichi();
        if(m_wall.LiveRemaining() == 0) {
            FinishExhaustiveDraw();
            return;
        }
        DrawFor(Next(m_discarder), Draw::Wall);
    }

    std::optional<AbortReason> Round::CheckAbort() const {
        if(!m_rules.abortiveDraws) {
            return std::nullopt;
        }
        if(PlayerCount() == 4) {
            const TileType first = m_players[0].river.empty() ? Types::East : m_players[0].river.front().tile.type;
            if(!m_anyCall && IsWind(first) &&
               std::all_of(m_players.begin(), m_players.end(), [&](const PlayerState& p) { return p.river.size() == 1 && p.river.front().tile.type == first; })) {
                return AbortReason::FourWinds;
            }
            if(std::all_of(m_players.begin(), m_players.end(), [](const PlayerState& p) { return p.riichi; })) {
                return AbortReason::FourRiichi;
            }
        }
        if(m_wall.KanCount() == Wall::kMaxKans) {
            // 1人で4回なら、四槓子をねらえるので続ける
            const bool alone = std::any_of(m_players.begin(), m_players.end(), [](const PlayerState& p) {
                return std::count_if(p.hand.melds.begin(), p.hand.melds.end(), [](const Meld& m) { return m.IsKan(); }) == Wall::kMaxKans;
            });
            if(!alone) {
                return AbortReason::FourKans;
            }
        }
        return std::nullopt;
    }

    void Round::AcceptPendingRiichi() {
        if(m_pendingRiichiSeat < 0) {
            return;
        }
        m_scores[m_pendingRiichiSeat] -= m_rules.riichiDeposit;
        ++m_deposits;
        Event e;
        e.type = EventType::RiichiAccepted;
        e.seat = m_pendingRiichiSeat;
        Emit(e);
        m_pendingRiichiSeat = -1;
    }

    void Round::RevealDora() {
        m_wall.RevealNextDora();
        Event e;
        e.type = EventType::DoraRevealed;
        e.tile = m_wall.DoraIndicators().back();
        Emit(e);
    }

    void Round::ClearIppatsu() {
        for(PlayerState& p : m_players) {
            p.ippatsu = false;
        }
    }

    // ---------------------------------------------------------------- 終局

    int Round::PayWin(const WinResult& result, int seat, bool tsumo, int fromSeat, int honba, int& liable) {
        const auto has = [&result](Yaku yaku) {
            return std::any_of(result.yaku.begin(), result.yaku.end(), [yaku](const YakuEntry& e) { return e.yaku == yaku; });
        };
        const PlayerState& p = m_players[seat];
        liable = has(Yaku::Daisangen) && p.liableDragons >= 0 ? p.liableDragons : has(Yaku::Daisuushii) ? p.liableWinds : -1;

        const int                    n      = PlayerCount();
        const bool                   dealer = seat == m_setup.dealer;
        std::array<int, kMaxPlayers> pays{};
        if(tsumo) {
            for(int other = 0; other < n; ++other) {
                if(other != seat) {
                    pays[liable >= 0 ? liable : other] += (dealer || other != m_setup.dealer) ? result.tsumoChildPayment : result.tsumoDealerPayment;
                }
            }
        } else if(liable >= 0 && liable != fromSeat) {
            pays[fromSeat] = pays[liable] = result.ronPayment / 2;
        } else {
            pays[fromSeat] = result.ronPayment;
        }
        if(m_setup.wareme >= 0) {
            for(int other = 0; other < n; ++other) {
                pays[other] *= seat == m_setup.wareme || other == m_setup.wareme ? 2 : 1;
            }
        }
        // 積み棒は2倍にしない。責任払いなら、その人がまとめて払う
        if(liable >= 0) {
            pays[liable] += honba * (tsumo ? m_rules.honbaRonBonus / (n - 1) * (n - 1) : m_rules.honbaRonBonus);
        } else if(tsumo) {
            for(int other = 0; other < n; ++other) {
                pays[other] += other != seat ? honba * (m_rules.honbaRonBonus / (n - 1)) : 0;
            }
        } else {
            pays[fromSeat] += honba * m_rules.honbaRonBonus;
        }
        int received = 0;
        for(int other = 0; other < n; ++other) {
            m_scores[other] -= pays[other];
            received += pays[other];
        }
        return received;
    }

    void Round::FinishWins(const std::vector<int>& winners, bool tsumo, int fromSeat, const Tile& tile, bool chankan) {
        // ロンされたリーチ宣言牌は不成立なので、供託は出さない
        if(!tsumo && m_pendingRiichiSeat == fromSeat) {
            m_pendingRiichiSeat = -1;
            m_players[fromSeat].riichi = false;
        }
        bool      first = true;
        bool      dealerWon = false;
        for(int seat : winners) {
            WinRecord record;
            record.seat     = seat;
            record.fromSeat = fromSeat;
            record.winTile  = tile;
            record.hand     = m_players[seat].hand;
            if(!tsumo) {
                record.hand.concealed.push_back(tile);
            }
            record.result = EvaluateWin(record.hand, tile, MakeContext(seat, tsumo, chankan), m_rules);
            dealerWon     = dealerWon || seat == m_setup.dealer;

            int received = PayWin(record.result, seat, tsumo, fromSeat, first ? m_setup.honba : 0, record.liable);
            if(first) {
                received += m_deposits * m_rules.riichiDeposit;
                m_deposits = 0;
            }
            m_scores[seat] += received;
            record.received = received;
            first           = false;

            Event e;
            e.type     = EventType::Win;
            e.seat     = seat;
            e.fromSeat = fromSeat;
            e.tile     = tile;
            Emit(e);
            m_result.wins.push_back(std::move(record));
        }
        Finish(tsumo ? RoundEndKind::Tsumo : RoundEndKind::Ron, dealerWon);
    }

    void Round::FinishExhaustiveDraw() {
        const int n          = PlayerCount();
        int       tenpaiCount = 0;
        for(int seat = 0; seat < n; ++seat) {
            const Hand& hand    = m_players[seat].hand;
            m_result.tenpai[seat] = Shanten(hand.ConcealedCounts(), hand.MeldCount()) == 0;
            tenpaiCount += m_result.tenpai[seat] ? 1 : 0;
        }
        // 流し満貫: 捨て牌がすべて幺九牌で、1枚も鳴かれていない。満貫のツモと同じ支払いで、ノーテン罰符の代わりになる
        bool anyNagashi = false;
        for(int seat = 0; seat < n && m_rules.nagashiMangan; ++seat) {
            const auto& river = m_players[seat].river;
            if(river.empty() || !std::all_of(river.begin(), river.end(), [](const RiverTile& r) { return !r.called && IsYaochu(r.tile.type); })) {
                continue;
            }
            m_result.nagashi[seat] = anyNagashi = true;
            for(int other = 0; other < n; ++other) {
                if(other != seat) {
                    const int pay = seat == m_setup.dealer || other == m_setup.dealer ? 4000 : 2000;
                    m_scores[other] -= pay;
                    m_scores[seat] += pay;
                }
            }
        }
        if(!anyNagashi && tenpaiCount > 0 && tenpaiCount < n) {
            const int receive = m_rules.notenPenaltyTotal / tenpaiCount;
            const int pay     = m_rules.notenPenaltyTotal / (n - tenpaiCount);
            for(int seat = 0; seat < n; ++seat) {
                m_scores[seat] += m_result.tenpai[seat] ? receive : -pay;
            }
        }
        Event e;
        e.type = EventType::ExhaustiveDraw;
        Emit(e);
        Finish(RoundEndKind::ExhaustiveDraw, m_result.tenpai[m_setup.dealer]);
    }

    void Round::FinishAbortiveDraw(AbortReason reason) {
        m_result.abort = reason;
        Event e;
        e.type = EventType::AbortiveDraw;
        e.seat = m_current;
        Emit(e);
        Finish(RoundEndKind::AbortiveDraw, true);
    }

    void Round::Finish(RoundEndKind kind, bool dealerContinues) {
        m_phase                  = Phase::Finished;
        m_result.kind            = kind;
        m_result.dealerContinues = dealerContinues;
        m_result.depositsLeft    = m_deposits;
        for(int seat = 0; seat < PlayerCount(); ++seat) {
            m_result.deltas[seat] = m_scores[seat] - m_setup.scores[seat];
        }
    }
}    // namespace Mahjong
