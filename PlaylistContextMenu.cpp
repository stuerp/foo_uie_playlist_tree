
/** $VER: PlaylistContextMenu.cpp (2026.12.22) P. Stuer **/

#include "pch.h"

#include "PlaylistUIElement.h"

#include <memory>
#include <vector>

#pragma hdrstop

namespace
{
    static constexpr GUID MenuItemGUID = { 0x7e09fb31, 0xa9c2, 0x4bda, { 0x8c, 0x54, 0x7a, 0x32, 0x0b, 0x89, 0x16, 0x42 } };

    struct playlist_entry_t
    {
        GUID Id;
        std::string Name;
        size_t TrackIndex;
    };

    /// <summary>
    /// Finds the playlists containing the specified track.
    /// </summary>
    static std::vector<playlist_entry_t> GetPlaylists(metadb_handle_list_cref tracks)
    {
        std::vector<playlist_entry_t> Playlists;

        if ((tracks.get_count() != 1) || (_UIElementTracker.GetCurrent() == nullptr))
            return Playlists;

        static_api_ptr_t<playlist_manager_v5> PlaylistManager;

        const auto Track = tracks[0];

        const size_t PlaylistCount = PlaylistManager->get_playlist_count();

        for (size_t Index = 0; Index < PlaylistCount; ++Index)
        {
            metadb_handle_list Items;

            PlaylistManager->playlist_get_all_items(Index, Items);

            size_t TrackIndex = SIZE_MAX;

            for (size_t i = 0; i < Items.get_count(); ++i)
            {
                if (Items[i] == Track)
                {
                    TrackIndex = i;

                    break;
                }
            }

            if (TrackIndex == SIZE_MAX)
                continue;

            pfc::string Name;

            if (!PlaylistManager->playlist_get_name(Index, Name))
                continue;

            Playlists.push_back({ PlaylistManager->playlist_get_guid(Index), Name.c_str(), TrackIndex });
        }

        return Playlists;
    }

    /// <summary>
    /// Selects the specified playlist in the tree view.
    /// </summary>
    static void SelectTrackInPlaylist(const GUID & id, size_t trackIndex)
    {
        auto UIElement = _UIElementTracker.GetCurrent();

        if (UIElement != nullptr)
            UIElement->SelectTrackInPlaylist(id, trackIndex);
    }

    /// <summary>
    /// Implements a playlist menu item.
    /// </summary>
    class playlist_menu_item_t : public contextmenu_item_node_leaf
    {
    public:
        playlist_menu_item_t(const GUID & id, const std::string & name, size_t trackIndex) : _Id(id), _Name(name), _TrackIndex(trackIndex) { }

        virtual ~playlist_menu_item_t() = default;

        /// <summary>
        /// Gets information on how to display the context menu.
        /// </summary>
        bool get_display_data(pfc::string_base & text, unsigned & flags, metadb_handle_list_cref tracks, const GUID & caller) override
        {
            text  = _Name.c_str();
            flags = 0;

            return true;
        }

        /// <summary>
        /// Gets a description of this menu item.
        /// </summary>
        bool get_description(pfc::string_base & text) override
        {
            text = "Select this playlist in the playlist tree.";

            return true;
        }

        /// <summary>
        /// Gets the id of this menu item.
        /// </summary>
        GUID get_guid() override
        {
            return _Id;
        }

        /// <summary>
        /// Executes the command of this menu item.
        /// </summary>
        void execute(metadb_handle_list_cref tracks, const GUID & caller) override
        {
            SelectTrackInPlaylist(_Id, _TrackIndex);
        }

        /// <summary>
        /// Returns true if the context menu can be mapped to a shortcut.
        /// </summary>
        bool is_mappable_shortcut() override
        {
            return false;
        }

    private:
        GUID _Id;
        std::string _Name;
        size_t _TrackIndex;
    };

    /// <summary>
    /// Implements a disabled placeholder menu item.
    /// </summary>
    class playlist_menu_empty_t : public contextmenu_item_node_leaf
    {
    public:
        virtual ~playlist_menu_empty_t() = default;

        /// <summary>
        /// Gets information on how to display the context menu.
        /// </summary>
        bool get_display_data(pfc::string_base & text, unsigned & flags, metadb_handle_list_cref tracks, const GUID & caller) override
        {
            text  = "(None)";
            flags = FLAG_DISABLED_GRAYED;

            return true;
        }

        /// <summary>
        /// Gets a description of this menu item.
        /// </summary>
        bool get_description(pfc::string_base & text) override
        {
            return false;
        }

        /// <summary>
        /// Gets the id of this menu item.
        /// </summary>
        GUID get_guid() override
        {
            return pfc::guid_null;
        }

        /// <summary>
        /// Executes the command of this menu item.
        /// </summary>
        void execute(metadb_handle_list_cref tracks, const GUID & caller) override
        {
        }

        /// <summary>
        /// Returns true if the context menu can be mapped to a shortcut.
        /// </summary>
        bool is_mappable_shortcut() override
        {
            return false;
        }
    };

    /// <summary>
    /// Implements the Playlists submenu.
    /// </summary>
    class playlist_menu_t : public contextmenu_item_node_root_popup
    {
    public:
        playlist_menu_t(const std::vector<playlist_entry_t> & playlists)
        {
            for (const auto & Playlist : playlists)
                _Items.push_back(std::make_unique<playlist_menu_item_t>(Playlist.Id, Playlist.Name, Playlist.TrackIndex));

            if (_Items.empty())
                _EmptyItem = std::make_unique<playlist_menu_empty_t>();
        }

        playlist_menu_t(const playlist_menu_t &) = delete;
        playlist_menu_t(playlist_menu_t &&) = delete;

        playlist_menu_t & operator=(const playlist_menu_t &) = delete;
        playlist_menu_t & operator=(playlist_menu_t &&) = delete;

        virtual ~playlist_menu_t() = default;

        /// <summary>
        /// Gets information on how to display the context menu.
        /// </summary>
        bool get_display_data(pfc::string_base & text, unsigned & flags, metadb_handle_list_cref tracks, const GUID & caller) override
        {
            text  = "Playlists";
            flags = _Items.empty() ? FLAG_DISABLED_GRAYED : 0;

            return true;
        }

        /// <summary>
        /// Gets the number of menu items of this context menu.
        /// </summary>
        t_size get_children_count() override
        {
            return _EmptyItem ? 1 : _Items.size();
        }

        /// <summary>
        /// Gets the specified context menu item.
        /// </summary>
        contextmenu_item_node * get_child(t_size index) override
        {
            if (_EmptyItem)
                return (index == 0) ? _EmptyItem.get() : nullptr;

            return (index < _Items.size()) ? _Items[index].get() : nullptr;
        }

        /// <summary>
        /// Gets the id of this context menu.
        /// </summary>
        GUID get_guid() override
        {
            return pfc::guid_null;
        }

        /// <summary>
        /// Returns true if the context menu can be mapped to a shortcut.
        /// </summary>
        bool is_mappable_shortcut() override
        {
            return false;
        }

    private:
        std::vector<std::unique_ptr<playlist_menu_item_t>> _Items;
        std::unique_ptr<playlist_menu_empty_t> _EmptyItem;
    };

    /// <summary>
    /// Adds the "Playlists" submenu to the track context menu.
    /// </summary>
    class playlist_context_menu_t : public contextmenu_item_v2
    {
    public:
        playlist_context_menu_t() = default;

        playlist_context_menu_t(const playlist_context_menu_t &) = delete;
        playlist_context_menu_t(playlist_context_menu_t &&) = delete;

        playlist_context_menu_t & operator=(const playlist_context_menu_t &) = delete;
        playlist_context_menu_t & operator=(playlist_context_menu_t &&) = delete;

        virtual ~playlist_context_menu_t() = default;

        /// <summary>
        /// Gets the number of menu items provided by this context menu.
        /// </summary>
        unsigned get_num_items() override
        {
            return 1;
        }

        /// <summary>
        /// Gets the GUID of this context menu.
        /// </summary>
        GUID get_item_guid(unsigned index) override
        {
            return MenuItemGUID;
        }

        /// <summary>
        /// Gets the display name of this context menu.
        /// </summary>
        void get_item_name(unsigned index, pfc::string_base & name) override
        {
            name = "Playlists";
        }

        /// <summary>
        /// Gets the description of this context menu.
        /// </summary>
        bool get_item_description(unsigned index, pfc::string_base & description) override
        {
            description = "Show the playlists containing this track.";

            return true;
        }

        /// <summary>
        /// Gets the Enabled state of this context menu.
        /// </summary>
        t_enabled_state get_enabled_state(unsigned index) override
        {
            return DEFAULT_ON; // Always visible
        }

        /// <summary>
        /// Gets the id of the parent of this context menu.
        /// </summary>
        GUID get_parent() override
        {
            return contextmenu_groups::root;
        }

        /// <summary>
        /// Instantiates the menu items of this context menu.
        /// </summary>
        contextmenu_item_node_root * instantiate_item(unsigned index, metadb_handle_list_cref tracks, const GUID & caller) override
        {
            return new playlist_menu_t(GetPlaylists(tracks));
        }

        /// <summary>
        /// Executes the command of the specified menu item.
        /// </summary>
        void item_execute_simple(unsigned index, const GUID & node, metadb_handle_list_cref tracks, const GUID & caller) override
        {
            // Resolve the playlist again to avoid navigating to a removed or changed playlist.
            const auto Playlists = GetPlaylists(tracks);

            for (const auto & Playlist : Playlists)
            {
                if (Playlist.Id == node)
                {
                    SelectTrackInPlaylist(Playlist.Id, Playlist.TrackIndex);

                    return;
                }
            }
        }
    };

    static contextmenu_item_factory_t<playlist_context_menu_t> _PlaylistContextMenuFactory;
}
