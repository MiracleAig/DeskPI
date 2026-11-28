# Applet UI inspection — 2026-11-18

Before changes: Qt 6.8 minimum, workstation Qt 6.12, actual Pi Qt 6.8.2.
The Pi has fontconfig and only DejaVu (no Noto/CJK/Indic coverage). Previous/next
use Unicode U+23EE/U+23ED in Text; missing font glyphs become tofu boxes.
MPRIS/JSON already use QString and UTF-8; metadata truncation uses UTF-16 left()
and needs grapheme-safe limits. Qt handles shaping/fallback if fonts are present.

Main.qml owns clock rendering and conditionally creates/destroys MediaScreen with
an overlay Loader. There is no registry/router. Two buttons implement media/clock
navigation. MediaReceiver independently maintains transport and automatic screen
requests; preserve that model and bridge its requests into the new navigator.
Settings overlay and the clock's long-press gesture must continue working.

MediaScreen has a two-color Gradient, Unicode transport Text and RoundedArtwork
(a cached QQuickPaintedItem). There is no Qt Graphical Effects or blur dependency.
The current receiver validates JPEG and retains bounded compressed images per
host; the foreground currently decodes on the GUI thread. Reuse Qt Gui/Quick and
Qt Core's thread pool for one shared decoded cover and a tiny blurred background.
No new runtime Qt module, shader effect, image framework or companion protocol.

Approach: native painted vectors; selected user-local Noto faces from Debian's
font packages; Qt 6.8 context font merging and script fallbacks; cached applet
Loaders in a circular swipe viewport; latest-only artwork work off the UI thread;
three separable box passes at 160×96, smoothly upscaled and adaptively darkened.

## Implemented architecture

`AppletNavigator.qml` owns the ordered registry, selected index, gesture state and
one transition. The modulo operation wraps both directions. Each registry entry
has one lazy Loader; visited clock/media items remain cached. Incoming and outgoing
items move together, without cloned pages. An `appletVisible` property controls
foreground timers, and optional `onActivated()` / `onDeactivated()` functions
provide lifecycle hooks. Hidden media keeps its receiver connection and state;
its progress timer stops, and artwork work waits until the page is visible again.
The clock refreshes its timestamp on becoming visible and then resumes its timer.

The default intentional distance is 96 px, with a 14 px drag-recognition threshold
and 240 ms slide/snap animation. A predominantly vertical gesture cannot commit.
Buttons and sliders declare `blocksAppletSwipe: true`; a passive PointHandler
checks the hit item's ancestors before allowing the DragHandler to grab. Normal
taps and seeks keep their own input. Transitions reject overlapping swipes. One
pending automatic request may wait for a short gesture to snap back; a completed
intentional swipe takes priority. The media receiver's auto-open/timeout requests
are bridged without forcing a future Photos applet back to Clock when media is
manually dismissed. The settings overlay defers automatic navigation.

Add future applets without changing the navigator:

```qml
navigation.registerApplet({
    id: "photos", order: 2,
    source: Qt.resolvedUrl("PhotosApplet.qml"),
    properties: { albumPath: "/home/admin/Pictures" },
    keepAlive: false  // release a heavy view on leaving; default is true
})
```

An applet can expose `property bool appletVisible: false` and reserve an interactive
region with `property bool blocksAppletSwipe: true`. `showApplet(id, reason)`
provides programmatic selection. Registry changes cancel an in-flight transition.

`DESKBUDDY_SWIPE_DISTANCE` (32–320 px) and `DESKBUDDY_SWIPE_DURATION` (0–800 ms)
override defaults at process startup, without a rebuild. For the deployed Cage
service, these can be supplied through its normal systemd Environment settings.
Existing clock/brightness/settings interactions are retained.

## Icons and multilingual text

`PlaybackIcon` draws four antialiased, locally compiled vectors in a normalized
32-unit box. All three transport targets share 64 px height and equal available
width. Disabled controls use a dimmer icon and darker panel. The artwork placeholder
is also drawn geometrically. No icon font, theme, SVG plugin or network request.

`TextSupport` selects Noto Sans, keeps Qt font merging enabled, and registers
available CJK, Hangul, Arabic and Devanagari fallbacks through Qt 6.8 APIs.
QML uses context font merging and native shaping/bidirectional layout. Metadata
remains QString → UTF-8 JSON → QString. `MediaText::bounded` truncates at a Qt
extended grapheme boundary while preserving the existing 1024 UTF-16-unit wire
limit. Its scan is bounded too. QML wraps/elides long titles into two lines; it
has no continuously scrolling marquee or rich-text interpretation.

On Debian/Pi OS, run as the same normal user that runs the display:

```sh
sh deployment/install-media-fonts.sh
```

The helper downloads the official Debian `fonts-noto-core` and `fonts-noto-cjk`
packages using apt, extracts ONLY Noto Sans Regular/Bold, Noto Sans Arabic Regular,
Noto Sans Devanagari Regular and Noto Sans CJK Regular (the shared regional TTC),
retains the copyright/license files, and refreshes fontconfig. Approximately
21 MiB lives under `~/.local/share/fonts/deskbuddy`; it does not bundle whole font
packages into the executable or need root. Restart the display after installing.
On other distributions install equivalent families and run fc-cache. Other scripts
use Qt/fontconfig fallback if their fonts are available; comprehensive emoji and
every Unicode script are not claimed. No new Qt runtime module was introduced.

## Cached blurred artwork

`ArtworkVisuals` runs one Qt Core thread-pool job at a time, with a single replaceable
pending request. It inspects and decodes the receiver's bounded JPEG off the GUI
thread. Cover and background share that decoded result; metadata-only updates do
not decode or blur again. Invalid/missing art uses the vector placeholder and dark
background; an announced replacement hash keeps the previous background until
its bytes and processed result are ready. Generation checks discard stale jobs.

The source is center-cropped in source coordinates and resampled directly to
160×96. This also avoids large intermediates for extremely wide artwork. Three
horizontal/vertical sliding-window box passes (radius 10) approximate a strong
Gaussian, corresponding to roughly 50 display pixels of softness. Work is linear
in a 15,360-pixel texture, once per changed artwork—not a full-resolution blur
running during every frame. Background painting smoothly upscales the cache and
uses a measured luminance-dependent dark scrim for white-text contrast.

`ArtworkBackdrop` crossfades cached backgrounds for 320 ms. Animation stops when
hidden/disabled and obeys the existing animation preference. Cache bounds are one
400 px cover, one 160×96 background, at most one previous low-resolution background
during a fade, and one worker result/pending compressed request. Receiver compressed
per-host caches keep their existing bounds. Obsolete decoded covers are released.
`RoundedArtwork` paints the shared sharp cover with rounded corners. The old
`gradients` configuration field is retained for compatibility but now enables the
blurred artwork background; dashboard labels describe this behavior. The protocol
and transport commands are unchanged.

## Validation and deployment

Version 0.3 was built on the workstation (Qt 6.12) and natively on the real Pi
(Qt 6.8.2, aarch64). All seven workstation CTest suites passed, including existing
admin/brightness/protocol checks. The Pi separately passed media_ui, visuals and
navigation suites, using the software/offscreen backend. These exercise:

- Locally drawn icons and no missing glyphs for accented Latin, Japanese, Chinese
  simplified/traditional, Korean, Cyrillic, Arabic, Devanagari and mixed text.
- Real QML long mixed-language layout, bidirectional shaping and plain metadata.
- Two/three applet wrapping in both directions, touch-event and mouse swipes,
  snapback, diagonal rejection, button taps, touch/mouse seeking, repeat input,
  stable page instances, lifecycle state and automatic-request arbitration.
- Artwork resize/crop/blur, bright/dark contrast, extreme aspect ratios, missing
  images, same-art reuse, latest-only processing, and repeated track changes.
- Playback command routing through the existing TLS protocol; no new command type.

The deployed Pi executable was activated atomically under the existing Cage unit.
Its companion automatically reconnected; the desktop service remains enabled and
active, now at 1.0.2 (grapheme-safe metadata). Existing settings values were compared
and preserved. The live Pi application journal had no new warnings. Old executable,
source and settings are backed up in `~/.cache/deskpi-ui-20261118/` on the Pi.
The user confirmed: **Everything looks and swipes correctly**, in response to
checking physical swipes, icons, non-English metadata and the blurred background.

### Measurements

| Actual Pi observation | Result |
| --- | --- |
| Before live process, 10 s | RSS 137,616 KiB; CPU 1.100% of one core |
| After live process, 15 s | RSS 139,120 KiB; CPU 1.133% of one core |
| After system used RAM | 219,484 KiB |
| JPEG decode + 160×96 blur fixture | 13.305 ms, off the UI thread |
| 120 fixture artwork changes | 8.749 s; RSS growth 1,456 KiB |
| Metadata change → software frame | 67 ms with 50 ms test polling resolution |
| Swipe injection + transition completion | 440 ms, 19 software frames presented |

Before/after are short live observations with the active applet not instrumented,
not a controlled per-scene allocation or CPU benchmark. The observed RSS difference
was 1,504 KiB; font-cache use varies by scripts encountered. PSS was unavailable
because /proc/PID/smaps_rollup denied this SSH session access. Whole-system memory
and swap vary with other workloads; no causal saving is claimed. Software frame
counts include injected input and test scheduling; they are not a physical DSI
frame-rate measurement. Navigation itself is configured for 240 ms. Physical
interaction was confirmed by the user, not measured with a high-speed camera.

Evidence:

- [Pi before](applet-pi-before.json), [Pi after](applet-pi-after.json)
- [Pi test results](applet-pi-tests.json), [desktop results](applet-desktop-tests.json)
- [Pi-rendered media screen](applet-pi-media-screen.png)
- [Pi-rendered mixed-language screen](applet-pi-media-screen-unicode.png)
- [Pi font samples](pi-font-samples/mixed.png)

The PNGs are native Pi offscreen test captures with synthetic artwork/metadata;
they are not photographs or screenshots of the user's live media. Synthetic touch
checks target Qt windows; the separate user confirmation covers real touchscreen
behavior. Real-player transport actions were not manually repeated in this pass;
existing D-Bus and protocol tests cover their routing. A long-duration production
soak and instrumented DSI frame-time profiling remain useful follow-ups.

Reproduce on a development checkout:

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j2
DESKBUDDY_STRESS=1 ctest --test-dir build --output-on-failure
```

On the Pi use `-DDESKBUDDY_BUILD_AGENT=OFF`, build appdeskpi/media_ui_tests/
visual_tests/navigation_tests with `-j1`, and run the latter suites with
`QT_QPA_PLATFORM=offscreen QT_QUICK_BACKEND=software`. `tools/process_metrics.py`
is a foreground development sampler, never a runtime service.

Qt references used to stay compatible with the installed version:
[Qt 6.8 DragHandler](https://doc.qt.io/qt-6.8/qml-qtquick-draghandler.html),
[Qt 6.8 font fallback API](https://doc.qt.io/qt-6.8/qfontdatabase.html),
[Qt 6.8 context font merging](https://doc.qt.io/qt-6.8/qml-font.html).

## Files added or modified in this update

- [AppletNavigator.qml](../../AppletNavigator.qml)
- [CMakeLists.txt](../../CMakeLists.txt)
- [ClockApplet.qml](../../ClockApplet.qml)
- [Main.qml](../../Main.qml)
- [MediaScreen.qml](../../MediaScreen.qml)
- [README.md](../../README.md)
- [companion/CMakeLists.txt](../../companion/CMakeLists.txt)
- [companion/MprisProvider.cpp](../../companion/MprisProvider.cpp)
- [companion/main.cpp](../../companion/main.cpp)
- [deployment/install-media-fonts.sh](../../deployment/install-media-fonts.sh)
- [docs/media/APPLET_IMPROVEMENTS.md](../../docs/media/APPLET_IMPROVEMENTS.md)
- [docs/media/ARCHITECTURE.md](../../docs/media/ARCHITECTURE.md)
- [docs/media/INSTALL.md](../../docs/media/INSTALL.md)
- [docs/media/applet-desktop-tests.json](../../docs/media/applet-desktop-tests.json)
- [docs/media/applet-media-screen-unicode.png](../../docs/media/applet-media-screen-unicode.png)
- [docs/media/applet-media-screen.png](../../docs/media/applet-media-screen.png)
- [docs/media/applet-pi-after.json](../../docs/media/applet-pi-after.json)
- [docs/media/applet-pi-before.json](../../docs/media/applet-pi-before.json)
- [docs/media/applet-pi-media-screen-unicode.png](../../docs/media/applet-pi-media-screen-unicode.png)
- [docs/media/applet-pi-media-screen.png](../../docs/media/applet-pi-media-screen.png)
- [docs/media/applet-pi-tests.json](../../docs/media/applet-pi-tests.json)
- [docs/media/font-samples/arabic.png](../../docs/media/font-samples/arabic.png)
- [docs/media/font-samples/chinese.png](../../docs/media/font-samples/chinese.png)
- [docs/media/font-samples/cyrillic.png](../../docs/media/font-samples/cyrillic.png)
- [docs/media/font-samples/devanagari.png](../../docs/media/font-samples/devanagari.png)
- [docs/media/font-samples/japanese.png](../../docs/media/font-samples/japanese.png)
- [docs/media/font-samples/korean.png](../../docs/media/font-samples/korean.png)
- [docs/media/font-samples/latin.png](../../docs/media/font-samples/latin.png)
- [docs/media/font-samples/mixed.png](../../docs/media/font-samples/mixed.png)
- [docs/media/pi-font-samples/arabic.png](../../docs/media/pi-font-samples/arabic.png)
- [docs/media/pi-font-samples/chinese.png](../../docs/media/pi-font-samples/chinese.png)
- [docs/media/pi-font-samples/cyrillic.png](../../docs/media/pi-font-samples/cyrillic.png)
- [docs/media/pi-font-samples/devanagari.png](../../docs/media/pi-font-samples/devanagari.png)
- [docs/media/pi-font-samples/japanese.png](../../docs/media/pi-font-samples/japanese.png)
- [docs/media/pi-font-samples/korean.png](../../docs/media/pi-font-samples/korean.png)
- [docs/media/pi-font-samples/latin.png](../../docs/media/pi-font-samples/latin.png)
- [docs/media/pi-font-samples/mixed.png](../../docs/media/pi-font-samples/mixed.png)
- [main.cpp](../../main.cpp)
- [media/ArtworkBackdrop.h](../../media/ArtworkBackdrop.h)
- [media/ArtworkVisuals.cpp](../../media/ArtworkVisuals.cpp)
- [media/ArtworkVisuals.h](../../media/ArtworkVisuals.h)
- [media/Grapheme.h](../../media/Grapheme.h)
- [media/MediaReceiver.cpp](../../media/MediaReceiver.cpp)
- [media/MediaReceiver.h](../../media/MediaReceiver.h)
- [media/PlaybackIcon.h](../../media/PlaybackIcon.h)
- [media/RoundedArtwork.h](../../media/RoundedArtwork.h)
- [releases/deskbuddy-agent-1.0.2-linux-x86_64.tar.gz](../../releases/deskbuddy-agent-1.0.2-linux-x86_64.tar.gz)
- [releases/manifest.json](../../releases/manifest.json)
- [tests/QuickTestHelpers.h](../../tests/QuickTestHelpers.h)
- [tests/brightness_ui_tests.cpp](../../tests/brightness_ui_tests.cpp)
- [tests/fixtures/NavigationApplet.qml](../../tests/fixtures/NavigationApplet.qml)
- [tests/media_ui_tests.cpp](../../tests/media_ui_tests.cpp)
- [tests/navigation_tests.cpp](../../tests/navigation_tests.cpp)
- [tests/visual_tests.cpp](../../tests/visual_tests.cpp)
- [tools/process_metrics.py](../../tools/process_metrics.py)
- [ui/Registration.h](../../ui/Registration.h)
- [ui/TextSupport.cpp](../../ui/TextSupport.cpp)
- [ui/TextSupport.h](../../ui/TextSupport.h)
- [web/index.html](../../web/index.html)
- [web/index.html.gz](../../web/index.html.gz)
