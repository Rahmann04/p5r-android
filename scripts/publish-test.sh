#!/usr/bin/env bash
set -euo pipefail

REPO_ROOT="$(git rev-parse --show-toplevel 2>/dev/null)" || {
  echo "ERROR: run this script inside the p5r-android repository." >&2
  exit 1
}
cd "$REPO_ROOT"

if [[ -n "$(git status --porcelain)" ]]; then
  echo "ERROR: working tree is not clean. Commit or stash local changes first." >&2
  exit 1
fi

REMOTE="${P5R_REMOTE:-}"
if [[ -z "$REMOTE" ]]; then
  for candidate in $(git remote); do
    url="$(git remote get-url "$candidate" 2>/dev/null || true)"
    if [[ "$url" == *"Rahmann04/p5r-android"* ]]; then
      REMOTE="$candidate"
      break
    fi
  done
fi

if [[ -z "$REMOTE" ]]; then
  echo "ERROR: could not find a remote for Rahmann04/p5r-android." >&2
  echo "Set it explicitly with P5R_REMOTE=<remote-name>." >&2
  exit 1
fi

git fetch "$REMOTE" development test
SOURCE="$REMOTE/development"
TARGET="$REMOTE/test"
MESSAGE="$(git log -1 --format=%B "$SOURCE")"

if [[ -z "$MESSAGE" ]]; then
  echo "ERROR: could not read the latest development commit message." >&2
  exit 1
fi

if git show-ref --verify --quiet refs/heads/test; then
  git switch test
else
  git switch --track -c test "$TARGET"
fi
git reset --hard "$TARGET"

# Replace the index and tracked working tree with the exact development snapshot.
# The current test HEAD remains the parent of the new single commit.
git read-tree -u "$SOURCE"
git add -A

if git diff --cached --quiet; then
  echo "No file changes: test already contains the current development snapshot."
  exit 0
fi

git -c core.hooksPath=/dev/null commit -m "$MESSAGE"
git push "$REMOTE" test

echo "Published the complete development snapshot to test in one commit."
