<img src="icon.png" width="72" alt="Link Board icon">

# Link Board

A live departure board for the Sound Transit Link light rail, styled like an LED station sign on a wood map. I originally made it so I could glance at it before heading out to work and know exactly when to leave, but it has since grown to include more QOL features.

**Live app:** https://ryandicicco.github.io/link-board/

## Features

- **Next two trains per direction** at any station, like the signs on the platform (`1 Federal Way DT 3, 14`). Rows are sorted with the soonest train on top. A small signal icon after the times shows the trains are tracked live: green when they're on time, red when one is 3 or more minutes late, and no icon when the board only has the schedule (those times show dim). When the next train is an hour or more away (overnight, before the first train), the board shows its scheduled time instead, like `5:04 AM`, and the leave-by panel shows a specific time of when to leave.
- **Leave-by time** for your commute. Set a home and work station plus how long it takes you to get there (walking or by scooter/bike), and it tells you when to head out (LEAVE IN # MIN) or says GO NOW. It also builds in spare minutes at the station (2 by default, adjustable in Settings), so you're not sprinting to catch the train only to see it leave as you get there.
- **Two tabs: Commute** and **Where to**. The board remembers which one you were on.
  - **Commute**
     -  The leave-by countdown between your home and work stations. With the location setting on, it opens to whichever of the two is closer, and once you're actually at the station (a 📍 YOU'RE HERE tag shows up) it switches from LEAVE IN to NEXT TRAIN IN # MIN. If you're at some other station, Commute shows that one instead, and Home and Work mean "get me there from here": tap one for the next train (and any transfer) to that station. Tap it again to clear.
  - **Where to**
     - This mode is meant for any other trip. Pick a **From** and **To** station and the app works out the route: which line and direction, the soonest train if both lines go there, or where to transfer. It shows the next trains rather than a leave-by time. With location on, **From** starts at the station nearest you (📍), and you can change it any time. You can also tap a departure row to just follow that train, or tap a station on the map to make it your destination (it gets an orange ring; tap it again to clear).
- **Station maps.** Tap the station name on the departure board (it has a small map icon) to open that station's interactive layout from GoodMaps, the indoor wayfinding app Sound Transit uses, with floors, entrances, elevators and platforms. There's a **Full screen** button for a bigger view (with **Exit full screen** to get back), and a link to open it in GoodMaps directly. As of the time of writing, Sound Transit has not published a web link for the Pinehurst station, so that popup will direct you to download the GoodMaps app from either the App Store or Google Play store.
- **Live train map** of the 1 and 2 Lines. Each line has two lanes, one per direction, and trains keep right like the real thing. A steady dot means a train is stopped at a station and a blinking dot with an arrow means it's moving.
- **Service alerts** for the whole 1 and 2 Lines, no matter which station you're looking at. The Alerts button shows an amber count when something affects travel (delays, single tracking, closures). Minor notices like escalator outages are listed separately and don't count toward the badge.
- **Future lines** (3 Line, 4 Line, Everett Extension, Tacoma Dome Extension, Ballard Extension, West Seattle Extension, infill stations) can be turned on in Settings. They show as dashed, unlit LEDs.
- **LED font** for the clock, station name and departures, drawn on a real 5x7 dot grid. The clock colon blinks.
- **Official Sound Transit line colors** and bullet style as specified in their [Brand Guidelines](https://www.soundtransit.org/get-to-know-us/our-brand/colors).
- **Connections** under the train list, like the displays on board: the Link lines that stop there, plus the N and S Line (Sounder), streetcar, Amtrak, ferry, monorail, Greyhound and airport where they connect. The row only shows where there's an actual connection, so most 1 Line stations south of Stadium and 2 Line stations from Judkins Park east don't have one. Amtrak and Greyhound use their official logos (see [`logos/`](logos/README.md)).
- **Fits the screen** on a Mac, iPad or big monitor. Phones instead get a stacked layout, where the departures and leave-by time fit on screen, and the map sits below at full width (scroll down), with a **Full screen** button to open it on its own.

## Setup

1. Open the live link above. For iPhone/iPad (Safari), Tap **Share > Add to Home Screen** to get it as a full-screen app. For Android (Google Chrome), Tap **More** <img width="16" height="16" alt="More" src="https://github.com/user-attachments/assets/6e1cea2c-4ef7-44e7-89c5-45c84245e77b" /> > **Install and create shortcut** <img width="16" height="16" alt="Install and create shortcut" src="https://github.com/user-attachments/assets/7cd46ab3-5bee-4969-b272-f43841977007" /> > **Create shortcut**. Or install the [iPhone app](#iphone-app) or [Android app](#android-app) instead.


2. If you already have a OneBusAway API key, tap the **gear** button to open Settings and paste it in the API Key box. It also works with the public `TEST` key, but that one is shared by everyone and gets heavily rate limited. You can request a free personal OneBusAway API key from Sound Transit by emailing oba_api_key@soundtransit.org, include your name, and acknowledge that you've read and agreed to the [Transit Data Terms of Use](https://www.soundtransit.org/help-contacts/business-information/open-transit-data-otd/transit-data-terms-use).
3. The first time you open the app, a setup card asks for your home and work stations and how long it takes you to get to the station. Nothing is preset, so no one else's commute is built into the page. You can change all of this later in Settings.

Your key and settings are saved in your own browser only. They are never part of this repo, so it's safe for the code to be public. As such, you will need to paste the key and adjust any other settings once on each device or browser you use.

## Settings

| Setting | Description |
| --- | --- |
| Home / Work station | Stations the Home and Work buttons jump to, and the trip the leave-by time is calculated for |
| Default (next to each station) | Walking or Scooter/bike for that side of your commute. When the board moves to that station (or you come back after a few hours), it switches to its default. Flipping it on the board still sticks for that trip. Tap the lit one again for no default |
| Walk / Scooter/bike times | Minutes to get to each station. The Walking or Scooter/bike button on the board picks which pair to use |
| Spare time at station | Extra minutes the leave-by time keeps in hand once you get to the station (2 by default, 0 to 15) |
| Show future lines and stations | Shows future planned stations and lines on the map. Off by default |
| Keep screen awake | Stops the screen from dimming or sleeping while the board is open. This works on the live app (not a local file) in Chrome and Safari, including Add to Home Screen on iPad |
| Pick home or work station by my location (optional) | Off by default. When on, **Commute** opens to whichever of your home and work stations is closer and switches to your next train when you're at the station, and **Where to** starts from the station nearest you. Your location is only compared to the station coordinates on your device and is never sent anywhere. Tapping Home or Work yourself overrides it for 20 minutes. See [Privacy](#privacy). |
| Clock | 12-hour or 24-hour |
| Frame | Light oak, maple, walnut, slate, black, cherry, navy, forest green or white, for the board and the pop-ups |
| LED text | Line colors (green 1 Line, blue 2 Line), or all amber, white, red, green, yellow or cyan |
| Highlight | Color of the leave-by text and the "you're here" marks: amber, yellow, red, white, green, cyan or pink. Line bullets and the map's train lights always keep the official colors. |
| OneBusAway API key | Your personal key. With a personal key, the board refreshes every 15 seconds instead of every 30. |

At the bottom of **Settings**, **Run setup again** reopens the setup card with your current choices, and **Reset everything** clears all saved settings on that device (API key included) and starts over like a new visitor. As such, reset needs a second tap to confirm.

You can also tap any station on the map to see its next departures.

## Test mode

Tap the clock five times in quick succession (no more than about half a second between taps) (or add `?test` to the end of the URL) to get a hidden **Test: pretend I'm at** dropdown in Settings. The five taps work from a home-screen web app too, and test mode stays on until you tap the clock five times again. Pick any station and the board acts as if you're already there, so you can try the station view and the nearest-station start of Where to from anywhere. This doesn't use your real location or need location permission. A small `TEST: at ...` tag shows in the status line while you're simulating, and the pretend station resets when you close the tab or app. If you have location turned on, it will also show how accurate the current GPS signal is (so an underground station will reflect this in a lower accuracy) and how close you are to the closest station.

## iPhone app

There's a small iOS app in [`ios/`](ios/), called **Link Live** on your Home Screen, that shows the board full screen, keeps the screen awake properly, and picks up board changes on its own with a simple pull-to-refresh. It installs free from Xcode. See [ios/README.md](ios/README.md).

## Android app

There's a matching Android app in [`android/`](android/), also called **Link Live**, with the same full screen board, keep-awake, pull-to-refresh and live board updates. Download [LinkBoard.apk](https://ryandicicco.github.io/link-board/android/LinkBoard.apk) on your phone and open it to install (Android asks you to allow installing from your browser first). It doesn't expire like the free iPhone install. See [android/README.md](android/README.md) for the step-by-step.

## Privacy

There's no account, analytics, tracking, or server of my own behind this. It's a single web page that runs entirely in your browser via GitHub Pages.

### Your settings

Everything you set is saved only in your browser's local storage on that device:

- Home and work stations
- Walk and scooter/bike times, spare time
- Walking or Scooter/bike mode and your default for each station, clock format, colors, and the on/off toggles
- Your OneBusAway API key
- Which station you last had open

None of it is uploaded, synced, or sent to me or anyone else. That's also why each device (phone, iPad, laptop, etc.) keeps its own settings and doesn't sync between them. Your API key is only ever sent to OneBusAway, since that's what it's for. To wipe everything, use **Reset everything** in Settings, or clear the site's data in your browser.

### Location (optional)

"Pick home or work station by my location" is off by default unless you turn it on, and your browser only asks for location permission once you do. Here's all it does with it:

1. Asks your browser for your location when you open the app, and keeps following it while the board is on screen: it checks at least every 15 seconds in Where to or while you're at a station (so it switches stations by itself as you ride if you just want to watch), and every minute otherwise. It stops as soon as the board is hidden. It asks for a precise fix, since it needs to tell whether you're actually at a station or just nearby.
2. Measures the distance from you to the stations, using the station coordinates already built into the page.
3. In Commute mode, it shows whichever of your home and work stations is closer, and if you're within about 250 m of it, switches to your next train. In Where to, it uses the nearest station as your starting point.

Your location is never sent anywhere, never saved, and never put in any request. It only exists in the page's memory long enough to do that comparison. You can check this yourself: search `index.html` for `getCurrentPosition` and you'll see the coordinates only go into a distance calculation. If you turn it off or block location for the site, it stops asking, and the app just won't guess your station for you until you turn it back on. Everything else works the same without it.

### What the app connects to

- **OneBusAway** (`api.pugetsound.onebusaway.org`) for arrivals and train positions. Requests include the station's stop ID and your API key. No location.
- **Sound Transit's alerts feed** (`s3.amazonaws.com`) for service alerts. A plain download of the public file.
- **Adobe Fonts** (`use.typekit.net`) and **Google Fonts** (`fonts.googleapis.com`) to load the fonts.
- **GoodMaps** (`studio.prod.goodmaps.io`, which uses Google Maps) only when you open a station map. It's loaded inside the app and closed again when you close the map. It's told which station you opened to show you the correct map, and the app blocks it from asking for your location.
- **GitHub Pages** hosts the app itself.

Like any website, those services can see your IP address when your browser connects to them. OneBusAway also sees which station you're looking up (the same as any transit app), but it isn't told which ones are your home and work, and none of these services get your location.

## Editing the map

Everything is in one file, `index.html`. Near the top of the script there is an `EDIT ME` block:

- `TRUNK` is the main north-south line, top to bottom. Stations marked `p:1` are planned.
- `LINE2_EAST` is the 2 Line from Int'l Dist/Chinatown out to Redmond. This interlines with the 1 Line between Lynnwood CC and Int'l Dist/Chinatown.
- `BRANCHES` are planned spurs (Ballard, West Seattle). Each one starts at an existing station and steps out by `dx`/`dy` per stop.
- `LINE4` is the 4 Line from South Kirkland to Issaquah.
- A station written as `{n:'Name', prov:1}` is provisional and shows extra faint.

Plans keep changing with funding constraints, so these are easy to update.

## How it works

- Live data comes from the [OneBusAway Puget Sound API](https://pugetsound.onebusaway.org/), the same feed behind Sound Transit's own real-time arrivals.
- Departures come from `arrivals-and-departures-for-stop` for both platforms of the selected station. Times shown dim are schedule-only (no live prediction). If a direction has nothing in the next 75 minutes, the app looks up to 10 hours ahead for the first scheduled train (checked every 10 minutes).
- Alerts come from Sound Transit's own [GTFS-realtime alerts feed](https://s3.amazonaws.com/st-service-alerts-prod/alerts_pb.json), which has every alert systemwide in one file and needs no API key. The app keeps the ones for the 1 and 2 Lines that are active right now, and checks again every 2 minutes. An alert counts as affecting travel if Sound Transit marks it as a delay, detour, reduced or suspended service, or if its text mentions things like delays or single tracking.
- Train positions come from `trips-for-route` with live GPS. Trips with no vehicle reporting GPS are skipped so the map doesn't show "ghost" trains.
- A train counts as stopped if its GPS is within about a platform's length of a station. Otherwise it gets placed between stations at its real position.
- No build, framework, or server required, as it's a single HTML file.

## Fonts

- Line bullets use **Akzidenz-Grotesk Next Pro Medium** (what Sound Transit uses), loaded through an Adobe Fonts web project so it should work on any device. If that can't load, it tries a locally installed copy, then falls back to Archivo.
- The LED text is drawn from a bitmap font built into the page, so it looks the same everywhere.
- Map labels use Overpass.

## Hardware version (someday)

The plan is to turn this into a physical display board with an Adafruit Matrix Portal S3 (or similar ESP32 board), RGB LED panels for the departures and other information, and an addressable LED strip for the map. The 5x7 LED font in this page is the same one the panel would use.

Update (19 Dec 2026): All the necessary parts have now either been ordered or will be ordered soon, and planning out the first prototype has started. I will add pictures in here once I have started assembling the board.

Update (30 Dec 2026): The Matrix Portal arrived and is already pulling live train times over Wi-Fi. The code for the physical board lives in [`firmware/`](firmware/README.md).

## Notes/Legal (the boring stuff)

Not affiliated with or endorsed by Sound Transit, or by any other company named here. Line names, colors and bullet icons belong to Sound Transit and are used here for a personal, non-commercial project. The Amtrak and Greyhound logos are only used to show where those connections are. Station maps are provided by GoodMaps, and transit data comes from OneBusAway under Sound Transit's [Transit Data Terms of Use](https://www.soundtransit.org/help-contacts/business-information/open-transit-data-otd/transit-data-terms-use).

Sound Transit is a trademark of the Central Puget Sound Regional Transit Authority. Apple, App Store, iPhone, iPad, Mac, Safari and Xcode are trademarks of Apple Inc., registered in the U.S. and other countries. App Store is a service mark of Apple Inc. Google, Google Play, Android, Google Chrome, Google Maps and Google Fonts are trademarks of Google LLC. Amtrak is a registered service mark of the National Railroad Passenger Corporation. Greyhound is a registered trademark of Greyhound Lines, Inc. GoodMaps is a trademark of GoodMaps Inc. OneBusAway is a trademark of the Open Transit Software Foundation. Adobe and Adobe Fonts are trademarks of Adobe Inc. Akzidenz-Grotesk is a trademark of Berthold Types Limited. GitHub is a trademark of GitHub, Inc. Amazon Web Services and Amazon S3 are trademarks of Amazon.com, Inc. or its affiliates. Adafruit and Matrix Portal are trademarks of Adafruit Industries. ESP32 is a trademark of Espressif Systems. All other trademarks belong to their respective owners.

Licensed under GPL-3.0. See `LICENSE`.

<img width="2547" height="1181" alt="Screenshot 2026-12-20 at 10 53 33 AM" src="https://github.com/user-attachments/assets/e1b7edba-1951-4c4a-8715-f7317c8a97d0" />
<img width="2547" height="1181" alt="Screenshot 2026-12-20 at 10 54 01 AM" src="https://github.com/user-attachments/assets/0032397b-2aa1-4d6c-afe1-08f4d1ed9bea" />
