#!/bin/zsh
# Keeps the Link Board app from expiring. A free Apple account signs apps for only 7 days, so this rebuilds the app
# with a fresh signature and reinstalls it on each of your devices when that device's copy is within 3 days of
# expiring. install.sh schedules it every 6 hours (and at login); you don't run it by hand.
# Devices:  ~/Library/Application Support/LinkBoardRefresh/devices  (one device ID per line, written by install.sh)
# Log:      ~/Library/Application Support/LinkBoardRefresh/refresh.log
export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
export PATH=/usr/bin:/bin:/usr/sbin:/sbin
IOS=${0:A:h:h}                                    # the ios/ folder this script lives in
STATE="$HOME/Library/Application Support/LinkBoardRefresh"
SOON=$((3*86400))
mkdir -p "$STATE"; exec >>"$STATE/refresh.log" 2>&1
[[ -f "$STATE/devices" ]] || { echo "$(date): no devices file, run install.sh"; exit 1 }
DEVICES=(${(f)"$(grep -v '^ *#' "$STATE/devices" | grep .)"})
BUNDLE=$(grep -m1 -o 'PRODUCT_BUNDLE_IDENTIFIER = [^;]*' "$IOS/LinkBoard.xcodeproj/project.pbxproj" | sed 's/.*= //;s/"//g')
now=$(date +%s)
toepoch(){ date -j -u -f "%Y-%m-%dT%H:%M:%SZ" "$1" +%s 2>/dev/null || echo 0 }

need=()
for id in $DEVICES; do exp=$(cat "$STATE/$id" 2>/dev/null || echo 0); (( exp - now < SOON )) && need+=$id; done
(( ${#need} )) || exit 0                          # everything has 3+ days left: nothing to do
# only build if at least one of those devices is around right now (awake on the same Wi-Fi, or plugged in)
list=$(xcrun devicectl list devices 2>/dev/null)
here=(); for id in $need; do print -r -- "$list" | grep "$id" | grep -qv unavailable && here+=$id; done
(( ${#here} )) || exit 0
need=($here)
echo "== $(date): refreshing $need"

# Throw out cached signing profiles for the app that expire soon, so Xcode makes a fresh 7-day one
for f in "$HOME/Library/Developer/Xcode/UserData/Provisioning Profiles"/*(N) "$HOME/Library/MobileDevice/Provisioning Profiles"/*(N); do
  p=$(security cms -D -i "$f" 2>/dev/null) || continue
  print -r -- "$p" | grep -q "$BUNDLE" || continue
  e=$(print -r -- "$p" | plutil -extract ExpirationDate raw -o - - 2>/dev/null)
  (( $(toepoch "$e") - now < SOON )) && { echo "removing old profile ($e)"; rm -f "$f" }
done

cd "$IOS" || exit 1
xcodebuild -project LinkBoard.xcodeproj -scheme LinkBoard -configuration Debug -destination generic/platform=iOS \
  -derivedDataPath "$STATE/build" -allowProvisioningUpdates -allowProvisioningDeviceRegistration build -quiet \
  || { echo "build failed, will try again next run"; exit 1 }
APP=("$STATE"/build/Build/Products/Debug-iphoneos/*.app(N)); APP=$APP[1]
e=$(security cms -D -i "$APP/embedded.mobileprovision" | plutil -extract ExpirationDate raw -o - -)
echo "built; signing good until $e"

for id in $need; do
  if xcrun devicectl device install app --device $id "$APP" >/dev/null 2>&1; then
    echo "$id: installed"; toepoch "$e" > "$STATE/$id"
  else
    echo "$id: not reachable, will try again next run"
  fi
done
