# Link board for iPhone

A small iOS app that shows the live board full screen. It's a thin shell around the website, so any change pushed to the board shows up in the app on its own. You only reinstall from Xcode when the free install runs out (every 7 days) or when the Swift code in this folder changes, and the app tells you both.

What the app adds over Safari:

- Opens full screen from your Home Screen, no browser bars
- **Keep screen awake** in Settings actually holds the screen on (Safari's version is spotty)
- Pull down to refresh
- Links (alerts, GoodMaps, GitHub) open in Safari instead of inside the app
- An offline screen with a retry button
- Banners when a rebuild is needed or the install is about to expire

## Set it up (about 10 minutes, once)

You need a Mac with Xcode and a free Apple account. No paid developer account.

1. **Get the code.** Clone this repo, or pull if you already have it.
2. **Make a new project.** In Xcode: File > New > Project > iOS > App. Name it `LinkBoard`, Interface **SwiftUI**, Language **Swift**. Save it anywhere (outside this repo is fine).
3. **Swap in the code.** In the project navigator, delete the `ContentView.swift` and `LinkBoardApp.swift` Xcode made (Move to Trash). Then drag `ContentView.swift` and `LinkBoardApp.swift` from this `ios/LinkBoard` folder into the project. In the dialog that pops up, pick **Reference files in place** (on older Xcode: uncheck **Copy items if needed**), so the project points at the files in the repo. That way pulling the repo updates the app's code.
4. **Icon.** Open `Assets` > `AppIcon` and drag `AppIcon-1024.png` into the 1024 slot.
5. **Location (for the optional location setting).** Click the project > the `LinkBoard` target > **Info** tab > hover a row and click **+**. Add **Privacy - Location When In Use Usage Description** with something like `Shows the station nearest you. Your location stays on this phone.`
6. **Minimum iOS.** On the **General** tab, set **Minimum Deployments** to iOS 17 or newer.
7. **Signing.** On **Signing & Capabilities**, check **Automatically manage signing** and pick your Apple account under **Team** (Xcode > Settings > Accounts to add it). If the bundle ID is taken, change it to something like `com.yourname.linkboard`.
8. **Install.** Plug in your iPhone, pick it as the run destination at the top, and press **Run** (⌘R).
   - First time only: turn on **Developer Mode** on the phone (Settings > Privacy & Security > Developer Mode) and restart when asked.
   - If the app won't open because of an "untrusted developer," go to Settings > General > VPN & Device Management and trust your Apple account.

This code hasn't been compiled yet. It was written without a Mac on hand, so if Xcode shows an error, copy it into an issue or a chat and it can be fixed quickly.

## Keeping it running

- **Board changes** (anything in `index.html`): nothing to do. The app loads the live site and refreshes when you come back to it after 5 minutes, or when you pull down.
- **Every 7 days:** a free Apple account signs apps for 7 days, then they stop opening. The app shows a **Reinstall soon** banner 2 days before. Plug in your phone, open the project, press Run. Your settings stay, since they live in the app's storage.
- **App code changes** (the Swift files here): the app shows an **App update available** banner. Pull the repo and press Run.

With a paid Apple Developer account ($99 a year), installs last a year instead of 7 days, and the same app can go out through TestFlight.

## For whoever edits the Swift code

When you change anything in this folder, bump `shellBuild` in `ContentView.swift` and `build` in `/ios-version.json` at the repo root to the same new number, and put a short line in `notes`. Installed apps compare the two and show the update banner.
