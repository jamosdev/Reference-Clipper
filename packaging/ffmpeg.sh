# Sourced after versions.sh and deps are set. Only the LGPL tree ships.
ffmpeg_lgpl="$deps/ffmpeg-$FFMPEG_BUILD-lgpl"
ffmpeg_gpl="$deps/ffmpeg-$FFMPEG_BUILD-gpl"

# Call directly under set -e. Bash disables errexit inside command substitutions.
fetch_ffmpeg() (
    local platform="$1" flavour="$2" dest="$3" ext name tmp
    if [ -d "$dest" ]; then return; fi
    case "$platform" in
        linux64) ext=tar.xz ;;
        win64) ext=zip ;;
        *) echo "Unsupported FFmpeg platform: $platform" >&2; return 1 ;;
    esac
    name="ffmpeg-$FFMPEG_BUILD-$platform-$flavour-shared-$FFMPEG_BRANCH"
    tmp="$(mktemp -d "$deps/ffmpeg.XXXXXXXX")"
    trap 'rm -rf "$tmp"' EXIT
    echo "Downloading $BTBN/$name.$ext"
    curl -fsSL --retry 3 -o "$tmp/$name.$ext" "$BTBN/$name.$ext"
    (
        cd "$tmp"
        echo "${FFMPEG_SHA256[$platform-$flavour]}  $name.$ext" | sha256sum -c -
        case "$platform" in
            linux64) tar -xJf "$name.$ext" ;;
            win64) 7z x -bso0 "$name.$ext" ;;
        esac
    )
    # Publish the cache directory only after the entire archive was extracted.
    mv "$tmp/$name" "$dest"
)
