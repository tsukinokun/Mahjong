//-------------------------------------------------------------
//! @file    SeatPresenter.cpp
//! @brief   席ごとの演出の既定（牌を動かすだけ）
//-------------------------------------------------------------
#include "View/SeatPresenter.hpp"

#include "View/TableView.hpp"

namespace Mahjong::View {
    float SeatPresenter::Present(const Event& e, const Round& round, TableView& table) { return table.Animate(e, round); }
}    // namespace Mahjong::View
