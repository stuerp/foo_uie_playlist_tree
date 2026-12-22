
# foo_uie_playlist_tree

[foo_uie_playlist_tree](https://github.com/stuerp/foo_uie_playlist_tree/releases) is a [foobar2000](https://www.foobar2000.org/) component to organize playlists in a tree view.

It attempts to recreate the functionality of [foo_plorg](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Components/Playlist_Organizer_%28foo_plorg%29).

## Features

- Supports the Default User Interface (DUI) and the [Columns User Interface](https://yuo.be/columns-ui) (CUI).
- Supports dark mode.
- Supports foobar2000 2.0 and later (Intel 32-bit/64-bit and ARM64EC version).
- Custom Title Formatting fields.
- Configurable tree node images.
- Drag & drop from foobar2000, Explorer and other applications.
- Supports the foobar2000 playlist recycle bin.
- Supports foobar2000 playlist locks.

## Requirements

- [foobar2000](https://www.foobar2000.org/download) v2.0 or later. ![foobar2000](https://www.foobar2000.org/button-small.png)
- Tested on Microsoft Windows 11.
- Tested with [Columns UI](https://yuo.be/columns-ui) 2.1.0.

## Getting started

- Double-click `foo_uie_playlist_tree.fbk2-component`.

or

- Import `foo_uie_playlist_tree.fbk2-component` into foobar2000 using the "*File / Preferences / Components / Install...*" menu item.

## Usage

You can find the user guide [here](docs/README.md).

## Developing

### Requirements

To build the code you need:

- [Microsoft Visual Studio 2026 Community Edition](https://visualstudio.microsoft.com/downloads/) or later
- [foobar2000 SDK](https://www.foobar2000.org/SDK) 2025-03-07
- [Windows Template Library (WTL)](https://github.com/Win32-WTL/WTL) 10.0.10320
- [Columns UI SDK](https://yuo.be/columns-ui-sdk) 8.1.0

To create the deployment package you need:

- [PowerShell 7.2](https://github.com/PowerShell/PowerShell) or later

### Setup

Create the following directory structure:

    3rdParty
        columns_ui-sdk
        WTL10_10320
    bin
    bin.x86
    foo_uie_playlist_tree
    int
    out
    sdk

- `3rdParty/columns_ui-sdk` contains the Columns UI SDK.
- `3rdParty/WTL10_10320` contains WTL 10.0.10320.
- `bin` contains a portable version of foobar2000 64-bit for debugging purposes.
- `bin.x86` contains a portable version of foobar2000 32-bit for debugging purposes.
- `foo_uie_playlist_tree` contains the [Git](https://github.com/stuerp/foo_uie_playlist_tree) repository.
- `int` receives the intermedidiate files of the build.
- `out` receives a deployable version of the component.
- `sdk` contains the foobar2000 SDK.

### Building

Open `foo_uie_playlist_tree.sln` with Visual Studio and build the solution.

### Packaging

To create the component first build the x86, x64 and/or ARMEC64 configuration.

## Change Log

v1.6.0.0-alpha2, 2026-12-22

- New: Added *Import* and *Export* context menu items to import or export the contents of the treeview from or to a file. The file format is documented in the [User Guide](https://github.com/stuerp/foo_uie_playlist_tree/blob/main/docs/README.md). [GitHub Issue 24](https://github.com/stuerp/foo_uie_playlist_tree/issues/24)
- New: You can horizontally scroll the treeview using the mouse wheel while holding the Shift key. [GitHub Issue 15](https://github.com/stuerp/foo_uie_playlist_tree/issues/15)
- New: *Playlists* context menu item for a track to select the playlist(s) it is member of. Selecting a playlist menu item will also select the track in the playlist. [GitHub Issue 22](https://github.com/stuerp/foo_uie_playlist_tree/issues/22)
- Fixed: Work-around to use foobar2000 shortcut keys again in ColumnsUI. [GitHub Issue 17](https://github.com/stuerp/foo_uie_playlist_tree/issues/17)
- Fixed: A couple of edge cases in the Preferences dialog that could result into a crash.

## Acknowledgements / Credits

- Peter Pawlowski for the [foobar2000](https://www.foobar2000.org/) audio player. ![foobar2000](https://www.foobar2000.org/button-small.png)
- [Niels Lohmann](https://github.com/nlohmann) for [JSON for Modern C++](https://github.com/nlohmann/json).

## Links

- Home page: [https://github.com/stuerp/foo_uie_playlist_tree](https://github.com/stuerp/foo_uie_playlist_tree)
- Repository: [https://github.com/stuerp/foo_uie_playlist_tree.git](https://github.com/stuerp/foo_uie_playlist_tree.git)
- Issue tracker: [https://github.com/stuerp/foo_uie_playlist_tree/issues](https://github.com/stuerp/foo_uie_playlist_tree/issues)
- Support: [Hydrogen Audio foobar2000 forum](https://hydrogenaud.io/index.php/topic,129734.0.html)

## License

![License: MIT](https://img.shields.io/badge/license-MIT-yellow.svg)
