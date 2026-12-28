
/** $VER: Preferences.cpp (2026.12.28) P. Stuer **/

#include "pch.h"

#include <sdk/preferences_page.h>

#include <helpers/atl-misc.h>
#include <helpers/DarkMode.h>

#include <format>
#include <ranges>
#include <cctype>

#include "PlaylistUIElement.h"
#include "Tracker.h"
#include "Resources.h"
#include "Preferences.h"
#include "SharedState.h"
#include "State.h"
#include "IconList.h"
#include "ImageList.h"
#include "Theme.h"
#include "TitleFormat.h"

#pragma hdrstop

/// <summary>
/// Implements the preferences page for the component.
/// </summary>
class preferences_t : public CDialogImpl<preferences_t>, public preferences_page_instance, public ui_config_callback
{
public:
    preferences_t(preferences_page_callback::ptr callback) : m_bMsgHandled(FALSE), _Callback(callback)
    {
        icon_list_t::Register(THIS_HINSTANCE);
    }

    virtual ~preferences_t() = default;

    enum
    {
        IDD = IDD_PREFERENCES
    };

    //! Called when user changes configuration of fonts.
    virtual void ui_fonts_changed()
    {
    }

    //! Called when user changes configuration of colors (also as a result of toggling dark mode). \n
    virtual void ui_colors_changed()
    {
    }

    #pragma region preferences_page_instance

    /// <summary>
    /// Returns a combination of preferences_state constants.
    /// </summary>
    virtual t_uint32 get_state() final
    {
        t_uint32 State = preferences_state::resettable | preferences_state::dark_mode_supported;

        if (HasChanged())
            State |= preferences_state::changed;

        return State;
    }

    /// <summary>
    /// Applies the changes to the preferences.
    /// </summary>
    virtual void apply() final
    {
        {
            auto * State = shared_state_t::Instance().Get();

            if (State == nullptr)
                return;

            _NewState._ImageSizeMap.insert_or_assign(_DPI, _ImageSize);

            *State = _NewState;
        }

        auto CurrentElement = _UIElementTracker.GetCurrent();

        if (CurrentElement != nullptr)
            CurrentElement->Refresh();

         OnChanged();
    }

    /// <summary>
    /// Resets this page's content to the default values. Does not apply any changes - lets user preview the changes before hitting "apply".
    /// </summary>
    virtual void reset() final
    {
        _NewState.Reset();

        InitializeControls();

        OnChanged();
    }

    #pragma endregion

    // WTL message map
    BEGIN_MSG_MAP_EX(preferences_t)
        MSG_WM_INITDIALOG(OnInitDialog)
        MSG_WM_DESTROY(OnDestroy)

    #ifdef _DEBUG
        MSG_WM_CTLCOLORDLG(OnCtlColorDlg)
    #endif

        COMMAND_HANDLER_EX(IDC_TEXT_FORMAT,             EN_CHANGE,      OnEditChange)
        COMMAND_HANDLER_EX(IDC_TOOL_TIP,                EN_CHANGE,      OnEditChange)
        COMMAND_HANDLER_EX(IDC_FILE_PATH,               EN_CHANGE,      OnEditChange)
        COMMAND_HANDLER_EX(IDC_IMAGE_SIZE,              EN_KILLFOCUS,   OnEditKillFocus)

        COMMAND_HANDLER_EX(IDC_NODE_TYPE,               CBN_SELCHANGE,  OnSelectionChange)
        COMMAND_HANDLER_EX(IDC_LOG_LEVEL,               CBN_SELCHANGE,  OnSelectionChange)

        COMMAND_HANDLER_EX(IDC_FILE_PATH_SELECT,        BN_CLICKED,     OnButtonClick)
        COMMAND_HANDLER_EX(IDC_QUICK_SEARCH,            BN_CLICKED,     OnButtonClick)
        COMMAND_HANDLER_EX(IDC_HSCROLLBAR,              BN_CLICKED,     OnButtonClick)
        COMMAND_HANDLER_EX(IDC_EXPAND_DROP_TARGET,      BN_CLICKED,     OnButtonClick)
        COMMAND_HANDLER_EX(IDC_ACTIVATE_DROP_TARGET,    BN_CLICKED,     OnButtonClick)
        COMMAND_HANDLER_EX(IDC_DRAW_NODE_IMAGES,        BN_CLICKED,     OnButtonClick)

        MSG_WM_NOTIFY(OnNotify);
    END_MSG_MAP()

private:
    /// <summary>
    /// Initializes the dialog.
    /// </summary>
    BOOL OnInitDialog(CWindow, LPARAM)
    {
        static const std::pair<int, const char *> Tips[] =
        {
            { IDC_TEXT_FORMAT, "Determines how the text of a tree node gets formatted using Title Formatting." },
            { IDC_TOOL_TIP, "Specifies Title Formatting for the tooltip displayed in the tree view." },

            { IDC_NODE_TYPE, "Determines for which node type the image will be selected." },
            { IDC_IMAGE_SIZE, "Specififies the size of the image in the tree view in pixels.\nThe default is 16 for a 16x16 image. The valid range is 16 to 256 pixels." },

            { IDC_FILE_PATH, "Determines which file will be used to create node images." },
            { IDC_FILE_PATH_SELECT, "Allows you to select the file using a standard Windows dialog box." },

            { IDC_IMAGE_LIST, "Selects the image for the selected node type from this list." },

            { IDC_QUICK_SEARCH, "Enable this setting to display the Quick Search text box at the bottom of the panel." },
            { IDC_HSCROLLBAR, "Enable this setting to display the horizontal scrollbar in the tree view when the node text becomes too long." },
            { IDC_EXPAND_DROP_TARGET, "Enable this setting to expand the drop target folder when dropping an item on it." },
            { IDC_ACTIVATE_DROP_TARGET, "Enable this setting to activate the drop target folder when dropping an item on it." },
            { IDC_DRAW_NODE_IMAGES, "Enable this setting to draw node images in the tree view." },

            // Component
            { IDC_LOG_LEVEL, "Sets the verbosity of the log information that gets written to the console." },
        };

        {
            const auto * State = shared_state_t::Instance().Get();

            if (State == nullptr)
            {
                Log.AtError().Write(STR_COMPONENT_NAME " is not able to show preferences: Protocol error.");

                return TRUE;
            }

            _NewState = *State;
        }

        {
            // Temporarily change DPI awareness for this thread.
            msc::scoped_dpi_awareness_t DPIAwareness(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

            _DPI = msc::GetMonitorDPI(m_hWnd);
        }

        _Theme.Initialize(m_hWnd, true);

        // Create the tooltip control.
        _ToolTipControl.Create(m_hWnd, nullptr, nullptr, TTS_ALWAYSTIP | TTS_NOANIMATE);

        if (_ToolTipControl.IsWindow())
        {
            _ToolTipControl.SetMaxTipWidth(200);

            ::SetWindowTheme(_ToolTipControl, _DarkMode ? L"DarkMode_Explorer" : nullptr, nullptr);

            for (const auto & [Id, Text] : Tips)
            {
                const auto hWnd = GetDlgItem(Id).m_hWnd;

                if (hWnd == nullptr)
                    continue;

                const auto TextW = msc::UTF8ToWide(Text);

                _ToolTipControl.AddTool(CToolInfo(TTF_IDISHWND | TTF_SUBCLASS, m_hWnd, (UINT_PTR) hWnd, nullptr, (LPWSTR) TextW.c_str()));
            }
        }

        _DarkMode.AddDialogWithControls(*this);

        InitializeControls();

        return FALSE;
    }

    /// <summary>
    /// Handles WM_DESTROY.
    /// </summary>
    void OnDestroy()
    {
        SendDlgItemMessageW(IDC_IMAGE_LIST, ILM_SETIMAGELIST, 0, 0);

        _ImageList.Reset();
    }

    #ifdef _DEBUG
    /// <summary>
    /// Returns a brush that the system uses to draw the dialog background. For layout debugging purposes.
    /// </summary>
    HBRUSH OnCtlColorDlg(HDC, HWND) const noexcept
    {
        return ::CreateSolidBrush(0xE8E8E8);
    }
    #endif

    /// <summary>
    /// Initializes the controls.
    /// </summary>
    void InitializeControls()
    {
        auto Scope = toggle_t(_IgnoreNotifications, true);

        _ImageSize = std::clamp(_NewState._ImageSize, (uint32_t) state_t::MinImageSize, (uint32_t) state_t::MaxImageSize);

        // Text Format
        {
            SetDlgItemTextW(IDC_TEXT_FORMAT, msc::UTF8ToWide(_NewState._TextFormat).c_str());
        }

        // Tool Tip
        {
            SetDlgItemTextW(IDC_TOOL_TIP, msc::UTF8ToWide(_NewState._ToolTipFormat).c_str());
        }

        // Node Type 
        {
            auto w = (CComboBox) GetDlgItem(IDC_NODE_TYPE);

            w.ResetContent();

            static const WCHAR * Labels[] = { L"Folder", L"Folder (Locked)", L"Folder (Frozen)", L"Playlist", L"Playlist (Playing)", L"Playlist (Locked)", L"Autoplaylist", L"Autoplaylist (Playing)" };

            assert(_countof(Labels) == ((size_t) ItemImage::Count));

            for (auto Label : Labels)
                w.AddString(Label);

            w.SetCurSel(0);

            _SelectedImage = ImageIndexToId(0);
        }

        // File Path and Icon Index
        {
            auto & Image = _NewState._Images[_SelectedImage];

            SetDlgItemTextW(IDC_FILE_PATH, msc::UTF8ToWide(Image._FilePath).c_str());

            UpdateIconList();
        }

        // Image Size
        {
            SetDlgItemTextW(IDC_IMAGE_SIZE, std::to_wstring(_ImageSize).c_str());
        }

        // Quick Search
        {
            SendDlgItemMessageW(IDC_QUICK_SEARCH, BM_SETCHECK, _NewState._UseQuickSearch);
        }

        // Horizontal Scrollbar
        {
            SendDlgItemMessageW(IDC_HSCROLLBAR, BM_SETCHECK, _NewState._UseHorizontalScrollbar);
        }

        // Expand Drop Target
        {
            SendDlgItemMessageW(IDC_EXPAND_DROP_TARGET, BM_SETCHECK, _NewState._ExpandDropTarget);
        }

        // Activate Drop Target
        {
            SendDlgItemMessageW(IDC_ACTIVATE_DROP_TARGET, BM_SETCHECK, _NewState._ActivateDropTarget);
        }

        // Draw Node Images
        {
            SendDlgItemMessageW(IDC_DRAW_NODE_IMAGES, BM_SETCHECK, _NewState._DrawNodeImages);
        }

        // Component
        {
            auto w = (CComboBox) GetDlgItem(IDC_LOG_LEVEL);

            w.ResetContent();

            int i = -1;

            for (const auto & Text : { L"Never", L"Fatal", L"Error", L"Warn", L"Info", L"Debug", L"Trace", L"Always", })
            {
                w.AddString(Text);

                if (++i == CfgLogLevel)
                    w.SetCurSel((int) i);
            }
        }
    }

    /// <summary>
    /// Handles an update of the selected item of a combo box.
    /// </summary>
    void OnSelectionChange(UINT, int id, CWindow w)
    {
        if (_IgnoreNotifications)
            return;

        auto cb = (CComboBox) w;

        const auto SelectedIndex = cb.GetCurSel();

        switch (id)
        {
            case IDC_NODE_TYPE:
            {
                _SelectedImage = ImageIndexToId(SelectedIndex);

                const auto & Image = _NewState._Images[_SelectedImage];

                {
                    auto Scope = toggle_t(_IgnoreNotifications, true);

                    SetDlgItemTextW(IDC_FILE_PATH, msc::UTF8ToWide(Image._FilePath).c_str());
                }

                UpdateIconList();
                break;
            }

            case IDC_LOG_LEVEL:
            {
                CfgLogLevel = (int64_t) SelectedIndex;

                Log.SetLevel((LogLevel) CfgLogLevel.get());

                return;
            }
        }

        OnChanged();
    }

    /// <summary>
    /// Handles a textbox change.
    /// </summary>
    void OnEditChange(UINT, int id, CWindow wnd)
    {
        if (_IgnoreNotifications)
            return;

        std::wstring Text;

        switch (id)
        {
            case IDC_TEXT_FORMAT:
            {
                auto Edit = (CEdit) wnd;

                {
                    Text.resize((size_t) Edit.GetWindowTextLengthW() + 1);

                    const auto Length = Edit.GetWindowTextW(Text.data(), (int) Text.size());

                    Text.resize((size_t) Length);

                    _NewState._TextFormat = msc::WideToUTF8(Text).c_str();
                }
                break;
            }

            case IDC_TOOL_TIP:
            {
                auto Edit = (CEdit) wnd;

                {
                    Text.resize((size_t) Edit.GetWindowTextLengthW() + 1);

                    const auto Length = Edit.GetWindowTextW(Text.data(), (int) Text.size());

                    Text.resize((size_t) Length);

                    _NewState._ToolTipFormat = msc::WideToUTF8(Text).c_str();
                }
                break;
            }

            case IDC_FILE_PATH:
            {
                auto Edit = (CEdit) wnd;

                auto & Image = _NewState._Images[_SelectedImage];

                {
                    Text.resize((size_t) Edit.GetWindowTextLengthW() + 1);

                    const auto Length = Edit.GetWindowTextW(Text.data(), (int) Text.size());

                    Text.resize((size_t) Length);

                    Image._FilePath  = msc::WideToUTF8(Text).c_str();
                    Image._IconIndex = 0;
                }

                UpdateIconList();
                break;
            }
        }

        OnChanged();
    }

    /// <summary>
    /// Handles a textbox change.
    /// </summary>
    void OnEditKillFocus(UINT, int id, CWindow wnd)
    {
        if (_IgnoreNotifications)
            return;

        if (id == IDC_IMAGE_SIZE)
        {
            auto Edit = (CEdit) wnd;

            {
                std::wstring Text(32, '\0');

                Edit.GetWindowTextW(Text.data(), (int) Text.size());

                _ImageSize = std::clamp((uint32_t) _wtoi(Text.c_str()), state_t::MinImageSize, state_t::MaxImageSize);

                // Convert the number back to text in case it got clamped.
                Text = std::to_wstring(_ImageSize);

                const auto CaretIndex = Edit.GetCaretIndex();

                {
                    auto Scope = toggle_t(_IgnoreNotifications, true);

                    Edit.SetWindowTextW(Text.c_str());
                }

                Edit.SetCaretIndex(CaretIndex);
            }

            UpdateIconList();
        }

        OnChanged();
    }

    /// <summary>
    /// Handles a click on a button.
    /// </summary>
    void OnButtonClick(UINT, int id, CWindow w) noexcept
    {
        if (_IgnoreNotifications)
            return;

        switch (id)
        {
            case IDC_FILE_PATH_SELECT:
            {
                const auto Edit = (CEdit) GetDlgItem(IDC_FILE_PATH);

                std::wstring FilePath;

                FilePath.resize((size_t) Edit.GetWindowTextLengthW() + 1);

                const auto Length = Edit.GetWindowTextW(FilePath.data(), (int) FilePath.size());

                FilePath.resize((size_t) Length);

                if (msc::OpenFileDialog(m_hWnd, { { L"All files (*.*)", L"*.*" }}, 0, L"dll", L"Choose the icon file...", msc::GetFullPath(FilePath).c_str(), FilePath))
                    SetDlgItemTextW(IDC_FILE_PATH, FilePath.c_str());
                break;
            }

            case IDC_QUICK_SEARCH:
            {
                _NewState._UseQuickSearch = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
                break;
            }

            case IDC_HSCROLLBAR:
            {
                _NewState._UseHorizontalScrollbar = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
                break;
            }

            case IDC_EXPAND_DROP_TARGET:
            {
                _NewState._ExpandDropTarget = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
                break;
            }

            case IDC_ACTIVATE_DROP_TARGET:
            {
                _NewState._ActivateDropTarget = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
                break;
            }

            case IDC_DRAW_NODE_IMAGES:
            {
                _NewState._DrawNodeImages = (bool) SendDlgItemMessageW(id, BM_GETCHECK);
                break;
            }
        }

        OnChanged();
    }

    /// <summary>
    /// Handles notifications from custom controls.
    /// </summary>
    LRESULT OnNotify(int id, NMHDR * nmhd) noexcept
    {
        if (_IgnoreNotifications)
            return FALSE;

        if (nmhd->idFrom != IDC_IMAGE_LIST)
            return FALSE;

        if (nmhd->code != ILN_SELCHANGE)
            return FALSE;

        const auto Index = SendDlgItemMessageW(IDC_IMAGE_LIST, ILM_GETSELECTEDITEM);

        if (Index == -1)
            return FALSE;

        auto & Image = _NewState._Images[_SelectedImage];

        Image._IconIndex = (uint32_t) Index;

        OnChanged();

        return TRUE;
    }

    /// <summary>
    /// Tells the host that our state has changed to enable/disable the apply button appropriately.
    /// </summary>
    void OnChanged() noexcept
    {
        _Callback->on_state_changed();
    }

    /// <summary>
    /// Returns whether our dialog content is different from the current configuration (whether the apply button should be enabled or not)
    /// </summary>
    bool HasChanged() noexcept
    {
        const auto * State = shared_state_t::Instance().Get();

        if (State == nullptr)
            return false;

        // Text Format
        {
            if (_NewState._TextFormat != State->_TextFormat)
                return true;
        }

        // Text Format
        {
            if (_NewState._ToolTipFormat != State->_ToolTipFormat)
                return true;
        }

        // File Path and Icon Index
        {
            for (size_t i = 0; i < (size_t) ItemImage::Count; ++i)
            {
                const auto & OldImage = State->_Images[i];
                const auto & NewImage = _NewState._Images[i];

                if (NewImage._FilePath != OldImage._FilePath || NewImage._IconIndex != OldImage._IconIndex)
                    return true;
            }
        }

        // Image Size
        {
            if (_ImageSize != State->_ImageSize)
                return true;
        }

        // Quick Search
        {
            if (_NewState._UseQuickSearch != State->_UseQuickSearch)
                return true;
        }

        // Horizontal scrollbar
        {
            if (_NewState._UseHorizontalScrollbar != State->_UseHorizontalScrollbar)
                return true;
        }

        // Expand drop target
        {
            if (_NewState._ExpandDropTarget != State->_ExpandDropTarget)
                return true;
        }

        // Activate drop target
        {
            if (_NewState._ActivateDropTarget != State->_ActivateDropTarget)
                return true;
        }

        // Draw node images
        {
            if (_NewState._DrawNodeImages != State->_DrawNodeImages)
                return true;
        }

        return false;
    }

    /// <summary>
    /// Updates the icon list.
    /// </summary>
    void UpdateIconList()
    {
        auto Scope = toggle_t(_IgnoreNotifications, true);

        const auto & Image = _NewState._Images[_SelectedImage];

        // Create the file path.
        pfc::string Text;

        HRESULT hr = title_formatter_t::Evaluate(Image._FilePath, nullptr, GUID_NULL, Text);

        if (FAILED(hr))
            Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to evaluate \"%s\": 0x%08X", Image._FilePath.c_str(), hr);

        const auto FilePath = SUCCEEDED(hr) ? Text.c_str() : Image._FilePath;

        HWND hIconList = GetDlgItem(IDC_IMAGE_LIST);

        if (hIconList == nullptr)
            return;

        // Disable the image size text box and clear the icon list when no file path is specfied.
        {
            const bool HasFilePath = !Image._FilePath.empty() && !FilePath.empty();

            ::EnableWindow(GetDlgItem(IDC_IMAGE_SIZE), HasFilePath);

            if (!HasFilePath)
            {
                // Detach the image list from the control.
                ::SendMessageW(hIconList, ILM_SETIMAGELIST, 0, 0);

                _ImageList.Reset();
                _ImageListFilePath.clear();

                return;
            }
        }

        // Create the image list, if necessary.
        {
            int Width = 0, Height = 0;

            if (_ImageList != nullptr)
            {
                if (!::ImageList_GetIconSize(_ImageList, &Width, &Height))
                {
                    Width  = 0;
                    Height = 0;
                }
            }

            const bool AreEqual = (Width == (int) _ImageSize) && std::ranges::equal(FilePath, _ImageListFilePath, std::equal_to<>{}, [](unsigned char c) { return std::tolower(c); }, [](unsigned char c) { return std::tolower(c); });

            if (!AreEqual)
            {
                // Detach the image list from the control.
                ::SendMessageW(hIconList, ILM_SETIMAGELIST, 0, 0);

                _ImageList = image_list_factory_t::Create(FilePath, _ImageSize);

                if (_ImageList == nullptr)
                    Log.AtWarn().Write("Failed to create image list from \"%s\": 0x%08X", FilePath.c_str(), ::GetLastError());

                _ImageListFilePath = FilePath;
            }
        }

        // Send the image list to the control. Note: We retain ownership of the image list.
        {
            ::SendMessageW(hIconList, ILM_SETIMAGELIST, 0, (LPARAM) _ImageList.Get());

            const int Count = (_ImageList != nullptr) ? ::ImageList_GetImageCount(_ImageList.Get()) : 0;

            if (Count > 0)
            {
                const uint32_t Index = (Image._IconIndex < (uint32_t) Count) ? Image._IconIndex : 0;

                ::SendMessageW(hIconList, ILM_SELECTITEM, (WPARAM) Index, 0);
            }
        }
    }

    /// <summary>
    /// UI helper function to map a combo box index to an image Id.
    /// </summary>
    size_t ImageIndexToId(int imageIndex) const noexcept
    {
        static const ItemImage Map[] =
        {
            ItemImage::Folder,
            ItemImage::FolderLocked,
            ItemImage::FolderFrozen,

            ItemImage::Playlist,
            ItemImage::PlaylistPlaying,
            ItemImage::PlaylistLocked,

            ItemImage::AutoPlaylist,
            ItemImage::AutoPlaylistPlaying,
        };

        assert(_countof(Map) == ((size_t) ItemImage::Count));

        if (imageIndex < 0 || imageIndex >= (int) _countof(Map))
            return (size_t) ItemImage::Folder;

        return (size_t) Map[imageIndex];
    }

private:
    const preferences_page_callback::ptr _Callback;

    size_t _SelectedImage = 0;
    bool _IgnoreNotifications = false;

    state_t _NewState;

    std::string _ImageListFilePath; // The file path of the last loaded image list.
    imagelist_t _ImageList;

    fb2k::CDarkModeHooks _DarkMode;
    CToolTipCtrl _ToolTipControl;

    UINT _DPI;
    uint32_t _ImageSize;
};

#pragma region PreferencesPage

/// <summary>
/// preferences_page_impl<> helper deals with instantiation of our dialog; inherits from preferences_page_v3.
/// </summary>
class PreferencesPage : public preferences_page_impl<preferences_t>
{
public:
    virtual ~PreferencesPage() = default;

    const char * get_name()
    {
        return STR_COMPONENT_NAME;
    }

    GUID get_guid()
    {
        return GUID_PREFERENCES;
    }

    GUID get_parent_guid()
    {
        return guid_display;
    }
};

static preferences_page_factory_t<PreferencesPage> _Factory;

#pragma endregion
