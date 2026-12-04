#!/usr/bin/env bash
# Brings the changes of a GaggiMate release into AnitaMate.
#
#   scripts/upstream-sync.sh            # latest GaggiMate release
#   scripts/upstream-sync.sh v1.11.0    # a specific release
#
# AnitaMate does not share git history with GaggiMate, so instead of a merge this applies the upstream
# diff between the release recorded in UPSTREAM and the new one, with a three-way fallback. Paths listed
# in .upstream-ignore are left out. The result is staged, including files with conflict markers, and a
# Markdown report is written to $SYNC_REPORT (default: .git/upstream-sync-report.md). Nothing is committed.
set -euo pipefail

cd "$(git rev-parse --show-toplevel)"

field() { sed -n "s/^$1=//p" UPSTREAM; }
repo="$(field repo)"
base="$(field tag)"
target="${1:-$(gh api "repos/${repo}/releases/latest" --jq .tag_name)}"
report="${SYNC_REPORT:-.git/upstream-sync-report.md}"

if [[ "$target" == "$base" ]]; then
  echo "Already on upstream ${base}."
  exit 0
fi
if [[ -n "$(git status --porcelain)" ]]; then
  echo "Working tree is not clean; commit or stash first." >&2
  exit 1
fi

echo "==> Fetching ${repo} ${base} and ${target}"
git fetch --quiet --no-tags --depth=1 "https://github.com/${repo}.git" \
  "+refs/tags/${base}:refs/upstream-sync/base" "+refs/tags/${target}:refs/upstream-sync/target"
target_commit="$(git rev-parse 'refs/upstream-sync/target^{commit}')"

excludes=()
while IFS= read -r path; do
  [[ -z "$path" || "$path" == \#* ]] && continue
  excludes+=(":(exclude)${path}")
done < .upstream-ignore

echo "==> Applying ${base}..${target}"
patch="$(mktemp)"
log="$(mktemp)"
trap 'rm -f "$patch" "$log"' EXIT
git diff --binary -M refs/upstream-sync/base refs/upstream-sync/target -- . "${excludes[@]}" > "$patch"
changed="$(git apply --numstat "$patch" | wc -l | tr -d ' ')"

apply_ok=true
git apply --3way --index "$patch" 2> "$log" || apply_ok=false
conflicts="$(git diff --name-only --diff-filter=U)"
failed="$(grep -E '^error: ' "$log" | grep -v 'Applied patch' || true)"

# Keep conflicted files staged with their markers, so the result can be committed and fixed in review.
if [[ -n "$conflicts" ]]; then
  echo "$conflicts" | xargs git add --
fi

sed -i.bak -e "s/^tag=.*/tag=${target}/" -e "s/^commit=.*/commit=${target_commit}/" UPSTREAM && rm -f UPSTREAM.bak
git add UPSTREAM

{
  echo "Upstream GaggiMate **${target}** (was ${base}): ${changed} files changed upstream."
  echo
  echo "Compare: https://github.com/${repo}/compare/${base}...${target}"
  echo
  if [[ -n "$conflicts" ]]; then
    echo "### Conflicts to resolve"
    echo "These files contain conflict markers (<<<<<<< / >>>>>>>):"
    echo
    echo "$conflicts" | sed 's/^/- `/; s/$/`/'
    echo
  fi
  if [[ "$apply_ok" == false && -n "$failed" ]]; then
    echo "### Changes that could not be applied"
    echo '```'
    echo "$failed"
    echo '```'
    echo
  fi
  if [[ -z "$conflicts" && "$apply_ok" == true ]]; then
    echo "All upstream changes applied cleanly."
  fi
} > "$report"

cat "$report"
