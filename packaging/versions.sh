# Dependency versions for the release builds, shared by both scripts.
QT_VERSION=6.8.3
LLVM_MINGW_TOOL=tools_llvm_mingw1706  # the toolchain Qt's win64_llvm_mingw build is made with
LLVM_MINGW_PACKAGE=qt.tools.win64_llvm_mingw1706

# Upstream keeps month-end builds for two years. The floating "latest"
# drops older branches, even when the requested FFmpeg version hasn't changed.
BTBN=https://github.com/FFmpeg-Builds/FFmpeg-Builds/releases/download/autobuild-2026-10-31-12-59
FFMPEG_BUILD=n9.0.2-39-g7adfbe40dc
FFMPEG_BRANCH=9.0
declare -A FFMPEG_SHA256=(
    [linux64-lgpl]=5a58e2dffad4835ee3418939f2676d6898489f8e047299f5f62ee0da3f8dd5dc
    [linux64-gpl]=90a42a7d9689c031beacc3d03b139fd8243351d616988e8a74188df949fe5d08
    [win64-lgpl]=e907b01fa4783913151237e37df2a10fa97d99a1598a021bf59d4ae62ffed4c0
    [win64-gpl]=1d9823c35c7a7e2f54d1438cf61030d6efabe3278de01c191309d1e828bb74df
)
