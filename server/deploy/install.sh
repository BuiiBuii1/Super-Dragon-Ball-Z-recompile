#!/bin/sh
# Installs or updates the Super Dragon Ball Z match server on a Linux machine with systemd (Ubuntu, Debian, ...). Run as root: sudo sh install.sh
set -eu
PORT=47743
[ "$(id -u)" = 0 ] || { echo "Please run: sudo sh install.sh"; exit 1; }
cd "$(dirname "$0")"
FILE="sdbz-server-$(uname -m)"
[ -f "$FILE" ] || { echo "There is no server program for this machine ($(uname -m))."; exit 1; }
install -m 755 "$FILE" /usr/local/bin/sdbz-server.new
mv /usr/local/bin/sdbz-server.new /usr/local/bin/sdbz-server
# DynamicUser: runs as a user of its own that owns nothing and cannot write anywhere
cat > /etc/systemd/system/sdbz-server.service <<UNIT
[Unit]
Description=Super Dragon Ball Z match server
After=network-online.target
Wants=network-online.target

[Service]
ExecStart=/usr/local/bin/sdbz-server $PORT
Restart=always
RestartSec=3
DynamicUser=yes
NoNewPrivileges=yes
ProtectSystem=strict
ProtectHome=yes
PrivateTmp=yes
PrivateDevices=yes
CapabilityBoundingSet=
RestrictAddressFamilies=AF_INET
MemoryMax=128M

[Install]
WantedBy=multi-user.target
UNIT
systemctl daemon-reload
systemctl enable sdbz-server >/dev/null 2>&1
systemctl restart sdbz-server
if command -v ufw >/dev/null && ufw status | grep -q "Status: active"; then ufw allow $PORT/udp >/dev/null; echo "Opened UDP port $PORT in the firewall."; fi
sleep 1
if systemctl is-active --quiet sdbz-server; then
  echo "The match server is running on UDP port $PORT and starts again by itself."
  echo "If your provider has its own firewall page, allow UDP port $PORT there too."
else
  echo "It did not start. The reason:"; journalctl -u sdbz-server -n 15 --no-pager; exit 1
fi
