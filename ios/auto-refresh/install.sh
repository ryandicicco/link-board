#!/bin/zsh
# Sets up automatic reinstalls of the Link Board app, so the free 7-day install never runs out.
#   ios/auto-refresh/install.sh               use every iPhone and iPad paired with this Mac
#   ios/auto-refresh/install.sh <ID> <ID>     use just these devices (IDs from: xcrun devicectl list devices)
#   ios/auto-refresh/install.sh --remove      turn it off
set -e
HERE=${0:A:h}
STATE="$HOME/Library/Application Support/LinkBoardRefresh"
LABEL=com.linkboard.refresh
PLIST="$HOME/Library/LaunchAgents/$LABEL.plist"
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
launchctl bootout gui/$(id -u)/$LABEL 2>/dev/null || true
if [[ $1 == --remove ]]; then rm -f "$PLIST"; echo "Auto-refresh is off. (The log is still in $STATE.)"; exit 0; fi

mkdir -p "$STATE" "$HOME/Library/LaunchAgents"
if (( $# )); then
  print -l -- "$@" > "$STATE/devices"
else
  j=$(mktemp); xcrun devicectl list devices --json-output "$j" >/dev/null 2>&1
  : > "$STATE/devices"; i=0
  while id=$(plutil -extract "result.devices.$i.hardwareProperties.udid" raw -o - "$j" 2>/dev/null); do
    [[ $(plutil -extract "result.devices.$i.hardwareProperties.reality" raw -o - "$j" 2>/dev/null) == physical ]] && echo "$id" >> "$STATE/devices"
    i=$((i+1))
  done; rm -f "$j"
fi
[[ -s "$STATE/devices" ]] || { echo "No devices found. Install the app once from Xcode first, or pass the device IDs."; exit 1 }
chmod +x "$HERE/refresh.sh"
cat > "$PLIST" <<PL
<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0"><dict>
  <key>Label</key><string>$LABEL</string>
  <key>ProgramArguments</key><array><string>/bin/zsh</string><string>$HERE/refresh.sh</string></array>
  <key>StartInterval</key><integer>21600</integer>
  <key>RunAtLoad</key><true/>
  <key>LowPriorityIO</key><true/>
</dict></plist>
PL
launchctl bootstrap gui/$(id -u) "$PLIST"
echo "Auto-refresh is on for:"; sed 's/^/  /' "$STATE/devices"
echo "It checks every 6 hours. Log: $STATE/refresh.log"
