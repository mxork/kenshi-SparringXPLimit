#!/usr/bin/env bash
# Builds build/SparringXPLimit.dll with the VC++ 2010 x64 compiler under Wine.
# The toolchain lives outside the project; override with TOOLCHAIN=...
set -euo pipefail
cd "$(dirname "$0")"

TOOLCHAIN=${TOOLCHAIN:-$HOME/.local/share/kenshi-toolchain}
export WINEPREFIX=$TOOLCHAIN/wineprefix WINEDEBUG=-all
unset DISPLAY WAYLAND_DISPLAY

VC="$TOOLCHAIN/msroot/vc_stdamd64/Program Files(64)/Microsoft Visual Studio 10.0/VC"
VCINC="$TOOLCHAIN/msroot/vc_stdx86/Program Files/Microsoft Visual Studio 10.0/VC/include"
SDK="$TOOLCHAIN/msroot/WinSDKBuild_amd64/Program Files/Microsoft SDKs/Windows/v7.1"
DEPS=$TOOLCHAIN/deps

win() { winepath -w "$1"; }
INCLUDE="$(win "$VCINC");$(win "$SDK/Include");$(win "$DEPS");$(win "$DEPS/KenshiLib/Include");$(win "$DEPS/KenshiLib/Include/kenshi");$(win "$DEPS/boost_1_60_0")"
LIB="$(win "$VC/lib/amd64");$(win "$SDK/Lib/x64");$(win "$DEPS/KenshiLib/Libraries");$(win "$DEPS/boost_1_60_0/stage/lib")"
export INCLUDE LIB

mkdir -p build
rm -f build/*.obj build/SparringXPLimit.dll

# flags follow the Release configuration of KenshiLib_Examples
wine "$VC/bin/amd64/cl.exe" /nologo /c /W3 /O2 /Oi /Gy /GL /MD /EHsc \
    /DNDEBUG /D_CONSOLE /DUNICODE /D_UNICODE \
    /Fobuild\\ src\\*.cpp

wine "$VC/bin/amd64/link.exe" /nologo /DLL /LTCG /OPT:REF /OPT:ICF /MACHINE:X64 \
    /OUT:build\\SparringXPLimit.dll build\\*.obj \
    kenshilib.lib MyGUIEngine_x64.lib OgreMain_x64.lib

# mod/ is the folder to install and publish
cp build/SparringXPLimit.dll LICENSE mod/

ls -l build/SparringXPLimit.dll
