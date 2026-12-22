
/** $VER: TreeViewSubClass.h (2026.12.22) P. Stuer **/

#pragma once

#define NOMINMAX

#include <SDKDDKVer.h>
#include <Windows.h>
#include <CommCtrl.h>

#include <algorithm>

#define NM_MCLICK ((0U-9999U))

/// <summary>
/// Subclasses a TreeView control.
/// </summary>
class treeview_subclass_t
{
public:
    treeview_subclass_t() = default;

    treeview_subclass_t(const treeview_subclass_t &) = delete;
    treeview_subclass_t(treeview_subclass_t &&) = delete;

    treeview_subclass_t & operator=(const treeview_subclass_t &) = delete;
    treeview_subclass_t & operator=(treeview_subclass_t &&) = delete;

    ~treeview_subclass_t()
    {
        Detach(_hWnd);
    }

    /// <summary>
    /// Attaches an existing tree view control.
    /// </summary>
    void Attach(HWND hWnd)
    {
        if (hWnd == _hWnd)
            return;

        Detach(_hWnd);

        if (hWnd == NULL)
            return;

        if (!::SetWindowSubclass(hWnd, &treeview_subclass_t::WndProc, (UINT_PTR) this, (DWORD_PTR) this))
            return;

        _hWnd = hWnd;
        _WheelDelta = 0;
    }

    /// <summary>
    /// Detaches an existing tree view control.
    /// </summary>
    void Detach(HWND hWnd)
    {
        if ((hWnd == NULL) || (hWnd != _hWnd))
            return;

        ::RemoveWindowSubclass(hWnd, &treeview_subclass_t::WndProc, (UINT_PTR) this);

        _hWnd = NULL;
        _WheelDelta = 0;
    }

private:
    /// <summary>
    /// Handles Windows messages.
    /// </summary>
    static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam, UINT_PTR idSubclass, DWORD_PTR refData)
    {
        const auto This = (treeview_subclass_t *) refData;

        // Shift + mouse wheel scrolls horizontally; ordinary wheel scrolling is unchanged.
        if (msg == WM_MOUSEWHEEL)
        {
            if ((GET_KEYSTATE_WPARAM(wParam) & MK_SHIFT) != 0)
            {
                SCROLLINFO si =
                {
                    .cbSize = sizeof(si),
                    .fMask  = SIF_RANGE | SIF_PAGE | SIF_POS
                };

                if (::GetScrollInfo(hWnd, SB_HORZ, &si) && (si.nPage != 0) && (si.nMax - std::max((int) si.nPage - 1, 0) > si.nMin))
                {
                    // Respect the system-configured mouse wheel scrolling speed.
                    UINT ScrollLines = 3;

                    ::SystemParametersInfoW(SPI_GETWHEELSCROLLLINES, 0, &ScrollLines, 0);

                    This->_WheelDelta += GET_WHEEL_DELTA_WPARAM(wParam);

                    while (This->_WheelDelta >= WHEEL_DELTA)
                    {
                        if (ScrollLines == WHEEL_PAGESCROLL)
                            ::SendMessageW(hWnd, WM_HSCROLL, MAKEWPARAM(SB_PAGELEFT, 0), 0);
                        else
                        for (UINT i = 0; i < ScrollLines; ++i)
                            ::SendMessageW(hWnd, WM_HSCROLL, MAKEWPARAM(SB_LINELEFT, 0), 0);

                        This->_WheelDelta -= WHEEL_DELTA;
                    }

                    while (This->_WheelDelta <= -WHEEL_DELTA)
                    {
                        if (ScrollLines == WHEEL_PAGESCROLL)
                            ::SendMessageW(hWnd, WM_HSCROLL, MAKEWPARAM(SB_PAGERIGHT, 0), 0);
                        else
                        for (UINT i = 0; i < ScrollLines; ++i)
                            ::SendMessageW(hWnd, WM_HSCROLL, MAKEWPARAM(SB_LINERIGHT, 0), 0);

                        This->_WheelDelta += WHEEL_DELTA;
                    }

                    return 0;
                }
            }

            This->_WheelDelta = 0;
        }
        else

        // Send a middle mouse button click notification.
        if (msg == WM_MBUTTONUP)
        {
            const NMHDR nmhd
            {
                .hwndFrom = hWnd,
                .idFrom   = (UINT_PTR) ::GetWindowLongPtrW(hWnd, GWLP_ID),
                .code     = NM_MCLICK
            };

            ::SendMessageW(::GetParent(hWnd), WM_NOTIFY, (WPARAM) nmhd.idFrom, (LPARAM) &nmhd);

            return 0;
        }
        else

        if (msg == WM_NCDESTROY)
        {
            // Remove the subclass before the window is destroyed.
            ::RemoveWindowSubclass(hWnd, &treeview_subclass_t::WndProc, idSubclass);

            This->_hWnd = NULL;
            This->_WheelDelta = 0;
        }
        return ::DefSubclassProc(hWnd, msg, wParam, lParam);
    }

private:
    HWND _hWnd = NULL;
    int _WheelDelta = 0;
};
