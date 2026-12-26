
/** $VER: DUIElement.cpp (2026.12.26) P. Stuer - Implements Default User Interface support **/

#include "pch.h"

#include "DUIElement.h"
#include "Theme.h"

#pragma warning(push, 0)
#include <helpers/BumpableElem.h>
#pragma warning(pop)

#pragma hdrstop

namespace
{

/// <summary>
/// Initializes a new instance.
/// </summary>
dui_element_t::dui_element_t(ui_element_config::ptr data, ui_element_instance_callback::ptr callback) : m_callback(callback)
{
    set_configuration(data);
}

#pragma region ui_element_instance interface

/// <summary>
/// Retrieves the name of the element.
/// </summary>
void dui_element_t::g_get_name(pfc::string_base & name) noexcept
{
    name = STR_COMPONENT_NAME;
}

/// <summary>
/// Retrieves the description of the element.
/// </summary>
const char * dui_element_t::g_get_description() noexcept
{
    return STR_COMPONENT_DESCRIPTION;
}

/// <summary>
/// Retrieves the GUID of the element.
/// </summary>
GUID dui_element_t::g_get_guid() noexcept
{
    return uielement_t::GetGUID();
}

/// <summary>
/// Retrieves the subclass GUID of the element.
/// </summary>
GUID dui_element_t::g_get_subclass() noexcept
{
    return ui_element_subclass_utility;
}

/// <summary>
/// Retrieves the default configuration of the element.
/// </summary>
ui_element_config::ptr dui_element_t::g_get_default_configuration() noexcept
{
    const auto Config = GetDefaultConfiguration();

    return ui_element_config::g_create(g_get_guid(), Config.c_str(), Config.size());
}

/// <summary>
/// Initializes the element's windows.
/// </summary>
void dui_element_t::initialize_window(HWND hWndParent) noexcept
{
    constexpr DWORD Style   = WS_CHILD | WS_CLIPCHILDREN | WS_CLIPSIBLINGS;
    constexpr DWORD ExStyle = 0;

    this->Create(hWndParent, nullptr, nullptr, Style, ExStyle);

    _Theme.Initialize(m_hWnd, true);
}

/// <summary>
/// Sets the instance configuration data.
/// </summary>
void dui_element_t::set_configuration(ui_element_config::ptr config) noexcept
{
    ui_element_config_parser Parser(config);

    SetConfiguration((const char *) config->get_data(), config->get_data_size());
}

/// <summary>
/// Gets the instance configuration data.
/// </summary>
ui_element_config::ptr dui_element_t::get_configuration() noexcept
{
    const auto Config = GetConfiguration(false);

    return ui_element_config::g_create(g_get_guid(), Config.c_str(), Config.size());
}

/// <summary>
/// Used by the host to notify the element about various events.
/// See ui_element_notify_* GUIDs for possible "what" parameter; meaning of other parameters depends on the "what" value.
/// Container classes should dispatch all notifications to their children.
/// </summary>
void dui_element_t::notify(const GUID & what, t_size param1, const void * param2, t_size param2Size)
{
    if (what == ui_element_notify_colors_changed)
        OnColorsChanged();
    else
    if (what == ui_element_notify_font_changed)
        OnFontsChanged();
}

/// <summary>
/// Gets the colors.
/// </summary>
void dui_element_t::GetColors() noexcept
{
    _Theme.SetWindowColor               ((COLORREF) m_callback->query_std_color(ui_color_background));
    _Theme.SetWindowTextColor           ((COLORREF) m_callback->query_std_color(ui_color_text));

    _Theme.SetSelectionColor            ((COLORREF) m_callback->query_std_color(ui_color_selection));
    _Theme.SetSelectionTextColor        (fb2k::isDarkMode() ? RGB(255, 255, 255) : (COLORREF) m_callback->query_std_color(ui_color_text)); // Don't use fb2k::CCoreDarkModeHooks.

    _Theme.SetInactiveSelectionColor    ((COLORREF) m_callback->query_std_color(ui_color_selection));
    _Theme.SetInactiveSelectionTextColor((COLORREF) m_callback->query_std_color(ui_color_text));

    _Theme.SetHighlightColor            ((COLORREF) m_callback->query_std_color(ui_color_highlight));
    _Theme.SetHighlightTextColor        (fb2k::isDarkMode() ? RGB(255, 255, 255) : (COLORREF) m_callback->query_std_color(ui_color_text)); // Don't use fb2k::CCoreDarkModeHooks.
}

/// <summary>
/// Gets the fonts.
/// </summary>
void dui_element_t::GetFonts() noexcept
{
    _Theme.SetPlaylistFont(m_callback->query_font_ex(ui_font_playlists));
}

static service_factory_single_t<ui_element_impl_withpopup<dui_element_t>> _Factory;

#pragma endregion

}
