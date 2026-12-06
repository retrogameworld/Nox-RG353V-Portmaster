#!/bin/bash
# Optional system tweaks for ArkOS on RK3566 handhelds (RG353V/VS/M/P, RG503...), made alongside the NoX Core
# port. None is needed to play. Run on the handheld (over SSH, or from a terminal) as the ark user:
#
#   bash install-extras.sh zram volume-click controllers     (any of the three)
#   bash install-extras.sh remove                            (takes all three away again)
#
#   zram          1 GB of compressed RAM swap at every boot: heavy games can't run out of memory.
#   volume-click  a short tick at each volume-button press, at the new volume, heard in every game
#                 (ArkOS shows no volume bar over games).
#   controllers   lets games talk to Sony DualSense / DualShock 4 pads directly (SDL's full driver:
#                 right mapping, light bar, rumble), over USB and Bluetooth.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
[ $# -gt 0 ] || { sed -n '2,14p' "$0"; exit 1; }

for what in "$@"; do
  case "$what" in
    zram)
      sudo install -m 755 "$HERE/zram-swap/zram-swap.sh" /usr/local/bin/zram-swap.sh
      sudo install -m 644 "$HERE/zram-swap/zram-swap.service" /etc/systemd/system/zram-swap.service
      sudo systemctl daemon-reload && sudo systemctl enable --now zram-swap.service
      swapon --show ;;
    volume-click)
      sudo install -m 755 "$HERE/volume-click/volume-click.py" /usr/local/bin/volume-click.py
      sudo install -m 644 "$HERE/volume-click/volume-click.service" /etc/systemd/system/volume-click.service
      sudo systemctl daemon-reload && sudo systemctl enable --now volume-click.service
      systemctl is-active volume-click ;;
    controllers)
      sudo install -m 644 "$HERE/controllers/70-sony-controllers.rules" /etc/udev/rules.d/70-sony-controllers.rules
      sudo udevadm control --reload-rules && echo "controller rule installed (reconnect the pad)" ;;
    remove)
      sudo systemctl disable --now zram-swap.service volume-click.service 2>/dev/null || true
      sudo rm -f /usr/local/bin/zram-swap.sh /etc/systemd/system/zram-swap.service \
                 /usr/local/bin/volume-click.py /etc/systemd/system/volume-click.service \
                 /etc/udev/rules.d/70-sony-controllers.rules
      sudo systemctl daemon-reload && sudo udevadm control --reload-rules
      echo "extras removed" ;;
    *) echo "unknown: $what (zram, volume-click, controllers or remove)"; exit 1 ;;
  esac
done
