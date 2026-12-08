#!/bin/zsh
# Build the `reclaim` wrapper to ~/.local/bin/reclaim and ad-hoc sign it.
#   build.sh         -> build + sign
#   build.sh --lock  -> also chflags uchg (protect against accidental deletion by security tools)
set -e
DIR=${0:A:h}
BIN="$HOME/.local/bin/reclaim"
mkdir -p "$HOME/.local/bin"
[[ -e "$BIN" ]] && chflags nouchg "$BIN" 2>/dev/null || true
clang -O2 -Wall -o "$BIN" "$DIR/reclaim.c"
codesign --force --sign - "$BIN"
echo "built: $BIN ($(stat -f '%z' "$BIN") bytes, cdhash stable across identical rebuilds)"
if [[ "$1" == "--lock" ]]; then
  chflags uchg "$BIN"
  echo "locked with uchg (user-immutable). To update later: chflags nouchg \"$BIN\"; rebuild."
fi
