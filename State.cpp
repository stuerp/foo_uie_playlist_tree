
/** $VER: State.cpp (2026.12.28) P. Stuer **/

#include "pch.h"

#include "State.h"

#pragma hdrstop

/// <summary>
/// Initializes a new instance.
/// </summary>
state_t::state_t()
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

    {
        _Images.clear();

        // Important: Don't change the order of these images.
        _Images.push_back({ "Folder",              "imageres.dll",   4 }); // Folder
        _Images.push_back({ "Playlist",            "imageres.dll", 126 }); // Playlist
        _Images.push_back({ "PlaylistPlaying",     "imageres.dll", 125 }); // Playlist (Playing)
        _Images.push_back({ "PlaylistLocked",      "shell32.dll",   47 }); // Playlist (Locked)
        _Images.push_back({ "FolderLocked",        "imageres.dll",   8 }); // Folder (Locked)
        _Images.push_back({ "AutoPlaylist",        "imageres.dll", 126 }); // AutoPlaylist
        _Images.push_back({ "AutoPlaylistPlaying", "imageres.dll", 125 }); // AutoPlaylist (Playing)
        _Images.push_back({ "FolderFrozen",        "imageres.dll",   8 }); // Folder (Frozen)

        assert(_Images.size() == ItemImage::Count);
    }

    {
        UINT DPI = msc::GetMonitorDPI(::GetDesktopWindow());

        const int SmallIconSize = ::GetSystemMetrics(SM_CXSMICON);

        _ImageSizeMap.clear();
        _ImageSizeMap.emplace((uint32_t) DPI, (uint32_t) SmallIconSize);
    }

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
    _ImageSizeMap           = other._ImageSizeMap;
    _Object                 = other._Object;

    return *this;
}

/// <summary>
/// Deserializes this instance from a JSON character array.
/// </summary>
void state_t::Deserialize(const char * data, size_t size)
{
    if ((data == nullptr) || (size == 0))
        return;

    const json Object = json::parse(data, data + size, nullptr, true);

    const uint32_t SchemaVersion = Object.value("schemaVersion", 0u);

    if ((SchemaVersion == 0) || (SchemaVersion > CurrentSchemaVersion))
        throw std::runtime_error("Unsupported configuration schema");

    state_t NewState;

    NewState._TextFormat    = Object.value("nameFormat", NewState._TextFormat);
    NewState._ToolTipFormat = Object.value("toolTip",    NewState._ToolTipFormat);

    {
        const auto & QuickSearch = Object.value("quickSearch", json::object());

        NewState._UseQuickSearch = QuickSearch.value("visible", NewState._UseQuickSearch);
    }

    {
        const auto & HorizontalScrollbar = Object.value("horizontalScrollbar", json::object());

        NewState._UseHorizontalScrollbar = HorizontalScrollbar.value("visible", NewState._UseHorizontalScrollbar);
    }

    NewState._ExpandDropTarget   = Object.value("expandDropTarget", NewState._ExpandDropTarget);
    NewState._ActivateDropTarget = Object.value("activateDropTarget", NewState._ActivateDropTarget);
    NewState._DrawNodeImages     = Object.value("drawNodeImages", NewState._DrawNodeImages);

    const auto & Images = GetArray(Object, "images");
    {
        size_t Index = 0;

        for (const auto & Image : Images)
        {
            if (Index == ItemImage::Count)
                break;

            auto & Target = NewState._Images[Index++];

            // Note: Don't replace the image name.
            Target._FilePath  = Image.at("filePath").get<std::string>();
            Target._IconIndex = Image.at("iconIndex").get<uint32_t>();
        }
    }

    if (SchemaVersion == 1)
    {
        // Migrate the old settings.
        const auto Size = std::clamp(Object.value("imageSize", NewState._ImageSize), MinImageSize, MaxImageSize);

        NewState._ImageSizeMap.insert_or_assign(USER_DEFAULT_SCREEN_DPI, Size);
    }
    else
    {
        const auto & ImageSizes = GetArray(Object, "imageSizes");
        {
            for (const auto & ImageSize : ImageSizes)
            {
                const auto DPI  = ImageSize.at("dpi") .get<uint32_t>();
                const auto Size = ImageSize.at("size").get<uint32_t>();

                if (DPI == 0 || !msc::InRange(Size, MinImageSize, MaxImageSize))
                    continue;

                NewState._ImageSizeMap.insert_or_assign(DPI, Size);
            }
        }
    }

    // Retain the JSON object. We'll deserialize the treeview nodes separately.
    NewState._Object = Object;

    *this = NewState;
}

/// <summary>
/// Serializes this instance to a JSON object.
/// </summary>
json state_t::Serialize() const
{
    json Object =
    {
        { "schemaVersion", CurrentSchemaVersion },

        { "nameFormat", _TextFormat },
        { "toolTip", _ToolTipFormat },

        { "quickSearch", { { "visible", _UseQuickSearch } } },
        { "horizontalScrollbar", { { "visible", _UseHorizontalScrollbar } } },

        { "expandDropTarget", _ExpandDropTarget },
        { "activateDropTarget", _ActivateDropTarget },

        { "drawNodeImages", _DrawNodeImages},
    };

    {
        json::array_t Images;

        Images.reserve(_Images.size());

        for (const auto & Image : _Images)
        {
            Images.push_back
            ({
                { "name",      Image._Name },
                { "filePath",  Image._FilePath },
                { "iconIndex", Image._IconIndex }
            });
        };

        Object["images"] = std::move(Images);
    }

    {
        json::array_t ImageSizes;

        ImageSizes.reserve(_ImageSizeMap.size());

        for (const auto & [DPI, Size] : _ImageSizeMap)
        {
            ImageSizes.push_back
            ({
                { "dpi",  DPI },
                { "size", Size },
            });
        }

        Object["imageSizes"] = std::move(ImageSizes);
    }

    return Object;
}

/// <summary>
/// Gets the image size for the specified DPI value.
/// </summary>
uint32_t state_t::GetImageSize(uint32_t dpi) const noexcept
{
    if (const auto It = _ImageSizeMap.find(dpi); It != _ImageSizeMap.end())
        return It->second;

    return (uint32_t) ::GetSystemMetrics(SM_CXSMICON);
}
