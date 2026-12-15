#!/bin/sh
set -eu

if [ "$(id -u)" -ne 0 ] || [ "$#" -ne 1 ]; then
    printf 'Aufruf: sudo sh deploy/netwatch6-live/install.sh IPv6-Adresse-des-Servers\n' >&2
    exit 2
fi
address=$1
if ! ip -6 -o address show scope global | awk -v target="$address" '
    { split($4, address, "/"); if (address[1] == target) found = 1 }
    END { exit !found }
'; then
    printf 'Die IPv6-Adresse ist auf diesem Server nicht konfiguriert.\n' >&2
    exit 2
fi

app_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
query="$app_dir/../../sql/mariadb/04_live_status.sql"
test -r "$query"
id netwatch6_reader >/dev/null
busybox --list | grep -qx httpd
runuser -u netwatch6_reader -- mariadb --protocol=SOCKET --user=netwatch6_reader \
    --database=netwatch6 --batch --skip-column-names < "$query" >/dev/null

install -d -m 0755 /opt/netwatch6-live
install -d -m 0755 -o netwatch6_reader -g netwatch6_reader \
    /var/lib/netwatch6-live /var/lib/netwatch6-live/public
install -m 0644 "$query" /opt/netwatch6-live/04_live_status.sql
install -m 0755 "$app_dir/publish.sh" /opt/netwatch6-live/publish.sh
install -m 0644 "$app_dir/index.html" /var/lib/netwatch6-live/public/index.html
for unit in netwatch6-live.service netwatch6-live-export.service netwatch6-live-export.timer; do
    install -m 0644 "$app_dir/$unit" "/etc/systemd/system/$unit"
done
printf 'NETWATCH6_LISTEN=[%s]:8086\n' "$address" > /etc/netwatch6-live.conf

systemctl daemon-reload
systemctl start netwatch6-live-export.service
systemctl enable --now netwatch6-live-export.timer netwatch6-live.service
systemctl restart netwatch6-live.service
systemctl is-active --quiet netwatch6-live-export.timer
systemctl is-active --quiet netwatch6-live.service
printf 'Dashboard: http://[%s]:8086/\n' "$address"
