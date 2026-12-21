#!/usr/bin/env bash
# CodeBro LightBar Pro — Terminal Build / Command Alert Wrapper
# Usage: ./companion/notify.sh <command...>
# Example: ./companion/notify.sh npm run build
# Flashes LightBar GREEN on exit code 0, RED on failure!

HOST="${LIGHTBAR_HOST:-lightbar.local}"

if [ "$#" -eq 0 ]; then
  echo "Usage: $0 <command...>"
  exit 1
fi

"$@"
STATUS=$?

if [ "$STATUS" -eq 0 ]; then
  curl -fsS --max-time 2 "http://${HOST}/alert?type=ok" >/dev/null 2>&1 || true
else
  curl -fsS --max-time 2 "http://${HOST}/alert?type=fail" >/dev/null 2>&1 || true
fi

exit "$STATUS"
