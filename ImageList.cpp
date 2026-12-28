
/** $VER: ImageList.cpp (2026.12.28) P. Stuer **/

#include "pch.h"

#include "ImageList.h"
#include "RAII.h"
#include "Log.h"
#include "WIC.h"

#include <wrl/client.h>

using namespace Microsoft::WRL;

#pragma hdrstop

/// <summary>
/// Creates an image list from the icons in the specified file.
/// </summary>
HIMAGELIST image_list_factory_t::Create(const std::string & filePath, uint32_t iconSize, uint32_t maxIcons)
{
    HIMAGELIST hImageList = nullptr;

    #pragma warning(disable: 6388) // 'THIS_HINSTANCE' might not be '0': this does not adhere to the specification for the function 'ExtractIconW'.

    const std::wstring FilePath = msc::UTF8ToWide(filePath);

    msc::module_t Module(FilePath, true);

    if (Module)
    {
        if (maxIcons == UINT32_MAX)
            maxIcons = ::ExtractIconExW(FilePath.c_str(), -1, nullptr, nullptr, 0);

        hImageList = ::ImageList_Create((int) iconSize, (int) iconSize, ILC_COLOR32 | ILC_MASK, (int) maxIcons, 0);

        if (hImageList == nullptr)
            return nullptr;

        for (uint32_t i = 0; i < maxIcons; ++i)
        {
            HICON hIcon = nullptr;

            const UINT Extracted = ::ExtractIconExW(FilePath.c_str(), (int) i, &hIcon, nullptr, 1);

            if (Extracted != 1 || hIcon == nullptr)
            {
                if (hIcon != nullptr)
                    ::DestroyIcon(hIcon);

                break; // No more icons available
            }

            const int Index = ::ImageList_ReplaceIcon(hImageList, -1, hIcon);

            ::DestroyIcon(hIcon);

            if (Index == -1)
                break;
        }
    }
    else
    {
        hImageList = ::ImageList_Create((int) iconSize, (int) iconSize, ILC_COLOR32 | ILC_MASK, (int) 1, 0);

        if (hImageList == nullptr)
            return nullptr;

        static_api_ptr_t<wic_t> WIC;

        HBITMAP hBitmap = nullptr;

        HRESULT hr = WIC->Load(FilePath, iconSize, iconSize, &hBitmap);

        if (SUCCEEDED(hr) && (hBitmap != nullptr))
            ::ImageList_Add(hImageList, hBitmap, nullptr);

        if (hBitmap != nullptr)
            ::DeleteObject(hBitmap);
    }

    if (hImageList != nullptr)
    {
        if (::ImageList_GetImageCount(hImageList) == 0)
        {
            ::ImageList_Destroy(hImageList);

            return nullptr;
        }
    }

    return hImageList;
}

/// <summary>
/// Gets the number of icons in a module.
/// </summary>
uint32_t image_list_factory_t::GetIconCount(HMODULE hModule) noexcept
{
    #pragma warning(disable: 5039) // 'EnumResourceTypesW': pointer or reference to potentially throwing function passed to 'extern "C"' function under -EHc. Undefined behavior may occur if this function throws an exception.
    #pragma warning(disable: 6387) // 'type' could be '0':  this does not adhere to the specification for the function 'EnumResourceNamesW'.

    struct context_t
    {
        HMODULE hModule;
        uint32_t IconCount;
    } Context =
    {
        .hModule = hModule
    };

    ::EnumResourceTypesW(hModule, (ENUMRESTYPEPROCW) [](HMODULE hModule, LPWSTR type, LONG_PTR lParam) -> BOOL
    {
        if (type != RT_GROUP_ICON)
            return TRUE; // Continue enumeration

        auto Context = (context_t *) lParam;

        ::EnumResourceNamesW(Context->hModule, type, (ENUMRESNAMEPROCW) [](HMODULE hModule, LPCWSTR type, LPWSTR name, LONG_PTR lParam) -> BOOL
        {
            auto Context = (context_t *) lParam;

            ++Context->IconCount;

            return TRUE;
        }, lParam);

        return FALSE;
    }, (LONG_PTR) &Context);

    return Context.IconCount;
}
