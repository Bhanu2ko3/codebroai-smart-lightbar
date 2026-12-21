#!/usr/bin/env bash
# CodeBro LightBar Pro — Keyboard Shortcut CLI Controller
# Bind to Ubuntu Settings -> Keyboard -> Custom Shortcuts:
#   toggle | next | coding | warm | night | cinema | flash-ok | flash-fail

HOST="${LIGHTBAR_HOST:-lightbar.local}"
CMD="${1:-toggle}"

get_state() {
  curl -fsS --max-time 2 "http://${HOST}/state"
}

case "$CMD" in
  toggle)
    CUR=$(get_state | python3 -c "import sys,json; print(json.load(sys.stdin)['p'])")
    NEXT=$((1 - CUR))
    curl -fsS --max-time 2 "http://${HOST}/set?p=${NEXT}" >/dev/null
    ;;
  next)
    CUR=$(get_state | python3 -c "import sys,json; print(json.load(sys.stdin)['fx'])")
    NEXT=$(( (CUR + 1) % 23 ))
    curl -fsS --max-time 2 "http://${HOST}/set?fx=${NEXT}" >/dev/null
    ;;
  coding)   curl -fsS --max-time 2 "http://${HOST}/preset?id=0" >/dev/null ;;
  warm)     curl -fsS --max-time 2 "http://${HOST}/preset?id=1" >/dev/null ;;
  night)    curl -fsS --max-time 2 "http://${HOST}/preset?id=2" >/dev/null ;;
  cinema)   curl -fsS --max-time 2 "http://${HOST}/preset?id=3" >/dev/null ;;
  flash-ok) curl -fsS --max-time 2 "http://${HOST}/alert?type=ok" >/dev/null ;;
  flash-fail) curl -fsS --max-time 2 "http://${HOST}/alert?type=fail" >/dev/null ;;
  *)
    echo "Usage: $0 {toggle|next|coding|warm|night|cinema|flash-ok|flash-fail}"
    exit 1
    ;;
esac
