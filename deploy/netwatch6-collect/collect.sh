#!/bin/sh
set -eu

umask 077
app=/opt/netwatch6/bin
state=/var/lib/netwatch6-collect
config=/etc/netwatch6-collect
pending="$state/pending"
mkdir -p "$pending"
cycle=$(mktemp -d "$state/.capture.XXXXXX")
trap 'rm -rf -- "$cycle"' EXIT
trap 'exit 1' HUP INT TERM

capture() {
    source_kind=$1
    devices=$2
    shift 2
    capture_result=0
    "$app/netwatch6" "$@" --devices "$devices" --once --no-dashboard \
        --timeout-ms 3000 --csv "$cycle/$source_kind.csv" \
        --log "$cycle/$source_kind.log" --status-json "$cycle/$source_kind.json" || capture_result=$?
    [ "$capture_result" -eq 0 ] || [ "$capture_result" -eq 4 ] || return "$capture_result"
    test -s "$cycle/$source_kind.csv" || return 1
    mv -- "$cycle/$source_kind.csv" "$pending/$source_kind.$(date -u +%s).${cycle##*.}.csv"
}

result=0
capture NODE_EXPORTER "$config/pi-devices.csv" --pi || result=1
if [ -f "$config/router-devices.csv" ]; then
    capture ICMPV6 "$config/router-devices.csv" --metrics /dev/null || result=1
fi

for source_kind in NODE_EXPORTER ICMPV6; do
    for csv in "$pending/$source_kind".*.csv; do
        [ -f "$csv" ] || continue
        if "$app/netwatch6-mariadb" "$csv" "$NETWATCH6_COLLECTOR_ID" "$source_kind"; then
            rm -- "$csv"
        else
            result=1
            break
        fi
    done
done
exit "$result"
