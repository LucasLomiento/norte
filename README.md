# Norte

*[Português](README.pt-BR.md)*

**Website:** [lucaslomiento.github.io/norte](https://lucaslomiento.github.io/norte/en/)

Norte is a Linux browser built on Chromium, with your tabs in a sidebar, **spaces**, **containers** and a built-in **ad blocker**. Dark, minimal and with no AI features. (Until version 20 it was called Navegador, which is why the code and the package still use that name in places.)

![Norte](docs/imagens/navegador.png)

> **Language:** Norte's own menus and settings are in Portuguese for now. Run it with `NORTE_IDIOMA=en-US` and everything that comes from Chromium is in English.

## Features

- **Tabs in a sidebar.** Hide it with `Ctrl+S`; it comes back over the page when the pointer touches the left edge.
- **Spaces.** Each space has its own tabs, pinned sites, folders, bookmarks and color. Use `Alt + Mouse 4` for the previous space and `Alt + Mouse 5` for the next. Over the sidebar, the mouse buttons work without Alt. You can also click the space name or press `Ctrl+Alt+←/→`.
- **Palette.** `Ctrl+Shift+A` searches tabs from every space, pinned sites, history, commands and quick math in a single field.
- **`Ctrl+Tab` with thumbnails**, most recently used tab first.
- **Containers.** Separate cookies and logins inside the same profile, like Firefox containers. A space can open its tabs in a container.
- **Multiple profiles**, each in its own window.
- **Ad and tracker blocker.** Uses EasyList, EasyPrivacy, EasyList Portuguese and uBlock Origin's fixes. It blocks requests, hides ad slots and repairs sites that depend on the blocked scripts. You can allow a site from its icon in the address bar.
- **Erase parts of a site.** Right-click, choose "Apagar elementos deste site" (erase elements on this site) and click whatever bothers you. It stays erased on your next visits, and you can bring it back.
- **Customizable new tab**, with the time, the date, shortcuts and recently closed tabs. Its light takes the space's color and changes with the time of day.
- **Address bar in the site's color**, sampled from the top of the open page.
- **Import from Zen:** containers, spaces, pinned sites, each container's cookies, passwords, bookmarks and history.
- **Updates itself:** a notice at the bottom of the sidebar tells you when a new version is out.
- **No AI features, no Google account and no usage statistics.**

## Performance

Measured on December 25, 2026 on the same machine, with fresh profiles and no extensions. Each browser runs as shipped: Norte with its blocker on, Zen without an ad blocker.

| | Norte 83 | Zen 1.28 | Chromium 159 (Omarchy) |
|---|---|---|---|
| Opening a window | 0.23 s | 0.61 s | not measured |
| Memory with 6 sites open | 1.18 GB | 1.76 GB | not measured |
| Speedometer 3.1 (higher is better) | 36.5 | 43.2 | 55.9 |

Norte still loses at Speedometer: the other two are compiled with optimizations (PGO and LTO) that it doesn't use.

When a session reopens, only the tabs of the visible space load. With 20 tabs in three spaces, version 83 uses 711 MB and 18 processes; before, it was 1,148 MB and 30 processes.

The tests run on a virtual screen with software rendering. On a machine with a graphics card the numbers will differ.

## Install

Versions are published in [LucasLomiento/norte-releases](https://github.com/LucasLomiento/norte-releases), signed with a GPG key.

- **Arch Linux and derivatives** (CachyOS, EndeavourOS, Manjaro): the signed pacman repository, which updates with the rest of your system. [Step by step](https://github.com/LucasLomiento/norte-releases#readme).
- **Debian 12+, Ubuntu 24.04+ and derivatives:** the `.deb` from the [latest version](https://github.com/LucasLomiento/norte-releases/releases/latest). Norte itself tells you about new versions and installs them.
- **Windows:** no release yet. The code is prepared (see "Build"), but it hasn't been tested.

## Build

This repository only holds what belongs to Norte: the changes to Chromium's files (`patches/`), the new code (`navegador/`) and the scripts (`tools/`). Chromium is downloaded separately, at the version in `CHROMIUM_VERSION`.

1. Install [depot_tools](https://commondatastorage.googleapis.com/chrome-infra-docs/flat/depot_tools/docs/html/depot_tools_tutorial.html) and fetch the Chromium tag from `CHROMIUM_VERSION` with `gclient`. Use a `src` solution with `"managed": False`.
2. `tools/fonte.sh` links `navegador/` into the tree, applies the patches, swaps the product name in the strings and adds the icons.
3. **Linux:** `tools/compilar.sh out/release chrome chrome_sandbox chrome_crashpad_handler` uses the arguments in `tools/args-release.gn`. Then `tools/listas.sh` builds the blocker's lists and `makepkg` in `pacote/` builds the package. `tools/outros-pacotes.sh` turns that package into a `.deb`.
4. **Windows** (experimental, untested; cross-compiled from Linux):
   - `tools/vm-ferramentas-windows.sh subir` creates a virtual machine that installs Visual Studio and the Windows SDK and generates Microsoft's toolchain package.
   - Add `"win"` to the `target_os` in `.gclient` and run `gclient sync`.
   - Then `tools/windows.sh ferramentas`, `tools/windows.sh gerar`, `tools/windows.sh compilar` and `tools/windows.sh pacote`.

Building Chromium from scratch takes a few hours and about 16 GB of free RAM. `tools/compilar.sh` runs at low priority.

How each part works (in Portuguese): [docs/ARQUITETURA.md](docs/ARQUITETURA.md).

## Contributing

Bug reports, suggestions and pull requests are welcome, in English, Portuguese or Spanish: see [CONTRIBUTING.md](CONTRIBUTING.md). Every change goes through a pull request with review. Security issues go through the private channel in [SECURITY.md](SECURITY.md).

## Licenses

- **Norte's code:** BSD-3-Clause ([LICENSE](LICENSE)), the same as Chromium.
- **Chromium:** BSD and the licenses of its components (`chrome://credits`). Norte is not a Google product.
- **Geist and Bricolage Grotesque fonts:** SIL Open Font License 1.1 (`navegador/app/fontes`).
- **[Lucide](https://lucide.dev) icons:** ISC (`navegador/icones`).
- **Blocker lists**, downloaded at packaging time: EasyList under GPL v3 or CC BY-SA 3.0, and uBlock Origin under GPL v3.
