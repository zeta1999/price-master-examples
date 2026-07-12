#!/usr/bin/env bash
# Reassemble the split SibeliusSaga demo binaries.
#
# The binaries are shipped as <=30 MB `SibeliusSaga-<platform>.partNN` chunks
# (too big to store as single git blobs). This concatenates each set of chunks
# back into the runnable binary and verifies it against the recorded SHA-256.
#
#   ./reassemble.sh            # reassemble every platform found here
#   ./reassemble.sh linux-amd64-cuda   # just one platform
#
# run_examples.sh also does this automatically for the platform it needs.
set -euo pipefail
cd "$(dirname "$0")"
shopt -s nullglob

# Portable SHA-256 (Linux: sha256sum; macOS: shasum -a 256).
sha256_of() {
  if command -v sha256sum >/dev/null 2>&1; then sha256sum "$1" | cut -d' ' -f1
  elif command -v shasum   >/dev/null 2>&1; then shasum -a 256 "$1" | cut -d' ' -f1
  else echo "no sha256 tool (need sha256sum or shasum)" >&2; return 1; fi
}

want="${1:-}"
found=0
for shaf in SibeliusSaga-*.sha256; do
  base="${shaf%.sha256}"                 # e.g. SibeliusSaga-linux-amd64
  tag="${base#SibeliusSaga-}"
  [ -z "$want" ] || [ "$want" = "$tag" ] || continue
  parts=( "$base".part* )
  if [ ${#parts[@]} -eq 0 ]; then
    echo "no .part chunks for $base — skipping" >&2
    continue
  fi
  found=1
  cat "${parts[@]}" > "$base"
  chmod +x "$base"
  exp="$(cat "$shaf")"
  got="$(sha256_of "$base")"
  if [ "$exp" = "$got" ]; then
    echo "OK   $base  ($got)"
  else
    echo "FAIL $base  sha256 mismatch (want $exp, got $got)" >&2
    exit 1
  fi
done

if [ "$found" != 1 ]; then
  echo "no split binaries found in $(pwd)${want:+ for platform '$want'}" >&2
  exit 1
fi
