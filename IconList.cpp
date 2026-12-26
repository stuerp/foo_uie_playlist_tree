
/** $VER: IconList.cpp (2026.12.26) P. Stuer **/

#include "pch.h"

#include "IconList.h"

#include "Theme.h"

#pragma hdrstop

#define IDC_LISTVIEW  100

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace icon_list_t
{

/// <summary>
/// Registers the control.
/// </summary>
bool Register(HINSTANCE hInstance) noexcept
{
    const WNDCLASSEXW wcx =
    {
        .cbSize        = sizeof(wcx),
        .style         = CS_HREDRAW | CS_VREDRAW,
        .lpfnWndProc   = WndProc,
        .hInstance     = hInstance,
        .hCursor       = ::LoadCursorW(NULL, IDC_ARROW),
        .lpszClassName = WC_ICON_LIST
    };

    return (::RegisterClassExW(&wcx) != 0);
}

}

struct instance_t
{
    HWND hListView = NULL;
    HIMAGELIST hImageList = NULL;

    int IconSize = 16;
};

constexpr int xPadding = 2;
constexpr int yPadding = 2;

/// <summary>
/// 
/// </summary>
LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            auto Instance = new(std::nothrow) instance_t();

            if (Instance == nullptr)
                return -1;

            ::SetWindowLongPtrW(hWnd, GWLP_USERDATA, (LONG_PTR) Instance);

            {
                const DWORD Styles   = WS_CHILD | WS_VISIBLE | LVS_ICON | LVS_SHAREIMAGELISTS | LVS_SHOWSELALWAYS | LVS_SINGLESEL;
                const DWORD ExStyles = WS_EX_CLIENTEDGE;

                Instance->hListView = ::CreateWindowExW(ExStyles, WC_LISTVIEW, L"", Styles, 0, 0, 0, 0, hWnd, (HMENU) IDC_LISTVIEW, ::GetModuleHandleW(NULL), NULL);

                if (Instance->hListView == NULL)
                {
                    ::SetWindowLongPtrW(hWnd, GWLP_USERDATA, 0);
                    delete Instance;

                    return -1;
                }

                ListView_SetExtendedListViewStyle(Instance->hListView, LVS_EX_DOUBLEBUFFER | LVS_EX_FLATSB);

                ::SetWindowTheme(Instance->hListView, ui_config_manager::get()->is_dark_mode() ? L"DarkMode_Explorer" : L"Explorer", nullptr);
            }

            return 0;
        }

        // Release per-window instance data.
        case WM_NCDESTROY:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            ::SetWindowLongPtrW(hWnd, GWLP_USERDATA, 0);

            delete Instance;

            break;
        }

        case WM_SIZE:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            if (Instance == nullptr)
                return FALSE;

            const LONG Width  = LOWORD(lParam);
            const LONG Height = HIWORD(lParam);

            ::MoveWindow(Instance->hListView, 0, 0, Width, Height, TRUE);

            return 0;
        }

        case WM_SETFOCUS:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            if (Instance == nullptr)
                return FALSE;

            ::SetFocus(Instance->hListView); // Forward the focus.

            return 0;
        }

        case WM_NOTIFY:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            if (Instance == nullptr)
                return FALSE;

            const auto * nmhd = (NMHDR *) lParam;

            if ((nmhd->idFrom != IDC_LISTVIEW) || (nmhd->hwndFrom != Instance->hListView))
                return FALSE;

            switch (nmhd->code)
            {
                case NM_CUSTOMDRAW:
                {
                    const auto * lvcd = (NMLVCUSTOMDRAW *) lParam;

                    const auto hListView = lvcd->nmcd.hdr.hwndFrom;
                    const auto hDC       = lvcd->nmcd.hdc;

                    switch (lvcd->nmcd.dwDrawStage)
                    {
                        case CDDS_PREPAINT:
                        {
                            // Draw the control background ourselves because a light/dark switch is not handled by fb2k::CCoreDarkModeHooks.
                            {
                                const RECT & rcItem = lvcd->nmcd.rc;

                                ::FillRect(hDC, &rcItem, _Theme.GetWindowBrush());
                            }

                            return CDRF_NOTIFYITEMDRAW; // Request item-specific notifications.
                        }

                        case CDDS_ITEMPREPAINT:
                        {
                            const RECT & rcItem = lvcd->nmcd.rc;

                            // ListView_GetItemState(hListView, (int) lvcd->nmcd.dwItemSpec, LVIS_SELECTED); // Don't use CDIS_SELECTED (see https://learn.microsoft.com/en-us/windows/win32/api/commctrl/ns-commctrl-nmcustomdraw)
                            LVITEMW lvi
                            {
                                .mask      = LVIF_STATE | LVIF_IMAGE,
                                .iItem     = (int) lvcd->nmcd.dwItemSpec,
                                .stateMask = LVIS_SELECTED | LVIS_DROPHILITED | LVIS_FOCUSED,
                            };

                            if (!ListView_GetItem(hListView, &lvi))
                                return CDRF_SKIPDEFAULT;

                            const auto IsSelected    = ((lvi.state & LVIS_SELECTED) != 0);
                            const auto IsHighlighted = ((lvi.state & LVIS_DROPHILITED) != 0);
                            const auto IsFocused     = ((lvi.state & LVIS_FOCUSED) != 0);

                            const auto IsHot         = ((lvcd->nmcd.uItemState & CDIS_HOT) != 0);

                            // Draw the background.
                            if (IsSelected)
                            {
                                const auto & hBrush = _Theme.GetHighlightBrush();

                                ::FillRect(hDC, &rcItem, hBrush);

                                // Draw the focus rectangle.
                                if (IsFocused)
                                {
                                    auto & hPen = _Theme.GetHighlightPen();

                                    auto hOldBrush = ::SelectObject(hDC, hBrush);
                                    auto hOldPen   = ::SelectObject(hDC, hPen);

                                    ::RoundRect(hDC, rcItem.left, rcItem.top, rcItem.right, rcItem.bottom, 2, 2);

                                    ::SelectObject(hDC, hOldPen);
                                    ::SelectObject(hDC, hOldBrush);
                                }
                            }
                            else
                            if (IsHot || IsHighlighted)
                            {
                                const auto & hBrush = _Theme.GetHighlightBrush();

                                ::FillRect(hDC, &rcItem, hBrush);
                            }

                            if ((Instance->hImageList != NULL) && (lvi.iImage >= 0))
                                ::ImageList_Draw(Instance->hImageList, lvi.iImage, hDC, rcItem.left + xPadding, rcItem.top + yPadding, ILD_NORMAL);

                            return CDRF_SKIPDEFAULT; // Skip all other stages because we've drawn the complete item.
                        }
                    }
                    break;
                }

                case LVN_ITEMCHANGED:
                {
                    const auto nmlv = (NMLISTVIEW *) nmhd;

                    if ((nmlv->uChanged & LVIF_STATE) && !(nmlv->uOldState & LVIS_SELECTED) && (nmlv->uNewState & LVIS_SELECTED))
                    {
                        // Notify the parent only of the selection change, not the deselection.
                        const NMHDR nh
                        {
                            .hwndFrom = hWnd,
                            .idFrom   = (UINT_PTR) ::GetWindowLongPtrW(hWnd, GWLP_ID),
                            .code     = ILN_SELCHANGE
                        };

                        ::SendMessageW(::GetParent(hWnd), WM_NOTIFY, (WPARAM) nh.idFrom, (LPARAM) &nh);
                    }

                    break;
                }
            }
            break;
        }

        case ILM_ADDITEM:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            if (Instance == nullptr)
                return FALSE;

            const LVITEM lvi =
            {
                .mask   = LVIF_IMAGE,
                .iItem  = (int) lParam,
                .iImage = (int) lParam,
            };

            if (ListView_InsertItem(Instance->hListView, &lvi) == -1)
                return FALSE;

            return TRUE;
        }

        case ILM_SELECTITEM:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            if (Instance == nullptr)
                return FALSE;

            // Validate the index of the new item.
            const auto NewIndex = (int) wParam;

            if ((NewIndex < 0) || (NewIndex >= ListView_GetItemCount(Instance->hListView)))
                return FALSE;

            // Deselect the old item.
            const int OldIndex = ListView_GetNextItem(Instance->hListView, -1, (LPARAM) LVNI_SELECTED);

            if (OldIndex == NewIndex)
                return TRUE;

            if (OldIndex != -1)
                ListView_SetItemState(Instance->hListView, OldIndex, 0, LVIS_FOCUSED | LVIS_SELECTED);

            // Select the new item.
            ListView_SetItemState(Instance->hListView, NewIndex, LVIS_FOCUSED | LVIS_SELECTED, LVIS_FOCUSED | LVIS_SELECTED);

            if (!ListView_EnsureVisible(Instance->hListView, NewIndex, FALSE))
                return FALSE;

            return TRUE;
        }

        case ILM_GETSELECTEDITEM:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            if (Instance == nullptr)
                return -1;

            const int Index = ListView_GetNextItem(Instance->hListView, -1, (LPARAM) LVNI_SELECTED);

            return Index;
        }

        case ILM_SETIMAGELIST:
        {
            const auto Instance = (instance_t *) ::GetWindowLongPtrW(hWnd, GWLP_USERDATA);

            if (Instance == nullptr)
                return FALSE;

            {
                const auto hImageList = (HIMAGELIST) lParam; // The parent remains owner of the image list.

                if (hImageList == NULL)
                {
                    ListView_DeleteAllItems(Instance->hListView);
                    ListView_SetImageList(Instance->hListView, NULL, LVSIL_NORMAL);

                    Instance->hImageList = NULL;
                    Instance->IconSize = 16;

                    return TRUE;
                }

                int cx, cy;

                if (!::ImageList_GetIconSize(hImageList, &cx, &cy))
                    return FALSE;

                Instance->IconSize = std::max(cx, cy);

                ListView_DeleteAllItems(Instance->hListView);

                Instance->hImageList = hImageList;
            }

            {
                ListView_SetImageList(Instance->hListView, Instance->hImageList, LVSIL_NORMAL); // Required for correct layout calculations

                const LVTILEVIEWINFO lvtvi =
                {
                    .cbSize   = sizeof(lvtvi),
                    .dwMask   = /*LVTVIM_COLUMNS |*/ LVTVIM_TILESIZE,
                    .dwFlags  = LVTVIF_FIXEDSIZE,
                    .sizeTile = { Instance->IconSize + (xPadding * 4), Instance->IconSize + (yPadding * 3) },
//                  .cLines   = 0
                };

                if (!ListView_SetTileViewInfo(Instance->hListView, &lvtvi))
                    return FALSE;

                if (ListView_SetView(Instance->hListView, LV_VIEW_TILE) != 1)
                    return FALSE;
            }

            {
                LRESULT Result = TRUE;

                const int ImageCount = ::ImageList_GetImageCount(Instance->hImageList);

                LVITEM lvi =
                {
                    .mask = LVIF_IMAGE,
                };

                for (int i = 0; i < ImageCount; ++i)
                {
                    lvi.iItem  =
                    lvi.iImage = i;

                    if (ListView_InsertItem(Instance->hListView, &lvi) == -1)
                    {
                        Result = FALSE;

                        break;
                    }
                }

                return Result;
            }
        }
    }

    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}
