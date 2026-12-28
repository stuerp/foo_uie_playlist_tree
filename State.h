
/** $VER: State.h (2026.12.28) P. Stuer **/

#pragma once

#include <cstdint>
#include <string>
#include <map>
#include <vector>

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
    std::string _Name;
    std::string _FilePath;
    uint32_t _IconIndex;
};

/// <summary>
/// Represents the state of the component.
/// </summary>
class state_t
{
public:
    state_t();

    state_t(const state_t &) = delete;
    state_t(state_t &&) = delete;

    state_t & operator=(const state_t &);
    state_t & operator=(state_t &&) = delete;

    ~state_t() = default;

    void Reset();

    void Deserialize(const char * data, size_t size);
    json Serialize() const;

    uint32_t GetImageSize(uint32_t DPI) const noexcept;

private:
    /// <summary>
    /// Helper that avoids copying nested JSON values.
    /// </summary>
    static const json & GetArray(const json & object, const char * key)
    {
        static const json Empty = json::array();

        auto Iter = object.find(key);

        return (Iter != object.end() && Iter->is_array()) ? *Iter : Empty;
    }

public:
    std::string _TextFormat;
    std::string _ToolTipFormat;
    bool _UseQuickSearch;
    bool _UseHorizontalScrollbar;
    bool _ExpandDropTarget;
    bool _ActivateDropTarget;
    bool _DrawNodeImages;

    std::vector<image_t> _Images;

    inline static constexpr uint32_t CurrentSchemaVersion = 2; // v1.7.0.0

    inline static constexpr uint32_t MinImageSize =  16;
    inline static constexpr uint32_t MaxImageSize = 256;

    /* Not serialized */
    uint32_t _ImageSize;    // The image size for the current DPI setting.
    json _Object;

private:
    std::map<uint32_t, uint32_t> _ImageSizeMap;
};

extern state_t _State;
