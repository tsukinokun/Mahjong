//-------------------------------------------------------------
//! @file    main.cpp
//! @brief   ルール層の単体テストの入口（引数に文字列を渡すと、名前に含むテストだけ実行）
//-------------------------------------------------------------
#include <Tsukino/Core/Testing/UnitTest.hpp>

int main(int argc, char* argv[]) {
    return Tsukino::Core::Testing::RunAll(argc, argv);
}
