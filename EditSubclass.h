
/** $VER: EditSubclass.h (2026.12.23) P. Stuer **/

#pragma once

#define NOMINMAX

#include <SDKDDKVer.h>
#include <Windows.h>
#include <CommCtrl.h>

#pragma comment(lib, "Comctl32.lib")

/// <summary>
/// Subclasses an Edit control.
/// </summary>
class edit_subclass_t
{
public:
    edit_subclass_t() = default;

    /// <summary>
    /// Attaches an existing edit control.
    /// </summary>
    void Attach(HWND hWnd)
    {
        if (hWnd == NULL)
            return;

        if ((_hWnd != NULL) && (_hWnd != hWnd))
            return;

        if (::SetWindowSubclass(hWnd, &edit_subclass_t::WndProc, 0, (DWORD_PTR) this))
            _hWnd = hWnd;
    }

    /// <summary>
    /// Detaches an existing edit control.
    /// </summary>
    void Detach(HWND hWnd)
    {
        if ((hWnd == NULL) || (_hWnd != hWnd))
            return;

        if (::RemoveWindowSubclass(hWnd, &edit_subclass_t::WndProc, 0))
            _hWnd = NULL;
    }

private:
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR uIdSubclass, DWORD_PTR dwRefData)
    {
        const auto This = (edit_subclass_t *) dwRefData;

        if (msg == WM_GETDLGCODE)
            // Request all keyboard input so the Edit control doesn't swallow Enter/Escape. We need it to control the AutoComplete drop down.
            return DLGC_WANTALLKEYS | ::DefSubclassProc(hWnd, msg, wParam, lParam);

        if (msg == WM_NCDESTROY)
            This->Detach(hWnd);

        return ::DefSubclassProc(hWnd, msg, wParam, lParam);
    }

private:
    HWND _hWnd = NULL;
};
