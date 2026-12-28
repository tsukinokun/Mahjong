//-------------------------------------------------------------
//! @file    ResultText.cpp
//! @brief   局の結果の文章化
//-------------------------------------------------------------
#include "Game/ResultText.hpp"

namespace Mahjong::Game {
    std::string DescribeYaku(const WinResult& result) {
        std::string text;
        for(const YakuEntry& y : result.yaku) {
            if(!text.empty()) {
                text += " ";
            }
            text += YakuName(y.yaku);
        }
        if(result.yakuman == 0) {
            if(result.dora > 0) text += " ドラ" + std::to_string(result.dora);
            if(result.aka > 0) text += " 赤" + std::to_string(result.aka);
            if(result.ura > 0) text += " 裏" + std::to_string(result.ura);
            if(result.nuki > 0) text += " 北" + std::to_string(result.nuki);
        }
        return text;
    }

    std::string DescribePoints(const WinResult& result, int points) {
        std::string text;
        if(result.limit == LimitKind::Yakuman) {
            text = result.yakuman > 1 ? std::to_string(result.yakuman) + "倍役満" : "役満";
        } else if(result.limit != LimitKind::None) {
            text = std::to_string(result.han) + "翻 " + LimitName(result.limit);
        } else {
            text = std::to_string(result.han) + "翻" + std::to_string(result.fu) + "符";
        }
        return text + " " + std::to_string(points) + "点";
    }

    std::string DescribeRound(const Round& round) {
        const RoundResult& r = round.Result();
        switch(r.kind) {
            case RoundEndKind::Ron:
            case RoundEndKind::Tsumo: {
                std::string text;
                for(const WinRecord& w : r.wins) {
                    if(!text.empty()) {
                        text += " / ";
                    }
                    text += r.kind == RoundEndKind::Tsumo ? "ツモ 席" + std::to_string(w.seat)
                                                          : "ロン 席" + std::to_string(w.seat) + "←席" + std::to_string(w.fromSeat);
                    text += " [" + ToNotation(w.hand.concealed);
                    for(const Meld& m : w.hand.melds) {
                        text += " " + ToNotation(m.tiles);
                    }
                    text += "] " + DescribeYaku(w.result) + " " + DescribePoints(w.result, w.received);
                    text += w.liable >= 0 ? " 責任払い:席" + std::to_string(w.liable) : "";
                }
                return text;
            }
            case RoundEndKind::ExhaustiveDraw: {
                std::string text = "流局 聴牌:";
                bool        any  = false;
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    if(r.tenpai[seat]) {
                        text += " 席" + std::to_string(seat);
                        any = true;
                    }
                }
                text += any ? "" : " なし";
                for(int seat = 0; seat < round.PlayerCount(); ++seat) {
                    text += r.nagashi[seat] ? " 流し満貫:席" + std::to_string(seat) : "";
                }
                return text;
            }
            default: return AbortName(r.abort);
        }
    }
}    // namespace Mahjong::Game
