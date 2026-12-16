# RetroBattery

A battery card for the Nokia 808 PureView homescreen (Symbian Belle). It shows
the charge in big green numbers, the time left and a bar, and turns red at 15%
or below.

![icon](docs/icon.svg)

## What it shows

- **Battery level** in percent, updated whenever the phone reports a change.
- **Charging** while the charger or USB is connected.
- **Time remaining** while unplugged:
  - right after unplugging, from the drain rate it learned on earlier
    discharges (saved in `C:\data\retrobattery\rate.txt`, so it survives
    reboots). The very first time, before anything is learned, it assumes a
    full charge lasts about 26 hours. That number is a rough guess, not a
    measured 808 figure.
  - once the battery has dropped at least 2% over at least 20 minutes since
    unplugging, from the real drain rate of this discharge. Every further 2%
    is blended into the saved rate (3 parts old, 1 part new).
  - minutes below 2 hours.

## Install

1. Copy `RetroBattery-<version>.sis` to the phone and open it.
2. The installer says the app is not compatible with the phone: choose
   **Yes**. (The package has no platform check, see below.)
3. It installs to phone memory (C:). It starts at every boot by itself; after
   the first install, restart the phone once (or plug/unplug the charger after
   starting it).
4. On the homescreen, add the **RetroBattery** widget like any other widget.

Phones: **Nokia 808 PureView (Symbian Belle).** Tested on a white 808: the card shows the level and "Charging". The unplugged time estimate and the learned rate are not verified on the phone yet. It needs Belle's
homescreen publishing API, so it does not work on S60 3rd Edition phones such
as the N79 or N82, even though the package installs there.

Capabilities: ReadUserData, WriteUserData, ReadDeviceData (self-signed). It
runs in the background with no window and no menu.

## How it works

Belle lets third-party apps put content on the homescreen only through fixed
widget templates. RetroBattery uses the `wideimage` template: a background exe
reads the battery with `CTelephony`, draws the card into a PNG
(`C:\data\retrobattery\card0.png` / `card1.png`, alternating so the homescreen
reloads it) and publishes it with `HsWidgetPublisher`. A small square tile is
not possible: every template is full width.

## Build

Uses the owner's GnuPoc toolchain (S60 3rd FP2 SDK with GCCE 3.4.3,
https://github.com/RetroSym/symbian-dev-kit). The Belle homescreen
publisher and Open C++ files come from the Nokia Symbian Belle SDK v1.0, which
is not redistributable, so a script copies them into the FP2 SDK:

```sh
sh native/setup-belle.sh /path/to/Nokia_Symbian_Belle_SDK_v1.0.zip   # once
sh native/build.sh     # native/out/retrobattery.exe + retrobattery_reg.rsc
sh build_sis.sh        # dist/RetroBattery-<version>.sis (Ensymble simplesis)
```

Building Belle code with GCCE 3.4.3 needed three workarounds, all in this repo:

- `native/src/hsbridge.cpp` is the only file that sees the C++ standard
  library; `main.cpp` talks to it through plain C functions, because Open C++
  headers clash with the FP2 base headers.
- The publisher links `libstdcpp` (the older STLport in `stdapis/stlport`),
  not `libstdcppv5`. Building against STLport v5 compiles but crashes in
  `createHsWidget` (USER-EXEC 3).
- `native/compat/config/stl_epoc.h` is Belle's STLport config with fixed
  header-path macros: GCC 3.4 pastes `_STLP_MAKE_HEADER` as
  `<stdapis/ /stddef.h>`. The plain C headers must also come before STLport's
  wrappers in the include path.

These workarounds are also published on their own as
[belle-hswidget-gcce](https://github.com/RetroSym/belle-hswidget-gcce).

`publishHsWidget` throws `HsException(-1)` until the widget has been added to
the homescreen; that is expected and logged. The log is
`C:\data\retrobattery\log.txt`.

UID: `0xE7A3D503` (exe, SID and package).

## Credit

If you build on this, a link back to this repository is appreciated.

## License

MIT, see [LICENSE](LICENSE). `native/compat/config/stl_epoc.h` is from
STLport (as shipped in the Belle SDK) and keeps its own notice.
