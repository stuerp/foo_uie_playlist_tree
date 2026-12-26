
/** $VER: State.cpp (2026.12.26) P. Stuer **/

#include "pch.h"

#include "State.h"

#pragma hdrstop

/// <summary>
/// Initializes a new instance.
/// </summary>
state_t::state_t() noexcept
{
    Reset();
}

/// <summary>
/// Resets this instance.
/// </summary>
void state_t::Reset()
{
    _TextFormat             = "%node_name%$if(%node_is_folder%,,' ('%node_item_count_locale%')')";
    _ToolTipFormat          = "$if(%node_is_folder%,,$if(%playlist_size_natural%,%playlist_size_natural%$crlf()$if2(%playlist_duration_natural%,', N/A'),'N/A'))";
    _ImageSize              = (uint32_t) ::GetSystemMetrics(SM_CXSMICON);
    _UseQuickSearch         = true;
    _UseHorizontalScrollbar = true;
    _ExpandDropTarget       = true;
    _ActivateDropTarget     = true;
    _DrawNodeImages         = true;

    _Images.clear();

    // Important: Don't change the order of these images.
    _Images.push_back({ "imageres.dll",   4 }); // Folder
    _Images.push_back({ "imageres.dll", 126 }); // Playlist
    _Images.push_back({ "imageres.dll", 125 }); // Playlist (Playing)
    _Images.push_back({ "shell32.dll",   47 }); // Playlist (Locked)
    _Images.push_back({ "imageres.dll",   8 }); // Folder (Locked)
    _Images.push_back({ "imageres.dll", 126 }); // AutoPlaylist
    _Images.push_back({ "imageres.dll", 125 }); // AutoPlaylist (Playing)
    _Images.push_back({ "imageres.dll",   8 }); // Folder (Frozen)

    _Object.clear();
}

/// <summary>
/// Implements the = operator.
/// </summary>
state_t & state_t::operator=(const state_t & other)
{
    if (this == &other)
        return *this;

    _TextFormat             = other._TextFormat;
    _ToolTipFormat          = other._ToolTipFormat;
    _ImageSize              = other._ImageSize;
    _UseQuickSearch         = other._UseQuickSearch;
    _UseHorizontalScrollbar = other._UseHorizontalScrollbar;
    _ExpandDropTarget       = other._ExpandDropTarget;
    _ActivateDropTarget     = other._ActivateDropTarget;
    _DrawNodeImages         = other._DrawNodeImages;

    _Images                 = other._Images;
    _Object                 = other._Object;

    return *this;
}

/// <summary>
/// Deserializes this instance from a JSON character array.
/// </summary>
void state_t::FromJSON(const char * data, size_t size)
{
    if ((data == nullptr) || (size == 0))
        return;

    const json Object = json::parse(data, data + size, nullptr, true);

    const uint32_t SchemaVersion = Object.value("schemaVersion", 0u);

    if (SchemaVersion == 0)
        return;

    _TextFormat    = Object.value("nameFormat", _TextFormat).c_str();
    _ToolTipFormat = Object.value("toolTip",    _ToolTipFormat).c_str();

    _ImageSize     = std::clamp(Object.value("imageSize", _ImageSize), (uint32_t) 16, (uint32_t) 256);

    const auto & QuickSearch = Object.value("quickSearch", json::object());

    _UseQuickSearch = QuickSearch.value("visible", _UseQuickSearch);

    const auto & HorizontalScrollbar = Object.value("horizontalScrollbar", json::object());

    _UseHorizontalScrollbar = HorizontalScrollbar.value("visible", _UseHorizontalScrollbar);

    _ExpandDropTarget   = Object.value("expandDropTarget", _ExpandDropTarget);
    _ActivateDropTarget = Object.value("activateDropTarget", _ActivateDropTarget);
    _DrawNodeImages     = Object.value("drawNodeImages", _DrawNodeImages);

    size_t Index = 0;

    for (const auto & Image : Object["images"])
    {
        if (Index < _Images.size())
        {
            _Images[Index] =
            {
                Image["filePath"],
                Image["iconIndex"]
            };
        }
        else
        {
            _Images.push_back
            ({
                Image["filePath"],
                Image["iconIndex"]
            });
        }

        ++Index;
    }

    // Retain the JSON object. We'll deserialize the treeview nodes separately.
    _Object = Object;
}

/// <summary>
/// Serializes this instance to a JSON object.
/// </summary>
json state_t::ToJSON() const
{
    json Object =
    {
        { "schemaVersion", CurrentSchemaVersion },

        { "nameFormat", _TextFormat },
        { "toolTip", _ToolTipFormat },
        { "imageSize", _ImageSize },

        { "quickSearch", { { "visible", _UseQuickSearch } } },
        { "horizontalScrollbar", { { "visible", _UseHorizontalScrollbar } } },

        { "expandDropTarget", _ExpandDropTarget },
        { "activateDropTarget", _ActivateDropTarget },

        { "drawNodeImages", _DrawNodeImages},
    };

    constexpr const char * const ImageNames[] =
    {
        "Folder",               // 0
        "Playlist",             // 1
        "PlaylistPlaying",      // 2
        "PlaylistLocked",       // 3
        "FolderLocked",         // 4
        "AutoPlaylist",         // 5
        "AutoPlaylistPlaying",  // 6
        "FolderFrozen",         // 7
    };

    static_assert(_countof(ImageNames) == ItemImage::Count, "Insufficient image names");

    json::array_t Images;

    size_t i = 0;

    for (auto & Image : _Images)
    {
        Images.push_back(json::object_t
        ({
            { "name",      ImageNames[i] },
            { "filePath",  Image._FilePath },
            { "iconIndex", Image._IconIndex }
        }));

        ++i;
    };

    Object["images"] = Images;

    return Object;
}
