
/** $VER: CUIElement.cpp (2026.12.28) P. Stuer **/

#include "pch.h"

#include "CUIElement.h"
#include "CUIColorClient.h"
#include "CUIFontClient.h"

#include "Resources.h"
#include "Theme.h"

#pragma hdrstop

namespace uie
{

static uie::window_factory<cui_element_t> _CUIElementFactory;

static cui::colours::client::factory<cui_color_client_t> _CUIColorClientFactory;
static cui::fonts::client::factory<cui_font_client_t> _CUIFontClientFactory;

/// <summary>
/// Creates or transfers the window.
/// </summary>
HWND cui_element_t::create_or_transfer_window(HWND hParent, const window_host_ptr & newHost, const ui_helpers::window_position_t & position)
{
    if (!::IsWindow(hParent) || !newHost.is_valid())
        return nullptr;

    if (*this == nullptr)
    {
        CRect r;

        position.convert_to_rect(r);

        if (Create(hParent, r, 0, WS_CHILD, 0) == nullptr)
            return nullptr;
    }
    else
    {
        const HWND hOldParent = ::GetParent(m_hWnd);
        const BOOL WasVisible = ::IsWindowVisible(m_hWnd);

        ShowWindow(SW_HIDE);

        ::SetLastError(ERROR_SUCCESS);

        if ((::SetParent(m_hWnd, hParent) == nullptr) && (::GetLastError() != ERROR_SUCCESS))
        {
            if (WasVisible)
                ShowWindow(SW_SHOW);

            return nullptr;
        }

        if (!SetWindowPos(NULL, position.x, position.y, (int) position.cx, (int) position.cy, (UINT) (SWP_NOZORDER | (WasVisible ? SWP_SHOWWINDOW : SWP_HIDEWINDOW))))
        {
            ::SetParent(m_hWnd, hOldParent);

            if (WasVisible)
                ShowWindow(SW_SHOW);

            return nullptr;
        }

        if (_Host.is_valid())
            _Host->relinquish_ownership(*this);
    }

    _hParent = hParent;
    _Host    = newHost;

    if (!_IsColorClientRegistered)
    {
        auto Client = &_CUIColorClientFactory.get_static_instance();

        if (Client != nullptr)
            Client->_Element = this;
    }

    if (!_IsFontClientRegistered)
    {
        auto Client = &_CUIFontClientFactory.get_static_instance();

        if (Client != nullptr)
            Client->_Element = this;
    }

    _Theme.Initialize(m_hWnd, false);

    return *this;
}

/// <summary>
/// Destroys the window.
/// </summary>
void cui_element_t::destroy_window()
{
    if (::IsWindow(m_hWnd))
        ::DestroyWindow(m_hWnd);

    _Host.release();
    _hParent = nullptr;
}

/// <summary>
/// Sets the instance configuration data.
/// </summary>
void cui_element_t::set_config(stream_reader * stream, size_t size, abort_callback & abortHandler)
{
    std::vector<uint8_t> Config(size);

    stream->read(Config.data(), size, abortHandler);

    SetConfiguration((const char *) Config.data(), Config.size());
}

/// <summary>
/// Gets the instance configuration data.
/// </summary>
void cui_element_t::get_config(stream_writer * stream, abort_callback & abortHandler) const
{
    const auto Config = GetConfiguration(false);

    stream->write_string_raw(Config.c_str(), abortHandler);
}

/// <summary>
/// Gets the colors.
/// </summary>
void cui_element_t::GetColors() noexcept
{
    cui::colours::helper Helper(GUID_UI_ELEMENT); // Use pfc::guid_null for Global

    _Theme.SetWindowColor               (Helper.get_colour(cui::colours::colour_background));
    _Theme.SetWindowTextColor           (Helper.get_colour(cui::colours::colour_text));

    _Theme.SetSelectionColor            (Helper.get_colour(cui::colours::colour_selection_background));
    _Theme.SetSelectionTextColor        (Helper.get_colour(cui::colours::colour_selection_text));

    _Theme.SetInactiveSelectionColor    (Helper.get_colour(cui::colours::colour_inactive_selection_background));
    _Theme.SetInactiveSelectionTextColor(Helper.get_colour(cui::colours::colour_inactive_selection_text));

    _Theme.SetHighlightColor            (Helper.get_colour(cui::colours::colour_selection_background));
    _Theme.SetHighlightTextColor        (Helper.get_colour(cui::colours::colour_selection_text));
}

/// <summary>
/// Gets the fonts.
/// </summary>
void cui_element_t::GetFonts() noexcept
{
    cui::fonts::helper Helper(GUID_UI_ELEMENT); // Use pfc::guid_null for Global

    _Theme.SetPlaylistFont(Helper.get_font());
}

/// <summary>
/// Forward the foobar2000 keyboard shortcuts.
/// </summary>
bool cui_element_t::ProcessKeyboardShortcut(WPARAM key) noexcept
{
    if (!_Host.is_valid())
        return false;

    if (!_Host->get_keyboard_shortcuts_enabled())
        return false;

    return uie::window::g_process_keydown_keyboard_shortcuts(key);
}

}
