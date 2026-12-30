#!/usr/bin/env bash
# Create a readable GitHub issue containing the tail of a failed CI log.
# (Public repo API reads issues without auth, so the agent can inspect failures.)
set -u

LOG="${1:?log path required}"
STAGE="${2:-build}"

if [ ! -f "$LOG" ]; then
    echo "report_failure: log not found: $LOG"
    exit 0
fi

if [ -z "${GITHUB_TOKEN:-}" ] || [ -z "${GITHUB_REPOSITORY:-}" ]; then
    echo "report_failure: no GITHUB_TOKEN/GITHUB_REPOSITORY; dumping tail:"
    tail -n 120 "$LOG"
    exit 0
fi

python3 - "$LOG" "$STAGE" <<'PY'
import json, os, sys, urllib.request

log_path, stage = sys.argv[1], sys.argv[2]
try:
    text = open(log_path, errors="replace").read()
except Exception as exc:
    text = "cannot read log: %s" % exc
tail = "\n".join(text.splitlines()[-220:])
run_id = os.environ.get("GITHUB_RUN_ID", "?")
run_url = "https://github.com/%s/actions/runs/%s" % (os.environ.get("GITHUB_REPOSITORY", ""), run_id)
body = ("CI stage failed: **%s**\n\nRun: %s\n\n```\n%s\n```\n" % (stage, run_url, tail))[:60000]
payload = {
    "title": "[fable-rom ci] %s failed (run %s)" % (stage, run_id),
    "body": body,
}
req = urllib.request.Request(
    "https://api.github.com/repos/%s/issues" % os.environ["GITHUB_REPOSITORY"],
    data=json.dumps(payload).encode(),
    headers={
        "Authorization": "Bearer " + os.environ["GITHUB_TOKEN"],
        "Accept": "application/vnd.github+json",
        "Content-Type": "application/json",
        "User-Agent": "fable-ci",
    },
    method="POST",
)
try:
    with urllib.request.urlopen(req, timeout=20) as resp:
        data = json.load(resp)
        print("failure issue created: #%s %s" % (data.get("number"), data.get("html_url")))
except Exception as exc:
    print("failed to create issue:", exc)
    print(tail)
PY
exit 0
