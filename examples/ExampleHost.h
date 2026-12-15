#pragma once

// Shared Win32 host for the examples: window, message loop, Context and platform.

#if !defined(NOMINMAX)
#    define NOMINMAX
#endif

#include <cstddef>
#include <cstdint>
#include <malloc.h>

#include <ReZeroGui/Platform/Win32Impl.h>
#include <ReZeroGui/ReZeroGui.h>

namespace ExampleHost {

    /// Allocator handed to the context: Context asks for aligned blocks, so use the CRT pair.
    struct Allocator {
        void *allocate(std::size_t size, std::size_t alignment) noexcept {
            return ::_aligned_malloc(size, alignment);
        }

        void deallocate(void *pointer) noexcept { ::_aligned_free(pointer); }
    };

    namespace Detail {

        inline ReZeroGui::Context *context = nullptr;
        inline void *backend = nullptr;
        inline void (*resizeBackend)(void *, std::uint32_t, std::uint32_t) = nullptr;

        /// Per-monitor DPI awareness v2 when available, process default otherwise.
        inline void declareDpiAwareness() noexcept {
            const HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
            if (user32 != nullptr) {
                using SetProcessDpiAwarenessContextFn = BOOL(WINAPI *)(DPI_AWARENESS_CONTEXT);
                const auto setContext = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
                    reinterpret_cast<void *>(::GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
                if (setContext != nullptr) {
                    // -4 == DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2. Spelled out so
                    // the helper builds against SDKs that predate the macro.
                    const auto perMonitorV2 =
                        static_cast<DPI_AWARENESS_CONTEXT>(reinterpret_cast<void *>(-4));
                    if (setContext(perMonitorV2) != FALSE) {
                        return;
                    }
                }
            }
            ::SetProcessDPIAware();
        }

        inline LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
            if (context != nullptr && ReZeroGui::Platform::handleMessage(*context, message, wParam, lParam)) {
                return 0;
            }

            switch (message) {
            case WM_SIZE: {
                const auto width = static_cast<std::uint32_t>(LOWORD(lParam));
                const auto height = static_cast<std::uint32_t>(HIWORD(lParam));
                if (width != 0 && height != 0 && backend != nullptr && resizeBackend != nullptr) {
                    resizeBackend(backend, width, height);
                }
                return 0;
            }

            case WM_DESTROY:
                ::PostQuitMessage(0);
                return 0;

            default:
                return ::DefWindowProcW(window, message, wParam, lParam);
            }
        }

    } // namespace Detail

    /// Runs one example until the window quits.
    /// \p backendInstance is duck-typed:
    ///     bool create(HWND window, std::uint32_t width, std::uint32_t height);
    ///     void resize(std::uint32_t width, std::uint32_t height);
    ///     void render(ReZeroGui::Context &context); // draws and presents one frame
    ///     void shutdown();
    /// \p initialize runs once, after the platform is initialized and before the
    /// first frame; fonts and assets are loaded there.
    template <class Backend, class Draw>
    auto run(HINSTANCE instance, const wchar_t *className, const wchar_t *title, int width, int height,
             int showCommand, Backend &backendInstance, Draw &&drawFrame,
             void (*initialize)(ReZeroGui::Context &) = nullptr) -> int {
        Detail::declareDpiAwareness();

        WNDCLASSEXW windowClass{};
        windowClass.cbSize = sizeof(windowClass);
        windowClass.style = CS_HREDRAW | CS_VREDRAW;
        windowClass.lpfnWndProc = Detail::windowProcedure;
        windowClass.hInstance = instance;
        // IDC_ARROW is an ANSI resource id, so use the ANSI entry point here.
        windowClass.hCursor = ::LoadCursorA(nullptr, IDC_ARROW);
        windowClass.hbrBackground = nullptr;
        windowClass.lpszClassName = className;
        if (::RegisterClassExW(&windowClass) == 0) {
            return 1;
        }

        HWND window = ::CreateWindowExW(0, className, title, WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                        width, height, nullptr, nullptr, instance, nullptr);
        if (window == nullptr) {
            return 1;
        }

        RECT clientRect{};
        ::GetClientRect(window, &clientRect);
        const auto clientWidth = static_cast<std::uint32_t>(clientRect.right - clientRect.left);
        const auto clientHeight = static_cast<std::uint32_t>(clientRect.bottom - clientRect.top);

        if (!backendInstance.create(window, clientWidth, clientHeight)) {
            return 1;
        }

        // The first WM_SIZE arrives on ShowWindow, so publish the backend before that.
        Detail::backend = &backendInstance;
        Detail::resizeBackend = [](void *backendPointer, std::uint32_t newWidth, std::uint32_t newHeight) {
            static_cast<Backend *>(backendPointer)->resize(newWidth, newHeight);
        };

        Allocator allocator;
        ReZeroGui::AllocatorView allocatorView(allocator);
        ReZeroGui::Context ctx(allocatorView);

        // Platform::Win32 owns the frame timer and publishes the client size used for layout.
        ReZeroGui::Platform::Win32 platform;
        if (!platform.initialize(ctx, window)) {
            platform.shutdown();
            Detail::backend = nullptr;
            Detail::resizeBackend = nullptr;
            backendInstance.shutdown();
            return 1;
        }

        if (initialize != nullptr) {
            initialize(ctx);
        }

        Detail::context = &ctx;

        ::ShowWindow(window, showCommand);
        ::UpdateWindow(window);

        bool running = true;
        while (running) {
            MSG message{};
            while (::PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                if (message.message == WM_QUIT) {
                    running = false;
                    break;
                }
                ::TranslateMessage(&message);
                ::DispatchMessageW(&message);
            }
            if (!running) {
                break;
            }

            ctx.beginFrame(platform.newFrame(ctx));
            drawFrame(ctx);
            ctx.endFrame();
            backendInstance.render(ctx);
        }

        Detail::context = nullptr;
        Detail::backend = nullptr;
        Detail::resizeBackend = nullptr;
        platform.shutdown();
        backendInstance.shutdown();
        return 0;
    }

} // namespace ExampleHost
