<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/images/logo-white.png">
    <img alt="InkTavla" src="docs/images/logo.png" width="440">
  </picture>
</p>

<img align="right" width="50%" alt="InkTavla on its 3D-printed stand, showing departures, calendar and weather" src="docs/images/display.png">

InkTavla is a firmware for a 7.5" e-paper display that shows the day at a
glance: the next departures of your station in Munich (or elsewhere in
Bavaria), the weather and your calendar, below a short sentence that sums
them up ("Guten Morgen. Mal Sonne, mal Wolken, bis 12°. Heute um 18:30: Kino
mit Lena."). Everything runs on the display itself; no server, no account, no app. It is set up in the
browser of your phone or computer.

**Install: <https://fluddel94.github.io/InkTavla/>** (Chrome, Edge or
Firefox 151 or later, on a computer)

**Print the stand: [Slim Stand on MakerWorld](https://makerworld.com/models/3703269-slim-stand-for-seeed-trmnl-7-5-og-diy-kit)** (STL files and print
profiles; also in [`case/`](case/))

<p align="center">
  <img alt="The screen of InkTavla in German: departures, calendar and weather below the band with date, time and a sentence" src="docs/images/screen-de.png" width="50%"><img alt="The same morning in English with another layout: route and weather below the band" src="docs/images/screen-en.png" width="50%">
</p>
<p align="center"><sub>The same morning in German and in English (setting <code>language</code>), with two of the layouts: three columns, or two wider ones with the route.</sub></p>

## What you need

- The [Seeed TRMNL 7.5" (OG) DIY Kit](https://wiki.seeedstudio.com/trmnl_7inch5_diy_kit_main_page/)
  (XIAO ESP32-S3 Plus, EE04 driver board, 7.5" 800×480 black-and-white
  panel). It is the only hardware InkTavla is tested on.
- A USB-C cable that carries data, and a computer with Chrome, Edge or
  Firefox (version 151 or later) for the installation.
- A Wi-Fi with 2.4 GHz (the display does not use 5 GHz).
- Optional: a 3D printer for the stand ([MakerWorld](https://makerworld.com/models/3703269-slim-stand-for-seeed-trmnl-7-5-og-diy-kit), see
  [Case](#case)).

## Installing

1. Open the **[web installer](https://fluddel94.github.io/InkTavla/)** and
   connect the display with the USB cable.
2. Press **Install InkTavla**, choose the serial port of the display and
   wait about a minute.
3. Enter your Wi-Fi when asked (Improv). The name and password go straight
   to the display and stay there.

The display restarts. On a new device it opens its settings page by
itself; otherwise press **KEY3**. Details and
other ways to install: [docs/updating.md](docs/updating.md). Problems:
[docs/troubleshooting.md](docs/troubleshooting.md).

## Case

A 3D-printed stand in two versions, **Slim** (USB cable) and **Slim+Battery**
(with room for the kit's battery).

- **Download:** [Slim Stand for Seeed TRMNL 7.5" (OG) DIY Kit on MakerWorld](https://makerworld.com/models/3703269-slim-stand-for-seeed-trmnl-7-5-og-diy-kit)
  – STL files and ready print profiles for Bambu Lab printers. The same STL
  files are in [`case/`](case/).
- **Print settings and assembly:** [docs/case.md](docs/case.md).

## Setting it up

Press **KEY3** on the display: it shows an address, a six-digit code and a
QR code. Scan the QR code with your phone (or open the address in a
browser in the same Wi-Fi and enter the code). On the settings page you
choose the station, the place for the weather, the calendar address and
the arrangement of the screen, then **Speichern und neu starten** / **Save
and restart**. The page closes by itself after 30 minutes.

<p align="center">
  <img alt="The settings page in a browser: the state of the display and the overview on the left, on the right the page for the layout with the widgets of the three columns and a sketch of the screen" src="docs/images/settings-page.png">
</p>

More: [the settings page](docs/settings-page.md),
[the screen and its sentence](docs/screen.md),
[the configuration file](docs/configuration.md).

## Widgets

| Widget | Looks | Shows |
|---|---|---|
| [MVG departures](docs/widgets/departures.md) | <a href="docs/widgets/departures.md"><img src="docs/images/widget-mvg-departures.png" width="110" alt="Departure list of the MVG widget"></a> | Departures of one or two stations, in one list or in two directions, with delays, cancellations and disruptions.<br><sub>Data from: MVG (made for Munich; much of Bavaria works too)</sub> |
| [DB departures](docs/widgets/db.md) | <a href="docs/widgets/db.md"><img src="docs/images/widget-db-departures.png" width="110" alt="Departure list of the DB widget"></a> | Trains of one station in Germany (long-distance, regional, S-Bahn) with delays, platforms, cancellations and disruptions.<br><sub>Data from: Deutsche Bahn OpenBoards API (your own free access)</sub> |
| [Weather](docs/widgets/weather.md) | <a href="docs/widgets/weather.md"><img src="docs/images/widget-weather.png" width="110" alt="Weather curve with symbols and the next days"></a> | Today as a curve with symbols, the next days.<br><sub>Data from: Open-Meteo</sub> |
| [Calendar](docs/widgets/calendar.md) | <a href="docs/widgets/calendar.md"><img src="docs/images/widget-calendar.png" width="110" alt="Calendar column with today and tomorrow"></a> | Today, the next day with events and the rest of the week.<br><sub>Data from: Your calendar's private iCal address (Google, Outlook, Nextcloud, iCloud, …)</sub> |
| [Route](docs/widgets/route.md) | <a href="docs/widgets/route.md"><img src="docs/images/widget-route.png" width="110" alt="Route with travel time and alternatives"></a> | Travel time by car with the traffic of now, the route with its jams and up to two alternatives.<br><sub>Data from: TomTom Routing API (your own free key)</sub> |
| [Wi-Fi QR code](docs/widgets/wifi_qr.md) | <a href="docs/widgets/wifi_qr.md"><img src="docs/images/widget-wifi-qr.png" width="110" alt="Wi-Fi QR code with network name and password"></a> | A code that lets a phone join your guest network, with name and password.<br><sub>Data from: Entered by you; nothing is fetched</sub> |

The screen shows three of them below the band, or two in wide columns.

## Buttons

The three buttons of the EE04 board:

| Button | Short press |
|---|---|
| KEY1 | Fetch everything now and refresh the whole panel |
| KEY2 | Show the system page (state and log, see [docs/system-log.md](docs/system-log.md)); again: back |
| KEY3 | Open the settings page (close it when open) |

## Updating

On the settings page, **Gerät / Device → Firmware → Nach Updates suchen /
Check for updates** installs a new release over Wi-Fi; settings, Wi-Fi and
the calendar address stay. If the new version does not start properly, the
display goes back to the previous one by itself.
See [docs/updating.md](docs/updating.md) and the [changelog](CHANGELOG.md).

## Help

- [Troubleshooting](docs/troubleshooting.md): what the texts on the display
  mean, Wi-Fi problems, starting over.
- [System log](docs/system-log.md): KEY2 or the page *System* of the
  settings page tells why data is missing or the Wi-Fi drops.
- Found a bug? [Open an issue](https://github.com/Fluddel94/InkTavla/issues/new/choose).
  Please never post your Wi-Fi password, your calendar address or other
  personal details.

## Privacy and data sources

- The display only talks to the services you set up, and to a time
  server. No account, no telemetry. The update button asks GitHub for the
  newest release only when you press it.
- Your Wi-Fi password and your calendar address are kept only on the
  display, in its protected storage; they cannot be read back, not even on
  the settings page, and are never written to the system log.
- The settings page uses plain HTTP: use it only in your private home
  network ([why](docs/settings-page.md#security)).
- **MVG departures** come from the **unofficial** MVG API, which is not
  affiliated with or endorsed by MVG, MVV or DB and may change or stop
  working at any time.
- **Weather data by [Open-Meteo.com](https://open-meteo.com/)**, licensed
  under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/). The free
  API is for non-commercial use only; the source is named in the title of
  the weather column. Changes: values are rounded, and the symbol of a day
  is computed from its hourly values.
- **DB departures:** data source Deutsche Bahn AG / DB InfraGO AG –
  OpenBoards API, requested directly from the display with your own access;
  InkTavla is independent of Deutsche Bahn and not endorsed by it
  ([notes on the use](docs/widgets/db.md#using-the-openboards-api)).
- **Calendar:** your own calendar, requested only from the service that
  publishes it.

## Contributing

How to build, test and change InkTavla: [CONTRIBUTING.md](CONTRIBUTING.md).

- InkTavla is developed with the help of Claude, Anthropic's AI assistant;
  every change is reviewed and committed by the maintainer.
- Because this is stated here once, commits, pull requests and files carry no
  AI notes of their own (no co-author lines or "generated with" footers),
  and links to AI chat sessions are never added: they can lead to private
  conversations, and once the repository is public they stay in its history
  (pull requests cannot be deleted). For contributors this is a request, not
  a requirement; CI only warns (`tools/check_ai_notes.py`).

## Credits

| Library | Version | License | Used for |
|---|---|---|---|
| [ArduinoJson](https://arduinojson.org/) | 7.4.3 | MIT | Reading API responses |
| [QR Code generator](https://www.nayuki.io/page/qr-code-generator-library) (C) | 1.8.0 | MIT | QR code of the settings notice, copied into `lib/qrcodegen` |
| [Unity](https://www.throwtheswitch.org/unity) | 2.6.1 | MIT | Unit tests only |
| [Roboto Condensed](https://github.com/googlefonts/roboto-classic) (font) | 3.008 | SIL OFL 1.1 | Text on the display, converted by `tools/fontgen` |
| [Fraunces](https://github.com/undercasetype/Fraunces) (font) | 1.000 | SIL OFL 1.1 (no Reserved Font Name) | Sentence and events of the "Briefing" layout, converted by `tools/fontgen` |
| [Pillow](https://python-pillow.org/) | 12.3.0 | MIT-CMU | Font generator only, not part of the firmware |
| [esptool](https://github.com/espressif/esptool) | 5.6.0 (pioarduino) | GPL-2.0-or-later | Merges `firmware-full.bin` during the build; a build tool, not part of the firmware |
| [ESP Web Tools](https://github.com/esphome/esp-web-tools) | 10.4.0 | Apache-2.0 | Web installer page only (bundles esptool-js, Lit, Material Web, tslib), downloaded from npm when the site is built, not part of the firmware or the repository |

Station list of the DB departures (`lib/widgets/src/widgets/db/station_list.cpp`):
from OpenStation of DB InfraGO AG, under
[CC0](https://creativecommons.org/publicdomain/zero/1.0/), reduced to EVA
number, category and name.

MVV line symbols (S-Bahn, U-Bahn): from Wikimedia Commons ("München S1.svg"
etc. by Claus Färber, marked as public domain), converted to 1 bit. They may
be trademarks of MVV, MVG or DB. Tram and night tram symbols are our own.

Weather symbols, the large weather pictures of the "Briefing" layout and the
small symbols (calendar, location pin, stop sign) are our own, drawn by `tools/icongen`
(Pillow).

## License

InkTavla is free software: you can redistribute it and/or modify it under the
terms of the GNU General Public License as published by the Free Software
Foundation, either version 3 of the License, or (at your option) any later
version. It is distributed in the hope that it will be useful, but without any
warranty; without even the implied warranty of merchantability or fitness for
a particular purpose. The full text is in [LICENSE](LICENSE)
(SPDX: `GPL-3.0-or-later`).

Copyright (C) 2026 Fluddel94

Exceptions:

- The fonts (Roboto Condensed, Fraunces) are under the SIL Open Font License
  1.1; the license texts are in `lib/ui/src/ui/fonts/`.
- `lib/qrcodegen` is under the MIT license (see its `README.md`).
- The MVV line symbols are public domain, but may be trademarks (see
  [Credits](#credits)).
- Design files are under
  [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/), with
  a `LICENSE` of their own in their folder: the logo in
  [`docs/images/`](docs/images/) and the case (3D models and their source) in
  [`case/`](case/).
