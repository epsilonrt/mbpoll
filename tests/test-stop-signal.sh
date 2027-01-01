#!/bin/sh
# A server ends properly when a signal asks for it: test-stop-signal.sh mbpoll2 directory
set -eu
rm -rf "$2"; mkdir -p "$2"; cd "$2"
echo '{"mode": "tcp", "connection": "127.0.0.1", "settings": "15149", "slaves": [{"id": 1}]}' > server.json

for signal in TERM HUP INT; do
  rm -f log
  "$1" -S server.json -f --log-file log &
  pid=$!
  trap 'kill -9 $pid 2>/dev/null || true' EXIT
  n=0
  until grep -q "server on" log 2>/dev/null; do
    n=$((n + 1)); [ $n -lt 100 ] || { echo "not started"; exit 1; }
    sleep 0.1
  done
  kill -$signal $pid
  code=0; wait $pid || code=$?
  [ $code = 0 ] || { echo "$signal: exit code $code"; exit 1; }
  tail -n 1 log | grep -q "info: stopped$" || { echo "$signal: wrong log"; cat log; exit 1; }
done

# nohup: the end of the session has no effect
rm -f log
(trap '' HUP; exec "$1" -S server.json -f --log-file log) &
pid=$!
n=0
until grep -q "server on" log 2>/dev/null; do
  n=$((n + 1)); [ $n -lt 100 ] || { echo "not started"; exit 1; }
  sleep 0.1
done
kill -HUP $pid; sleep 0.5
kill -0 $pid || { echo "nohup: stopped by HUP"; exit 1; }
kill -TERM $pid; wait $pid
