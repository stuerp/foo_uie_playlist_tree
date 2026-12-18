
/** $VER: ContextMenu.cpp (2026.12.06) P. Stuer **/

#include "pch.h"

#include "PlaylistUIElement.h"
#include "Tracker.h"

static constexpr GUID ContextMenuGroupGUID = { 0x7cb1b579, 0x7d27, 0x46fe,{ 0xa2, 0xed, 0x87, 0x82, 0xf4, 0x4b, 0xcb, 0x11 } };
static constexpr GUID CommandGUID = { 0xbebc4624, 0xef74, 0x43b5,{ 0xa0, 0xbb, 0x84, 0xe7, 0xc3, 0xb7, 0x35, 0x70 } };

static contextmenu_group_factory ContextMenuGroup(ContextMenuGroupGUID, contextmenu_groups::root, 0);

extern tracker_t<playlist_uielement_t> _UIElementTracker;

class playlist_lookup_context_menu_t : public contextmenu_item_simple
{
public:
    unsigned get_num_items() override
    {
        return 1;
    }

    GUID get_item_guid(unsigned index) override
    {
        return index == 0 ? CommandGUID : pfc::guid_null;
    }

    void get_item_name(unsigned index, pfc::string_base & out) override
    {
        if (index == 0)
            out = "Show playlist";
    }

    bool get_item_description(unsigned index, pfc::string_base & out) override
    {
        if (index != 0)
            return false;

        out = "Finds the current playlist in Playlist Tree, expands its parent folders and selects it.";

        return true;
    }

    t_enabled_state get_enabled_state(unsigned index) override
    {
        return index == 0 ? DEFAULT_ON : FORCE_OFF;
    }

    bool get_display_data(unsigned index, metadb_handle_list_cref data, pfc::string_base & out, unsigned & flags, const GUID & caller) override
    {
        if (index != 0 || caller != contextmenu_item::caller_playlist || data.get_count() != 1)
            return false;

        out   = "Show playlist";
        flags = 0;

        auto pm = playlist_manager::get();

        if (pm->get_active_playlist() == pfc_infinite)
            flags |= contextmenu_item_node::FLAG_DISABLED;

        return true;
    }

    void context_command(unsigned index, metadb_handle_list_cref data, const GUID & caller) override 
    {
        if (index != 0 || caller != contextmenu_item::caller_playlist || data.get_count() != 1)
            return;

        const size_t PlaylistIndex = playlist_manager::get()->get_active_playlist();

        if (PlaylistIndex == pfc_infinite)
            return;

        // Context-menu commands can be invoked from hosts other than the playlist view.
        // Dispatch asynchronously so selection happens after the native popup menu closes.
        fb2k::inMainThread([PlaylistIndex]
        {
            auto UIElement = _UIElementTracker.GetCurrent();

            UIElement->SelectPlaylist(PlaylistIndex);

            return true;
        });
    }
};

FB2K_SERVICE_FACTORY(playlist_lookup_context_menu_t);
