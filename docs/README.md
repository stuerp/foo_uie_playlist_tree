
# foo_uie_playlist_tree User Guide

Welcome to [foo_uie_playlist_tree](https://github.com/stuerp/foo_uie_playlist_tree/releases). This guide will help you understand how to use the component effectively and get the most out of its features.

---

## Table of Contents

1. [Introduction](#introduction)
2. [Features](#features)
3. [Getting Started](#getting-started)
4. [Context Menu](#context-menu)
5. [Drag & Drop](#drag--drop)
6. [Configuring](#configuring)
7. [Troubleshooting](#troubleshooting)
8. [FAQs](#faqs)
9. [Reference Material](#reference-material)
10. [History](#history)
11. [Acknowledgements and Credits](#acknowledgements-and-credits)
12. [Support](#support)

---

## Introduction

[foo_uie_playlist_tree](https://github.com/stuerp/foo_uie_playlist_tree/releases) is a [foobar2000](https://www.foobar2000.org/) component to organize playlists in a tree view.

It attempts to recreate the functionality of [foo_plorg](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Components/Playlist_Organizer_%28foo_plorg%29).

---

### System Requirements

- [foobar2000](https://www.foobar2000.org/download) v2.0 or later (Intel 32-bit/64-bit and ARM64EC version). ![foobar2000](https://www.foobar2000.org/button-small.png)
- Tested on Microsoft Windows 11.

### Download foo_uie_playlist_tree

You can download the component from the foobar2000 [Components](https://www.foobar2000.org/components/view/foo_uie_playlist_tree+%28x64%29) repository or from the GitHub [Releases](https://github.com/stuerp/foo_uie_playlist_tree/releases) page.

### Installation

- Double-click `foo_uie_playlist_tree.fbk2-component` or import `foo_uie_playlist_tree.fbk2-component` using the foobar2000 Preferences dialog. Select the **File / Preferences / Components** menu item, select the **Components** page and click the **Install...** button.
- Follow the foobar2000 instructions.

> [!Tip]
> To verify if the installation was successful open the foobar2000 Preferences using the **File / Preferences / Components** menu item and look for **Playlist Tree** in the **Installed components** list.

You can experiment with the component without modifying your layout by selecting **Playlist Tree** from the **View** menu.

---

## Features

- Supports the Default User Interface (DUI) and the [Columns User Interface](https://yuo.be/columns-ui) (CUI).
- Supports dark mode.
- Supports foobar2000 2.0 and later (Intel 32-bit/64-bit and ARM64EC version).
- Custom Title Formatting fields
- Configurable tree node images
- Drag & drop from foobar2000, Explorer and other applications.
- Supports the foobar2000 playlist recycle bin.
- Supports foobar2000 playlist locks.

---

## Getting Started

The first time the component opens it loads all the playlists that are currently open and adds them to the root of the tree.

The idea is to create a tree structure using folders to group your playlists any way you see fit.

Navigate the tree just like you would any other Windows tree view.

> [!Note]
> Hold the `Ctrl` key when you click the chevron of a folder to collapse or expand the complete branch.

At the bottom of the panel there's a Quick Search text box. Typing the name of a folder or playlist will highlight its node in the tree.
The text box has an Auto Complete feature that contains all the nodes names of the tree.

> [!Note]
> Press the `Escape` key to close the drop down.

### Track Context Menu

The context menu of a track in a playlist or in the media library contains a new submenu called *Playlists*. It contains the names of a all the playlists that contain the selected track.

Selecting a playlist menu item will select the corresponding playlist node in the treeview and will select the track in the playlist.

When the track does not belong to any playlist the menu will contain a disabled menuitem *(None)*.

---

## Context Menu

Right-click on the component window to display the context menu. The following items are available:

### New

Creates a new folder or playlist item.

By default the new item gets created as a child of a folder item or below a playlist item over which the mouse pointer hovers.

If no item is highlighted the new item gets created at the bottom of the tree.

> [!Note]
> You can specify an icon image to recognize a folder or a playlist.

### Rename

Allows you to rename the highlighted item. You can not rename a playlist that is [locked for renaming](#rename-playlist). The menu item will be disabled.

### Remove

Allows you to remove the highlighted item. You can not remove a playlist that is [locked for removal](#remove-playlist). The menu item will be disabled.

A folder that contains at least one playlist that is [locked for removal](#remove-playlist) can not be removed.

> [!Note]
> Removing a folder also removes all the items it contains.
> A click with the middle mouse button will also remove the highlighed item.

### Frozen

Sometimes you don't want the collapsed or expanded state of a folder to change. The `Frozen`menu item is enabled only for a folder and allows you to *freeze* the current state of a folder.

> [!Note]
> You can specify an icon image to recognize a frozen folder.

### Sort

Sorts the contents of the highlighed folder or the siblings of the selected playlist.

### Preferences

Opens the foobar2000 preferences dialog with the component page selected.

### Save playlist

Saves the playlist the mouse pointer is hovering over.

### Save all playlists

Saves all the playlists.

### Load playlist

Loads a playlist.

### Autoplaylist

This menu item allows you to call up a dialog to edit an autoplaylist.

> [!Note]
> This menu item only appears when the highlighted playlist is an autoplaylist.
> You can specify an icon image to recognize autoplaylists.

### Import

This menu items allows you to import the configuration of the component from a file.

See the [Export](#export) command for an explanation of the file format.

> [!Warning]
> The imported nodes completely replace the existing content of the treeview.

> [!Note]
> Removing the component from a foobar2000 layout and placing it back will not retain the folder structure. Use Export/Import to save your folder structure.

### Export

This menu items allows you to export the configuration of the component to a file. The default file extension is `fplt`.

The content of the file is formatted as JSON object.

``` JSON
{
    "schemaVersion": 1,
    "nameFormat": "%node_name%$if(%node_is_folder%,,' ('%node_item_count_locale%')')",
    "toolTip": "$if(%node_is_folder%,,$if(%playlist_size_natural%,%playlist_size_natural%$crlf()$if2(%playlist_duration_natural%,', N/A'),'N/A'))",
    "imageSize": 16,
    "quickSearch": {
        "visible": true
    },
    "horizontalScrollbar": {
        "visible": true
    },
    "expandDropTarget": true,
    "activateDropTarget": true,
    "drawNodeImages": true,
    "images": [
        {
            "name": "Folder",
            "filePath": "imageres.dll",
            "iconIndex": 5
        },
        {
            "name": "Playlist",
            "filePath": "imageres.dll",
            "iconIndex": 126
        },
        {
            "name": "PlaylistPlaying",
            "filePath": "imageres.dll",
            "iconIndex": 125
        },
        {
            "name": "PlaylistLocked",
            "filePath": "shell32.dll",
            "iconIndex": 47
        },
        {
            "name": "FolderLocked",
            "filePath": "imageres.dll",
            "iconIndex": 8
        },
        {
            "name": "AutoPlaylist",
            "filePath": "imageres.dll",
            "iconIndex": 103
        },
        {
            "name": "AutoPlaylistPlaying",
            "filePath": "imageres.dll",
            "iconIndex": 281
        },
        {
            "name": "FolderFrozen",
            "filePath": "imageres.dll",
            "iconIndex": 9
        }
    ],
    "nodes": [
        {
            "id": "{00000000-0000-0000-0000-000000000000}",
            "name": "Folder Name",
            "isFolder": true,
            "isExpanded": true,
            "isFrozen": false,
            "filterMask": 0,
            "nodes": [
                {
                    "id": "{00000000-0000-0000-0000-000000000000}",
                    "name": "Playlist Name",
                    "isFolder": false,
                    "filterMask": 0
                },
            ]
        },
    ]
}
```

| Value                 | Description                                               | User Interface           |
| --------------------- | --------------------------------------------------------- | ------------------------ |
| `schemaVersion`       | The version of the schema used by the object              | N/A                      |
| `nameFormat`          | Title Formatting text for a tree node                     | Text format              |
| `toolTip`             | Title Formatting for the tooltip of a tree node           | Tool tip                 |
| `imageSize`           | Size of the tree node images in pixels                    | Image size               |
| `quickSearch`         | Determines if the Quick Search text box is visible or not | Quick search             |
| `horizontalScrollbar` | Determines if the horizontal scroll is visible or not     | Horizontal scrollbar     |
| `expandDropTarget`    | Expand the drop target or not                             | Expand drop target       |
| `activateDropTarget`  | Activate the drop target or not                           | Activate drop target     |
| `drawNodeImages`      | Draw nodes images or not                                  | Draw node images         |
| `images`              | File path and icon index of a node image                  | Node type                |

For each tree node:

| Value        | Description                                               | User Interface |
| ------------ | --------------------------------------------------------- | -------------- |
| `id`         | Unique GUID that identifies the folder or playlist        | N/A            |
| `name`       | The name of the folder                                    | Treeview       |
| `isFolder`   | Should be `true` for a folder                             | Treeview       |
| `isFrozen`   | Should be `true` if the folder is frozen                  | Context menu   |
| `filterMask` | Should be `0`. Only modify this value using the component | Context menu   |
| `nodes`      | Array that contains the nested folders or playlists       | N/A            |

If you manually add folders you can leave the `id` empty. The component's Folder Manager will assign it a unique GUID upon import.

The `id` of a playlist is the internal foobar2000 id. If you use a GUID of a playlist that is unknown to the application it will be ignored.

### Restore Submenu

Allows you to restore a playlist that has been removed during the current session from the foobar2000 playlist recycle bin.

> [!Note]
> This submenu only appears when one ore more playlists were removed.
> The `Clear history` menu item empties the playlist recycle bin.

### Lock Submenu

The `Lock` submenu allows you to lock a playlist or inspect an existing lock from another component.

> [!Note]
> This submenu only appears when the highlighted playlist is locked.
> You can specify an icon image to recognize a locked folder or playlist.

The name of the component that locked the playlist is displayed at the bottom of the submenu. If another component has applied the lock the menu items will be disabled. You'll have to use the lock owner component to modify the locks.

![Screenshot](assets/Lock-Menu.png?raw=true "Screenshot")

#### Add items

Prevents items from being added to the playlist when enabled.

#### Remove items

Prevents items from being removed from the playlist when enabled.

#### Reorder items

Prevents items from being reordered in the playlist when enabled.

#### Replace items

Prevents items from being replaced in the playlist when enabled.

#### Rename playlist

Prevents the playlist from being renamed when enabled.

#### Remove playlist

Prevents the playlist from being removed when enabled.

#### Default action

Prevents the playlist from executing its default item action (usually starting playback) when enabled.

#### All

Enables all restrictions.

#### None

Disables all restrictions.

### Playlist Submenu

The `Playlist` menu allows you to access the menu items that would appear in a normal playlist context menu.

> [!Note]
> This submenu only appears when the highlighted item is a playlist.

---

## Drag & Drop

### Within the control

You can reorder the items of the tree using drag and drop.

When dropping a folder or playlist node think about how the drop target is divided into three zones:

- A top zone that occupies the top quarter of a node
- A bottom zone that occupies the bottom quarter of a node
- A center zone that is double as high as the top or the bottom zone.

Drop an item (folder or playlist) on the center zone of a folder to add it to that folder. Dropping an item on a playlist is ignored.

Drop an item (folder or playlist) on the top zone of an item to insert it before that item.

Drop an item (folder or playlist) on the bottom zone of an item to insert it after that item.

### From foobar2000

You can drag items from any playlist or from the media library.

When you drop one or more tracks on a playlist item the tracks get added to the playlist unless the playlist has been [locked for modification](#add-items).

Drop one or more tracks on a folder item or anywhere on the panel and a new playlist gets created with the dragged tracks.

### From other applications

You can drag items from Windows Explorer or other applications that process foobar2000 supported files on the tree.

---

## Configuring

A preferences page is used to change all parameters used by the component. You can find it by selecting the **File / Preferences** menu item and then selecting **Display / Playlist Tree** in the dialog.

![Screenshot](assets/Preferences.png?raw=true "Screenshot")

You can configure the colors and fonts on the `Colors and Fonts` page for DUI (Default User Interface) or CUI (Columns User Interface),

`Apply`

Applies the configuration to the component.

`OK`

Closes the dialog box and preserves the changes to the configuration during the current session.

> [!Note]
> The settings will only be saved to your profile when foobar2000 is closed.

`Cancel`

Closes the dialog box and undoes any changes to the configuration.

### Title Formatting Support

Where noted you can use the foobar2000 [Title Formatting](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Title_Formatting_Introduction).

The component provides the following custom formatting fields:

| Name                             | Description                                                                           |
| -------------------------------- | ------------------------------------------------------------------------------------- |
| %node_name%                      | The name of the item, either a playlist or a folder.                                  |
| %node_is_folder%                 | Boolean value for use in $if( ...) expressions and is true when the item is a folder. |
| %node_item_count%                | The number of nodes in a folder or the number of items in a playlist.                 |
| %node_item_count_locale%         | The number of nodes in a folder or the number of items in a playlist, formatted.      |
| %node_is_locked%                 | Boolean value for use in $if( ...) expressions and is true when the item is locked.   |
| %node_lock_name%                 | The name of the lock if the item is locked.                                           |
| %playlist_duration%              | The duration of the playlist (in seconds).                                            |
| %playlist_duration_locale%       | The duration of the playlist (in seconds), formatted.                                 |
| %playlist_duration_natural%      | The duration of the playlist in weeks, days, hours, minutes and seconds.              |
| %playlist_size%                  | The size of the playlist (in bytes).                                                  |
| %playlist_size_locale%           | The size of the playlist (in bytes), formatted.                                       |
| %playlist_size_natural%          | The size of the playlist in TB, GB, MB, KB or bytes.                                  |
| %fb2k_path%                      | The directory path of the foobar2000 installation.                                    |
| %fb2k_component_path%            | The directory path of the component.                                                  |
| %fb2k_profile_path%              | The directory path of the foobar2000 profile.                                         |
| Any Windows environment variable | For example %UserProfile% or %WinDir% (See [Full List of Environment Variables](https://gist.github.com/RebeccaWhit3/5dad8627b8227142e1bea432db3f8824)) |

> [!Note]
> `%node_item_count_locale%`, `%playlist_duration_locale%` and `%playlist_size_locale%` are formatted using your Windows Regional Number format settings.

### Text Format

This setting determines how the text of a tree node gets formatted using foobar2000 [Title Formatting](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Title_Formatting_Introduction).

Here are some examples:

``` foobar2000
%node_name%$if(%node_is_folder%,,' ('%node_item_count_locale%')')

%node_name%$if(%node_is_folder%,,' ('%node_item_count_locale%') '%playlist_size_locale%' bytes')
```

> [!Note]
> This setting supports foobar2000 [Title Formatting](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Title_Formatting_Introduction).

### Tooltip

This setting specifies foobar2000 [Title Formatting](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Title_Formatting_Introduction) for the tooltip displayed in the tree view.

The default is:

``` foobar2000
$if(%node_is_folder%,,$if(%playlist_size_natural%,%playlist_size_natural%$crlf()$if2(%playlist_duration_natural%,', N/A'),'N/A'))
```

Leave the text empty to disable the tooltips.

> [!Note]
> This setting supports foobar2000 [Title Formatting](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Title_Formatting_Introduction).
> `$crlf()` is a foobar2000 function that inserts a line break in the text.

### Node Image

You can configure the image that is used for each node type.

### Node Type

This setting determines for which node type the image will be selected.

- Folder: A folder in the tree
- Folder (Locked): A folder in the tree that contains one or more playlists that are locked for removal.
- Playlist: A playlist in the tree
- Playlist (Playing): The playlist from which foobar2000 is playing audio. This can be different from the currently displayed playlist.
- Playlist (Locked): The playlist has one or more [restrictions](#lock-submenu) applied to it.

### Image Size

This setting specififies the size of the image in the tree view in pixels. The default is 16 for a 16x16 image. The valid range is 16 to 256 pixels.

### File Path

This setting determines which file will be used to create node images. Many Windows executables (.exe) and libraries (.dll) contain icons. The component can extract those icons and create node images from them.

You can also use any image in a format supported by the [Windows Imaging Component](https://learn.microsoft.com/en-us/windows/win32/wic/-wic-about-windows-imaging-codec) (WIC) such as ICO, PNG, GIF, TIFF, JPEG, WebP, etc...

Here are some examples:

- `imageres.dll` *Default*
- `shell32.dll`
- `foobar2000.exe`
- `%fb2k_component_path%\SomeIconLibrary.icl`

> [!Note]
> This setting supports foobar2000 [Title Formatting](https://wiki.hydrogenaudio.org/index.php?title=Foobar2000:Title_Formatting_Introduction).

### Image List

Select the image for the selected node type from this list.

### Quick Search

Enable this setting to display the Quick Search text box at the bottom of the panel (Default: on).

### Horizontal scrollbar

Enable this setting to display the horizontal scrollbar in the tree view (Default: on).

### Expand drop target

Enable this setting to expand the drop target folder when dropping an item on it (Default: on).

### Activate drop target

Enable this setting to activate the drop target folder when dropping an item on it (Default: on).

### Draw node images

Enable this setting to draw node images in the tree view (Default: on).

> [!Note]
> To prevent an indidivual node image from drawing set clear it's image file path.

---

## Troubleshooting

🔧 *Work in Progress*

---

## FAQs

- Q: When I open a second instance of the component the tree structure becomes unstable.
- A: The current version of the component does not support multiple instances.

---

## Reference Material

This chapter contains some reference material I consulted during the development of foo_uie_playlist_tree.

### foobar2000

- [foobar2000 Development](https://wiki.hydrogenaud.io/index.php?title=Foobar2000:Development:Overview)

### Windows User Interface

- [Desktop App User Interface](https://learn.microsoft.com/en-us/windows/win32/windows-application-ui-development)
- [Windows User Experience Interaction Guidelines](https://learn.microsoft.com/en-us/windows/win32/uxguide/guidelines)
- [Windows Controls](https://learn.microsoft.com/en-us/windows/win32/controls/window-controls)
- [Control Library](https://learn.microsoft.com/en-us/windows/win32/controls/individual-control-info)
- [Resource-Definition Statements](https://learn.microsoft.com/en-us/windows/win32/menurc/resource-definition-statements)
- [About Custom Draw](https://learn.microsoft.com/en-us/windows/win32/controls/about-custom-draw)
- [Control Parts and States](https://learn.microsoft.com/en-us/windows/win32/controls/parts-and-states)
- [Visuals, Layout](https://learn.microsoft.com/en-us/windows/win32/uxguide/vis-layout)
- [The Old New Thing](https://devblogs.microsoft.com/oldnewthing/tag/what-a-drag)

### Various

- [Windows Icons](https://diymediahome.org/windows-icons-reference-list-with-details-locations-images/)
- [Using Explorer's fancy drag/drop effects in your own programs](https://devblogs.microsoft.com/oldnewthing/20210512-00/?p=105208), Raymond Chen, The Old New Thing, 2021-05-12
- [Drag/drop effects: The little drop information box](https://devblogs.microsoft.com/oldnewthing/20210513-00/?p=105212), Raymond Chen, The Old New Thing, 2021-05-13

---

## History

The history of foo_uie_playlist_tree development is available in a separate [document](History.md).

---

## Acknowledgements and Credits

- Peter Pawlowski for the [foobar2000](https://www.foobar2000.org/) audio player. ![foobar2000](https://www.foobar2000.org/button-small.png)
- [Niels Lohmann](https://github.com/nlohmann) for [JSON for Modern C++](https://github.com/nlohmann/json).

---

## Support

For further assistance:

🌐 Home page: [https://github.com/stuerp/foo_uie_playlist_tree](https://github.com/stuerp/foo_uie_playlist_tree)<br>
🌐 Repository: [https://github.com/stuerp/foo_uie_playlist_tree.git](https://github.com/stuerp/foo_uie_playlist_tree.git)<br>
🌐 Issue tracker: [https://github.com/stuerp/foo_uie_playlist_tree/issues](https://github.com/stuerp/foo_uie_playlist_tree/issues)<br>
🌐 Support: [Hydrogen Audio foobar2000 forum](https://hydrogenaud.io/index.php/topic,129734.0.html)<br>
