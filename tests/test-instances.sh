#!/bin/sh
# Several programs at the same time, and one that is killed: test-instances.sh mbpoll2 mbpollctl directory
set -eu
mbpoll2=$1; mbpollctl=$2
rm -rf "$3"; mkdir -p "$3"; cd "$3"
export MBPOLL_STATE_DIR=private/state
pids=
trap 'kill -9 $pids 2>/dev/null || true' EXIT
fail() { echo "$*"; cat ./*.log; exit 1; }

# Waits until this number of servers is listed
wait_for() {
  n=0
  until [ "$("$mbpollctl" list 2>/dev/null | wc -l)" -eq "$1" ]; do
    n=$((n + 1)); [ $n -lt 100 ] || fail "$1 servers expected"
    sleep 0.1
  done
}

for i in 1 2 3 4 5; do
  echo "{\"mode\": \"tcp\", \"connection\": \"127.0.0.1\", \"settings\": \"1517$i\", \"slaves\": [{\"id\": $i}]}" > $i.json
done
for i in 1 2 3 4 5; do
  "$mbpoll2" -S $i.json -f --log-file $i.log &
  pids="$pids $!"
done
wait_for 5
[ "$("$mbpollctl" list | cut -d' ' -f1 | xargs)" = "1 2 3 4 5" ] || fail "wrong numbers"

# Nobody else can use them
[ "$(ls -ld private/state | cut -c1-10)" = drwx------ ] || fail "the directory is not private"
[ "$(ls -l private/state/1.sock | cut -c1-10)" = srw------- ] || fail "the socket is not private"

# The numbers do not have to follow the order of the commands
file=$("$mbpollctl" list | sed -n 's/^3 .* //p')
kill -9 "$("$mbpollctl" status 3 | sed -n 's/.*process //p')"
wait_for 4
"$mbpollctl" list | grep -q '^3 ' && fail "a killed server is listed"
[ ! -e private/state/3.sock ] || fail "a killed server leaves its socket"
"$mbpoll2" -S "$file" -f --log-file again.log &
pids="$pids $!"
wait_for 5
grep -q "number 3 for mbpollctl" again.log || fail "the number 3 is not used again"

for i in 1 2 3 4 5; do "$mbpollctl" stop $i; done
wait_for 0
[ -z "$(ls private/state)" ] || fail "files remain: $(ls private/state)"
