//-------------------------------------------------------------
//! @file    SeatPresenter.hpp
//! @brief   席ごとの演出の窓口
//!
//! 席の人の出来事（ツモ・打牌・鳴き・リーチ・和了）は、まずここに届く。
//! 今は卓の牌を動かすだけ。キャラクターを足すときは、派生クラスでモーション・セリフ・表情を再生し、
//! その長さを返す（牌の出発点をキャラクターの手の位置にするのもここ）。
//-------------------------------------------------------------
#pragma once
#include "Mahjong/Round.hpp"

namespace Mahjong::View {
    class TableView;

    class SeatPresenter {
    public:
        explicit SeatPresenter(int seat)
            : m_seat(seat) {}
        virtual ~SeatPresenter() = default;

        //! 局の始め
        virtual void BeginRound(const Round&) {}
        //! 席の出来事を演出し、次へ進むまで待つ秒数を返す
        virtual float Present(const Event& e, const Round& round, TableView& table);

        int Seat() const { return m_seat; }

    private:
        int m_seat;
    };
}    // namespace Mahjong::View
