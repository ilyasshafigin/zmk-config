#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT="$(cd "$SCRIPT_DIR/.." && pwd)"
source "$SCRIPT_DIR/lib/common.sh"

os=macos
if [[ $# -gt 0 ]]; then
  [[ $# -eq 1 ]] || usage_error "Select exactly one target"
  case "$1" in
    -h|--help)
      echo "Usage: $0 [--os=macos|windows|linux]"
      echo "       $0 --help"
      echo "Generate layouts in local-build/layout (default: macos Universal.bundle)."
      echo "Windows and Linux output goes to the respective target directory."
      echo "Requires git and Bun 1.4 or later."
      exit 0
      ;;
    --os=macos|--os=windows|--os=linux) os="${1#--os=}" ;;
    *) usage_error "Unknown argument: $1" ;;
  esac
fi

need git
need bun

KLAYDE_URL="https://github.com/braindefender/klayde.git"
KLAYDE_COMMIT="762d8ee42130ff2587234df70a02b5c3dfcd1f25"
OUTPUT_ROOT="$ROOT/local-build/layout"
CACHE="$OUTPUT_ROOT/klayde"
SOURCE_BUNDLE="$ROOT/layout/macOS/Universal.bundle"
ensure_file "$ROOT/layout/klayde/en.toml"
ensure_file "$ROOT/layout/klayde/ru.toml"

mkdir -p "$OUTPUT_ROOT"
STAGE="$(mktemp -d "$OUTPUT_ROOT/.stage.XXXXXX")"
cleanup() {
  rm -rf "$STAGE"
}
trap cleanup EXIT

if [[ ! -e "$CACHE" ]]; then
  git init -q "$STAGE/klayde"
  git -C "$STAGE/klayde" remote add origin "$KLAYDE_URL"
  git -C "$STAGE/klayde" fetch -q --depth 1 origin "$KLAYDE_COMMIT"
  git -C "$STAGE/klayde" checkout -q --detach FETCH_HEAD
  mv "$STAGE/klayde" "$CACHE"
fi
[[ -d "$CACHE/.git" ]] || die "Invalid klayde cache: $CACHE"
[[ "$(git -C "$CACHE" rev-parse HEAD)" == "$KLAYDE_COMMIT" ]] || die "Incorrect klayde cache revision: $CACHE"
[[ -z "$(git -C "$CACHE" status --porcelain)" ]] || die "Klayde cache has local changes: $CACHE"

bun run "$CACHE/index.ts" --os="$os" \
  --layout="$ROOT/layout/klayde/en.toml" \
  --layout="$ROOT/layout/klayde/ru.toml" \
  --out="$STAGE/generated"

if [[ "$os" == macos ]]; then
  cp -R "$SOURCE_BUNDLE" "$STAGE/Universal.bundle"
  for lang in En Ru; do
    case "$lang" in
      En) code=EN ;;
      Ru) code=RU ;;
    esac
    name="Universal Layout $lang.keylayout"
    original="$SOURCE_BUNDLE/Contents/Resources/$name"
    generated="$STAGE/generated/macos/ZMK Universal $code.bundle/Contents/Resources/ZMKUniversal$code.keylayout"
    destination="$STAGE/Universal.bundle/Contents/Resources/$name"
    ensure_file "$original"
    ensure_file "$generated"
    opening="$(awk '
      /^<keyboard[[:space:]]/ { count++; tag = $0 }
      END {
        if (count != 1 || tag !~ />[[:space:]]*$/ || tag !~ /maxout="[0-9]+"/) exit 1
        sub(/\r$/, "", tag)
        print tag
      }
    ' "$original")" || die "Expected one keyboard opening tag in $original"
    awk -v opening="$opening" '
      /^<keyboard[[:space:]]/ {
        count++
        if ($0 !~ />[[:space:]]*$/ || !match($0, /maxout="[0-9]+"/)) exit 1
        maxout = substr($0, RSTART, RLENGTH)
        sub(/maxout="[0-9]+"/, maxout, opening)
        print opening
        next
      }
      { print }
      END { if (count != 1) exit 1 }
    ' "$generated" > "$destination" || die "Expected one keyboard opening tag in $generated"
  done
  publish_name="Universal.bundle"
else
  case "$os" in
    windows)
      ensure_file "$STAGE/generated/windows/ZMK Universal EN.klc"
      ensure_file "$STAGE/generated/windows/ZMK Universal RU.klc"
      ;;
    linux)
      ensure_file "$STAGE/generated/linux/ZMKEN"
      ensure_file "$STAGE/generated/linux/ZMKRU"
      ;;
  esac
  mv "$STAGE/generated/$os" "$STAGE/$os"
  publish_name="$os"
fi

if [[ -e "$OUTPUT_ROOT/$publish_name" ]]; then
  mv "$OUTPUT_ROOT/$publish_name" "$STAGE/previous"
  if ! mv "$STAGE/$publish_name" "$OUTPUT_ROOT/$publish_name"; then
    if ! mv "$STAGE/previous" "$OUTPUT_ROOT/$publish_name"; then
      trap - EXIT
      die "Could not restore previous output; preserved at $STAGE/previous"
    fi
    die "Could not publish $publish_name"
  fi
else
  mv "$STAGE/$publish_name" "$OUTPUT_ROOT/$publish_name"
fi
echo "Generated: $OUTPUT_ROOT/$publish_name"
