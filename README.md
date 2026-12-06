# GooPad

GooPad turns the Guition / CYD **ESP32-S3-4848S040** (4-inch, 480×480)
touch display into a Wi-Fi macro pad. It is built with ESP-IDF 6.1 and LVGL
9; the existing display, GT911 touch, SD-card, and board drivers are retained.

<img src="web/logo.svg" alt="GooPad logo" width="128">

For maintainers: [architecture and code map](docs/architecture.md),
[development and recovery](docs/development.md), and
[API and data contracts](docs/api.md). Future coding agents should also read
[AGENTS.md](AGENTS.md).

## Current release

The [latest GooPad release](https://github.com/jeromedontdev/GooPad/releases/latest)
includes the application-only firmware, matching Windows Companion installer
and portable ZIP, SD resources, notices and checksums. The source supports
corner-drag tile resizing and omits the misleading Apple Home tile state
indicator; see the release notes for the changes in each release.
For configured devices, use the OTA image only; preserve configuration,
HomeKit pairing and existing SD files. Install the matching SD resources
before upgrading. See the release notes for validation and remaining latency
limitations.

## First boot

1. Power the board and use its touch-screen keyboard to enter Wi-Fi details.
   **Scan networks** fills the SSID list; selecting a network populates its
   name. The password field uses the same on-screen keyboard.
2. After joining, the device shows its IP address and unique web-admin
   password. Open `https://<device-ip>/` on a computer or phone on that Wi-Fi.
   The device creates its own self-signed certificate: accept the browser's
   certificate warning for your GooPad before signing in.
   New devices use an eight-character initial password without ambiguous
   letters. Changing the password never changes the initial password shown
   in Info, and the new password is never displayed. Older firmware did not
   preserve the initial password separately; upgrades keep your login intact
   and omit the password from Info rather than expose a changed password.
3. Sign in as `admin` with the password on the display. Create macros, choose
   a 2–4 column and row layout, colors, theme, and tile shape, then save.
4. Tap a configured tile on GooPad to run its action. Unconfigured tiles stay
   inactive, so you can save a layout before adding every action. Swipe between
   pages; the page dots show the current page.

The browser editor and preview fonts are streamed from the matching SD resource
pack, without loading the complete editor into device RAM. If the card or pack
is missing/damaged, an embedded recovery page lets you restore resources or
upload application-only firmware; configuration and pairing are not erased.
Keep the matching resources under `/goopad/resources/` and retain old packs
for rollback. See [SD resources](docs/unicode-fonts.md).
The site remains at the current DHCP address. Reserve an address for GooPad in
your router if you want a stable bookmark.
If nonvolatile storage cannot be initialized, startup stops rather than erasing
Wi-Fi credentials and configuration. Check the serial log and recover a backup
before deliberately reinitializing storage.

## Tiles and customization

Each tile supports an optional label, color, visual, and a plain-language action.
Open **Icon & Graphic** and choose **Icon / Emoji**, **Font Awesome**, **Image**, or **Animated GIF** from the visual-type
cards. Blank labels stay blank; the visual is enlarged and centered.
The live preview is the editor's centerpiece: select any tile, including an
empty slot, to edit it. Choose the button type at the top of its settings.
Click outside the preview and tile editor to deselect without discarding draft
changes.
The workspace navigation keeps Tiles, Settings and About available on desktop
and mobile; the website theme is independent of the device theme.
Grid positions, spacing and enlarged tile dimensions follow the device layout,
and label sizes use the device's available font sizes and display scale.
The browser preview is still an approximation: fonts, live data, animations,
glass effects and hardware rendering can differ from the physical screen.
New empty tiles show a **Choose an action** prompt until a type is selected.
Action cards and compact choices replace common dropdowns; use Tab and arrow
keys to navigate them. Layout, website theme and other short
settings also use choice groups. Longer lists, such as fonts, feeds and tile
themes, remain native dropdowns. Gradient direction uses choices and label
and widget text sizes use discrete sliders. Action settings appear first; expand **Icon & Graphic**, **Appearance**, **Text**,
or **Sound** for the remaining controls. Only that tile's controls are shown. You can configure
positions in any order. **Button Label** is optional on-screen text; tiles have
no separate editor name.
Select a tile and drag one of its corner handles to resize it in grid
positions; keyboard users can focus a handle and use the arrow keys. For
example, drag the bottom-right corner of the top-left tile of a 3×3 page
down and right to make a 2×2 tile. Move or clear neighboring tiles first;
resizing never removes them. Top and left handles move the tile's anchor.
Tiles cannot extend past the page or the 32-position limit. Turn off
**Compact Configured Tiles** and use the Grid layout to resize tiles;
**Hide Empty Tiles** still works.
Shrinking a tile reveals its covered positions again. Moving a large tile or
changing the grid is rejected if the result would overlap or cross a boundary.
**Clear Tile** leaves other positions untouched. Drag a preview tile onto an
empty position to move it, or onto another tile to swap them. Hold a dragged
tile over a navigation arrow, or near the preview's left/right edge, to change pages. Mouse swiping starts
in the space between tiles; touch scrolling remains available.
The preview-only arrows navigate without dragging. **+** inserts a page after
the current page and leaves all tiles unselected; **−** removes the current page, confirming if it contains
tiles. Other pages shift with their contents. At least one page remains, with
up to 32 positions total; insertion is rejected if it would discard configured
tiles beyond that limit. Turn off **Compact Configured Tiles** to edit pages.
Page changes apply when you save. GooPad stays on the nearest current page when
the layout reloads, or moves to the last page if that page was removed. A device
restart returns to the first page.
Hidden pages skip widget text and graphic updates and pause GIFs; stopwatches
and Pomodoro state still advance. The destination refreshes after scrolling
settles, retaining cached-page swipes. Network polling is separate and still
runs for hidden pages; see the [refresh inventory](docs/cpu-memory-map.md#widget-refresh-inventory).
Open **Layout Settings** below the preview to change the grid and enable
**Hide Empty Tiles (keep positions)** to remove empty
boxes without shifting configured tiles or removing pages. The preview's empty
spaces remain selectable for editing and accept dragged tiles. Alternatively,
**Compact Configured Tiles** packs configured tiles together and hides unused
pages. Existing compact layouts retain their behavior. Save to apply either option.
**Save to Device** is below the live preview.
Save progress, confirmation, and errors appear only there. **Save Settings**
returns to the preview so its result is visible. **About** includes
downloads, setup instructions, examples, troubleshooting, and source links.
The **Text** section offers 16 font families, including handwriting,
display, monospace and pixel styles. Styled tile fonts are SD-backed; core
Montserrat and essential offline fonts remain embedded. Without matching SD
fonts, core fallback text remains readable. Some browser previews use similar
system fonts.
**Custom web request** sends a GET or POST from GooPad and allows a JSON body
and optional `X-GooPad-Token` header. Choose **Show response on tile** to display
the returned text or JSON after tapping; **Send only (webhook)** sends the
request without replacing the tile contents. Responses are bounded to 191
bytes, with explicit HTTP/network/empty-body errors; long responses are
truncated, not parsed into selectable JSON fields. Existing webhook records
remain send-only. Existing service-link tiles remain GET
requests. To open a website on your
PC, choose **Macro** and the **Open a website** starter or step.
It uses the Companion pairing in Settings and opens HTTP(S) links in the PC's
default browser. Existing website tiles keep working. Requests from GooPad
validate HTTPS certificates.

### Display options

- **About → Saved Images** shows thumbnails of uploaded icons, GIFs and screen backgrounds
  and deletes unused files. Images referenced by the saved layout or current
  editor draft are protected. This is not a general SD-card file browser.
- Every tile's **Appearance** section offers preset themes and **Custom**.
  Layered centers its inset surface/visual; Modern has an accent and, where
  space allows, a heading/card layout. Full-cover visuals retain priority.
  Card Accent is available for every tile in Custom; preset themes select
  their own accent. Classic, Layered, full-cover visuals, Material and Glass
  do not use the Modern accent strip.
  **Liquid Glass** uses frosted backdrops, translucent surfaces and luminous edges;
  the browser uses real backdrop blur, while the device shares a small blurred
  background rather than simulating optical refraction. A soft colored scene
  accompanies the device theme; glass tiles also frost custom image backgrounds.
  **Material** uses flat Material 3 tonal containers, restrained elevation,
  subtle outlines and a primary-colored pressed state, without Modern's decorative
  accent strip. **Device Default** inherits these
  new device palettes without changing historical palettes on older themes.
  Choosing Material or Liquid Glass in Layout Settings applies it to all tiles,
  replacing existing tile-theme overrides in the draft. **Apply to Every Tile**
  reapplies the current palette; individual tile themes can be changed afterward.
  Filled GIFs and images stay above the frosted surface, preserving their animation
  and colors. Opaque cover images naturally hide the surface beneath them.
- **Appearance → Custom Gradient** offers two to six color stops. Select a
  marker, pick its color, and slide its position; endpoints stay at 0% and 100%.
  Choose horizontal, vertical or circle (center-outward) direction. Matching stop
  colors makes a solid tile. Select Custom tile theme to edit gradients.
- **Text → Font Style** offers independent Bold and Italic for labels and
  widget readings. The device synthesizes weight/slant on the existing fonts;
  no additional SD font pack is required. Text still shrinks to fit.
- **Widgets → Clock → Date & Time** combines both readings. Clock, Date and
  Date & time accept percent formats: `%H:%M`, `%-I:%M %p`, or
  `%a %b %-d%n%H:%M`. `%n` starts a new line; `%%` shows a percent sign.
  English names and the configured fixed UTC offset apply. Existing saved
  format presets remain supported. See [supported directives](docs/api.md).
- **Widgets → News → Headlines** reads RSS/Atom and offers BBC World/Technology,
  NPR, The Guardian, NYTimes, Ars Technica, The Verge and Hacker News presets,
  plus a custom HTTPS feed URL. Choose up to three additional preset feeds
  to alternate cached sources each minute. Each source refreshes every 15
  minutes in multi-source tiles; a single feed refreshes hourly.
  Choose **one to five headlines** (default three), separated by divider lines.
  Only the primary feed can use a custom URL. Use fewer headlines
  or enlarge the tile when long titles cannot fit.
  XML feeds are limited to 1 MiB; DTDs, redirects and malformed feeds are
  rejected. JSON sources are no longer offered. Untouched legacy configurations
  remain supported; choosing an RSS feed explicitly replaces the legacy source.
  Provider/network errors are shown explicitly; feed availability can change.
- **Layout Settings → Screen Layout** offers Grid, **Circles** (icons around
  a ring) and **Arches**: distinct
  stacked upward-curved rows inside a circular viewport, not a single ring.
  Existing ring configurations remain Circles; older arched-ring configurations
  retain an existing-layout option until explicitly changed. Indices/pages are preserved;
  use fewer rows/columns for larger targets.
  Enlarged tiles require Grid. Physical circular-screen operation is unverified.
- **Show Battery Indicator** is off by default. It displays a percentage only
  when the board supplies valid telemetry. This Guition board has no readable
  battery gauge and shows **Battery unavailable**; hardware/backend support
  is required for an actual reading.

See the release notes for features included in each version and the
[change log](docs/change-log.md) for verified installation and validation.
Circular-screen hardware and every newly configured widget have not been
physically exercised. Firmware updates require the matching SD editor pack.
Before downgrading, remove new
widgets/themes/layouts and restore legacy time presets or a compatible backup;
older firmware does not accept the new configuration values.
Older firmware ignores multi-stop gradients, font emphasis and headline counts;
restore legacy colors/gradient ends and three-headline behavior before downgrading.

To wake a computer, choose **Widgets → PC → Wake-on-LAN** and enter the
target network adapter's MAC address (on Windows, its **Physical Address** in
`ipconfig /all`). Enable Wake-on-LAN in the computer's firmware and operating
system/network-adapter settings; support varies by adapter and power state, and
wired Ethernet is usually needed. Windows Fast Startup can prevent waking from
shutdown; test sleep separately. GooPad sends a UDP magic packet to its own
IPv4 subnet's broadcast address, so the computer must be reachable on that
subnet; routed networks and Wi-Fi client isolation may block it. The Companion
is not required. The action result confirms only that GooPad sent the packet,
not that the computer received it or woke. Wake packets have no authentication;
keep the feature on a trusted local network.
The searchable icon picker includes 275+
symbols, and the icon field accepts other short icon codes or glyphs.
**Full-color emoji** renders the browser's emoji as a transparent 160×160
image on save and requires SD; unchanged saved emoji images are reused.
New tiles use this mode. Existing tiles retain **Built-in device symbol (no SD)**,
which maps common emoji to monochrome LVGL symbols rather than a full emoji font.
Gear, play and other mapped symbols accept either text or emoji variation selectors.
Unsupported built-in glyphs fall back to the label's initial or `?` and are logged;
choose full-color mode or Font Awesome for these. The editor also bundles 2,163
searchable Font Awesome Free solid, regular, and brand icons. Enter Font
Awesome codes such as `fa-server` or `fa-brands fa-github`, or search the
bundled catalog. The picker first downloads a small compressed name index and
only fetches matching drawings. Selection progress stays inside the picker;
direct-code progress uses the main page. Repeated selections reuse uploaded
assets, and lossless run-length compression reduces icon-upload traffic.
Selected tile images, GIFs, and custom backgrounds remain in the browser until
you save; closing the page discards unsaved selections. On Save, GooPad
automatically reuses matching SD assets before uploading any new ones, then
saves their configuration and reports lookup or upload
errors without saving broken references. In an Image or Animated GIF picker,
use **Browse Saved Images and GIFs** to reuse SD assets without re-uploading.
Font Awesome selections and uploaded images are converted to
160×160 RGB565 with an 8-bit alpha plane and saved under
`/goopad` on the SD card; a card is required to use them. **Tiles → Layout Settings**
contains device themes and Custom background controls. The **Settings** page contains website appearance, backups, firmware
updates, and admin-password changes. Swipe downward from the top edge of the
device to slide open its information menu; the old information icon is removed.
Start within the top 32 pixels and pull down at least 64 pixels.
The menu's Settings has display-brightness, sound-volume, and SD firmware-update
controls. Appearance and themes are configured only from the website. Brightness
and volume changes take effect immediately; **Save Settings** persists them.
Website themes are independent of device themes and are saved in the current browser.
The display has Midnight, Ocean, Forest, Light, Slate, Violet, Ember, Berry,
Teal, and Black palettes, custom background colors, and per-macro font colors and
rounded, square, circle, pill, or soft-corner tile shapes. Up to 32 macros are stored locally;
grid size controls how many appear on each page. Each macro can choose an
outline color or remove its outline. Custom tile gradients have two to six
stops and vertical, horizontal or circular direction; match the colors for a
solid tile. GIFs set to fill the tile ignore the visual-size setting.
**Icon color** independently tints built-in symbols and Font Awesome icons.
For Font Awesome, use the icon gradient's two to six color stops and choose
vertical, horizontal or circular direction; no enable checkbox is needed.
**Use Icon Color** removes the gradient. An optional icon outline has a color
and width of one to four device pixels. Older firmware 0.7.19 rejects the new
gradient format, so remove it or restore a compatible configuration before
downgrading; older releases may ignore the new effects.
Full-color emoji, uploaded images and GIFs retain their original colors. Use
**Use default color** to restore the previous appearance.
Existing page-navigation tiles continue to work until cleared or changed, but
new ones cannot be created. Preset themes always use their own
background; choose **Custom** for your own background. Custom also accepts an
uploaded image (up to 15 MB input, SD required). The browser center-crops it to
480x480 RGB565 and fills transparent pixels with the selected background color.
The device loads the 460,800-byte image into PSRAM. Preset themes ignore the
stored image; switching back to Custom restores it. Removing it from the layout
requires saving. Images are stored separately on SD, so a config-only backup
does not include the assets.

Choose **Widgets**, then **Clock**, **Weather**, **Market**, or **PC** and a
widget type. **Smart Home** groups Apple Home, Home Assistant actions and Home
Assistant state. **Image Only** makes a non-actionable image or GIF tile; select
its visual under **Icon & Graphic**.
Select widgets in the editor to configure them; stopwatch, Pomodoro and
now-playing widgets also respond to touch. Time format offers 12/24-hour displays, with optional seconds and optional
AM/PM for 12-hour clocks. Twelve-hour displays omit a leading zero; the default
remains 24-hour without seconds. Date format offers year-month-day, month/day/year,
day/month/year, and short month/day; the default remains year-month-day. Date preview text
scales to the tile's dimensions. Clock/date use network time or time
synced when the website opens; Settings includes a fixed UTC offset, initially
matched to the browser. Update that offset after daylight-saving changes.
Each widget has 25 color presets, including Midnight glass, Cloud,
Lavender, Mint, Aurora, Ember, Arctic, and Berry, or Custom to use your own tile, gradient
end, text, outline and graphic-accent colors. Switching away from Custom
preserves those colors for switching back. New tiles use **Classic**; existing
tiles without an explicit style retain **Modern**. Every tile can select
Classic, Modern, or Layered; action tiles hide this choice when a fill visual
covers their card styling. The **Modern** layout
adds a compact heading and accent to larger rounded or square tiles, and falls
back to the classic layout on smaller tiles and other shapes to keep readings
legible. Layered adds the newer caption and icon surfaces where they fit.
Choose text-only or an icon badge, a live analog clock, a calendar card, or a
PC usage bar/ring. Usage graphics support CPU, RAM and GPU percentages; the
combined PC summary graphic shows CPU usage. Missing readings dim the gauge
and show an unavailable message rather than a fabricated zero reading.
Text size supports Auto or 12, 14, 16, 20, 28 and 40 device pixels, fitting down
to keep readings inside the tile. Tiny tiles simplify graphics to text when
necessary. Built-in graphics use lightweight LVGL vectors; selected icons can
also use uploaded assets.
PC stats use the paired Companion. Choose CPU/RAM combined, CPU usage,
RAM percentage or used GiB, GPU usage, dedicated GPU RAM used, CPU temperature,
or GPU temperature, download/upload speed, or fastest reported fan RPM per tile.
Temperature tiles support Celsius/Fahrenheit. Network speed sums non-loopback
interfaces and fan readings require LibreHardwareMonitor or OpenHardwareMonitor.
CPU/RAM refresh every five seconds; cached GPU/sensor readings update about
every ten seconds, without blocking incoming PC commands.
The web preview reads the device's cached result without blocking its web
server on a second PC request. Save pairing/widget changes to update that result.
After updating firmware, reload open editor tabs: older direct monitor-proxy
requests return a reload message rather than tying up the upload server.
It requires the same LAN reachability as PC commands and shows an explicit
unavailable/sampling message when no reading is available.
GPU usage is the busiest Windows GPU engine (summed across its processes);
dedicated GPU memory sums adapters, not shared system RAM. GPU counters require
supported Windows drivers. NVIDIA GPU temperature uses the driver's
`nvidia-smi.exe` when available. For CPU temperatures and other GPU temperature
sensors, optionally run the official
[LibreHardwareMonitor](https://github.com/LibreHardwareMonitor/LibreHardwareMonitor/releases)
Windows Forms app alongside Companion, keeping its WMI sensor provider available.
Some sensors require **that sensor app** to run as administrator; keep GooPad
Companion running as your normal user. No remote web server is needed.
Unsupported sensors display **Unavailable**, not a fake zero; CPU package/GPU
core readings are preferred, with the highest matching temperature used if needed.

Countdown shows calendar days until a date using the device's configured UTC
offset and synchronized clock. Tap the stopwatch or Pomodoro timer to start or
pause; hold to reset. Pomodoro focus and break durations are configurable from
1 to 180 minutes (defaults: 25 and 5); it chimes and pauses between phases.
Both timers reset when the layout reloads or the device restarts.

Choose **Clock → Alarm** for a daily alarm, with a time, enable switch and
alert, chime or beep. It runs independently of the visible page and Wi-Fi
after the clock is synchronized, using the configured speaker volume and fixed
UTC offset. Adjust the offset for daylight-saving changes. GooPad must be
powered on; missed alarms are not replayed. A restart during the alarm minute
can repeat it, and muted audio, audio contention or a clock adjustment can
prevent it from sounding. Do not rely on it as your only alarm or for safety.
Older firmware rejects configurations containing alarm widgets: remove them or
restore a compatible configuration before downgrading.

All widgets can combine their reading with a selected icon, emoji,
image, or GIF using **Icon & Graphic → Icon / Graphic → Selected Icon and Text**. Weather defaults
to its automatic multicolor condition icon; a selected icon replaces it.
Choose **Visual placement → Fill tile behind text** to enlarge the selected
visual behind the reading and label. Fill trims transparent outer margins when
scaling still images, including previously saved assets; interior transparency
remains. Text contrast depends on the visual.
Each tile can choose a bundled font, label
size, alignment, decoration, and letter spacing; widgets also have a separate
reading size. Fonts fit down to available space in discrete device sizes.
Goo Script, Pacifico, Goo Terminal, Goo Rounded, Acme, Bangers, Patrick Hand,
Press Start 2P and Space Mono use bundled browser previews; other browser
previews use approximate system fonts. Browser wrapping and glyph metrics may
still differ from the display. The additional font subsets
include ASCII and the degree symbol; other glyphs fall back to Montserrat when
available. Goo Sans, Goo Serif, Goo Display and Goo Script are bitmap subsets
derived from Lato, Bree Serif, Abril Fatface and Lobster, respectively. Goo
Terminal and Goo Rounded are derived from Share Tech Mono and Righteous. Their
licenses, and those of the other bundled families, are in
[main/fonts/licenses](./main/fonts/licenses/).

Weather uses latitude/longitude and Celsius or Fahrenheit. Weather data by
[Open-Meteo.com](https://open-meteo.com/), [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/):
temperatures are rounded and weather codes summarized. The free endpoint is for
non-commercial use and transmits the coordinates to Open-Meteo. Weather refreshes
every 60 minutes by default. Choose **Weather** for conditions, alerts or air quality;
choose **Market** for Stock, Cryptocurrency or Exchange rate.
**Weather alerts (US NWS)** sends the chosen coordinates to the US National
Weather Service every 15 minutes per tile by default (with at least 30 seconds between
all NWS requests) and shows the number and first event. Incomplete responses
retain the last successful reading, which may no longer reflect current alerts.
Coverage is limited to NWS alerts. This display is not a substitute for official
emergency alerts and must not be your sole source of warnings.
Crypto uses Coinbase USD spot prices every ten minutes by default.
The **Exchange rate** widget uses Frankfurter without an API key. Enter two
different three-letter currency codes; it refreshes every twelve hours by default and shows
the reference-rate date. These are not live market or transaction rates.
Air quality uses Open-Meteo's model-based US AQI and refreshes every 60 minutes by default;
it is not a local sensor or a substitute for official warnings. Existing GitHub
profile widgets refresh hourly by default and remain editable, but cannot be chosen for new tiles.
For stocks, choose Finnhub (the default for new tiles) or Alpha Vantage, and
enter that provider's key. Finnhub's free personal-use US stock quotes refresh
every ten minutes per tile by default; its published rate limit is shared by the key, so many
tiles, other apps or reboots can cause throttling. Alpha Vantage refreshes every
six hours per tile; its free quota is 25 requests per day per key. Existing
stock tiles remain on Alpha Vantage. Quotes may be delayed. Provider errors are
recorded without raw responses; Finnhub authentication uses a header and does not
follow redirects. Keys are stored in device configuration and backups; protect
both. Live widgets use verified HTTPS and retain the last successful reading
on errors, provider limits or stale connections. Before the first success they
show **Waiting for data**; immediately after a restart they may briefly show
**Waiting for clock sync** (verified HTTPS needs the correct time) and then
**Updating...** until their turn in the refresh queue. Readings are cached in RAM, not across reboots, and
can be old; they are informational, not financial advice.

Each network-data tile offers **On-Screen Refresh** and **Background Refresh**
in whole minutes. Leave them blank for the defaults above and a background
interval three times the on-screen interval. Overrides allow 1–10,080 minutes
on screen and 1–30,240 minutes in the background. Each news source uses the
tile's interval independently; rotating cached headlines does not fetch again.
Refreshes may wait for network access, memory or clock synchronization.
Hidden tiles do not continuously redraw; cached pages still support swiping.

Companion polling is automatic, not user configurable: visible now-playing
requests target 500 ms, fast statistics two seconds, other visible statistics
five seconds, and hidden widgets 30 seconds after the previous request.
The fastest currently visible requirement wins; statistics share a response,
and Companion's own sensor caches can update more slowly. Successful readings
survive communication failures until replaced or the saved configuration changes.

**PC now playing** uses the paired Windows Companion and displays the current
Windows media session's title and artist. Enable **sharing and PC controls** locally
in Companion; it is off by default. Metadata is shared only with authenticated
paired clients. Apps that do not expose Windows media sessions will not appear.
Paused, disabled and unavailable states are shown explicitly.

Button actions run in order through a bounded queue (one running, up to four
waiting). If it is full, GooPad reports the rejection; acceptance means queued,
not necessarily completed. Manual network actions take precedence over background
polls, but an already-running action, DNS, a slow network or the receiving service
can still cause delays.

About can download a diagnostic report containing only numeric event
codes, reset reason and memory statistics. Raw serial output, configuration
backups and screenshots may contain private information and are not shareable
diagnostic reports.

Home Assistant switch/light tiles support toggle, on and off through its REST
API. Enter a long-lived access token and an HTTPS address with a publicly
trusted certificate; HTTP and self-signed certificates are not supported. The
token is stored in the device configuration and backups. Action tiles do not
show live switch state. To read any entity's state, add a separate **Home
Assistant state** widget with its entity ID, address and token. It polls about
every three minutes by default, with a refresh queued after a successful GooPad
Home Assistant switch/light action. Failed requests retain the last reading.
Only entities available to Home Assistant can be
read or controlled.

### Apple Home bridge

With the ESP-IDF 6.1 HomeKit build, choose **Apple Home switch** for a tile,
enter a switch name, and save. Adding, removing, or renaming a switch restarts
GooPad; moving a switch preserves its HomeKit identity. In Settings, open
pairing and use the displayed code in the Apple Home app's **More options**.
The code expires after five minutes. Keep it private. Create an automation in
Apple Home to make the virtual switch control a light or another accessory;
the switch does not directly control the light. Switch states start off after
a restart. Tiles do not show switch state. With no switch tiles, the bridge is
not running.

HomeKit uses its own encrypted protocol on TCP port 80; the GooPad editor
continues to use HTTPS. Pairing and accessory identity are stored separately
from the configuration and are not included in SD configuration backups.
Without flash encryption, someone with physical flash access can read pairing
keys. This build does not enable flash encryption or secure boot.

HomeKit claims 68 KB at the end of the `storage` SPIFFS partition only if the
partition is initially erased; otherwise it refuses to start rather than
overwriting existing data. The rest of that partition must remain erased.
Do not mount or format it as SPIFFS while using HomeKit, including after a
downgrade; doing so could destroy pairing data. Existing NVS configuration and
SD assets are separate. Older ESP-IDF builds do not enable this bridge; they
have not been validated with configurations containing HomeKit tiles.

The bridge has been tested with a software HomeKit controller; a user has also
confirmed Apple Home pairing and switch operation. Broader compatibility testing
remains limited.

Animated GIFs require SD and are limited to 160×160 pixels, 128 KB, 240 frames,
and four GIF tiles per layout.
Device frame delays are clamped to at least
100 ms (10 fps); animations pause on hidden pages, during page scrolling and
behind the Info panel.
The browser preview may animate faster than the device. Resize or compress
larger GIFs before uploading. Upload progress and errors appear beside the
GIF file chooser; saving a GIF without a successfully uploaded asset is rejected.
Choose **Visual placement → Fill tile behind text** to zoom proportionally and crop to the
tile shape, with any button label overlaid. **Fit inside tile** preserves the
existing centered-icon sizing. This changes display size, not upload limits.
**Custom Zoom and Crop** adds a 25–400% zoom relative to either placement,
plus horizontal and vertical offsets from -100% to 100% of the tile size.
Positive offsets move right/down. Enlarge and reposition GIFs, images,
Font Awesome icons or emoji to choose the crop; the tile shape clips overflow
and labels stay fixed. **Reset Zoom and Position** restores the original fit.
These controls also apply to widgets using **Selected Icon and Text**, not
automatic weather graphics or live charts. Existing tiles remain unchanged.
TLS allocations use PSRAM to avoid exhausting internal RAM when browsers
open multiple HTTPS connections, and software AES avoids additional internal
DMA-buffer pressure. Wi-Fi connections prefer the strongest matching access
point found across channels. The HTTPS session pool is bounded at six
connections, leaving socket capacity for server control and outbound commands.
Unconfigured device tiles have no plus sign and cannot be tapped.
**Hide unconfigured tiles** compacts
configured actions and widgets without changing their action assignments.
Turn it off in the editor to access empty positions.
An existing SD configuration backup can be downloaded with an authenticated
`GET /api/backup`. This is read-only and never replaces the backup.

Each button can play a click, beep, chime, or alert through the board's I2S
speaker, either alongside its web action or with **Play a sound only**.
Sound-only tiles require a sound selection before saving.
Select **Uploaded WAV / MP3** to upload a sound up to 30 seconds (15 MB input).
The browser decodes and resamples it to 22050 Hz mono PCM WAV; the device
streams it from SD on a separate task. Repeat taps while playback is busy
are rejected rather than accumulating sounds or web actions.
The board must have a speaker and the speaker routing links fitted.
All sounds, including uploads, retain the original 60% waveform-amplitude
cap; backlight brightness retains its 70% PWM cap. The user-facing sliders
still range from 0–100. These caps do not replace an adequate USB supply.

New icons retain transparency even when the tile color changes. Saving
automatically upgrades older Font Awesome icons to the higher resolution.
Re-upload older custom
images once: their original alpha was discarded by the previous firmware
and cannot be reconstructed reliably.

The editor and device API now use HTTPS on port 443 only. Each device generates
its own P-256 key and self-signed certificate and saves them in NVS; firmware
updates and reboots preserve them. The certificate includes the initial IP
address, so reserve that address in your router. Browsers will warn because
the certificate is self-signed (and if the IP changes). Only accept it for
your own device on a trusted LAN; do not expose GooPad to the internet.

The bundled Font Awesome icon data is version 7.3.1; attribution and license
details are in [third_party/fontawesome/NOTICE.txt](./third_party/fontawesome/NOTICE.txt).
To regenerate the catalog from the official npm packages, unpack the matching
`free-solid-svg-icons`, `free-regular-svg-icons`, and `free-brands-svg-icons`
packages into one directory and run
`python tools/generate_fa_catalog.py <packages-directory> main/fa-icons.json`.

The HomeKit SDK's attribution and license notices are in
[third_party/esp-homekit-sdk/NOTICE.txt](./third_party/esp-homekit-sdk/NOTICE.txt).
Include these notices and the referenced licenses when distributing firmware.

### Windows companion

Download the Companion installer from
[the latest release](https://github.com/jeromedontdev/GooPad/releases/latest),
or use the portable **GooPadCompanion-Windows.zip** from the site's **About** tab.
The installer installs for the current Windows user without administrator
access. Quit any running portable copy before installing. Uninstalling removes
the application but keeps configuration and pairing in `%LOCALAPPDATA%\GooPad`.
For the portable ZIP, extract the entire folder and keep `_internal` beside
`GooPadCompanion.exe`; copying only the executable no longer works.
No Python installation is needed for either packaged app. Closing quits and minimizing uses the
taskbar by default. You can independently change either button to **Hide in Tray**;
the receiver keeps running while hidden. Choose **Copy Secure Pairing**, paste
the code under website **Settings > Windows Companion**, and select **Apply Secure Pairing**.
This imports the HTTPS address, private token and public certificate. Check
the HTTPS connection, then save. The last-result check also shows errors and whether
PowerShell is enabled. Allow TCP port 8787 only on a trusted Private network.
Secure pairing is the only pairing UI: there are no separate address/token/
certificate fields or Copy buttons. Existing saved pairing is retained when
saving unrelated appearance changes. The Companion executable, window,
taskbar and tray share the original GooPad grid icon.
On Save, PC tiles share the root pairing instead of repeating its address and
token. Older firmware cannot use these compact PC tiles; keep a compatible
backup before downgrading.

Choose **Macro** on a tile. Starters include Copy,
Paste, Screenshot, Play/Pause and Mute. Add/reorder/remove up to 12 steps:
hotkeys, media keys, typed text, waits, HTTP(S) websites, PowerShell commands,
and locally approved app actions. No webhook or JSON knowledge is required.
Total waits are limited to 10 seconds; each serialized sequence is limited to
3072 UTF-8 bytes, and all device configuration must fit 12 KB.
Sequences do not overlap: repeated taps while a PC sequence runs are rejected.
Keyboard/text steps target the foreground application, not a chosen window.
Windows blocks input into elevated apps, locked screens, and some games.

The single **Enable Sharing and PC Controls** checkbox replaces the three
separate permissions: it enables now playing, PowerShell and PC power/monitor
controls together after one security confirmation. Switching it off disables
all three. These optional features remain off on a new installation.
Updating preserves existing permissions. Older mixed choices show a partially
checked box; switch it off to disable all, then on to enable the combined set.

PowerShell is **off by default**. Enable it locally using the Companion checkbox
only on a trusted network. Anyone holding the token can then execute commands
as your Windows user. Each command is limited to 512 characters and 10 seconds;
a failed step stops the sequence and is reported in the app/log and last-result
check. Do not run Companion as Administrator. Its config and log are in
`%LOCALAPPDATA%\GooPad`.

PC power and monitor controls are disabled by default and are enabled by the
same combined checkbox. They include lock, monitor off, sleep, hibernate,
shutdown, restart, and cancelling a scheduled shutdown/restart. Shutdown and
restart wait 60 seconds and then force-close applications; unsaved work can be
lost. Sleep may hibernate depending on Windows settings. Anyone with the paired
token can invoke enabled system controls, so only enable them on trusted networks.

#### Manual or automatic Windows startup

| Mode | Starts | Stops | Available actions |
| --- | --- | --- | --- |
| Open the app manually | When you open it | Quit Companion or sign out | All desktop actions |
| **Start with Windows** checkbox | When this user signs in, minimized or hidden in tray | Quit Companion or sign out | Same desktop actions |

**Desktop startup is recommended** for everyday macro-pad use. Hotkeys, media
keys and typed text require your awake, logged-in, unlocked desktop. Minimize
the app to keep it running, or select tray behavior for Close/Minimize.
**Hide in the Tray on Windows Startup** starts without a taskbar window.
Use the tray's **Open GooPad Companion** item to restore it and **Quit** to
stop the listener, regardless of the Close preference. Windows startup uses
only this user's `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` entry.
For the packaged app it copies the executable and its `_internal` runtime into
`%LOCALAPPDATA%\GooPad\bin`, so moving the extracted download does not break
startup. Disabling the checkbox removes the startup entry, retaining that copy.
The installer also uses this location, so updates replace the startup copy.
Remove any old manual
`shell:startup` shortcut to avoid launching two copies. When running from Python
source, keep the source directory and interpreter at their registered paths.

#### Updating Companion

Select **Check for Updates** in Companion. If a newer stable release contains
the installer, confirm the update; Companion downloads it, checks the GitHub
release's SHA-256 and size over verified HTTPS, exits, installs and restarts.
The current port, configuration and pairing are preserved. Source checkouts are
not modified by the installer. If Windows startup was configured from source,
re-enable it from the installed app to use the installed version.

Version 0.7.4 fixes the missing `_MEI...\python312.dll` error during restart,
including updates launched by older Companion versions. If an earlier failed
update closed Companion, dismiss the error and open it again from the Start
menu, then check for updates, or run the latest installer directly.
Do not delete the GooPad settings folder to repair this error.

Installer updates require a published `GooPadCompanion-Setup-<version>.exe`
release asset with GitHub's SHA-256 metadata. From 0.7.23, Companion has its
own version: it reads the version from the installer name on the latest
release, so firmware-only releases, or releases that re-attach the same
installer, do not prompt for a Companion update. Older releases, including 0.7.0,
may not contain it. The installer is not code-signed; Windows may show a
SmartScreen warning. The release digest detects a bad download but is not an
independent publisher signature. Only install releases you trust.

Defender detected the published 0.7.4 executable as
`Trojan:Win32/Bearfoos.B!ml`; this is a malware alert, not a SmartScreen warning.
Version 0.7.5 uses a standard application folder instead of extracting Python
and DLLs to a temporary directory on every launch. No antivirus exclusions or
permission changes are needed. A clean scan is specific to the tested bytes
and antivirus definitions, not a guarantee against future detections. If an
alert persists, leave protection enabled and submit the exact application
file to [Microsoft for analysis](https://www.microsoft.com/en-us/wdsi/filesubmission).
Do not submit configuration, tokens or pairing keys.

Both launch methods support PowerShell when enabled locally, running as your
normal Windows user. No administrator prompt or Windows service is needed.
The app does not run before sign-in or after sign-out. Windows service support
is intentionally not included.

The device talks to Companion over token-authenticated **verified HTTPS** on
port 8787. Each installation has a unique persistent certificate and private key.
GooPad trusts the public certificate copied directly from your PC and verifies
the fixed identity `companion.goopad`, even when connecting by IP.
Neither endpoint falls back to plaintext HTTP. Never port-forward either app.
Keep the pairing code private; never copy a private key into GooPad.
Certificates and keys remain in `%LOCALAPPDATA%\GooPad`; back them up together
with Companion configuration. An incomplete, invalid or expired identity fails
explicitly rather than silently replacing an already paired identity.

**Upgrading from 0.5.x:** replace Companion, import its secure pairing code,
check the connection and save Settings, then save your PC macros to regenerate
their HTTPS URLs. Legacy HTTP macros remain stored but are blocked from sending
tokens until migrated. Advanced `/hook/` actions targeting the paired Companion
also use its trusted certificate. Public HTTPS webhooks use the public CA bundle.
**Test Saved Action** actually runs the saved macro after confirmation.
Live preview reports running, HTTP success/rejection, or transport/TLS failure;
HTTP 204 is a successful webhook response.
Firmware enables certificate validity-date checks and cross-signed CA-bundle
verification, including the public chain used by Discord webhooks.

`companion\Start-GooPadCompanion.cmd` starts a Python
webhook receiver on the Windows PC. On first run it creates
`%LOCALAPPDATA%\GooPad\companion.json` with a random shared token. Add an
action entry that maps a short ID to a program and argument list, then set a
GooPad macro URL to `https://<pc-ip>:8787/hook/<id>` and copy the token into
that macro's companion-token field. For the simple **Open a website on my
Windows PC** action, use secure pairing in Settings; no JSON
or action entry is needed. The companion opens only HTTP(S) links in the
default browser. Requests are token-checked and private-LAN only. Configured
program actions launch only explicitly allowed programs with `shell=False`.
For SSH, map an action to Windows OpenSSH (`ssh.exe`) with a preconfigured
host/key and fixed argument list; the macro cannot supply or alter commands.
Allow port 8787 only on a trusted/private Windows network when prompted.

For example, an action can open a fixed web page:

```json
{
  "token": "the-generated-token",
  "actions": {
    "dashboard": {
      "program": "C:\\Program Files\\Google\\Chrome\\Application\\chrome.exe",
      "arguments": ["http://192.168.1.50"]
    }
  }
}
```

For SSH, use the same structure with `program` set to
`C:\\Windows\\System32\\OpenSSH\\ssh.exe` and `arguments` set to a fixed key,
host, and remote command. Prefer key-based authentication and validate host
keys with the OpenSSH `known_hosts` file.

### Backup and firmware update

The installed firmware version appears in website **About** and in the
device's swipe-down information panel.

* **Backup to SD** writes `goopad-config.json` to the mounted card.
* **Restore from SD** replaces the saved configuration with that backup after
  confirmation, discarding unsaved editor changes. Images, sounds, Wi-Fi
  credentials and Apple Home pairing are not included; protect the backup
  because it may contain tokens.
* **Upload firmware** accepts an ESP-IDF application `.bin`.
* **Check for Update** asks GooPad to check the latest stable GitHub release.
  If a newer version is available, confirm to download and install its
  app-only image. GooPad needs internet access and an accurate clock for
  certificate verification. It checks the release's SHA-256 digest and image
  version before switching slots. If an older version cannot download an
  update, download the release's app-only binary and use **Upload firmware**.
* On the **device's** info-panel Settings page, install `/goopad.bin` from
  the mounted SD card.
* **Change admin password** is available in website Settings. Use 8-64
  printable ASCII characters; the browser asks you to sign in again after
  saving.

The OTA partition layout supports rollback if a new image fails to boot.
Initial installation must flash the full merged image because it also installs
the OTA partition table. Later updates use an application-only image.

## Build and flash

**ESP-IDF environment setup (required):** Install ESP-IDF **6.1** to a persistent location. The default Windows location is `C:\esp\v6.1\esp-idf`. Activate the environment in PowerShell with:

```powershell
& C:\esp\v6.1\esp-idf\export.ps1
```

This configures the Python environment, tools, and sets `IDF_PATH`. The activation is session-scoped; each new PowerShell window requires re-running this export script. Verify activation with `idf.py --version` (should show v1.0.3 or later for IDF 6.1).

**Build firmware:** Use a dedicated build directory to avoid stale artifacts:

```powershell
idf.py -B C:\Temp\GooPad-idf-build build
```

For an existing configured device, use the app-only OTA image; do not casually
erase or full-flash its NVS or HomeKit storage. See the
[developer guide](docs/development.md#safe-update-first-flash-and-release)
for build configuration, backups, first installation and recovery. The board
is an ESP32-S3-WROOM-1U-N16R8: 16 MB flash, 8 MB octal
PSRAM, ST7701S RGB display, GT911 touch, and microSD slot.

Run Companion tests in an isolated Python environment:

```powershell
python -m venv build\companion-test-venv
.\build\companion-test-venv\Scripts\python.exe -m pip install -r companion\requirements.txt
.\build\companion-test-venv\Scripts\python.exe -m unittest discover -s tests -p test_companion.py
```

Isolation avoids globally installed `pip_system_certs` injecting client
certificate verification into the test HTTPS server. It does not change the
system Python installation. The desktop tray uses pystray and Pillow.
Build the Windows ZIP and installer with `.\tools\make_companion.ps1`;
PyInstaller and Inno Setup's `ISCC.exe` must also be installed. Pass
`-InnoCompiler <path-to-ISCC.exe>` if it is not on PATH. The packages
include dependency licenses and pystray source for replacing/rebuilding that
LGPL library. The source GUI can be launched with
`python companion\GooPadCompanion.py --gui --hidden`.
For authenticated hardware regression checks (PowerShell 7), run
`.\tests\Test-GooPadDevice.ps1 -Device https://<device-ip> -Credential (Get-Credential admin)`.
This temporarily exercises nine grid sizes, five shapes, power clamps,
uploaded WAV playback and rapid sound taps, then restores configuration
and power settings and deletes the test sound even if a check fails.
Add `-NonMutating` to check HTTPS, authentication, icon catalog and rejection
of invalid tile settings without replacing the layout or changing power controls.
Add `-TileVisibilityOnly` instead to run the focused native empty-tile fixtures
with snapshot restoration and built-in emoji checks, without the broader audio/power/asset tests.
These checks require firmware 0.6.0 or later and refuse older schemas before
sending invalid-input tests that older firmware might otherwise accept.
They skip TLS certificate verification and are intended only for a trusted LAN;
they do not verify device identity.
Browser editor regressions are in [tests/test_editor.js](tests/test_editor.js).
Open the local [editor](main/index.html), load that script as a classic script,
and call `runGooPadEditorTests()` in its console. It uses synthetic layouts and
mocked saves, refuses device URLs, and checks page editing, drag-hover navigation,
widget controls, empty-slot hiding and drag/drop, shared website pairing, and
actual text bounds across all grids, shapes and text sizes.

To create a full-flash image and an app-only OTA image:

```powershell
.\tools\make_release.ps1 -BuildDir C:\Temp\GooPad-idf-build
```

The script reads flash parameters from the root `sdkconfig`, which must match
the selected build. Its `-Port` option writes the merged image and is intended
for fresh boards or explicitly planned recovery, not routine updates.

## Security notes

The editor and its API require HTTP Basic authentication using a random,
device-specific password. That password is displayed on the touchscreen.
HTTPS encrypts editor credentials and configuration in transit. The certificate
is self-signed rather than publicly trusted. Use a trusted Wi-Fi network; do
not port-forward it or use an untrusted public hotspot. Wi-Fi credentials,
the TLS private key, and the admin password are stored in NVS and are not
flash-encrypted by this development build.

Macros intentionally make requests to the URLs you configure. Treat editor
access as privileged and avoid targets that you would not trust the device to
contact. The Windows companion uses a separate random token and
accepts only validated PC steps or locally configured app actions. PowerShell
from a macro is accepted only after explicit local opt-in; treat that token as
full access to your Windows account when enabled.

Build the Windows ZIP and installer on Windows with PyInstaller and Inno Setup,
then `.\tools\make_companion.ps1`. The ZIP contains the self-contained app,
Python source, launcher, and this README. No signing certificate is included
in this development build; Windows may display an unsigned-app warning.

## Hardware and pins

| Part | Detail |
|---|---|
| MCU | ESP32-S3-WROOM-1U-N16R8, dual core, 240 MHz |
| Flash / PSRAM | 16 MB / 8 MB octal |
| Display | ST7701S, 480×480 RGB |
| Touch | GT911, I²C at `0x5D` |
| SD | microSD over SPI2 |
| Wi-Fi | 2.4 GHz station |

The RGB display uses two PSRAM frames and internal 10-line DMA bounce buffers.
VSYNC DMA restart prevents permanent scanout shifts after underruns; PSRAM
instruction/rodata execution keeps the cache available during NVS/OTA writes.
Rendering and HTTPS run on core 1, away from the core-0 scanout interrupt.

```text
LCD RGB: DE 18, VSYNC 17, HSYNC 16, PCLK 21
LCD data: B0-B4 4,5,6,7,15; G0-G5 8,20,3,46,9,10; R0-R4 11,12,13,14,0
LCD command: CS 39, SCLK 48, MOSI 47
Backlight: 38
Touch: SDA 19, SCL 45
microSD: CS 42, MISO 41, MOSI 47, SCLK 48
```

## Current scope

This initial GooPad firmware implements Wi-Fi onboarding, the local editor,
persisted HTTP/webhook macros, grid/layout/theme controls, SD config backup,
and file/GitHub/SD application OTA. SSH can be delegated to a predefined
Windows companion action; there is no SSH client on the ESP32 itself.
The ESP32 itself does not include an SSH client; SSH actions are delegated to
the allowlisted Windows companion. The source retains the original hardware
diagnostics files as reference, but GooPad no longer launches the test UI or
writes hardware-test files to the SD card.

## Porting and now-playing controls

Now-playing tiles support tap to play/pause and hold to skip to the next track
through the paired Windows Companion's existing media-key actions. Releasing
after a hold does not also toggle playback. Media keys address Windows' active
player; sharing metadata must still be enabled locally in the Companion.

The development firmware's matching SD resource pack supplies 51,647 glyphs per
size, including Chinese, Japanese, Korean, extended Latin (Æ/æ), punctuation,
other scripts and grayscale outline emoji. Printable ASCII/basic extended Latin
and punctuation remain usable without the card. Selected styled glyphs retain
their appearance. See [multilingual resources](docs/unicode-fonts.md) for setup,
coverage, offline behavior and complex-script/emoji-sequence limitations.

Now-playing uses a persistent 250 ms Windows sampler and a 500 ms device poll,
instead of the old five-second sampling cache. Full UTF-8 title/artist text is
retained up to 80 Unicode characters each. Windows/player publication delay
remains outside GooPad's control.

For other hardware, see the [board porting guide](docs/boards.md). Screen
dimensions inform preview geometry and grid limits; Waveshare variants still
require their exact controller/pin maps and hardware verification.
