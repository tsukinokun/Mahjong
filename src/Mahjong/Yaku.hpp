//-------------------------------------------------------------
//! @file    Yaku.hpp
//! @brief   役と、和了時の状況
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Agari.hpp"
#include "Mahjong/Hand.hpp"
#include "Mahjong/RuleConfig.hpp"

#include <cstdint>
#include <vector>

namespace Mahjong {
    enum class Yaku : std::uint8_t {
        // 1翻
        Riichi, Ippatsu, MenzenTsumo, Pinfu, Tanyao, Iipeikou,
        Haku, Hatsu, Chun, SeatWind, RoundWind,
        Haitei, Houtei, Rinshan, Chankan,
        // 2翻
        DoubleRiichi, Sanshoku, Ittsu, Chanta, Chiitoitsu, Toitoi, Sanankou,
        SanshokuDoukou, Sankantsu, Shousangen, Honroutou,
        // 3翻以上
        Ryanpeikou, Honitsu, Junchan, Chinitsu,
        // 役満
        Kokushi, Suuankou, Daisangen, Tsuuiisou, Ryuuiisou, Chinroutou,
        Shousuushii, Daisuushii, Chuuren, Suukantsu, Tenhou, Chiihou,
        Count,
    };

    const char* YakuName(Yaku yaku);
    constexpr bool IsYakuman(Yaku yaku) { return yaku >= Yaku::Kokushi; }

    //! 成立した役1つ。役満は han = 13 * 倍数
    struct YakuEntry {
        Yaku yaku = Yaku::Riichi;
        int  han  = 0;
    };

    //-------------------------------------------------------------
    //! @struct  WinContext
    //! @brief   和了したときの状況（役の判定に要る、手牌以外のこと）
    //-------------------------------------------------------------
    struct WinContext {
        bool tsumo        = false;
        int  seatWind     = 0;        // 0=東 … 3=北。0 なら親
        int  roundWind    = 0;        // 場風
        bool riichi       = false;
        bool doubleRiichi = false;
        bool ippatsu      = false;
        bool lastTile     = false;    // 海底（ツモ）・河底（ロン）
        bool rinshan      = false;
        bool chankan      = false;
        bool tenhou       = false;
        bool chiihou      = false;
        std::vector<TileType> doraIndicators;
        std::vector<TileType> uraIndicators;    // リーチしていなければ数えない
        int  playerCount  = 4;

        bool IsDealer() const { return seatWind == 0; }
    };

    struct YakuResult {
        std::vector<YakuEntry> list;
        int                    han     = 0;    // 役の翻の合計（ドラを除く）
        int                    yakuman = 0;    // 役満の倍数（0 なら通常の役）
    };

    //! 1つの分解と待ちの選び方で成立する役を挙げる。hand.concealed は和了牌を含む
    YakuResult DetectYaku(const AgariShape& shape, const WaitChoice& wait, const Hand& hand, TileType winTile,
                          const WinContext& context, const RuleConfig& rules);
}    // namespace Mahjong
