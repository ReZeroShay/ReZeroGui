#include <cstdio>
#include <string>

#include <ReZeroGui/ReZeroGui.h>
#include <ReZeroGui/Renderer/Dx11Impl.h>
#include <ReZeroGui/Platform/Win32Impl.h>
#include <wrl/client.h>

#include "ClayDemos.h"
#include "ClayDemosAssets.h"

namespace ClayDemos {

    namespace {
        auto executableDirectory() -> std::string {
            wchar_t buffer[MAX_PATH]{};
            const DWORD length = ::GetModuleFileNameW(nullptr, buffer, MAX_PATH);
            std::string directory;
            if (length == 0) {
                return directory;
            }
            for (DWORD index = 0; index < length; ++index) {
                directory.push_back(static_cast<char>(buffer[index]));
            }
            const std::size_t slash = directory.find_last_of("\\/");
            return slash == std::string::npos ? directory : directory.substr(0, slash + 1);
        }
    } // namespace

    /// 资源既可能在 exe 旁边的 assets/（CMake 会拷过去），也可能在源码树里。
    auto loadAssetsFromDefaultPaths(Context &ctx) -> bool {
        const std::string candidates[] = {
            executableDirectory() + "assets/",
            "assets/",
            "D:/ReZeroGui/examples/ClayDemos/assets/",
        };
        for (const std::string &path : candidates) {
            if (loadAssets(ctx, path.c_str())) {
                std::printf("ClayDemos: assets from %s\n", path.c_str());
                return true;
            }
        }
        std::printf("ClayDemos: no assets found, falling back to the default font\n");
        return false;
    }

} // namespace ClayDemos

namespace {

    struct CAllocator {
        void *allocate(std::size_t size, [[maybe_unused]] std::size_t alignment) noexcept { return malloc(size); }
        void deallocate(void *ptr) noexcept { free(ptr); }
    };

    constexpr const wchar_t *windowClassName = L"ReZeroGuiClayDemos";

    auto declareDpiAwareness() noexcept {
        const HMODULE user32 = ::GetModuleHandleW(L"user32.dll");
        if (user32 != nullptr) {
            using SetProcessDpiAwarenessContextFn = BOOL(WINAPI *)(DPI_AWARENESS_CONTEXT);
            const auto setContext = reinterpret_cast<SetProcessDpiAwarenessContextFn>(
                reinterpret_cast<void *>(::GetProcAddress(user32, "SetProcessDpiAwarenessContext")));
            if (setContext != nullptr) {
                const auto perMonitorV2 = static_cast<DPI_AWARENESS_CONTEXT>(reinterpret_cast<void *>(-4));
                if (setContext(perMonitorV2) != FALSE) {
                    return;
                }
            }
        }
        ::SetProcessDPIAware();
    }

    ReZeroGui::Context *uiContext{nullptr};
    ReZeroGui::Dx11Renderer *dx11renderer{nullptr};
    Microsoft::WRL::ComPtr<IDXGISwapChain> hostSwapChain;
    Microsoft::WRL::ComPtr<ID3D11Device> hostDevice;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> hostDeviceContext;
    Microsoft::WRL::ComPtr<ID3D11RenderTargetView> hostRenderTargetView;

} // namespace

LRESULT CALLBACK windowProcedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    if (uiContext != nullptr && ReZeroGui::Platform::handleMessage(*uiContext, message, wParam, lParam)) {
        return 0;
    }

    switch (message) {
    case WM_SIZE: {
        const auto width = static_cast<std::uint32_t>(LOWORD(lParam));
        const auto height = static_cast<std::uint32_t>(HIWORD(lParam));
        if (width != 0 && height != 0 && hostSwapChain != nullptr && dx11renderer != nullptr) {
            dx11renderer->resize(width, height);
            hostRenderTargetView.Reset();
            hostSwapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
            Microsoft::WRL::ComPtr<ID3D11Texture2D> backbuffer;
            if (SUCCEEDED(hostSwapChain->GetBuffer(0, IID_PPV_ARGS(&backbuffer)))) {
                hostDevice->CreateRenderTargetView(backbuffer.Get(), nullptr, &hostRenderTargetView);
            }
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

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    declareDpiAwareness();

    WNDCLASSEXW windowClass{};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_HREDRAW | CS_VREDRAW;
    windowClass.lpfnWndProc = windowProcedure;
    windowClass.hInstance = instance;
    windowClass.hCursor = ::LoadCursorA(nullptr, IDC_ARROW);
    windowClass.hbrBackground = nullptr;
    windowClass.lpszClassName = windowClassName;
    if (::RegisterClassExW(&windowClass) == 0) {
        return 1;
    }

    HWND window = ::CreateWindowExW(0, windowClassName, L"ReZeroGui - Clay demos", WS_OVERLAPPEDWINDOW,
                                    CW_USEDEFAULT, CW_USEDEFAULT, 1400, 860, nullptr, nullptr, instance, nullptr);
    if (window == nullptr) {
        return 1;
    }

    RECT clientRect{};
    ::GetClientRect(window, &clientRect);
    const auto width = static_cast<std::uint32_t>(clientRect.right - clientRect.left);
    const auto height = static_cast<std::uint32_t>(clientRect.bottom - clientRect.top);

    Microsoft::WRL::ComPtr<ID3D11Device> device;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
    UINT creationFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
    const D3D_FEATURE_LEVEL featureLevels[] = {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_1,
        D3D_FEATURE_LEVEL_10_0,
    };
    D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_10_0;
    HRESULT result = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, creationFlags, featureLevels,
                                       static_cast<UINT>(std::size(featureLevels)), D3D11_SDK_VERSION, &device,
                                       &featureLevel, &deviceContext);
    if (FAILED(result)) {
        ::MessageBoxW(window, L"Failed to create a Direct3D 11 device.", L"ReZeroGui", MB_OK | MB_ICONERROR);
        return 1;
    }

    hostDevice = device;
    hostDeviceContext = deviceContext;

    Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
    Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
    Microsoft::WRL::ComPtr<IDXGIFactory> factory;
    if (FAILED(device.As(&dxgiDevice)) || FAILED(dxgiDevice->GetAdapter(&adapter)) ||
        FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) {
        ::MessageBoxW(window, L"Failed to reach the DXGI factory.", L"ReZeroGui", MB_OK | MB_ICONERROR);
        return 1;
    }

    DXGI_SWAP_CHAIN_DESC swapChainDesc{};
    swapChainDesc.BufferCount = 2;
    swapChainDesc.BufferDesc.Width = width;
    swapChainDesc.BufferDesc.Height = height;
    swapChainDesc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swapChainDesc.OutputWindow = window;
    swapChainDesc.SampleDesc.Count = 1;
    swapChainDesc.Windowed = TRUE;
    swapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    swapChainDesc.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    if (FAILED(factory->CreateSwapChain(device.Get(), &swapChainDesc, &hostSwapChain))) {
        ::MessageBoxW(window, L"Failed to create the swap chain.", L"ReZeroGui", MB_OK | MB_ICONERROR);
        return 1;
    }

    CAllocator cAllocator{};
    ReZeroGui::AllocatorView allocatorView(cAllocator);
    ReZeroGui::Dx11Renderer renderer(allocatorView);
    renderer.initialize(device.Get(), hostSwapChain.Get(), hostDeviceContext.Get());
    dx11renderer = &renderer;

    ReZeroGui::Context ctx(allocatorView);

    ReZeroGui::Platform::Win32 platform;
    if (!platform.initialize(ctx, window)) {
        return 1;
    }

    auto &font = ctx.fonts();
    font.loadDefaultFont(ReZeroGui::defaultFontSizePixels, 2u);
    ClayDemos::loadAssetsFromDefaultPaths(ctx);
    font.build();

    uiContext = &ctx;

    {
        Microsoft::WRL::ComPtr<ID3D11Texture2D> backbuffer;
        if (SUCCEEDED(hostSwapChain->GetBuffer(0, IID_PPV_ARGS(&backbuffer)))) {
            hostDevice->CreateRenderTargetView(backbuffer.Get(), nullptr, &hostRenderTargetView);
        }
    }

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

        if (hostRenderTargetView != nullptr) {
            const float clearColor[4] = {0.09f, 0.09f, 0.12f, 1.0f};
            hostDeviceContext->ClearRenderTargetView(hostRenderTargetView.Get(), clearColor);
        }
        platform.newFrame(ctx);
        ctx.beginFrame(platform.deltaTime());
        ClayDemos::showClayDemos(ctx);
        ctx.endFrame();
        dx11renderer->renderDrawData(ctx.drawItems());
        hostSwapChain->Present(1u, 0u);
    }

    uiContext = nullptr;
    platform.shutdown();
    dx11renderer->shutdown();
    return 0;
}
