# Navidrome (/SubSonic) Browser for Fooyin

Browse and stream music from a [Navidrome](https://navidrome.org) / Subsonic server in [fooyin](https://fooyin.org)

[![Build Fooyin Plugin Status](https://github.com/martrewes/fooyin-navidrome/actions/workflows/build.yml/badge.svg)](https://github.com/martrewes/fooyin-navidrome/actions/workflows/build.yml)

![img](./img/Screenshot.png)
<sup>Shown here with a custom layout with a Tab Stack to include both local and Navidrome sources. For more information see the Fooyin [documentation](https://docs.fooyin.org/en/latest/quick-start/understanding-layouts.html). Font is `FiraCode Nerd Font Propo`<sup>

## Features
- **Artist & Album Browser:** Dual-pane (`Album Artist` | `Album`) library widget designed for fooyin's Layout Editing Mode.
- **Native Playlist Integration:** Single-click an album to load tracks into your active playlist (inheriting your existing columns and FooScript formatting); double-click to play immediately.
- **Album Cover Art:** Fetches and caches cover art from `/rest/getCoverArt` into fooyin's Artwork Panel.
- **Now Playing & Scrobbling:** Reports active playback and completed plays to Navidrome via `/rest/scrobble` (toggleable in settings).
- **Two-Way Favourite Sync:** Syncs fooyin's `Loved` status with Navidrome `starred` tracks (`star` / `unstar`).
- **Built-in Settings Page:** Configure server URL, credentials, connection testing, and reporting toggles under **Settings → Plugins → Navidrome**.

## Installation

### Windows & Ubuntu / Debian (Prebuilt `.fyplugin` Releases)
1. Download the matching bundle from the [Releases](../../releases) page:
   - **Windows (x64):** `navidrome-windows-x64.fyplugin`
   - **Ubuntu 24.04 / Debian (x64):** `navidrome-linux-x64.fyplugin`
2. Open fooyin and go to **File → Settings → Plugins → Install**.
3. Select the downloaded `.fyplugin` file and restart fooyin.

> **Note:** Prebuilt `.fyplugin` binaries must match the Qt 6 and fooyin ABI they were compiled against. If you use a rolling-release Linux distro (such as Arch or CachyOS) or a `-git` build of fooyin, build from source below.


### Arch Linux / CachyOS (Build from Source)
Arch-based `fooyin` packages include the C++ development headers and CMake config files out of the box.

1. Ensure build dependencies are installed:
   ```bash
   sudo pacman -S --needed cmake ninja base-devel qt6-base fooyin
   ```
2. Clone and build:
   ```bash
   git clone https://github.com<your-username>/fooyin-navidrome.git
   cd fooyin-navidrome
   cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
   cmake --build build
   ```
3. Install the compiled plugin to your user plugin folder and restart fooyin:
   ```bash
   mkdir -p ~/.local/lib/fooyin/plugins
   cp build/fyplugin_navidrome.so ~/.local/lib/fooyin/plugins/
   ```

### Building from Source on Other Linux Distros or Windows
If your system does not include `/usr/include/fooyin`, download the matching `fooyin-sdk-*` archive from [fooyin's Releases](https://github.com/fooyin/fooyin/releases) and pass `-DCMAKE_PREFIX_PATH` to CMake:

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH="/path/to/fooyin-sdk"
cmake --build build --target package_plugin
```
This produces a `.fyplugin` bundle in `build/` that can be installed via **Settings → Plugins → Install**.

---

## Setup & Usage
1. Open **File → Settings → Plugins → Navidrome**, enter your **Server URL**, **Username**, and **Password**, and click **Test Connection**.
2. Configure **Scrobbling** and **Favourite Sync** as desired.
3. Enable **Layout → Layout Editing Mode** (`Ctrl+E`).
4. Right-click a container or add a **Tab Stack** next to your local library filters, then choose **Add Widget → Library → Navidrome Browser**.
5. Exit Layout Editing Mode and select an artist and album to start streaming.

## TODO

- [ ] Make Searchable
- [ ] Double-click to add all albums from artist selection
- [x] Cover Art so appears like Local
- [x] Sync loved tracks between Navidrome and Fooyin
- [x] Create plugin file and mark release (Windows untested)
- [x] Scrobbling back to played tracks and now playing Navidrome
- [x] Provide proper build/installation instructions
- [ ] _Anything else I can find_
