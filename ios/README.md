# Link board for iPhone

A small iOS app, called **Link Live** on your Home Screen, that shows the live board full screen. It's a thin shell around the website, so any change pushed to the board shows up in the app on its own. You only reinstall from Xcode when the free install runs out (every 7 days) or when the Swift code in this folder changes, and the app tells you both.

What the app adds over Safari:

- Opens full screen from your Home Screen, no browser bars
- **Keep screen awake** in Settings actually holds the screen on (Safari's version is spotty)
- Pull down to refresh
- Links (alerts, GoodMaps, GitHub) open in Safari instead of inside the app
- An offline screen with a retry button
- Banners when a rebuild is needed or the install is about to expire

## Set it up (a few minutes, once)

You need a Mac with Xcode (16 or newer) and a free Apple account. No paid developer account.

1. **Open the project.** Clone or pull this repo, then open `ios/LinkBoard.xcodeproj` (GitHub Desktop's "Open in Xcode" works if it opens that file).
2. **Signing.** Click the blue **LinkBoard** project at the top of the file list > the **LinkBoard** target > **Signing & Capabilities**. Pick your Apple account under **Team** (add it in Xcode > Settings > Accounts if it's not there). If Xcode says the bundle ID is taken, change `com.ryandicicco.linkboard` to something like `com.yourname.linkboard`.
3. **Install.** Plug in your iPhone, pick it at the top of the window as the run destination, and press **Run** (⌘R).
   - First time only: turn on **Developer Mode** on the phone (Settings > Privacy & Security > Developer Mode) and restart when asked.
   - If the app won't open because of an "untrusted developer," go to Settings > General > VPN & Device Management and trust your Apple account.

The icon, the location permission text and iOS 17 as the minimum are already set in the project.

## Keeping it running

- **Board changes** (anything in `index.html`): nothing to do. The app loads the live site and refreshes when you come back to it after 5 minutes, or when you pull down.
- **Every 7 days:** a free Apple account signs apps for 7 days, then they stop opening. The app shows a **Reinstall soon** banner 2 days before. Plug in your phone, open the project, press Run. Or let your Mac do it for you (below). Your settings stay, since they live in the app's storage.
- **App code changes** (the Swift files here): the app shows an **App update available** banner. Pull the repo and press Run.

### Never reinstall by hand (optional)

Your Mac can do the weekly reinstall for you. [`auto-refresh/`](auto-refresh/) has a script that checks every 6 hours, and when an install has less than 3 days left, rebuilds the app with a fresh 7-day signature and puts it back on your phone or iPad. You'd basically never see it expire.

1. Install the app once from Xcode as above, on each device you want covered.
2. On each device, open Xcode > Window > Devices and Simulators, pick the device and tick **Connect via network**, so the Mac can reach it over Wi-Fi.
3. In Terminal, from the repo folder, run:
   ```
   ios/auto-refresh/install.sh
   ```
   That signs up every iPhone and iPad paired with the Mac. To pick specific ones, add their IDs after it (`xcrun devicectl list devices` lists them).

What it needs: the Mac awake at some point every few days (a closed, sleeping Mac catches up when it wakes), and each device on the same Wi-Fi or plugged in when a check runs. A locked device is fine. If a device is away, the script skips it and tries again at the next check.

To see what it did: `~/Library/Application Support/LinkBoardRefresh/refresh.log`. To turn it off: `ios/auto-refresh/install.sh --remove`. Your device IDs stay in that folder on your Mac, not in the repo.

With a paid Apple Developer account ($99 a year), installs last a year instead of 7 days, and the same app can go out through TestFlight.

## For whoever edits the Swift code

When you change anything in this folder, bump `shellBuild` in `ContentView.swift` and `build` in `/ios-version.json` at the repo root to the same new number, and put a short line in `notes`. Installed apps compare the two and show the update banner.
