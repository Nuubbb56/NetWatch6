#!/bin/sh
set -eu

if [ "$(id -u)" -ne 0 ] || { [ "$#" -ne 2 ] && [ "$#" -ne 4 ]; }; then
    printf 'Aufruf: sudo sh %s SERVER_IPV6 SERVER_NAME [ROUTER_IPV6 ROUTER_NAME]\n' "$0" >&2
    exit 2
fi

server_ip=$1
server_name=$2
case "$server_name${4-}" in
    *[!A-Za-z0-9._-]*|'') printf 'Ungueltiger Geraetename.\n' >&2; exit 2 ;;
esac
ip -6 -o addr show | awk -v expected="$server_ip" '
    { split($4, address, "/"); if (address[1] == expected) found=1 }
    END { exit !found }
'
if [ "$#" -eq 4 ]; then
    case "$3" in
        *[!0-9a-fA-F:]*|'') printf 'Ungueltige Routeradresse.\n' >&2; exit 2 ;;
    esac
    test -n "$4"
fi

source_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
app=/opt/netwatch6/bin
config=/etc/netwatch6-collect
for binary in netwatch6 netwatch6-mariadb prometheus-node-exporter; do
    test -x "$app/$binary"
done
test -n "$server_name"
id netwatch6_writer >/dev/null
install -d -m 0755 "$config"
printf 'NETWATCH6_COLLECTOR_ID=%s\nNETWATCH6_EXPORTER_LISTEN=[%s]:9100\n' \
    "$server_name" "$server_ip" > "$config/collector.conf"
printf 'name,ipv6,location,role,enabled\n%s,%s,Hamburg,Datenbankserver,true\n' \
    "$server_name" "$server_ip" > "$config/pi-devices.csv"
if [ "$#" -eq 4 ]; then
    printf 'name,ipv6,location,role,enabled\n%s,%s,Hamburg,Router,true\n' \
        "$4" "$3" > "$config/router-devices.csv"
fi

install -m 0755 "$source_dir/collect.sh" "$app/collect.sh"
for unit in netwatch6-node-exporter.service netwatch6-collect.service netwatch6-collect.timer; do
    install -m 0644 "$source_dir/$unit" "/etc/systemd/system/$unit"
done
systemctl daemon-reload
systemctl enable netwatch6-node-exporter.service
systemctl restart netwatch6-node-exporter.service
curl --noproxy '*' -g -fsS --connect-timeout 2 --max-time 4 --retry 4 \
    --retry-connrefused "http://[$server_ip]:9100/metrics" -o /dev/null
systemctl start netwatch6-collect.service
systemctl enable --now netwatch6-collect.timer
systemctl is-active --quiet netwatch6-node-exporter.service
systemctl is-active --quiet netwatch6-collect.timer
