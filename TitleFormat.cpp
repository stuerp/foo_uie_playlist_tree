
/** $VER: TitleFormat.cpp (2026.12.23) P. Stuer **/

#include "pch.h"

#include "TitleFormat.h"

using namespace msc;

#pragma hdrstop

namespace
{

enum class field_t
{
    node_name,
    node_item_count,
    node_item_count_locale,
    node_is_folder,
    node_is_locked,
    node_lock_name,
    playlist_duration,
    playlist_duration_locale,
    playlist_duration_natural,
    playlist_size,
    playlist_size_locale,
    playlist_size_natural,
    fb2k_path,
    fb2k_component_path,
    fb2k_profile_path,
};

}

/// <summary>
/// Evaluates a foobar2000 Title Format script.
/// </summary>
HRESULT title_formatter_t::Evaluate(const std::string & script, const playlist_tree_view_t * treeView, const GUID id, pfc::string & result) noexcept
{
    try
    {
        service_ptr_t<titleformat_object> tfo;

        static_api_ptr_t<titleformat_compiler>()->compile_safe_ex(tfo, script.c_str());

        custom_titleformat_hook_t Hook(treeView, id);

        tfo->run(&Hook, result, nullptr);

        return S_OK;
    }
    catch (...)
    {
        return E_FAIL;
    }
}

/// <summary>
/// Returns the value of a Title Format field.
/// </summary>
bool custom_titleformat_hook_t::process_field(titleformat_text_out * out, const char * name, t_size size, bool & isFound)
{
    const size_t Index = _PlaylistManager->find_playlist_by_guid(_Id);

    const bool IsFolder = (Index == SIZE_MAX);

    static const std::unordered_map<std::string_view, field_t> Dispatcher =
    {
        { "node_name",                 field_t::node_name },
        { "node_item_count",           field_t::node_item_count },
        { "node_item_count_locale",    field_t::node_item_count_locale },
        { "node_is_folder",            field_t::node_is_folder },
        { "node_is_locked",            field_t::node_is_locked },
        { "node_lock_name",            field_t::node_lock_name },
        { "playlist_duration",         field_t::playlist_duration },
        { "playlist_duration_locale",  field_t::playlist_duration_locale },
        { "playlist_duration_natural", field_t::playlist_duration_natural },
        { "playlist_size",             field_t::playlist_size },
        { "playlist_size_locale",      field_t::playlist_size_locale },
        { "playlist_size_natural",     field_t::playlist_size_natural },
        { "fb2k_path",                 field_t::fb2k_path },
        { "fb2k_component_path",       field_t::fb2k_component_path },
        { "fb2k_profile_path",         field_t::fb2k_profile_path },
    };

    if (auto it = Dispatcher.find(std::string_view(name, size)); it != Dispatcher.end())
    {
        switch (it->second)
        {
            /** Component specific variables **/

            case field_t::node_name:
            {
                pfc::string Text;

                if (IsFolder)
                {
                    std::string Name;

                    _FolderManager->GetFolderName(_Id, Name);

                    Text = Name.c_str();
                }
                else
                    _PlaylistManager->playlist_get_name(Index, Text);

                out->write(titleformat_inputtypes::unknown, Text);

                isFound = true;

                return true;
            }

            case field_t::node_item_count:
            {
                size_t ItemCount;

                if (IsFolder)
                    ItemCount = (_TreeView != nullptr) ? _TreeView->GetChildCount(_Id) : SIZE_MAX;
                else
                    ItemCount = _PlaylistManager->playlist_get_item_count(Index);

                if (ItemCount == SIZE_MAX)
                    return false;

                char Text[32] = { };

                ::_i64toa_s((int64_t) ItemCount, Text, _countof(Text), 10);

                out->write(titleformat_inputtypes::unknown, Text);

                isFound = true;

                return true;
            }

            case field_t::node_item_count_locale:
            {
                size_t ItemCount;

                if (IsFolder)
                    ItemCount = (_TreeView != nullptr) ? _TreeView->GetChildCount(_Id) : SIZE_MAX;
                else
                    ItemCount = _PlaylistManager->playlist_get_item_count(Index);

                if (ItemCount == SIZE_MAX)
                    return false;

                out->write(titleformat_inputtypes::unknown, msc::WideToUTF8(_Locale.FormatNumber((int64_t) ItemCount)).c_str());

                isFound = true;

                return true;
            }

            case field_t::node_is_folder:
            {
                if (!IsFolder)
                    return false;

                out->write_int(titleformat_inputtypes::unknown, 1);

                isFound = true;

                return true;
            }

            case field_t::node_is_locked:
            {
                if (IsFolder)
                    return false;

                const auto Value = (_PlaylistManager->playlist_lock_get_filter_mask(Index) != 0) ? 1 : 0;

                out->write_int(titleformat_inputtypes::unknown, Value);

                isFound = true;

                return true;
            }

            case field_t::node_lock_name:
            {
                if (IsFolder)
                    return false;

                if (_PlaylistManager->playlist_lock_get_filter_mask(Index) == 0)
                    return false;

                pfc::string LockName;

                if (!_PlaylistManager->playlist_lock_query_name(Index, LockName))
                    return false;

                out->write(titleformat_inputtypes::unknown, LockName.c_str());

                isFound = true;

                return true;
            }

            case field_t::playlist_duration:
            {
                if (IsFolder)
                    return false;

                const auto Seconds = GetPlaylistDuration(Index);

                if (Seconds < 0.)
                    return false;

                char Text[32] = { };

                ::_i64toa_s((int64_t) Seconds, Text, _countof(Text), 10);

                out->write(titleformat_inputtypes::unknown, Text);

                isFound = true;

                return true;
            }

            case field_t::playlist_duration_locale:
            {
                if (IsFolder)
                    return false;

                const auto Seconds = GetPlaylistDuration(Index);

                if (Seconds < 0.)
                    return false;

                out->write(titleformat_inputtypes::unknown, msc::WideToUTF8(_Locale.FormatNumber((int64_t) Seconds)).c_str());

                isFound = true;

                return true;
            }

            case field_t::playlist_duration_natural:
            {
                if (IsFolder)
                    return false;

                const auto Seconds = GetPlaylistDuration(Index);

                if (!std::isfinite(Seconds) || (Seconds < 0.) || (Seconds >= 18'446'744'073'709'551'616.))
                    return false;

                constexpr uint64_t SECS_PER_WEEK = 604'800;
                constexpr uint64_t SECS_PER_DAY  =  86'400;
                constexpr uint64_t SECS_PER_HOUR =   3'600;
                constexpr uint64_t SECS_PER_MIN  =      60;

                auto Remaining = (uint64_t) Seconds;

                const auto Weeks       = Remaining / SECS_PER_WEEK; Remaining %= SECS_PER_WEEK;
                const auto Days        = Remaining / SECS_PER_DAY;  Remaining %= SECS_PER_DAY;
                const auto Hours       = Remaining / SECS_PER_HOUR; Remaining %= SECS_PER_HOUR;
                const auto Minutes     = Remaining / SECS_PER_MIN;
                const auto SecondsPart = Remaining % SECS_PER_MIN;

                std::ostringstream oss;

                if (Weeks > 0)
                    oss << Weeks << 'w';

                if (Days > 0)
                {
                    if (Weeks > 0)
                        oss << ' ';

                    oss << Days << 'd';
                }

                if ((Hours > 0) || (Minutes > 0) || (SecondsPart > 0) || ((Weeks == 0) && (Days == 0)))
                {
                    if ((Weeks > 0) || (Days > 0))
                        oss << ' ';

                    std::locale Locale(""); // User default Windows locale.

                    oss << std::format(Locale, "{:02L}:{:02L}:{:02}", Hours, Minutes, SecondsPart);
                }

                out->write(titleformat_inputtypes::unknown, oss.str().c_str());

                isFound = true;

                return true;
            }

            case field_t::playlist_size:
            {
                if (IsFolder)
                    return false;

                const auto Size = GetPlaylistSize(Index);

                if ((int64_t) Size < 0)
                    return false;

                char Text[32] = { };

                ::_i64toa_s((int64_t) Size, Text, _countof(Text), 10);

                out->write(titleformat_inputtypes::unknown, Text);

                isFound = true;

                return true;
            }

            case field_t::playlist_size_locale:
            {
                if (IsFolder)
                    return false;

                const auto Size = GetPlaylistSize(Index);

                if ((int64_t) Size < 0)
                    return false;

                out->write(titleformat_inputtypes::unknown, msc::WideToUTF8(_Locale.FormatNumber((int64_t) Size)).c_str());

                isFound = true;

                return true;
            }

            case field_t::playlist_size_natural:
            {
                if (IsFolder)
                    return false;

                auto Size = GetPlaylistSize(Index);

                if ((int64_t) Size < 0)
                    return false;

                std::string Text;
                std::locale Locale(""); // User default Windows locale.

                constexpr uint64_t TB = 1'099'511'627'776;
                constexpr uint64_t GB =     1'073'741'824;
                constexpr uint64_t MB =         1'048'576;
                constexpr uint64_t KB =             1'024;

                if (Size >= TB)
                    Text = std::format(Locale, "{:.3Lf} TB", (double) Size / TB);
                else
                if (Size >= GB)
                    Text = std::format(Locale, "{:.3Lf} GB", (double) Size / GB);
                else
                if (Size >= MB)
                    Text = std::format(Locale, "{:.3Lf} MB", (double) Size / MB);

                else
                if (Size >= KB)
                    Text = std::format(Locale, "{:.3Lf} KB", (double) Size / KB);
                else
                    Text = std::format(Locale, "{:L} bytes", Size);

                out->write(titleformat_inputtypes::unknown, Text.c_str());

                isFound = true;

                return true;
            }

            /** Common foobar2000 variables **/

            case field_t::fb2k_path:
            {
                pfc::string Path;

                ::uGetModuleFileName(NULL, Path);

                Path = pfc::string_directory(Path);

                out->write(titleformat_inputtypes::unknown, Path);

                isFound = true;

                return true;
            }

            case field_t::fb2k_component_path:
            {
                pfc::string Path;

                ::uGetModuleFileName(core_api::get_my_instance(), Path);

                Path = pfc::string_directory(Path);

                out->write(titleformat_inputtypes::unknown, Path);

                isFound = true;

                return true;
            }

            case field_t::fb2k_profile_path:
            {
                pfc::string Path = core_api::get_profile_path();

                Path = foobar2000_io::filesystem::g_get_native_path(Path);

                out->write(titleformat_inputtypes::unknown, Path);

                isFound = true;

                return true;
            }
        }
    }

    /** Windows environment variables **/

    {
        std::string Name = "%"; Name.append(name, size); Name += "%";

        pfc::string Path = ExpandEnvironmentStrings(Name.c_str()).c_str();

        out->write(titleformat_inputtypes::unknown, Path);

        isFound = true;

        return true;
    }
}

/// <summary>
/// Expands the environment variables in the specified string.
/// </summary>
std::string custom_titleformat_hook_t::ExpandEnvironmentStrings(const std::string & src) noexcept
{
    try
    {
        const DWORD Size = ::ExpandEnvironmentStringsA(src.c_str(), nullptr, 0);

        if (Size == 0)
            return src;

        std::string Dst;

        Dst.resize(Size);

        const DWORD Result = ::ExpandEnvironmentStringsA(src.c_str(), (LPSTR) Dst.data(), Size);

        if ((Result == 0) || (Result > Size))
            return src;

        Dst.resize(Result - 1);

        return Dst;
    }
    catch (...)
    {
        return src;
    }
}

/// <summary>
/// Gets the duration of a playlist in seconds.
/// </summary>
double custom_titleformat_hook_t::GetPlaylistDuration(size_t index) const noexcept
{
    if (_IsDurationCached)
        return _CachedDuration;

    auto OptimalThreadCount = std::thread::hardware_concurrency();

    if (OptimalThreadCount == 0)
        OptimalThreadCount = 1;

    metadb_handle_list Handles;

    _PlaylistManager->playlist_get_all_items(index, Handles);

    _CachedDuration = metadb_handle_list_helper::calc_total_duration_v2(Handles, OptimalThreadCount, fb2k::noAbort);
    _IsDurationCached = true;

    return _CachedDuration;
}

/// <summary>
/// Gets the size of a playlist in bytes.
/// </summary>
t_filesize custom_titleformat_hook_t::GetPlaylistSize(size_t index) const noexcept
{
    if (_IsSizeCached)
        return _CachedSize;

    metadb_handle_list Handles;

    _PlaylistManager->playlist_get_all_items(index, Handles);

    _CachedSize = metadb_handle_list_helper::calc_total_size(Handles, true);
    _IsSizeCached = true;

    return _CachedSize;
}
