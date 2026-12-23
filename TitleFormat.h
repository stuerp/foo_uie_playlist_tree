
/** $VER: TitleFormat.h (2026.12.23) P. Stuer - Implements a custom hook to expand title formatting **/

#pragma once

#define NOMINMAX

#include <SDKDDKVer.h>
#include <Windows.h>

#undef ExpandEnvironmentStrings

#include <string>

#include <sdk/foobar2000-lite.h>
#include <sdk/titleformat.h>

#include <libmsc.h>

#include "FolderManager.h"
#include "PlaylistTreeView.h"

/// <summary>
/// Implements a title formatter.
/// </summary>
class title_formatter_t
{
private:
    title_formatter_t();

public:
    static HRESULT Evaluate(const std::string & script, const playlist_tree_view_t * treeView, const GUID id, pfc::string & result) noexcept;
};

/// <summary>
/// Implements a title format hook.
/// </summary>
class custom_titleformat_hook_t : public titleformat_hook
{
public:
    custom_titleformat_hook_t(const playlist_tree_view_t * treeView, const GUID & id) : _TreeView(treeView), _Id(id)
    {
        _Locale._NumberFormat.NumDigits = 0; // Set number of decimat digits.
    }

    virtual ~custom_titleformat_hook_t() noexcept { }

    bool process_field(titleformat_text_out * out, const char * name, t_size size, bool & isFound) override final;

    bool process_function(titleformat_text_out * out, const char * name, t_size nameSize, titleformat_hook_function_params * parameters, bool & isFound) override final
    {
        return false;
    }

private:
    static std::string ExpandEnvironmentStrings(const std::string & src) noexcept;

    double GetPlaylistDuration(size_t index) const noexcept;
    t_filesize GetPlaylistSize(size_t index) const noexcept;

private:
    static_api_ptr_t<playlist_manager_v5> _PlaylistManager;
    static_api_ptr_t<folder_manager_t> _FolderManager;

    const playlist_tree_view_t * _TreeView;
    const GUID & _Id;

    mutable bool _IsDurationCached = false;
    mutable double _CachedDuration = 0.;

    mutable bool _IsSizeCached = false;
    mutable t_filesize _CachedSize = 0;

    locale_t _Locale;
};
