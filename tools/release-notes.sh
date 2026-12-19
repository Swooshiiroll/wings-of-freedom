#!/usr/bin/env bash
# The notes of a GitHub release: a short change log, which is what the launcher shows, then the
# release notes. The change log comes from CHANGES.md, the release notes from CHANGELOG.md.
#   tools/release-notes.sh TAG    (v0.1.0-pre.96, v0.1.0 or v0.1.0-1), prints to stdout
# A stable (v0.1.0) and a fix (v0.1.0-1, #386) take their own sections, `## [0.1.0]` and
# `## [0.1.0-1]`. A test build takes Unreleased, and its change log lists only the notes the
# previous test build didn't have, so the earlier test-build tags must be fetched.
set -euo pipefail
cd "$(dirname "$0")/.."
tag=$1
version=${tag#v}
base=${version%%-*}
suffix=${version#"$base"}
suffix=${suffix#-}
test_build=false
if [ -z "$suffix" ]; then
  section_name=$base
elif [[ "$suffix" =~ ^[1-9][0-9]*$ ]]; then
  section_name=$version # a fix: its own section
else
  section_name=Unreleased
  test_build=true
fi
heading="## [$section_name]"

section() { # $1 = file; the lines under this release's heading
  awk -v h="$heading" 'index($0, h) == 1 {on=1; next} on && index($0, "## [") == 1 {exit} on' "$1" |
    tr -d '\r'
}

details=$(section CHANGELOG.md)
[ -n "${details//[[:space:]]/}" ] || {
  echo "CHANGELOG.md has no section $heading for $tag" >&2
  exit 1
}
changes=$(section CHANGES.md | grep '^- ' || true)

if [ "$test_build" = true ]; then
  number=${version##*-pre.}
  previous=$(git tag -l "v$base-pre.*" | sed 's/.*-pre\.//' | sort -n |
    awk -v n="$number" '$1 + 0 < n + 0' | tail -1)
  if [ -n "$previous" ]; then
    seen=$(git show "v$base-pre.$previous:CHANGES.md" 2>/dev/null | tr -d '\r' | grep '^- ' || true)
    if [ -n "$seen" ] && [ -n "$changes" ]; then
      changes=$(grep -vxF -e "$seen" <<<"$changes" || true)
    fi
  fi
fi

printf '## Change log\n\n%s\n\n## Release notes\n\n%s\n' \
  "${changes:-No changes you would notice.}" "$details"
