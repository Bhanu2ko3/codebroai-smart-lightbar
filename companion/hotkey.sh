#!/usr/bin/env bash
# CodeBro LightBar Pro — Keyboard Shortcut CLI Controller
# Bind to Ubuntu Settings -> Keyboard -> Custom Shortcuts:
#   toggle | next | coding | warm | night | cinema | flash-ok | flash-fail

HOST="${LIGHTBAR_HOST:-lightbar.local}"
FALLBACK_IP="${LIGHTBAR_IP:-192.168.1.18}"
CMD="${1:-toggle}"

TARGET=$(getent hosts "$HOST" | awk '{print $1; exit}')
[ -z "$TARGET" ] && TARGET="$FALLBACK_IP"

get_state() {
  curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/state"
}

case "$CMD" in
  toggle)
    CUR=$(get_state | python3 -c "import sys,json; print(json.load(sys.stdin)['p'])")
    NEXT=$((1 - CUR))
    curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/set?p=${NEXT}" >/dev/null
    ;;
  next)
    CUR=$(get_state | python3 -c "import sys,json; print(json.load(sys.stdin)['fx'])")
    NEXT=$(( (CUR + 1) % 23 ))
    curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/set?fx=${NEXT}" >/dev/null
    ;;
  coding)     curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/preset?id=0" >/dev/null ;;
  warm)       curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/preset?id=1" >/dev/null ;;
  night)      curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/preset?id=2" >/dev/null ;;
  cinema)     curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/preset?id=3" >/dev/null ;;
  flash-ok)   curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/alert?type=ok" >/dev/null ;;
  flash-fail) curl --noproxy '*' -fsS --max-time 2 "http://${TARGET}/alert?type=fail" >/dev/null ;;
  *)
    echo "Usage: $0 {toggle|next|coding|warm|night|cinema|flash-ok|flash-fail}"
    exit 1
    ;;
esac
