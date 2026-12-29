
/** $VER: HostHook.h (2026.12.29) P. Stuer **/

#pragma once

#include <SDKDDKVer.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX

#include <Windows.h>

#include <cassert>

constexpr UINT UM_NOTIFY_COMPONENT = WM_APP + 1;

/// <summary>
/// Installs a message hook to get notifications about movements of the host window.
/// </summary>
class host_hook_t
{
public:
    explicit host_hook_t(HWND hwnd, HWND hWndTarget) : _hwnd(hwnd), _hWndTarget(hWndTarget)
    {
        assert(hwnd); assert(hWndTarget); assert(_This == nullptr);

        const DWORD ThreadId = ::GetWindowThreadProcessId(hwnd, nullptr);

        // This implementation requires the owning UI thread.
        assert(ThreadId == ::GetCurrentThreadId());

        _This = this;

        _hHook = ::SetWindowsHookExW(WH_CALLWNDPROC, HookProc, nullptr, ThreadId);

        if (!_hHook)
            _This = nullptr;
    }

    host_hook_t(const host_hook_t &) = delete;

    host_hook_t& operator=(const host_hook_t &) = delete;

    ~host_hook_t()
    {
        if (_hHook)
            ::UnhookWindowsHookEx(_hHook);

        if (_This == this)
            _This = nullptr;
    }

private:
    static LRESULT CALLBACK HookProc(int code, WPARAM wParam, LPARAM lParam)
    {
        if ((code == HC_ACTION) && _This)
        {
            const auto * cwd = (const CWPSTRUCT *) lParam;

            if (cwd->hwnd == _This->_hwnd)
            {
                switch (cwd->message)
                {
                    case WM_EXITSIZEMOVE:
                    {
                        // Send a notification when the user stops moving the window.
                        ::PostMessageW(_This->_hWndTarget, UM_NOTIFY_COMPONENT, 0, 0);
                        break;
                    }

                    case WM_WINDOWPOSCHANGED:
                    {
                        if (!_This->_NotifyComponent)
                            break;

                        const auto * wp = (const WINDOWPOS *) cwd->lParam;

                        if (wp->flags & SWP_NOMOVE)
                            break;

                        ::PostMessageW(_This->_hWndTarget, UM_NOTIFY_COMPONENT, 0, 0);

                        // Only send a notification for the first WM_WINDOWPOSCHANGED.
                        _This->_NotifyComponent = false;
                        break;
                    }
                }
            }
        }

        return ::CallNextHookEx(nullptr, code, wParam, lParam);
    }

    HWND _hwnd = nullptr;
    HWND _hWndTarget = nullptr;
    HHOOK _hHook = nullptr;
    bool _NotifyComponent = true;

    inline static thread_local host_hook_t * _This = nullptr;
};
