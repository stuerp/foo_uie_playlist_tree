
/** $VER: PlaylistsUIElement.cpp (2026.12.26) P. Stuer **/

#include "pch.h"

#include "PlaylistUIElement.h"

#include "ImageList.h"
#include "TitleFormat.h"
#include "Node.h"
#include "SharedState.h"
#include "State.h"
#include "Theme.h"
#include "Toggle.h"
#include "Log.h"

#include <unordered_map>

#pragma hdrstop

static int FindMenuItemPosition(HMENU hMenu, const std::wstring & menuName) noexcept;
static std::vector<std::wstring> GetFilePaths(IDataObject * dataObject);

#define NodesExtension "fplt"

/// <summary>
/// Initializes a new instance. Note to self: Don't put anything expensive here. Brain-dead CUI constructs and destructs UI elements at will.
/// </summary>
playlist_uielement_t::playlist_uielement_t() : multi_select_tree_view_t(IDC_TREEVIEW)
{
    HRESULT hr = ::OleInitialize(nullptr);

    if (SUCCEEDED(hr))
        _IsOLEInitialized = true;
    else
        Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to initialize OLE: 0x%08X.", hr);

    _PlaylistManager->register_callback(this, (t_uint32) playlist_callback::flag_all);
    _FolderManager->RegisterCallback(this);
}

/// <summary>
/// Deletes this instance. Note to self: Don't put anything expensive here. Brain-dead CUI constructs and destructs UI elements at will.
/// </summary>
playlist_uielement_t::~playlist_uielement_t()
{
    _FolderManager->UnregisterCallback(this);
    _PlaylistManager->unregister_callback(this);

    if (_IsOLEInitialized)
    {
        ::OleUninitialize();
        _IsOLEInitialized = false;
    }
}

class ParentWindowSubclass
{
public:
    explicit ParentWindowSubclass(HWND hwnd) : m_hwnd(hwnd)
    {
        SetWindowSubclass(m_hwnd, SubclassProc, reinterpret_cast<UINT_PTR>(this), reinterpret_cast<DWORD_PTR>(this));
    }

    ~ParentWindowSubclass()
    {
        if (m_hwnd && IsWindow(m_hwnd))
            RemoveWindowSubclass(m_hwnd, SubclassProc, reinterpret_cast<UINT_PTR>(this));
    }

    ParentWindowSubclass(const ParentWindowSubclass &) = delete;
    ParentWindowSubclass & operator=(const ParentWindowSubclass &) = delete;

private:
    static LRESULT CALLBACK SubclassProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR subclassId, DWORD_PTR refData)
    {
        auto * This = reinterpret_cast<ParentWindowSubclass*>(refData);

        switch (msg)
        {
            case WM_WINDOWPOSCHANGED:
            {
                const auto * pos = reinterpret_cast<const WINDOWPOS*>(lParam);

                This->OnWindowPosChanged(*pos);
                break;
            }

            case WM_DPICHANGED:
            {
                const UINT dpi = HIWORD(wParam);

                console::print("************** DPI changed ********************");
                break;
            }

            case WM_NCDESTROY:
                ::RemoveWindowSubclass(hwnd, SubclassProc, subclassId);

                This->m_hwnd = nullptr;
                break;
        }

        return ::DefSubclassProc(hwnd, msg, wParam, lParam);
    }

    void OnWindowPosChanged(const WINDOWPOS& pos)
    {
        console::print(std::format("{},{},{},{}", pos.x, pos.y, pos.cx, pos.cy).c_str());
    }

    HWND m_hwnd = nullptr;
};

/// <summary>
/// Creates the window.
/// </summary>
LRESULT playlist_uielement_t::OnCreate(CREATESTRUCTW * cs) noexcept
{
    HWND hParent = ::GetAncestor(m_hWnd, GA_ROOT);

    wchar_t className[256]{};
    ::GetWindowTextW(hParent, className, 256);

    OutputDebugStringW(className);

    static ParentWindowSubclass Subclass(hParent);

    // Create the tree view.
    {
        if (!_TreeView.Create(m_hWnd, IDC_TREEVIEW))
            return -1;

        _TreeViewSubclass.Attach(_TreeView.Get());

        {
            HRESULT hr = InitImageList();

            if (FAILED(hr))
                Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to initialize image list: 0x%08X.", hr);
        }

        _TreeView.SetHorizontalScrollbar(_State._UseHorizontalScrollbar);
        _TreeView.SetExpandDropTarget(_State._ExpandDropTarget);
    }

    // Create the edit box.
    {
        constexpr DWORD Styles   = WS_CHILD | WS_CLIPCHILDREN | WS_TABSTOP | ES_LEFT | ES_AUTOHSCROLL;
        constexpr DWORD ExStyles = WS_EX_NOPARENTNOTIFY | WS_EX_CLIENTEDGE;

        if (!_EditBox.Create(m_hWnd, NULL, nullptr, Styles, ExStyles, IDC_EDITBOX, nullptr))
            return -1;

        {
            HRESULT hr = AttachAutoComplete(_EditBox);

            if (FAILED(hr))
                Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to attach auto complete to edit box: 0x%08X.", hr);
        }

        _EditBox.ShowWindow(_State._UseQuickSearch ? SW_SHOW : SW_HIDE);
    }

    // Create the drop target.
    {
        _DropTarget = new drop_target_t(_TreeView.Get(), this);

        HRESULT hr = ::RegisterDragDrop(m_hWnd, _DropTarget);

        if (FAILED(hr))
            Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to register drop target: 0x%08X.", hr);
    }

    // Deserialize the treeview.
    {
    //  _State._Object.clear(); // Uncomment to reset the treeview configuration.

        DeserializeNodes(_State._Object);

        ResetAutoComplete();
    }

    // Select the active playlist.
    {
        const size_t Index = _PlaylistManager->get_active_playlist();

        if (Index != SIZE_MAX)
            SelectPlaylist(Index);
    }

    // Set the horizontal scroll position to 0 to start with. Items with long texts tend to force scrolling.
    SCROLLINFO si =
    {
        .cbSize = sizeof(si),
        .fMask = SIF_POS,
    };

    ::SetScrollInfo(_TreeView.Get(), SB_HORZ, &si, TRUE);

    GetColors();
    GetFonts();

    OnColorsChanged();
    OnFontsChanged();

    _DarkMode.AddControls(m_hWnd);

    _UIElementTracker.Add(this);

    return 0;
}

/// <summary>
/// Destroys the window.
/// </summary>
void playlist_uielement_t::OnDestroy() noexcept
{
    // Destroy the drop target.
    {
        if (m_hWnd != NULL)
        {
            HRESULT hr = ::RevokeDragDrop(m_hWnd);

            if (FAILED(hr))
                Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to revoke drop target: 0x%08X.", hr);
        }

        if (_DropTarget != nullptr)
        {
            delete _DropTarget;

            _DropTarget = nullptr;
        }
    }

    // Destroy the edit box.
    if (_EditBox.IsWindow())
    {
        // Important: Destroy the edit box first because there's no way to remove auto-complete from it.
        _EditBox.DestroyWindow();

        _ACDropDown.Release();

        // Destroy the string enumerator.
        _StringEnumerator.reset();
    }

    // Destroy the tree view.
    if (_TreeView.Get() != NULL)
    {
        auto Scope = toggle_t(_IgnoreNotifications, true);

        _ImageList.Reset();

        _TreeViewSubclass.Detach(_TreeView.Get());

        _TreeView.Destroy();
    }

    _UIElementTracker.Remove(this);
}

/// <summary>
/// Handles the WM_SIZE message.
/// </summary>
void playlist_uielement_t::OnSize(UINT type, CSize size) noexcept
{
    LONG Height = 0;

    if (_State._UseQuickSearch)
    {
        constexpr LONG Gap = 4;

        Height = CalculateEditHeight(_EditBox, _Theme.GetPlaylistFont());

        _EditBox.MoveWindow(4, size.cy - Height - Gap, size.cx - (Gap * 2), Height, TRUE);

        Height += (Gap * 2);
    }

    ::MoveWindow(_TreeView.Get(), 0, 0, size.cx, size.cy - Height, TRUE);
}

/// <summary>
/// Handles the WM_PAINT message.
/// </summary>
void playlist_uielement_t::OnPaint(CDCHandle) noexcept
{
//  Log.AtDebug().Write(STR_COMPONENT_BASENAME "::" __FUNCTION__ );

    PAINTSTRUCT ps;

    const auto hDC = ::BeginPaint(m_hWnd, &ps);

    CBrush Brush;

    Brush.CreateSolidBrush(fb2k::isDarkMode() ? 0X202020 :  0xF0F0F0);

    ::FillRect(hDC, &ps.rcPaint, Brush);

    ::EndPaint(m_hWnd, &ps);

    _TreeView.Redraw();
}

/// <summary>
/// Handles the WM_SETFOCUS message.
/// </summary>
void playlist_uielement_t::OnSetFocus(CWindow wndOld) noexcept
{
    _TreeView.SetFocus(); // Forward the focus.
}

/// <summary>
/// Handles the WM_COMMAND message.
/// </summary>
void playlist_uielement_t::OnCommand(UINT notifyCode, int id, CWindow wnd) noexcept
{
    if (notifyCode != 0)
        return;

    switch (id)
    {
        // Handles the "New Folder" command.
        case IDM_NEW_FOLDER:
        {
            HRESULT hr = _FolderManager->CreateFolder();

            if (FAILED(hr))
                Log.AtError().Write(STR_COMPONENT_BASENAME " failed to create folder: 0x%08X.", hr);

            return;
        }

        // Handles the "New Playlist" command.
        case IDM_NEW_PLAYLIST:
        {
            const size_t NewIndex = _PlaylistManager->create_playlist_autoname();

            if (NewIndex == SIZE_MAX)
                Log.AtError().Write(STR_COMPONENT_BASENAME " failed to create playlist.");

            return;
        }

        // Handles the "Rename" command.
        case IDM_RENAME:
        {
            _TreeView.EditItem(_hHighlightedtem);

            return;
        }

        // Handles the "Remove" command.
        case IDM_REMOVE:
        {
            {
                auto Scope = toggle_t(_IsUser, true);

                _TreeView.RemoveItem(_hHighlightedtem);
            }

            ResetAutoComplete();

            return;
        }

        case IDM_FROZEN:
        {
            const auto Node = (node_t *) _TreeView.GetItemData(_hHighlightedtem);

            if ((Node == nullptr) || !Node->IsFolder)
                return;

            Node->IsFrozen = !Node->IsFrozen;

            return;
        }

        // Handles the lock commands.
        case IDM_LOCK_ADD_ITEMS:
        {
            ModifyFilterMask(playlist_lock::filter_add);

            return;
        }

        case IDM_LOCK_REMOVE_ITEMS:
        {
            ModifyFilterMask(playlist_lock::filter_remove);

            return;
        }

        case IDM_LOCK_REORDER_ITEMS:
        {
            ModifyFilterMask(playlist_lock::filter_reorder);

            return;
        }

        case IDM_LOCK_REPLACE_ITEMS:
        {
            ModifyFilterMask(playlist_lock::filter_replace);

            return;
        }

        case IDM_LOCK_RENAME:
        {
            ModifyFilterMask(playlist_lock::filter_rename);

            return;
        }

        case IDM_LOCK_REMOVE:
        {
            ModifyFilterMask(playlist_lock::filter_remove_playlist);

            _TreeView.RefreshAllItems(); // Force the item images to be re-assessed.

            return;
        }

        case IDM_LOCK_DEFAULT_ACTION:
        {
            ModifyFilterMask(playlist_lock::filter_default_action);

            return;
        }

        case IDM_LOCK_ALL:
        {
            ModifyFilterMask(~0u);

            _TreeView.RefreshAllItems(); // Force the item images to be re-assessed.

            return;
        }

        case IDM_LOCK_NONE:
        {
            ModifyFilterMask(0);

            _TreeView.RefreshAllItems(); // Force the item images to be re-assessed.

            return;
        }

        // Handles the "Sort" command.
        case IDM_SORT:
        {
            if (!_TreeView.Sort(_hHighlightedtem))
                Log.AtError().Write(STR_COMPONENT_BASENAME " failed to sort.");

            return;
        }

        // Handles the "Preferences" command.
        case IDM_PREFERENCES:
        {
            shared_state_t::Instance().Put(&_State);

            try
            {
                static_api_ptr_t<ui_control>()->show_preferences(GUID_PREFERENCES);
            }
            catch (...)
            {
                shared_state_t::Instance().Clear();
            }

            return;
        }

        // Handles the "Save all playlists..." command.
        case IDM_SAVE_ALL:
        {
            if (!standard_commands::main_save_all_playlists())
                Log.AtError().Write(STR_COMPONENT_BASENAME " failed to save all playlists.");

            return;
        }

        // Handles the "Save playlist..." command.
        case IDM_SAVE:
        {
            const auto Node = (node_t *) _TreeView.GetItemData(_hHighlightedtem);

            if (Node == nullptr)
                return;

            const auto Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

            if (Index == SIZE_MAX)
                return;

            pfc::string FileName;

            if (!_PlaylistManager->playlist_get_name(Index, FileName))
                return;

            pfc::list_t<metadb_handle_ptr> Items;

            _PlaylistManager->playlist_get_all_items(Index, Items);

            pfc::string_formatter Extensions;
            uint32_t DefaultExtension = 0;

            // Create a string containing all the supported external playlist formats for the Windows dialog.
            {
                service_enum_t<playlist_loader> LoaderEnumerator;
                service_ptr_t<playlist_loader> Loader;

                for (uint32_t i = 0; LoaderEnumerator.next(Loader); )
                {
                    if (!Loader->can_write())
                        continue;

                    const char * Extension = Loader->get_extension();

                    Extensions << Extension << " files|*." << Extension << "|";

                    if (::stricmp_utf8(Extension, "fpl") == 0)
                        DefaultExtension = i;

                    i++;
                }
            }

            if (::uGetOpenFileName(wnd, Extensions, DefaultExtension, "fpl", "Save playlist...", nullptr, FileName, TRUE))
            {
                try
                {
                    playlist_loader::g_save_playlist(FileName, Items, fb2k::noAbort);
                }
                catch (const pfc::exception & ex)
                {
                    popup_message::g_show(msc::FormatText("Failed to save playlist:\n%s", ex.what()).c_str(), STR_COMPONENT_NAME, popup_message::icon_error);
                }
            }

            return;
        }

        // Handles the "Load playlist..." command.
        case IDM_LOAD:
        {
            if (!standard_commands::main_load_playlist())
                Log.AtError().Write(STR_COMPONENT_BASENAME " failed to load playlist.");

            return;
        }

        // Handles the "Import..." command.
        case IDM_IMPORT:
        {
            Import(wnd);

            return;
        }

        // Handles the "Export..." command.
        case IDM_EXPORT:
        {
            Export(wnd);

            return;
        }

        // Handles the "Autoplaylist..." command.
        case IDM_AUTOPLAYLIST:
        {
            const auto Node = (node_t *) _TreeView.GetItemData(_hHighlightedtem);

            if (Node == nullptr)
                return;

            const auto Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

            if (Index == SIZE_MAX)
                return;

            const auto apm = autoplaylist_manager::get();

            if (apm->is_client_present(Index))
            {
                auto Client = apm->query_client(Index);

                if (Client.is_valid())
                    Client->show_ui(Index);
            }

            return;
        }

        // Handles the "Clear history" command.
        case IDM_CLEAR_HISTORY:
        {
            int Result = popup_message_v3::get()->messageBox(m_hWnd, "Delete removed playlists permanently?", STR_COMPONENT_NAME, MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);

            if (Result == IDYES)
                _PlaylistManager->recycler_purge(bit_array_true());

            return;
        }

        default:
        {
            if (id >= IDM_HISTORY)
            {
                const auto Index = (size_t) (id - IDM_HISTORY);

                _PlaylistManager->recycler_restore(Index);
            }
        }
    }
}

/// <summary>
/// Handles the WM_CTLCOLOREDIT message.
/// </summary>
HBRUSH playlist_uielement_t::OnCtlColorEdit(CDCHandle dc, CEdit) const noexcept
{
    // CCoreDarkModeHooks does not seem to handle this.
    dc.SetBkColor(_Theme.GetWindowColor());
    dc.SetTextColor(_Theme.GetWindowTextColor());
    dc.SelectFont(_Theme.GetPlaylistFont());

    return _Theme.GetWindowBrush();
}

/// <summary>
/// Handles the WM_CONTEXTMENU message.
/// </summary>
void playlist_uielement_t::OnContextMenu(CWindow wnd, CPoint point) noexcept
{
    // Mouse context menus are handled by OnRightClick().
    if ((point.x != -1) || (point.y != -1))
        return;

    // Position the menu at the selected item.
    const auto hSelectedItem = _TreeView.GetSelectedItem();

    if (hSelectedItem != NULL)
    {
        RECT rc;

        if (TreeView_GetItemRect(_TreeView.Get(), hSelectedItem, &rc, TRUE))
        {
            point.x = rc.left;
            point.y = (rc.top + rc.bottom) / 2;

            ::ClientToScreen(_TreeView.Get(), &point);
        }
    }

    // Fall back to the center of the tree view.
    if ((point.x == -1) && (point.y == -1))
    {
        RECT rc;

        ::GetWindowRect(_TreeView.Get(), &rc);

        point.x = (rc.left + rc.right) / 2;
        point.y = (rc.top + rc.bottom) / 2;
    }

    ShowContextMenu(point, hSelectedItem);
}

/// <summary>
/// Handles the EN_CHANGE notification from the search box.
/// </summary>
void playlist_uielement_t::OnEditChange(UINT notifyCode, int id, CWindow wnd)
{
    wchar_t Text[256] = { };

    (void) _EditBox.GetWindowTextW(Text, _countof(Text));

    (void) _TreeView.SelectNode(msc::WideToUTF8(Text));

    _StringEnumerator->FilterItems(Text);

    if (_ACDropDown)
        _ACDropDown->ResetEnumerator();

}

/// <summary>
/// Handles the WM_MOUSEMOVE message.
/// </summary>
void playlist_uielement_t::OnMouseMove(UINT flags, CPoint point) noexcept
{
    _TreeView.DragMove(point);
}

/// <summary>
/// Handles the WM_MOUSELEAVE message.
/// </summary>
void playlist_uielement_t::OnMouseLeave() noexcept
{
    _TreeView.RemoveInsertMarker();
}

/// <summary>
/// Handles the WM_LBUTTONUP message.
/// </summary>
void playlist_uielement_t::OnLButtonUp(UINT flags, CPoint point) noexcept
{
    _TreeView.EndDrag(false);
}

/// <summary>
/// Handles the WM_LBUTTONUP message.
/// </summary>
void playlist_uielement_t::OnCaptureChanged(CWindow wnd) noexcept
{
    _TreeView.EndDrag(true);
}

/// <summary>
/// Handles the NM_CUSTOMDRAW notification.
/// </summary>
LRESULT playlist_uielement_t::OnCustomDraw(NMHDR * nmhd) noexcept
{
    const auto tvcd = (NMTVCUSTOMDRAW *) nmhd;

    const auto hTreeView = tvcd->nmcd.hdr.hwndFrom;
    const auto hDC       = tvcd->nmcd.hdc;
    const RECT & rcItem  = tvcd->nmcd.rc;

    switch (tvcd->nmcd.dwDrawStage)
    {
        case CDDS_PREPAINT:
        {
            // Draw the control background ourselves because a light/dark switch is not handled by fb2k::CCoreDarkModeHooks.
            ::FillRect(hDC, &rcItem, _Theme.GetWindowBrush());

            return CDRF_NOTIFYITEMDRAW; // Request item-specific notifications.
        }

        case CDDS_ITEMPREPAINT:
        {
            if ((rcItem.right - rcItem.left) <= 0)
                return CDRF_DODEFAULT;

            const auto hItem = (HTREEITEM) tvcd->nmcd.dwItemSpec;

            uint32_t Count;

            HRESULT hr = _FolderManager->GetFolderCount(Count);

            const bool HasFolders = SUCCEEDED(hr) && (Count > 0);

            const auto IsHot     = ((tvcd->nmcd.uItemState & CDIS_HOT) != 0);
            const auto IsFocused = ((tvcd->nmcd.uItemState & CDIS_FOCUS) != 0);

            // Adjust for horizontal scrolling.
            SCROLLINFO si
            {
                .cbSize = sizeof(si),
                .fMask = SIF_POS
            };

            ::GetScrollInfo(hTreeView, SB_HORZ, &si);

            const auto ImageList = _State._DrawNodeImages ? (HIMAGELIST) _ImageList : NULL;
            const auto ImageSize = _State._DrawNodeImages ? _State._ImageSize : 0;

            _TreeView.DrawNode(hDC, hItem, tvcd->iLevel, si.nPos, rcItem, ImageList, ImageSize, HasFolders, IsHot, IsFocused, false);

            return CDRF_SKIPDEFAULT; // Skip all other stages because we've drawn the complete item.
        }

        default:
            return CDRF_DODEFAULT;
    }
}

/// <summary>
/// Handles the NM_RCLICK notification.
/// </summary>
LRESULT playlist_uielement_t::OnRightClick(NMHDR * nmhd) noexcept
{
    const DWORD Position = ::GetMessagePos();

    POINT pt = { GET_X_LPARAM(Position), GET_Y_LPARAM(Position) };

    ShowContextMenu(pt, _TreeView.GetHighlightedItem(pt));

    return TRUE;
}

/// <summary>
/// Handles the NM_MCLICK notification. This is a custom notification to support removing nodes using a click from the middle mousebutton.
/// </summary>
LRESULT playlist_uielement_t::OnMiddleClick(NMHDR * nmhd) noexcept
{
    const DWORD Position = ::GetMessagePos();

    const POINT pt = { GET_X_LPARAM(Position), GET_Y_LPARAM(Position) };

    _hHighlightedtem = _TreeView.GetHighlightedItem(pt);

    if (_hHighlightedtem == NULL)
        return FALSE; // Not handled.

    auto Node = (const node_t * const) _TreeView.GetItemData(_hHighlightedtem);

    // Check for a playlist lock.
    if (IsProhibited(Node, playlist_lock::filter_remove_playlist))
        return TRUE; // Handled

    {
        auto Scope = toggle_t(_IsUser, true);

        _TreeView.RemoveItem(_hHighlightedtem);
    }

    return TRUE; // Handled
}

/// <summary>
/// Handles the NM_KILLFOCUS notification.
/// </summary>
LRESULT playlist_uielement_t::OnKillFocus(NMHDR * nmhd) noexcept
{
    _TreeView.EndDrag(true);

    return 0;
}

/// <summary>
/// Handles the TVN_GETDISPINFO notification.
/// </summary>
LRESULT playlist_uielement_t::OnGetDisplayInfo(NMHDR * nmhd) noexcept
{
    auto & tvi = ((NMTVDISPINFOW *) nmhd)->item;

    const auto Node = (node_t *) tvi.lParam;

    if (Node == nullptr)
        return FALSE;

    if (tvi.mask & TVIF_TEXT)
    {
        if (Node->FormattedText.empty())
        {
            pfc::string Text;

            HRESULT hr = title_formatter_t::Evaluate(_State._TextFormat, &_TreeView, Node->Id, Text);

            if (FAILED(hr))
                return FALSE;

            Node->FormattedText = msc::UTF8ToWide(Text.c_str());
        }

        ::wcscpy_s(tvi.pszText, (size_t) tvi.cchTextMax, Node->FormattedText.c_str());
    }

    if (tvi.mask & (TVIF_IMAGE | TVIF_SELECTEDIMAGE))
    {
        auto Image = ItemImage::Playlist;

        if (Node->IsFolder)
        {
            Image = ItemImage::Folder;

            // Is the folder locked?
            if (IsProhibited(Node, playlist_lock::filter_remove_playlist))
                Image = ItemImage::FolderLocked;
            else
            if (Node->IsFrozen)
                Image = ItemImage::FolderFrozen;
        }
        else
        {
            auto Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

            if (Index != SIZE_MAX)
            {
                // Is the playlist an autoplaylist?
                const auto apm = autoplaylist_manager::get();

                const auto IsAutoplaylist = apm->is_client_present(Index);

                if (IsAutoplaylist)
                    Image = ItemImage::AutoPlaylist;
                else
                // Is the playlist locked?
                if (_PlaylistManager->playlist_lock_is_present(Index))
                    Image = ItemImage::PlaylistLocked;

                // Is the playlist playing?
                if (_IsPlaying)
                {
                    Index = _PlaylistManager->get_playing_playlist();

                    if (Index != SIZE_MAX)
                    {
                        const auto Id = _PlaylistManager->playlist_get_guid(Index);

                        if (Id == Node->Id)
                            Image = IsAutoplaylist ? ItemImage::AutoPlaylistPlaying : ItemImage::PlaylistPlaying;
                    }
                }
            }
        }

        tvi.iImage = tvi.iSelectedImage = Image;
    }

    return FALSE;
}

/// <summary>
/// Handles the TVN_SELCHANGED notification.
/// </summary>
LRESULT playlist_uielement_t::OnSelectionChanged(NMHDR * nmhd) noexcept
{
    if (_IgnoreNotifications)
        return FALSE;

    const auto nmtv = (NMTREEVIEWW *) nmhd;

    const auto Node = (node_t *) nmtv->itemNew.lParam;

    if (Node == nullptr)
        return FALSE;

    const size_t Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

    if (Index == SIZE_MAX)
        return FALSE;

    _PlaylistManager->set_active_playlist(Index);

    return FALSE;
}

/// <summary>
/// Handles the TVN_DELETEITEM notification.
/// </summary>
LRESULT playlist_uielement_t::OnDeletingItem(NMHDR * nmhd) noexcept
{
    // Don't respond to Delete notifications caused by moving items after a drop.
    if (_TreeView.IsDragging())
        return 0; // Return value ignored

    const auto nmtv = (NMTREEVIEWW *) nmhd;

    const auto Node = (node_t *) nmtv->itemOld.lParam;

    if (Node == nullptr)
        return 0; // Return value ignored

    if (Node->IsFolder)
    {
        auto Scope = toggle_t(_IgnoreNotifications, true);

        _FolderManager->RemoveFolder(Node->Id);
    }
    else
    {
        // Remove the playlist only if triggered by a user action.
        if (_IsUser)
        {
            const size_t Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

            if (Index != SIZE_MAX)
            {
                auto Scope = toggle_t(_IgnoreNotifications, true);

                _PlaylistManager->remove_playlist(Index);
            }
        }
    }

    delete Node;

    return 0; // Return value ignored
}

/// <summary>
/// Handles the TVN_BEGINLABELEDIT notification.
/// </summary>
LRESULT playlist_uielement_t::OnBeginLabelEdit(NMHDR * nmhd) noexcept
{
    const auto nmdi = (NMTVDISPINFOW *) nmhd;

    const auto Node = (node_t *) nmdi->item.lParam;

    if (Node == nullptr)
        return TRUE; // Cancel editing

    // Check for a playlist lock.
    if (IsProhibited(Node, playlist_lock::filter_rename))
        return TRUE; // Cancel editing

    const auto hEdit = _TreeView.GetEditControl();

    if (hEdit == NULL)
        return TRUE; // Cancel editing

    _EditSubclass.Attach(hEdit);

    ::SetWindowTextW(hEdit, (LPCWSTR) msc::UTF8ToWide(Node->Name).c_str());

    ::SetFocus(hEdit);

    return FALSE; // Permit editing
}

/// <summary>
/// Handles the TVN_ENDLABELEDIT notification.
/// </summary>
LRESULT playlist_uielement_t::OnEndLabelEdit(NMHDR * nmhd) noexcept
{
    const auto hEdit = _TreeView.GetEditControl();

    if (hEdit != NULL)
        _EditSubclass.Detach(hEdit);

    const auto nmdi = (NMTVDISPINFOW *) nmhd;

    if (nmdi->item.pszText == nullptr)
        return FALSE; // Reject the edit

    auto Node = (node_t *) nmdi->item.lParam;

    if (Node == nullptr)
        return FALSE; // Reject the edit

    const auto NameUTF8 = msc::WideToUTF8(nmdi->item.pszText);

    if (Node->IsFolder)
    {
        HRESULT hr = _FolderManager->SetFolderName(Node->Id, NameUTF8);

        if (FAILED(hr))
            return FALSE; // Reject the edit
    }
    else
    {
        const size_t Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

        if (Index == SIZE_MAX)
            return FALSE; // Reject the edit

        if (!_PlaylistManager->playlist_rename(Index, NameUTF8.c_str(), NameUTF8.size()))
            return FALSE; // Reject the edit
    }

    Node->Name = NameUTF8;

    // Recalculate the item rectangle.
    (void) _TreeView.RefreshNode(Node->Id);

    return TRUE; // Keep the text.
}

/// <summary>
/// Handles the TVN_KEYDOWN notification.
/// </summary>
LRESULT playlist_uielement_t::OnKeyDown(NMHDR * nmhd) noexcept
{
    const auto Node = _TreeView.GetSelectedNode();

    if (Node == nullptr)
        return 0;

    const auto nmkd = (NMTVKEYDOWN *) nmhd;

    // Work-around for Columns UI.
    if (ProcessKeyboardShortcut(nmkd->wVKey))
        return 1; // Exclude the key from incremental search.

    switch (nmkd->wVKey)
    {
        case VK_F2:
        {
            _TreeView.EditSelectedItem(); // The lock is checked in OnBeginLabelEdit().
            break;
        }

        case VK_DELETE:
        {
            if (IsProhibited(Node, playlist_lock::filter_remove_playlist))
                return 0;

            {
                auto Scope = toggle_t(_IsUser, true);

                _TreeView.RemoveSelectedItem();
            }
            break;
        }
    }

    return 0;
}

/// <summary>
/// Handles the TVN_GETINFOTIP notification.
/// </summary>
LRESULT playlist_uielement_t::OnGetInfoTip(NMHDR * nmhd) noexcept
{
    if (_State._ToolTipFormat.empty())
        return 0; // Return value ignored

    auto nmgi = (NMTVGETINFOTIPW *) nmhd;

    const auto Node = (node_t *) nmgi->lParam;

    if (Node == nullptr)
        return 0; // Return value ignored

    pfc::string Text;

    HRESULT hr = title_formatter_t::Evaluate(_State._ToolTipFormat, &_TreeView, Node->Id, Text);

    if (FAILED(hr))
        return 0; // Return value ignored

    ::wcscpy_s(nmgi->pszText, (rsize_t) nmgi->cchTextMax, msc::UTF8ToWide(Text.c_str()).c_str());

    return 0; // Return value ignored
}

/// <summary>
/// Handles the TVN_BEGINDRAG notification.
/// </summary>
LRESULT playlist_uielement_t::OnBeginDrag(NMHDR * nmhd) noexcept
{
    const auto nmtv = (NMTREEVIEWW *) nmhd;

    _TreeView.BeginDrag(nmtv);

    return FALSE;
}

/// <summary>
/// Handles the TVN_ITEMEXPANDING notification.
/// </summary>
LRESULT playlist_uielement_t::OnItemExpanding(NMHDR * nmhd) noexcept
{
    const auto nmtv = (NMTREEVIEWW *) nmhd;

    const auto Node = (node_t *) _TreeView.GetItemData(nmtv->itemNew.hItem);

    if ((Node == nullptr) || !Node->IsFolder)
        return FALSE;

    return Node->IsFrozen ? TRUE : FALSE;
}

/// <summary>
/// Handles the TVN_ITEMEXPANDED notification.
/// </summary>
LRESULT playlist_uielement_t::OnItemExpanded(NMHDR * nmhd) noexcept
{
    const auto CtrlState = ::GetKeyState(VK_CONTROL);

    if ((CtrlState & 0x8000) == 0)
        return FALSE;

    const auto nmtv = (NMTREEVIEWW *) nmhd;

    if (nmtv->action == TVE_COLLAPSE)
        _TreeView.CollapseAll(nmtv->itemNew.hItem);
    else
    if (nmtv->action == TVE_EXPAND)
        _TreeView.ExpandAll(nmtv->itemNew.hItem);

    return FALSE;
}

/// <summary>
/// Displays the context menu at the specified screen position.
/// </summary>
void playlist_uielement_t::ShowContextMenu(POINT pt, HTREEITEM hSelectedItem) noexcept
{
    // Remember the item we're hovering over, if any.
    _hHighlightedtem = hSelectedItem;

    const HMENU hMenu = ::LoadMenuW(THIS_HINSTANCE, MAKEINTRESOURCE(IDM_CONTEXT_MENU));

    if (hMenu == NULL)
        return;

    const HMENU hPopupMenu = ::GetSubMenu(hMenu, 0);

    if (hPopupMenu != NULL)
    {
        static_api_ptr_t<contextmenu_manager> ContextMenuManager;

        const auto OnItem     = (_hHighlightedtem != NULL);
        const auto Node       = (node_t *) _TreeView.GetItemData(_hHighlightedtem);
        const auto Index      = (Node != nullptr) ? _PlaylistManager->find_playlist_by_guid(Node->Id) : SIZE_MAX;
        const bool IsPlaylist = (Index != SIZE_MAX);

        // Disable the Lock menu when we're not over a playlist.
        const int MenuPosition = FindMenuItemPosition(hPopupMenu, L"Lock");

        if (MenuPosition >= 0)
            ::EnableMenuItem(hPopupMenu, (UINT) MenuPosition, (UINT) (MF_BYPOSITION | (IsPlaylist ? MF_ENABLED : MF_DISABLED | MF_GRAYED)));

        ::EnableMenuItem(hPopupMenu, IDM_REMOVE, (OnItem && !IsProhibited(Node, playlist_lock::filter_remove_playlist)) ? MF_ENABLED : MF_DISABLED | MF_GRAYED);

        if (Node != nullptr)
        {
            ::EnableMenuItem(hPopupMenu, IDM_FROZEN, Node->IsFolder ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
            ::CheckMenuItem (hPopupMenu, IDM_FROZEN, Node->IsFrozen ? MF_CHECKED : 0);
        }

        if (IsPlaylist)
        {
            const auto FilterMask = _PlaylistManager->playlist_lock_get_filter_mask(Index);

            if (FilterMask != 0)
            {
                ::EnableMenuItem(hPopupMenu, IDM_RENAME, !playlist_lock_t::IsRenamePlaylistProhibited(FilterMask) ? MF_ENABLED : MF_DISABLED | MF_GRAYED);

                // Update the Lock submenu.
                {
                    ::CheckMenuItem(hPopupMenu, IDM_LOCK_ADD_ITEMS,      playlist_lock_t::IsAddProhibited(FilterMask)            ? MF_CHECKED : 0);
                    ::CheckMenuItem(hPopupMenu, IDM_LOCK_REMOVE_ITEMS,   playlist_lock_t::IsRemoveProhibited(FilterMask)         ? MF_CHECKED : 0);
                    ::CheckMenuItem(hPopupMenu, IDM_LOCK_REORDER_ITEMS,  playlist_lock_t::IsReorderProhibited(FilterMask)        ? MF_CHECKED : 0);
                    ::CheckMenuItem(hPopupMenu, IDM_LOCK_REPLACE_ITEMS,  playlist_lock_t::IsReplaceProhibited(FilterMask)        ? MF_CHECKED : 0);

                    ::CheckMenuItem(hPopupMenu, IDM_LOCK_RENAME,         playlist_lock_t::IsRenamePlaylistProhibited(FilterMask) ? MF_CHECKED : 0);
                    ::CheckMenuItem(hPopupMenu, IDM_LOCK_REMOVE,         playlist_lock_t::IsRemovePlaylistProhibited(FilterMask) ? MF_CHECKED : 0);

                    ::CheckMenuItem(hPopupMenu, IDM_LOCK_DEFAULT_ACTION, playlist_lock_t::IsDefaultActionProhibited(FilterMask)  ? MF_CHECKED : 0);

                    const auto IsOurLock = _LockManager->IsLockedByMe(Node->Id);

                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_ADD_ITEMS,      IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_REMOVE_ITEMS,   IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_REORDER_ITEMS,  IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_REPLACE_ITEMS,  IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);

                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_RENAME,         IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_REMOVE,         IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);

                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_DEFAULT_ACTION, IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);

                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_ALL,            IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
                    ::EnableMenuItem(hPopupMenu, IDM_LOCK_NONE,           IsOurLock ? MF_ENABLED : MF_DISABLED | MF_GRAYED);

                    pfc::string LockName;

                    if (!_PlaylistManager->playlist_lock_query_name(Index, LockName))
                        LockName = "<Unknown>";

                    if (MenuPosition >= 0)
                    { 
                        const HMENU hLockMenu = ::GetSubMenu(hPopupMenu, MenuPosition);

                        if (hLockMenu != NULL)
                        {
                            ::AppendMenuW(hLockMenu, MF_SEPARATOR, 0, NULL);
                            ::AppendMenuW(hLockMenu, MF_STRING | MF_GRAYED | MF_DISABLED, 0, msc::FormatText(L"Locked with %S", LockName.c_str()).c_str());
                        }
                    }
                }
            }

            // Create and append the "Playlist" submenu. It contains the other foobar2000 context menu items for a playlist.
            {
                metadb_handle_list Handles;

                _PlaylistManager->playlist_get_all_items(Index, Handles);

                ContextMenuManager->init_context(Handles, contextmenu_manager::flag_show_shortcuts | contextmenu_manager::flag_view_full);

                const HMENU hPlaylistMenu = ::CreatePopupMenu();

                if (hPlaylistMenu != NULL)
                {
                    ContextMenuManager->win32_build_menu(hPlaylistMenu, IDM_PLAYLIST, ~0);

                    ::AppendMenuW(hPopupMenu, MF_SEPARATOR, 0, NULL);

                    if (!::AppendMenuW(hPopupMenu, MF_STRING | MF_POPUP, (UINT_PTR) hPlaylistMenu, L"Playlist"))
                        ::DestroyMenu(hPlaylistMenu);
                }
            }

            // Append a menu item to show the UI of an autoplaylist.
            if (autoplaylist_manager::get()->is_client_present(Index))
                ::AppendMenuW(hPopupMenu, MF_STRING, IDM_AUTOPLAYLIST, L"Autoplaylist...");
        }

        {
            ::EnableMenuItem(hPopupMenu, IDM_SAVE,     IsPlaylist ? MF_ENABLED : MF_DISABLED | MF_GRAYED);

            ::EnableMenuItem(hPopupMenu, IDM_SAVE_ALL, !OnItem ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
            ::EnableMenuItem(hPopupMenu, IDM_LOAD,     !OnItem ? MF_ENABLED : MF_DISABLED | MF_GRAYED);
        }

        // Create and append the Restore submenu.
        {
            const size_t RecycleCount = _PlaylistManager->recycler_get_count();

            if (RecycleCount != 0)
            {
                const HMENU hRestoreMenu = ::CreatePopupMenu();

                if (hRestoreMenu != NULL)
                {
                    for (size_t RecycleIndex = 0; RecycleIndex < RecycleCount; ++RecycleIndex)
                    {
                        pfc::string Name;

                        _PlaylistManager->recycler_get_name(RecycleIndex, Name);

                        ::AppendMenuW(hRestoreMenu, MF_STRING, IDM_HISTORY + RecycleIndex, msc::UTF8ToWide(Name.c_str()).c_str());
                    }

                    ::AppendMenuW(hRestoreMenu, MF_SEPARATOR, 0, NULL);
                    ::AppendMenuW(hRestoreMenu, MF_STRING, IDM_CLEAR_HISTORY, L"Clear history");

                    // Append the Restore menu to the popup menu.
                    ::AppendMenuW(hPopupMenu, MF_SEPARATOR, 0, NULL);

                    const MENUITEMINFOW mii =
                    {
                        .cbSize     = sizeof(mii),
                        .fMask      = MIIM_STRING | MIIM_SUBMENU,
                        .hSubMenu   = hRestoreMenu,
                        .dwTypeData = (LPWSTR) L"Restore",
                    };

                    if (!::InsertMenuItemW(hPopupMenu, (UINT) ::GetMenuItemCount(hPopupMenu), TRUE, &mii))
                        ::DestroyMenu(hRestoreMenu);
                }
            }
        }

        const auto Command = (int) ::TrackPopupMenu(hPopupMenu, TPM_RETURNCMD | TPM_RIGHTBUTTON | TPM_NONOTIFY, pt.x, pt.y, 0, m_hWnd, nullptr); 

        ::PostMessageW(m_hWnd, WM_NULL, 0, 0);

        if (Command >= IDM_PLAYLIST)
            ContextMenuManager->execute_by_id((unsigned int) (Command - IDM_PLAYLIST));
        else
        if (Command > 0)
            ::PostMessageW(m_hWnd, WM_COMMAND, MAKEWPARAM(Command, 0), 0);
    }

    ::DestroyMenu(hMenu);
}

#pragma region playlist_callback

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_added(size_t playlistIndex, size_t start, const pfc::list_base_const_t<metadb_handle_ptr> & handles, const bit_array & selection) noexcept
{
    const auto Id = _PlaylistManager->playlist_get_guid(playlistIndex);

    (void) _TreeView.RefreshNode(Id);
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_reordered(size_t playlistIndex, const size_t * order, size_t count) noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_removing(size_t playlistIndex, const bit_array & mask, size_t oldCount, size_t newCount) noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_removed(size_t playlistIndex, const bit_array & mask, size_t oldCount, size_t newCount) noexcept
{
    const auto Id = _PlaylistManager->playlist_get_guid(playlistIndex);

    (void) _TreeView.RefreshNode(Id);
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_selection_change(size_t playlistIndex, const bit_array & affected, const bit_array & state) noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_item_focus_change(size_t playlistIndex, size_t from, size_t to) noexcept
{
}
    
/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_modified(size_t playlistIndex, const bit_array & mask) noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_modified_fromplayback(size_t playlistIndex, const bit_array & mask, play_control::t_display_level level) noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_items_replaced(size_t playlistIndex, const bit_array & mask, const pfc::list_base_const_t<t_on_items_replaced_entry> & data) noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_item_ensure_visible(size_t playlistIndex, size_t itemIndex) noexcept
{
}

/// <summary>
/// Handles the activation of a new playlist.
/// </summary>
void playlist_uielement_t::on_playlist_activate(size_t oldIndex, size_t newIndex) noexcept
{
    SelectPlaylist(newIndex);
}

/// <summary>
/// Handles the creation of a new playlist.
/// </summary>
void playlist_uielement_t::on_playlist_created(size_t index, const char * name, size_t size) noexcept
{
    if ((index == SIZE_MAX) || (name == nullptr) || (size == 0))
        return;

    const auto Id = _PlaylistManager->playlist_get_guid(index);

    Log.AtDebug().Write(STR_COMPONENT_BASENAME ": Playlist %s was created as \"%s\".", msc::GUIDToUTF8(Id).c_str(), name);

    // Get the data of the item we were hovering over, if any.
    const auto Parent = (node_t *) _TreeView.GetItemData(_hHighlightedtem);

    // Add the item.
    auto ParentId = GUID_NULL;
    auto InsertAfterId = GUID_NULL;

    if (Parent != nullptr)
    {
        if (Parent->IsFolder)
            ParentId = Parent->Id;
        else
            InsertAfterId = Parent->Id;
    }

    _TreeView.AddNode(ParentId, InsertAfterId, Id, name, false, false, false);

    // Activate the newly created playlist.
    if (!_IgnoreNotifications)
        _PlaylistManager->set_active_playlist(index);

    _hHighlightedtem = NULL;

    ResetAutoComplete();
}

/// <summary>
/// Handles playlists having been reordered.
/// </summary>
void playlist_uielement_t::on_playlists_reorder(const size_t * order, size_t count) noexcept
{
}

/// <summary>
/// Handles playlists that are being removed.
/// </summary>
void playlist_uielement_t::on_playlists_removing(const bit_array & mask, size_t oldCount, size_t newCount) noexcept
{
    Log.AtDebug().Write(STR_COMPONENT_BASENAME ": %d playlist(s) are being removed.", oldCount - newCount);

    if (_IgnoreNotifications)
        return;

    for (size_t Index = mask.find_first(true, 0, oldCount); Index < oldCount; Index = mask.find_next(true, Index, oldCount))
    {
        const auto Id = _PlaylistManager->playlist_get_guid(Index);

        Log.AtDebug().Write(STR_COMPONENT_BASENAME ": Playlist %s is being removed.", msc::GUIDToUTF8(Id).c_str());

        if (!_TreeView.RemoveNode(Id))
            Log.AtError().Write(STR_COMPONENT_BASENAME " failed to remove item %s.", msc::GUIDToUTF8(Id).c_str());
    }
}

/// <summary>
/// Handles removed playlists.
/// </summary>
void playlist_uielement_t::on_playlists_removed(const bit_array & mask, size_t oldCount, size_t newCount) noexcept
{
    Log.AtDebug().Write(STR_COMPONENT_BASENAME ": %d playlist(s) were removed.", oldCount - newCount);

    ResetAutoComplete();
}

/// <summary>
/// Handles a renamed playlist.
/// </summary>
void playlist_uielement_t::on_playlist_renamed(size_t index, const char * newName, size_t newSize) noexcept
{
    if ((index == SIZE_MAX) || (newName == nullptr) || (newSize == 0))
        return;

    const auto Id = _PlaylistManager->playlist_get_guid(index);

    Log.AtDebug().Write(STR_COMPONENT_BASENAME ": Playlist %s was renamed to \"%s\".", msc::GUIDToUTF8(Id).c_str(), newName);

    _TreeView.SetNodeName(Id, newName);

    ResetAutoComplete();
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_default_format_changed() noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_playback_order_changed(size_t p_new_index) noexcept
{
}

/// <summary>
/// 
/// </summary>
void playlist_uielement_t::on_playlist_locked(size_t index, bool isLocked) noexcept
{
    if (index == SIZE_MAX)
        return;

    if (isLocked)
    {
        pfc::string LockName;

        if (!_PlaylistManager->playlist_lock_query_name(index, LockName))
            LockName = "<Unknown>";

        Log.AtDebug().Write(STR_COMPONENT_BASENAME ": Playlist %d was locked with lock \"%s\".", index, LockName.c_str());
    }
    else
        Log.AtDebug().Write(STR_COMPONENT_BASENAME ": Playlist %d was unlocked.", index);

    const auto Id = _PlaylistManager->playlist_get_guid(index);

    (void) _TreeView.RefreshNode(Id);
}

#pragma endregion

#pragma region play_callback

/// <summary>
/// Playback advanced to new track.
/// </summary>
void playlist_uielement_t::on_playback_new_track(metadb_handle_ptr track)
{
    _IsPlaying = true;

    _TreeView.RefreshAllItems();
}

/// <summary>
/// Playback stopped.
/// </summary>
void playlist_uielement_t::on_playback_stop(play_control::t_stop_reason reason)
{
    _IsPlaying = false;

    _TreeView.RefreshAllItems();
}

/// <summary>
/// Playback paused/resumed.
/// </summary>
void playlist_uielement_t::on_playback_pause(bool isPaused)
{
    _IsPlaying = !isPaused;

    _TreeView.RefreshAllItems();
}

#pragma endregion

#pragma region folder_manager_callback_t

/// <summary>
/// Called after a folder has been created.
/// </summary>
void playlist_uielement_t::OnFolderCreated(const GUID & id, const std::string & name) noexcept
{
    if (_IgnoreNotifications || (id == GUID_NULL) || name.empty())
        return;

    Log.AtDebug().Write(STR_COMPONENT_BASENAME " is adding folder %s to the tree.", msc::GUIDToUTF8(id).c_str());

    // Get the node we were hovering over, if any.
    const auto Parent = (node_t *) _TreeView.GetItemData(_hHighlightedtem);

    // Add the item.
    auto ParentId = GUID_NULL;
    auto InsertAfterId = GUID_NULL;

    if (Parent != nullptr)
    {
        if (Parent->IsFolder)
            ParentId = Parent->Id;
        else
            InsertAfterId = Parent->Id;
    }

    _TreeView.AddNode(ParentId, InsertAfterId, id, name, true, false, false);

    _TreeView.SelectNode(id);

    _hHighlightedtem = NULL;

    ResetAutoComplete();

    // Redraw the control after adding the first folder because now we need to draw chevrons.
    {
        uint32_t Count;

        _FolderManager->GetFolderCount(Count);

        if (Count == 1)
            ::InvalidateRect(_TreeView.Get(), nullptr, TRUE);
    }

    _TreeView.EditSelectedItem();
};

/// <summary>
/// Called when a folder is about to be removed.
/// </summary>
void playlist_uielement_t::OnFolderRemoving(const GUID & id) noexcept
{
    if (_IgnoreNotifications || (id == GUID_NULL))
        return;

    Log.AtDebug().Write(STR_COMPONENT_BASENAME " is removing folder %s from the tree.", msc::GUIDToUTF8(id).c_str());

    if (!_TreeView.RemoveNode(id))
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to remove folder item %s.", msc::GUIDToUTF8(id).c_str());
};

/// <summary>
/// Called when a folder is has been removed.
/// </summary>
void playlist_uielement_t::OnFolderRemoved(const GUID & id) noexcept
{
    Log.AtDebug().Write(STR_COMPONENT_BASENAME " removed folder %s from the tree.", msc::GUIDToUTF8(id).c_str());

    ResetAutoComplete();

    // Redraw the control after deleting the last folder because now we don't need to draw chevrons.
    {
        uint32_t Count;

        _FolderManager->GetFolderCount(Count);

        if (Count == 0)
            ::InvalidateRect(_TreeView.Get(), nullptr, TRUE);
    }

    if (_IgnoreNotifications)
        return;
};

/// <summary>
/// Called after a folder has been renamed.
/// </summary>
void playlist_uielement_t::OnFolderRenamed(const GUID & id, const std::string & oldName, const std::string & newName) noexcept
{
    Log.AtDebug().Write(STR_COMPONENT_BASENAME " is renamed folder %s from \"%s\" to \"%s\".", msc::GUIDToUTF8(id).c_str(), oldName.c_str(), newName.c_str());

    const auto hItem = _TreeView.FindItem(id);

    if (hItem == NULL)
        return;

    const auto Node = (node_t *) _TreeView.GetItemData(hItem);

    if (Node == nullptr)
        return;

    Node->FormattedText.clear();

    ResetAutoComplete();

    if (_IgnoreNotifications)
        return;
};

#pragma endregion

/// <summary>
/// Deserializes this instance from a JSON object.
/// </summary>
void playlist_uielement_t::DeserializeNodes(const json & object) noexcept
{
    DeserializeNodes(object, GUID_NULL);

    // Add all playlists that are missing in the loaded configuration to the root.
    const size_t PlaylistCount = _PlaylistManager->get_playlist_count();

    for (size_t PlaylistIndex = 0; PlaylistIndex < PlaylistCount; ++PlaylistIndex)
    {
        const auto Id = _PlaylistManager->playlist_get_guid(PlaylistIndex);

        if (_TreeView.FindItem(Id) != NULL)
            continue;

        pfc::string Name;

        _PlaylistManager->playlist_get_name(PlaylistIndex, Name);

        _TreeView.AddNode(GUID_NULL, GUID_NULL, Id, Name.c_str(), false, false, false);
    }
}

/// <summary>
/// Deserializes the tree nodes from a JSON object.
/// </summary>
void playlist_uielement_t::DeserializeNodes(const json & object, const GUID & parentId) noexcept
{
    // Generates a UTF-8 string of a GUID (including braces).
    const auto GenerateGUID = []() -> std::string
    {
        GUID Id;

        if (FAILED(::CoCreateGuid(&Id)))
            return "";

        std::wstring Text(39, '\0');

        if (::StringFromGUID2(Id, (LPOLESTR) Text.data(), (int) Text.size()) == 0)
            return "";

        return msc::WideToUTF8(Text).c_str();
    };

    try
    {
        // Add all nodes from the JSON object.
        const auto & Nodes = object["nodes"];

        if (Nodes.is_null())
            return;

        for (auto Node : Nodes)
        {
            std::string IdText    = Node.value("id",   "");
            std::string Name      = Node.value("name", "");

            const bool IsFolder   = Node.value("isFolder",   false);
            const bool IsExpanded = Node.value("isExpanded", false);
            const bool IsFrozen   = Node.value("isFrozen",   false);

            const uint32_t FilterMask = Node.value("filterMask", 0u);

            const GUID Id = msc::UTF8ToGUID(!IdText.empty() ? IdText : GenerateGUID());

            if (Id == GUID_NULL)
                continue; // Should not happen...

            if (IsFolder)
            {
                {
                    auto Scope = toggle_t(_IgnoreNotifications, true);

                    _FolderManager->CreateFolder(Id, Name);
                }

                _TreeView.AddNode(parentId, { }, Id, Name, IsFolder, IsExpanded, IsFrozen);

                const auto & Children = Node["nodes"];

                if (!Children.is_null())
                    DeserializeNodes(Node, Id);
            }
            else
            {
                const size_t Index = _PlaylistManager->find_playlist_by_guid(Id);

                if (Index == SIZE_MAX)
                {
                    Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to find playlist %s with Id %s", Name.c_str(), IdText.c_str());

                    continue; // TODO: Use a grayed out image to indicate this playlist was removed when the component was not installed and add a command to restore it.
                }

                // Restore our lock.
                _LockManager->LockPlaylist(Id, FilterMask);

                _TreeView.AddNode(parentId, GUID_NULL, Id, Name, false, false, false);
            }
        }
    }
    catch (const std::exception & ex)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to get tree nodes from JSON: %s", ex.what());
    }
}

/// <summary>
/// Serializes the tree nodes to a JSON object.
/// </summary>
json::array_t playlist_uielement_t::SerializeNodes() const noexcept
{
    try
    {
        json::array_t Nodes;

        _TreeView.ToJSON([&](HTREEITEM hItem, json::object_t * node) -> bool
        {
            const auto Node = (node_t *) _TreeView.GetItemData(hItem);

            if ((Node == nullptr) || ((Node != nullptr) && (Node->Id == GUID_NULL)))
                return true; // Continue walking. Should not occur.

            uint32_t FilterMask = 0;

            _LockManager->GetFilterMask(Node->Id, FilterMask);

            (*node)["id"]       = msc::GUIDToUTF8(Node->Id);
            (*node)["name"]     = Node->Name;
            (*node)["isFolder"] = Node->IsFolder;

            if (Node->IsFolder)
            {
                (*node)["isExpanded"] = _TreeView.IsExpanded(Node->Id);
                (*node)["isFrozen"]   = Node->IsFrozen;
            }

            (*node)["filterMask"] = FilterMask;

            return true; // Continue walking.
        }, &Nodes);

        return Nodes;
    }
    catch (const std::exception & ex)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to generate JSON array from tree nodes: %s", ex.what());

        return { };
    }
}

/// <summary>
/// Selects the specified playlist in the tree view.
/// </summary>
void playlist_uielement_t::SelectPlaylist(size_t index) const noexcept
{
    const auto Id = _PlaylistManager->playlist_get_guid(index);

    _TreeView.SelectNode(Id);
}

/// <summary>
/// Selects the specified playlist node in the tree view and the specified track in the playlist.
/// </summary>
bool playlist_uielement_t::SelectTrackInPlaylist(const GUID & id, size_t trackIndex) noexcept
{
    const size_t PlaylistIndex = _PlaylistManager->find_playlist_by_guid(id);

    if (PlaylistIndex == SIZE_MAX)
        return false;

    if (!_TreeView.SelectNode(id))
        return false;

    _PlaylistManager->set_active_playlist(PlaylistIndex);

    if (trackIndex != SIZE_MAX)
    {
        const size_t TrackCount = _PlaylistManager->playlist_get_item_count(PlaylistIndex);

        if (trackIndex >= TrackCount)
            return false;

        _PlaylistManager->playlist_clear_selection(PlaylistIndex);
        _PlaylistManager->playlist_set_selection(PlaylistIndex, bit_array_one(trackIndex), bit_array_true());
        _PlaylistManager->playlist_set_focus_item(PlaylistIndex, trackIndex);
        _PlaylistManager->playlist_ensure_visible(PlaylistIndex, trackIndex);
    }

    return true;
}

/// <summary>
/// Determines the drop effect.
/// </summary>
DWORD playlist_uielement_t::GetDropEffect(DWORD keyState, const POINT & pt) noexcept
{
    const auto hItem = _TreeView.GetHighlightedItem(pt);

    // Highlight the drop target.
    if (hItem != _hDropTarget)
    {
        _TreeView.SetItemState(_hDropTarget, 0, TVIS_DROPHILITED);

        _hDropTarget = hItem;

        _TreeView.SetItemState(_hDropTarget, TVIS_DROPHILITED, TVIS_DROPHILITED);
    }

    // Determine the effect.
    const auto Node = (node_t *) _TreeView.GetItemData(hItem);

    if (IsProhibited(Node, playlist_lock::filter_add))
        return DROPEFFECT_NONE;

    if (keyState & MK_CONTROL)
        return DROPEFFECT_MOVE;

    return DROPEFFECT_COPY;
}

/// <summary>
/// Drops the specified data object on the tree view.
/// </summary>
void playlist_uielement_t::DropFiles(IDataObject * dataObject) noexcept
{
    _hHighlightedtem = _hDropTarget;

    const auto Node = (node_t *) _TreeView.GetItemData(_hDropTarget);

    // Remove the drop target highlight without changing the selected node.
    if (_hDropTarget != NULL)
        _TreeView.SetItemState(_hDropTarget, 0, TVIS_DROPHILITED);

    _hDropTarget = NULL;

    // Create or find the playlist that will receive the dropped items.
    size_t Index = SIZE_MAX;

    {
        if ((Node == nullptr) || Node->IsFolder)
        {
            auto Scope = toggle_t(_IgnoreNotifications, !_State._ActivateDropTarget);

            const auto FilePaths = GetFilePaths(dataObject);

            if (!FilePaths.empty())
            {
                const auto PlayListName = std::filesystem::path(FilePaths[0]).stem().string();

                Index = _PlaylistManager->create_playlist(PlayListName.c_str(), PlayListName.size(), Index);
            }
            else
                Index = _PlaylistManager->create_playlist_autoname();
        }
        else
            Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

        if (Index == SIZE_MAX)
            return;
    }

    ::SetCursor(::LoadCursorW(NULL, IDC_APPSTARTING));

    static_api_ptr_t<playlist_incoming_item_filter_v2>()->process_dropped_files_async
    (
        dataObject,
        playlist_incoming_item_filter_v2::op_flag_delay_ui,
        core_api::get_main_window(),
        new service_impl_t<incoming_item_filter_callback_t>(Index, _State._ActivateDropTarget)
    );

    if (_State._ActivateDropTarget)
    {
        SelectPlaylist(Index);
        _PlaylistManager->set_active_playlist(Index);
    }

    ::SetCursor(::LoadCursorW(NULL, IDC_ARROW));
}

/// <summary>
/// Refreshes this instance.
/// </summary>
void playlist_uielement_t::Refresh() noexcept
{
    _Theme.Initialize(m_hWnd);

    HRESULT hr = InitImageList();

    if (FAILED(hr))
        Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to initialize image list: 0x%08X.", hr);

    _TreeView.RefreshAllItems();

    // Quick Search visible or not?
    {
        _EditBox.ShowWindow(_State._UseQuickSearch ? SW_SHOW : SW_HIDE);

        RECT rc;

        ::GetClientRect(m_hWnd, &rc);

        ::SendMessageW(m_hWnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(rc.right, rc.bottom));
    }

    _TreeView.SetHorizontalScrollbar(_State._UseHorizontalScrollbar);
    _TreeView.SetExpandDropTarget(_State._ExpandDropTarget);
}

/// <summary>
/// Handles a change of the user interface colors.
/// </summary>
void playlist_uielement_t::OnColorsChanged() noexcept
{
    __super::OnColorsChanged();

    if (_TreeView.Get() != NULL)
        _TreeView.SetColors(_Theme.GetWindowColor(), _Theme.GetWindowTextColor());

    ::RedrawWindow(m_hWnd, nullptr, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

/// <summary>
/// Handles a change of the user interface fonts.
/// </summary>
void playlist_uielement_t::OnFontsChanged() noexcept
{
    __super::OnFontsChanged();

    if (_TreeView.Get() != NULL)
        _TreeView.SetFont(_Theme.GetPlaylistFont());

    if (_EditBox.IsWindow())
        _EditBox.SetFont(_Theme.GetPlaylistFont());

    RECT rc;

    ::GetClientRect(m_hWnd, &rc);

    OnSize(SIZE_RESTORED, { rc.right, rc.bottom });

    ::RedrawWindow(m_hWnd, nullptr, NULL, RDW_INVALIDATE | RDW_UPDATENOW | RDW_ALLCHILDREN);
}

/// <summary>
/// Sets the configuration.
/// </summary>
void playlist_uielement_t::SetConfiguration(const char * data, size_t size) noexcept
{
    try
    {
        _State.Deserialize(data, size);
    }
    catch (const std::exception & ex)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to set the configuration of the component: %s", ex.what());

        _State.Reset();
    }
}

/// <summary>
/// Gets the configuration.
/// </summary>
std::string playlist_uielement_t::GetConfiguration(bool format) const noexcept
{
    try
    {
        // Save the state to a JSON object.
        auto Object = _State.Serialize();

        // Add the treeview nodes to the JSON object.
        Object["nodes"] = SerializeNodes();

        const auto JSON = Object.dump(format ? 4 : -1);

        return JSON;
    }
    catch (const std::exception & ex)
    {
        Log.AtError().Write(STR_COMPONENT_BASENAME " failed to get the configuration from the component: %s", ex.what());

        return std::string();
    }
}

/// <summary>
/// Gets the default configuration.
/// </summary>
std::string playlist_uielement_t::GetDefaultConfiguration() noexcept
{
    state_t DefaultState;

    const auto Config = DefaultState.Serialize().dump(-1);

    return Config;
}

/// <summary>
/// Initializes the image list.
/// </summary>
HRESULT playlist_uielement_t::InitImageList() noexcept
{
    const auto InitImageSize = [&]() -> uint32_t
    {
        const HWND hWnd = m_hWnd ? m_hWnd : ::GetDesktopWindow();

        // Temporarily change DPI awareness for this thread.
        msc::scoped_dpi_awareness_t DPIAwareness(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        const UINT DPI = GetMonitorDPI(hWnd);

        return _State.GetImageSize(DPI);
    };

    _State._ImageSize = InitImageSize();

    _ImageList.Reset();

    _ImageList = ::ImageList_Create((int) _State._ImageSize, (int) _State._ImageSize, ILC_COLOR32 | ILC_MASK, (int) _State._Images.size(), 0);

    if (!_ImageList)
        return HRESULT_FROM_WIN32(::GetLastError());

    // Create a transparent icon for image slots without an extracted icon.
    const int IconSize = (int) _State._ImageSize;
    const size_t MaskSize = (size_t) ((IconSize + 15) / 16) * 2 * IconSize;
    const std::vector<BYTE> AndMask(MaskSize, 0xFF);
    const std::vector<BYTE> XorMask(MaskSize, 0);

    icon_t EmptyIcon = ::CreateIcon(THIS_HINSTANCE, IconSize, IconSize, 1, 1, AndMask.data(), XorMask.data());

    if (!EmptyIcon)
        return HRESULT_FROM_WIN32(::GetLastError());

    _HasImages = false;

    std::unordered_map<std::string, imagelist_t> ImageLists;

    for (const auto & Image : _State._Images)
    {
        // Add the empty icon in case no image file path was specified
        if (Image._FilePath.empty())
        {
            const int Index = ::ImageList_ReplaceIcon(_ImageList, -1, EmptyIcon);

            if (Index == -1)
                return HRESULT_FROM_WIN32(::GetLastError());

            continue;
        }

        const auto LowerView = Image._FilePath | std::views::transform([](unsigned char c) { return (char) std::tolower(c); });

        const std::string Lower(LowerView.begin(), LowerView.end());

        // Only create an image list if the file path hasn't been seen yet.
        imagelist_t * SrcImageList = nullptr;

        const auto Iter = ImageLists.find(Lower);

        if (Iter == ImageLists.end())
        {
            // Create the file path.
            pfc::string Text;

            HRESULT hr = title_formatter_t::Evaluate(Image._FilePath, nullptr, GUID_NULL, Text);

            if (FAILED(hr))
                Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to evaluate \"%s\": 0x%08X", Image._FilePath.c_str(), hr);

            const auto FilePath = SUCCEEDED(hr) ? Text.c_str() : Image._FilePath;

            imagelist_t NewImageList = image_list_factory_t::Create(FilePath, _State._ImageSize);

            if (!NewImageList)
                return HRESULT_FROM_WIN32(::GetLastError());

            auto Result = ImageLists.emplace(Lower, std::move(NewImageList));

            SrcImageList = &Result.first->second;
        }
        else
            SrcImageList = &Iter->second;

        icon_t Icon = ::ImageList_GetIcon(*SrcImageList, (int) Image._IconIndex, ILD_TRANSPARENT);

        if (!Icon)
            return HRESULT_FROM_WIN32(::GetLastError());

        ::ImageList_ReplaceIcon(_ImageList, -1, Icon);

        _HasImages = true;
    }

    _TreeView.SetNormalImageList(_ImageList);
    _TreeView.SetStateImageList(_ImageList);

    return S_OK;
}

/// <summary>
/// Modifies the filter mask of one of our locks.
/// </summary>
void playlist_uielement_t::ModifyFilterMask(uint32_t newFilterMask) const noexcept
{
    const auto Node = (node_t *) _TreeView.GetItemData(_hHighlightedtem);

    if (Node == nullptr)
        return;

    const auto Index = _PlaylistManager->find_playlist_by_guid(Node->Id);

    if (Index == SIZE_MAX)
        return;

    auto FilterMask = _PlaylistManager->playlist_lock_get_filter_mask(Index);

    if ((FilterMask != 0u) && !_LockManager->IsLockedByMe(Node->Id))
        return; // The playlist is locked but not by me.

    // Modify the lock.
    if ((newFilterMask == 0u) || (newFilterMask == ~0u))
        FilterMask = newFilterMask;
    else
    if (FilterMask & newFilterMask)
        FilterMask &= ~newFilterMask;
    else
        FilterMask |= newFilterMask;

    if (FilterMask != 0u)
    {
        HRESULT hr = _LockManager->LockPlaylist(Node->Id, FilterMask);

        if (FAILED(hr))
            Log.AtError().Write(STR_COMPONENT_BASENAME " failed to lock playlist %d: 0x%08X.", Index, hr);
    }
    else
    {
        HRESULT hr = _LockManager->UnlockPlaylist(Node->Id);

        if (FAILED(hr))
            Log.AtError().Write(STR_COMPONENT_BASENAME " failed to unlock playlist %d: 0x%08X.", Index, hr);
    }
}

/// <summary>
/// Returns true if the specified action is prohibited.
/// </summary>
bool playlist_uielement_t::IsProhibited(const node_t * const node, uint32_t filterMask) const noexcept
{
    if (node == nullptr)
        return false;

    if (node->IsFolder)
    {
        // Only check the "Remove Playlist" lock for a folder.
        if ((filterMask & playlist_lock::filter_remove_playlist) == 0)
            return false;

        // A folder should not be removed if it contains at least one playlist that has a removal lock.
        bool FoundLockedPlaylist = false;

        _TreeView.WalkBranch([&](const node_t * const child) -> bool
        {
            if (child == nullptr || child->IsFolder)
                return true;

            const size_t Index = _PlaylistManager->find_playlist_by_guid(child->Id);

            if (Index == SIZE_MAX)
                return true;

            const auto FilterMask = _PlaylistManager->playlist_lock_get_filter_mask(Index);

            if ((FilterMask & playlist_lock::filter_remove_playlist) != 0)
            {
                FoundLockedPlaylist = true;

                return false; // Stop walking
            }

            return true; // Continue walking
        }, node);

        return FoundLockedPlaylist;
    }

    const size_t Index = _PlaylistManager->find_playlist_by_guid(node->Id);

    if (Index == SIZE_MAX)
        return false;

    const auto FilterMask = _PlaylistManager->playlist_lock_get_filter_mask(Index);

    return ((FilterMask & filterMask) != 0);
}

/// <summary>
/// Imports the nodes of the treeview from a file. The existing nodes are replaced.
/// </summary>
void playlist_uielement_t::Import(HWND hWnd)
{
    pfc::string FilePath;

    if (!::uGetOpenFileName(hWnd, "PlaylistTree files|*." NodesExtension "|", 0, NodesExtension, "Import tree nodes...", nullptr, FilePath, FALSE))
        return;

    std::string JSON;

    {
        std::string ErrorMessage;

        const HANDLE hFile = ::CreateFileA(FilePath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);

        if (hFile != INVALID_HANDLE_VALUE)
        {
            LARGE_INTEGER FileSize;

            if (::GetFileSizeEx(hFile, &FileSize) && (FileSize.QuadPart <= UINT32_MAX))
            {
                JSON.resize((size_t) FileSize.QuadPart);

                DWORD BytesRead = 0;

                if (!::ReadFile(hFile, JSON.data(), (DWORD) JSON.size(), &BytesRead, nullptr) || (BytesRead != JSON.size()))
                    ErrorMessage = msc::GetErrorMessage(msc::FormatText("Failed to read nodes from import file \"%s\"", FilePath.c_str()).c_str(), ::GetLastError());
            }
            else
                ErrorMessage = msc::GetErrorMessage(msc::FormatText("Failed to determine size of import file \"%s\"", FilePath.c_str()).c_str(), ::GetLastError());
        }
        else
            ErrorMessage = msc::GetErrorMessage(msc::FormatText("Failed to open import file \"%s\"", FilePath.c_str()).c_str(), ::GetLastError());

        if (hFile != INVALID_HANDLE_VALUE)
            ::CloseHandle(hFile);

        if (!ErrorMessage.empty())
        {
            ::MessageBoxA(hWnd, ErrorMessage.c_str(), STR_COMPONENT_NAME, MB_ICONERROR);

            return;
        }
    }

    try
    {
        if (!_TreeView.Clear())
            return;

        SetConfiguration(JSON.data(), JSON.size());

        HRESULT hr = InitImageList();

        if (FAILED(hr))
            Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to initialize image list: 0x%08X.", hr);

        // Deserialize the treeview.
        {
            DeserializeNodes(_State._Object);

            ResetAutoComplete();
        }

        // Select the active playlist.
        {
            const size_t Index = _PlaylistManager->get_active_playlist();

            if (Index != SIZE_MAX)
                SelectPlaylist(Index);
        }
    }
    catch (const std::exception & ex)
    {
        popup_message::g_show(msc::FormatText("Failed to parse imported configuration file:\n%s", ex.what()).c_str(), STR_COMPONENT_NAME, popup_message::icon_error);
    }
}

/// <summary>
/// Exports the nodes of the treeview to a file.
/// </summary>
void playlist_uielement_t::Export(HWND hWnd)
{
    pfc::string FilePath;

    if (!::uGetOpenFileName(hWnd, "PlaylistTree files|*." NodesExtension "|", 0, NodesExtension, "Export tree nodes...", nullptr, FilePath, TRUE))
        return;

    const auto JSON = GetConfiguration(true);

    {
        std::string ErrorMessage;

        const HANDLE hFile = ::CreateFileA(FilePath.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);

        if (hFile != INVALID_HANDLE_VALUE)
        {
            DWORD BytesWritten = 0;

            if (!::WriteFile(hFile, JSON.data(), (DWORD) JSON.size(), &BytesWritten, nullptr) || (BytesWritten != JSON.size()))
                ErrorMessage = msc::GetErrorMessage(msc::FormatText("Failed to write nodes to export file \"%s\"", FilePath.c_str()).c_str(), ::GetLastError());
        }
        else
            ErrorMessage = msc::GetErrorMessage(msc::FormatText("Failed to open export file \"%s\"", FilePath.c_str()).c_str(), ::GetLastError());

        if (hFile != INVALID_HANDLE_VALUE)
            ::CloseHandle(hFile);

        if (!ErrorMessage.empty())
            ::MessageBoxA(hWnd, ErrorMessage.c_str(), STR_COMPONENT_NAME, MB_ICONERROR);
    }
}

/// <summary>
/// Calculates the ideal height of the edit box.
/// </summary>
LONG playlist_uielement_t::CalculateEditHeight(HWND hWnd, HFONT hFont) noexcept
{
    HDC hDC = ::GetDC(hWnd);

    auto hOldFont = ::SelectObject(hDC, hFont);

    TEXTMETRIC tmFont = {};

    ::GetTextMetricsW(hDC, &tmFont);

    auto hSysFont = (HFONT) ::GetStockObject(SYSTEM_FONT);

    (void) ::SelectObject(hDC, hSysFont);

    TEXTMETRIC tmSysFont = {};

    ::GetTextMetricsW(hDC, &tmSysFont);

    (void) ::SelectObject(hDC, hOldFont);

    ::ReleaseDC(hWnd, hDC);

    const LONG Height = tmFont.tmHeight + (std::min(tmFont.tmHeight, tmSysFont.tmHeight) / 2) + (::GetSystemMetrics(SM_CYEDGE) * 2);

    return Height;
}

/// <summary>
/// Attaches AutoComplete to the specified edit control.
/// </summary>
HRESULT playlist_uielement_t::AttachAutoComplete(HWND hEdit) noexcept
{
    // Enumerates the node names for Auto Complete to display.
    _StringEnumerator = std::make_unique<string_enumerator_t>();

    CComPtr<IAutoComplete> ac;

    HRESULT hr = ::CoCreateInstance(CLSID_AutoComplete, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&ac));

    if (FAILED(hr))
        return hr;

    hr = ::SHAutoComplete(_EditBox, 0); // TODO: Use IAutoComplete2 for more control.

    if (FAILED(hr))
        return hr;

    hr = ac->Init(_EditBox, _StringEnumerator.get(), nullptr, nullptr);

    if (FAILED(hr))
        return hr;

    CComPtr<IAutoComplete2> ac2;

    hr = ac->QueryInterface(IID_PPV_ARGS(&ac2));

    if (SUCCEEDED(hr))
    {
        hr = ac2->SetOptions(ACO_AUTOSUGGEST | ACO_UPDOWNKEYDROPSLIST | ACO_NOPREFIXFILTERING);

        if (FAILED(hr))
            Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to set auto complete options: 0x%08X.", hr);

        hr = ac2->QueryInterface(IID_PPV_ARGS(&_ACDropDown));

        if (FAILED(hr))
            Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to get IAutoCompleteDropDown interface: 0x%08X.", hr);
    }
    else
        Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to get IAutoComplete2 interface: 0x%08X.", hr);

    return S_OK;
}

/// <summary>
/// Resets AutoComplete.
/// </summary>
void playlist_uielement_t::ResetAutoComplete() noexcept
{
    if (!_StringEnumerator)
        return;

    Log.AtDebug().Write(STR_COMPONENT_BASENAME " is resetting auto complete.");

    _StringEnumerator->Clear();

    _TreeView.Walk([&](node_t * node) -> bool
    {
        _StringEnumerator->AddItem(msc::UTF8ToWide(node->Name));

        return true; // Continue walking.
    });

    try { _EditBox.SetWindowTextW(L""); } catch (...) { }

    _StringEnumerator->FilterItems(L"");

    if (_ACDropDown)
        _ACDropDown->ResetEnumerator();
}

/// <summary>
/// Finds the position of a menu item in a menu.
/// </summary>
static int FindMenuItemPosition(HMENU hMenu, const std::wstring & menuName) noexcept
{
    const int Count = ::GetMenuItemCount(hMenu);

    for (int i = 0; i < Count; ++i)
    {
        wchar_t Name[64];

        MENUITEMINFOW mii =
        {
            .cbSize     = sizeof(mii),
            .fMask      = MIIM_STRING,
            .dwTypeData = Name,
            .cch        = _countof(Name),
        };

        if (!::GetMenuItemInfoW(hMenu, (UINT) i, TRUE, &mii))
            return -1;

        if (::wcscmp(Name, menuName.c_str()) == 0)
            return i;
    }

    return -1;
}

/// <summary>
/// Gets the file paths of the dropped files from the data object.
/// </summary>
static std::vector<std::wstring> GetFilePaths(IDataObject * dataObject)
{
    std::vector<std::wstring> FilePaths;

    if (dataObject == nullptr)
        return FilePaths;

    FORMATETC Format =
    {
        .cfFormat = CF_HDROP,
        .dwAspect = DVASPECT_CONTENT,
        .lindex   = -1,
        .tymed    = TYMED_HGLOBAL
    };

    STGMEDIUM Medium = { };

    if (FAILED(dataObject->GetData(&Format, &Medium)))
        return FilePaths;

    const HDROP hDrop = (HDROP) Medium.hGlobal;

    const UINT DropCount = ::DragQueryFileW(hDrop, 0xFFFFFFFF, nullptr, 0);

    for (UINT i = 0; i < DropCount; ++i)
    {
        const UINT Size = ::DragQueryFileW(hDrop, i, nullptr, 0);

        std::wstring FilePath(Size + 1, L'\0');

        ::DragQueryFileW(hDrop, i, FilePath.data(), Size + 1);

        FilePath.resize(Size);

        FilePaths.push_back(std::move(FilePath));
    }

    ::ReleaseStgMedium(&Medium);

    return FilePaths;
}

tracker_t<playlist_uielement_t> _UIElementTracker;
