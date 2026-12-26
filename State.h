
/** $VER: State.h (2026.12.26) P. Stuer **/

#pragma once

#pragma warning(push)
#pragma warning(disable: 4868) // compiler may not enforce left-to-right evaluation order in braced initializer list

#include <nlohmann/json.hpp>

using json = nlohmann::ordered_json;

#pragma warning(pop)

enum ItemImage : int
{
    Folder              = 0,
    Playlist            = 1,
    PlaylistPlaying     = 2,
    PlaylistLocked      = 3,
    FolderLocked        = 4,
    AutoPlaylist        = 5,
    AutoPlaylistPlaying = 6,
    FolderFrozen        = 7,

    Count,
};

struct image_t
{
    std::string _FilePath;
    uint32_t _IconIndex;
};

/// <summary>
/// Represents the state of the component.
/// </summary>
class state_t
{
public:
    state_t() noexcept;

    state_t(const state_t &) = delete;
    state_t(state_t &&) = delete;

    state_t & operator=(const state_t &);
    state_t & operator=(state_t &&) = delete;

    ~state_t() = default;

    void Reset();

    void FromJSON(const char * data, size_t size);
    json ToJSON() const;

public:
    std::string _TextFormat;
    std::string _ToolTipFormat;
    uint32_t _ImageSize;
    bool _UseQuickSearch;
    bool _UseHorizontalScrollbar;
    bool _ExpandDropTarget;
    bool _ActivateDropTarget;
    bool _DrawNodeImages;

    std::vector<image_t> _Images;

    static const uint32_t CurrentSchemaVersion = 1; // v0.1.0.0

    /* Not serialized */
    json _Object;
};

extern state_t _State;
