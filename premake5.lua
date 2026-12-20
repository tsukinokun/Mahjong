include "External/TsukinoEngine/Tools/premake/tsukino.lua"

workspace "Mahjong"
    startproject "Mahjong"
    location ".build"
    tsukino_workspace_defaults()

include "External/TsukinoEngine"

project "Mahjong"
    kind "WindowedApp"
    language "C++"
    cppdialect "C++20"
    location ".build/Mahjong"

    targetdir ("bin/%{cfg.buildcfg}")
    objdir ("bin-int/%{cfg.buildcfg}/Mahjong")

    files { "src/**.cpp", "src/**.hpp" }
    includedirs { "src" }

    filter "action:vs*"
        buildoptions { "/permissive-" }
    filter {}

    tsukino_link()             -- エンジンのinclude・lib・NuGet
    tsukino_release_payload()  -- 組み込みアセット・ツール・ライセンス条文

----------------------------------------
-- ルール層の単体テスト。bin/<構成>/Mahjong.Tests.exe を実行し、終了コード 0 なら全部成功
-- ルール層（src/Mahjong）と CPU（src/AI）はエンジンに依存しないので、そのファイルだけを一緒にコンパイルする
----------------------------------------
project "Mahjong.Tests"
    kind "ConsoleApp"
    language "C++"
    cppdialect "C++20"
    location ".build/Mahjong.Tests"

    targetdir ("bin/%{cfg.buildcfg}")
    objdir ("bin-int/%{cfg.buildcfg}/Mahjong.Tests")

    files { "tests/**.cpp", "src/Mahjong/**.cpp", "src/Mahjong/**.hpp", "src/AI/**.cpp", "src/AI/**.hpp" }
    includedirs { "src" }

    filter "action:vs*"
        buildoptions { "/permissive-" }
    filter {}

    tsukino_link()
