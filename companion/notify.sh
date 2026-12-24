#!/usr/bin/env bash
# CodeBro LightBar Pro — Terminal Build / Command Alert Wrapper
# Usage: ./companion/notify.sh <command...>
# Example: ./companion/notify.sh npm run build
# Flashes LightBar GREEN on exit code 0, RED on failure!

HOST="${LIGHTBAR_HOST:-lightbar.local}"
FALLBACK_IP="${LIGHTBAR_IP:-192.168.1.18}"

if [ "$#" -eq 0 ]; then
  echo "Usage: $0 <command...>"
  exit 1
fi

"$@"
STATUS=$?

TYPE="ok"
[ "$STATUS" -ne 0 ] && TYPE="fail"

curl --noproxy '*' -fsS --max-time 2 "http://${HOST}/alert?type=${TYPE}" >/dev/null 2>&1 || \
  curl --noproxy '*' -fsS --max-time 2 "http://${FALLBACK_IP}/alert?type=${TYPE}" >/dev/null 2>&1 || true

exit "$STATUS"
