#!/bin/sh
set -eu

public_dir=/var/lib/netwatch6-live/public
query=/opt/netwatch6-live/04_live_status.sql
temporary=$(mktemp /var/lib/netwatch6-live/.status.XXXXXX)
trap 'rm -f -- "$temporary"' EXIT
trap 'exit 1' HUP INT TERM

mariadb --protocol=SOCKET --user=netwatch6_reader --database=netwatch6 \
    --default-character-set=utf8mb4 --connect-timeout=3 \
    --batch --skip-column-names --raw < "$query" > "$temporary"
test -s "$temporary"
chmod 0644 "$temporary"
mv -f -- "$temporary" "$public_dir/live-status.json"
