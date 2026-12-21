
/** $VER: DropTarget.h (2026.12.21) P. Stuer - Implements an OLE2 drop target **/

#pragma once

#include <ole2.h>
#include <shlobj.h>
#include <shobjidl.h> // For IDropTargetHelper

#include "Resources.h"
#include "Log.h"

class playlist_uielement_t;

/// <summary>
/// Implements an OLE2 drop target.
/// </summary>
class drop_target_t : public IDropTarget
{
public:
    drop_target_t(HWND hWnd, playlist_uielement_t * uiElement) noexcept : _hWnd(hWnd), _UIElement(uiElement)
    {
        HRESULT hr = ::CoCreateInstance(CLSID_DragDropHelper, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&_DragDropHelper));

        if (!SUCCEEDED(hr))
            Log.AtWarn().Write(STR_COMPONENT_BASENAME " failed to create shell drag/drop helper: 0x%08X", hr);
    }

    drop_target_t(const drop_target_t &) = delete;
    drop_target_t(drop_target_t &&) = delete;

    drop_target_t & operator=(const drop_target_t &) = delete;
    drop_target_t & operator=(drop_target_t &&) = delete;

    virtual ~drop_target_t() noexcept
    {
        if (_DragDropHelper != nullptr)
        {
            _DragDropHelper->Release();
            _DragDropHelper = nullptr;
        }
    }

    // IUnknown
    STDMETHODIMP QueryInterface(REFIID riid, void ** ppv) noexcept final;
    STDMETHODIMP_(ULONG) AddRef() noexcept final;
    STDMETHODIMP_(ULONG) Release() noexcept final;

    // IDropTarget
    STDMETHODIMP DragEnter(IDataObject * dataObject, DWORD keyState, POINTL pt, DWORD * effect) noexcept final;
    STDMETHODIMP DragOver(DWORD keyState, POINTL pt, DWORD* effect) noexcept final;
    STDMETHODIMP DragLeave() noexcept final;
    STDMETHODIMP Drop(IDataObject * dataObject, DWORD keyState, POINTL pt, DWORD * effect) noexcept final;

private:
    void ExamineDataObject(IDataObject * dataObject) const;

private:
    LONG _ReferenceCount = 1;

    HWND _hWnd;
    playlist_uielement_t * _UIElement;

    IDropTargetHelper * _DragDropHelper = nullptr; // Allows drop targets to display a drag image while the image is over the target window. Exposed by the Shell's drag-image manager. It is not implemented by applications.
};
