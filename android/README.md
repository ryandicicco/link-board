# Link Board for Android

A small Android app, called **Link Live** in your app drawer, that shows the live board full screen, like the [iPhone app](../ios/README.md). It's a thin shell around the website, so any change pushed to the board shows up in the app on its own. Unlike the iPhone app, a sideloaded Android app never expires, so you only have to install it once.

What the app adds over a Chrome shortcut:

- Opens full screen from your home screen, no browser bars
- **Keep screen awake** in Settings actually holds the screen on
- Pull down to refresh
- Links (alerts, GitHub) open in your browser instead of inside the app
- An offline screen with a retry button
- A banner when a new version of the app is out

Needs Android 8.0 or newer.

## Install it

1. On your phone or tablet, download **[LinkBoard.apk](https://ryandicicco.github.io/link-board/android/LinkBoard.apk)**.
2. Open the downloaded file (from the notification, or Files > Downloads).
3. The first time, Android asks whether your browser or Files app can install unknown apps. Tap **Settings**, turn on **Allow from this source**, then go back and tap **Install**. You can turn this setting back off later.
4. If Google Play Protect warns that it doesn't recognize the app, tap **More details** > **Install anyway**. That warning shows for any app that isn't from the Play Store.
5. Open **Link Live** from your app drawer, then follow the board's own setup (API key, home and work stations), same as on the web.

Settings live inside the app, so they don't carry over from Chrome. Your location is only used if you turn on "Pick home or work station by my location" in the board's Settings, and then Android asks for permission the first time. It's never sent anywhere, same as on the web (see [Privacy](../README.md#privacy)).

## Updates

- **Board changes** (anything in `index.html`): nothing to do. The app loads the live site, refreshes when you come back to it after 5 minutes, or when you pull down.
- **App changes** (the code in this folder, which is rare): the app shows an **App update available** banner. Tap **Download**, open the file, and install it over the old one. Your settings stay.

## Build it yourself

You don't need to, but if you want to change the app or would rather not install someone else's APK:

1. Install [Android Studio](https://developer.android.com/studio) (or just the command-line tools and a JDK 17+).
2. Open this `android/` folder in Android Studio and press **Run** with your phone plugged in (USB debugging on), or from a terminal run `./gradlew assembleRelease` in this folder.
3. Without a `keystore.properties` file, the release build is signed with your computer's debug key. It installs fine, but Android won't install it over a copy signed with a different key (like the one linked above), so uninstall that one first.

## For whoever edits the app code

- When you change anything in this folder, bump `versionCode` (and `versionName`) in `app/build.gradle`, and set `build` in [`/android-version.json`](../android-version.json) to the same number, with a short line in `notes`. Installed apps compare the two and show the update banner.
- Release builds are signed with the project's key, which is **not in this repo**. Put a `keystore.properties` next to this README (it's git-ignored) with `storeFile`, `storePassword`, `keyAlias` and `keyPassword`, run `./gradlew assembleRelease`, and copy `app/build/outputs/apk/release/app-release.apk` to `android/LinkBoard.apk`. Every update has to be signed with that same key, or Android refuses to install it over the old version.
- The page talks to the app through `window.LinkBoardAndroid.postMessage()`, with the same `{awake: true/false}` message the iPhone app gets.
