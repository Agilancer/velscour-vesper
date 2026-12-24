#!/bin/bash
# tools/ci.sh [commit] [out folder]: waits until GitHub has built and tried the card of a commit (HEAD), then says how it went. The logs are left as <out folder>/<job>.log (default build/ci).
# Only GitHub's REST interface through `gh api`: that is what a Claude session in the cloud has. It takes twenty minutes or so from the push: run it in the background. JOBS_ONLY=1 does not wait.
cd "$(dirname "$0")/.." || exit 2; C=$(git rev-parse "${1:-HEAD}") O=${2:-build/ci}; R=repos/$(git remote get-url origin | sed -E 's#(\.git)?/?$##; s#.*[:/]([^/]+/[^/]+)$#\1#')
for _ in $(seq 30); do id=$(gh api "$R/actions/runs?head_sha=$C&per_page=20" --jq '[.workflow_runs[]|select(.name=="console")][0].id // empty'); [ -n "$id" ] && break; sleep 4; done; [ -n "$id" ] || { echo "no run for $C (a push of nothing but .md files starts none)"; exit 1; }
until [ -n "$JOBS_ONLY" ] || [ "$(gh api "$R/actions/runs/$id" --jq .status 2>/dev/null)" = completed ]; do sleep 20; done
mkdir -p "$O"; bad=0; echo "run $id of $C"
while read -r job name end; do gh api "$R/actions/jobs/$job/logs" 2>/dev/null | sed -E 's/^\xEF?\xBB?\xBF?[0-9TZ:.-]+ //' >"$O/$name.log"; echo "== $name: $end"; grep -nE '^FAULT|stopped at line|^##\[error|^[0-9]+ faults|places, ' "$O/$name.log" | cut -c1-200; case $end in success|skipped) ;; *) bad=1 ;; esac; done < <(gh api "$R/actions/runs/$id/jobs" --jq '.jobs[]|"\(.id) \(.name) \(.conclusion)"')
gh api "$R/actions/runs/$id/artifacts" --jq '.artifacts[]|"\(.name)  \(.size_in_bytes / 1000000 | floor) MB  '"https://github.com/${R#repos/}/actions/runs/$id"'/artifacts/\(.id)"'; exit $bad
