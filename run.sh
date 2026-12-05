#!/bin/sh
set -eu

ROOT=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
API_PID=
WEB_PID=
OPEN_BROWSER=1
API_URL=http://127.0.0.1:8765/
WEB_URL=http://127.0.0.1:8000/

case "${1:-}" in
  "") ;;
  --no-browser) OPEN_BROWSER=0 ;;
  -h|--help)
    echo "Usage: ./run.sh [--no-browser]"
    exit 0
    ;;
  *)
    echo "Unknown option: $1" >&2
    echo "Usage: ./run.sh [--no-browser]" >&2
    exit 2
    ;;
esac

port_in_use() {
  command -v lsof >/dev/null 2>&1 || return 1
  lsof -nP -iTCP:"$1" -sTCP:LISTEN >/dev/null 2>&1
}

for port in 8765 8000; do
  if port_in_use "$port"; then
    echo "Port $port is already in use. Stop the existing service and run ./run.sh again." >&2
    exit 1
  fi
done

cleanup() {
  trap - EXIT INT TERM
  if [ -n "$WEB_PID" ]; then
    kill "$WEB_PID" 2>/dev/null || true
    wait "$WEB_PID" 2>/dev/null || true
  fi
  if [ -n "$API_PID" ]; then
    kill "$API_PID" 2>/dev/null || true
    wait "$API_PID" 2>/dev/null || true
  fi
  echo "Mini-C Studio stopped."
}
trap cleanup EXIT
trap 'exit 130' INT
trap 'exit 143' TERM

cd "$ROOT"
echo "Building Mini-C compiler..."
make -j8

echo "Starting local compiler API..."
python3 backend/server.py &
API_PID=$!

echo "Starting Mini-C Studio..."
python3 -m http.server 8000 --bind 127.0.0.1 --directory "$ROOT/frontend" &
WEB_PID=$!

wait_for_service() {
  name=$1
  url=$2
  pid=$3
  attempt=0
  while [ "$attempt" -lt 10 ]; do
    if curl --silent --max-time 1 --output /dev/null "$url"; then
      return 0
    fi
    if ! kill -0 "$pid" 2>/dev/null; then
      echo "$name failed to start. Check the error above." >&2
      return 1
    fi
    attempt=$((attempt + 1))
    sleep 1
  done
  echo "$name did not respond at $url" >&2
  return 1
}

wait_for_service "Compiler API" "$API_URL" "$API_PID"
wait_for_service "Web app" "$WEB_URL" "$WEB_PID"

echo "Mini-C Studio is ready at $WEB_URL"
echo "Press Ctrl+C to stop both local services."

if [ "$OPEN_BROWSER" -eq 1 ]; then
  if command -v open >/dev/null 2>&1; then
    open "$WEB_URL" >/dev/null 2>&1 || true
  elif command -v xdg-open >/dev/null 2>&1; then
    xdg-open "$WEB_URL" >/dev/null 2>&1 || true
  fi
fi

wait "$WEB_PID"
