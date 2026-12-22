
/** $VER: FolderManager.cpp (2026.12.21) P. Stuer **/

#include "pch.h"

#include "FolderManager.h"

#include <map>
#include <unordered_set>

#pragma hdrstop

const GUID folder_manager_t::class_guid = { 0x5746f1d2, 0xec43, 0x4cc6, { 0x8e, 0x58, 0x92, 0xcf, 0x2b, 0xf4, 0xa0, 0x49 } };

struct GUIDLess
{
    bool operator()(const GUID & l, const GUID & r) const noexcept
    {
        return std::memcmp(&l, &r, sizeof(GUID)) < 0;
    }
};

/// <summary>
/// Implements the folder manager service.
/// </summary>
class folder_manager_impl : public folder_manager_t
{
public:
    folder_manager_impl() = default;

    folder_manager_impl(const folder_manager_impl &) = delete;
    folder_manager_impl(folder_manager_impl &&) = delete;

    folder_manager_impl & operator=(const folder_manager_impl &) = delete;
    folder_manager_impl & operator=(folder_manager_impl &&) = delete;

    virtual ~folder_manager_impl() = default;

    /// <summary>
    /// Creates a new folder with a default name.
    /// </summary>
    HRESULT CreateFolder() noexcept final
    {
        GUID Id;

        HRESULT hr = ::CoCreateGuid(&Id);

        if (FAILED(hr))
            return hr;

        try
        {
            return CreateFolder(Id, "New Folder");
        }
        catch (const std::bad_alloc &)
        {
            return E_OUTOFMEMORY;
        }
    }

    /// <summary>
    /// Creates a new folder.
    /// </summary>
    HRESULT CreateFolder(const GUID & id, const std::string & name) noexcept final
    {
        try
        {
            const auto Result = _Items.try_emplace(id, name);

            if (!Result.second)
                return HRESULT_FROM_WIN32(ERROR_ALREADY_EXISTS);

            for (auto Callback : _Callbacks)
                Callback->OnFolderCreated(id, name);

            return S_OK;
        }
        catch (const std::bad_alloc &)
        {
            return E_OUTOFMEMORY;
        }
        catch (...)
        {
            return E_FAIL;
        }
    }

    /// <summary>
    /// Gets the name of the specified folder.
    /// </summary>
    HRESULT GetFolderName(const GUID & id, std::string & name) const noexcept final
    {
        auto Iter = _Items.find(id);

        if (Iter == _Items.end())
        {
            name.clear();

            return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);
        }

        try
        {
            name = Iter->second.Name;

            return S_OK;
        }
        catch (const std::bad_alloc &)
        {
            return E_OUTOFMEMORY;
        }
    }

    /// <summary>
    /// Sets the name of the specified folder.
    /// </summary>
    HRESULT SetFolderName(const GUID & id, const std::string & newName) noexcept final
    {
        auto Iter = _Items.find(id);

        if (Iter == _Items.end())
            return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);

        if (Iter->second.Name == newName)
            return S_FALSE;

        try
        {
            const std::string OldName = Iter->second.Name;

            Iter->second.Name = newName;

            for (auto Callback : _Callbacks)
                Callback->OnFolderRenamed(id, OldName, newName);

            return S_OK;
        }
        catch (const std::bad_alloc &)
        {
            return E_OUTOFMEMORY;
        }
    }

    /// <summary>
    /// Removes the specified folder.
    /// </summary>
    HRESULT RemoveFolder(const GUID & id) noexcept final
    {
        auto Iter = _Items.find(id);

        if (Iter == _Items.end())
            return HRESULT_FROM_WIN32(ERROR_NOT_FOUND);

        for (auto Callback : _Callbacks)
            Callback->OnFolderRemoving(id);

        _Items.erase(id);

        for (auto Callback : _Callbacks)
            Callback->OnFolderRemoved(id);

        return S_OK;
    }

    /// <summary>
    /// Returns the number of folders.
    /// </summary>
    HRESULT GetFolderCount(uint32_t & count) const noexcept final
    {
        count = (uint32_t) _Items.size();

        return S_OK;
    }

    /// <summary>
    /// Registers a callback.
    /// </summary>
    HRESULT RegisterCallback(folder_manager_callback_t * callback) noexcept final
    {
        if (callback == nullptr)
            return E_POINTER;

        try
        {
            return _Callbacks.insert(callback).second ? S_OK : S_FALSE;
        }
        catch (const std::bad_alloc &)
        {
            return E_OUTOFMEMORY;
        }
        catch (...)
        {
            return E_FAIL;
        }
    }

    /// <summary>
    /// Unregisters a callback.
    /// </summary>
    HRESULT UnregisterCallback(folder_manager_callback_t * callback) noexcept final
    {
        if (callback == nullptr)
            return E_POINTER;

        return (_Callbacks.erase(callback) != 0) ? S_OK : S_FALSE;
    }

private:
    std::map<GUID, folder_t, GUIDLess> _Items;
    std::unordered_set<folder_manager_callback_t *> _Callbacks;
};

FB2K_SERVICE_FACTORY(folder_manager_impl);
