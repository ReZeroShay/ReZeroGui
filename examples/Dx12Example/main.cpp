#define NOMINMAX
#include <cstdint>

#include <ReZeroGui/Renderer/Dx12Impl.h>
#include <wrl/client.h>

#include "../Example.h"
#include "../ExampleHost.h"

namespace {

    constexpr const wchar_t *windowClassName = L"ReZeroGuiDx12Example";

    class Dx12Backend {
      public:
        Dx12Backend() : renderer(ReZeroGui::AllocatorView(allocator)) {}

        auto create(HWND window, std::uint32_t width, std::uint32_t height) -> bool {
            // No debug layer is requested here; a host that wants one enables it first.
            Microsoft::WRL::ComPtr<IDXGIFactory4> factory;
            if (FAILED(::CreateDXGIFactory2(0, IID_PPV_ARGS(&factory)))) {
                ::MessageBoxW(window, L"Failed to create the DXGI factory.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }

            if (FAILED(::D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)))) {
                // No hardware device: WARP is still a real Direct3D 12 pipeline, just slower.
                Microsoft::WRL::ComPtr<IDXGIAdapter> warpAdapter;
                if (FAILED(factory->EnumWarpAdapter(IID_PPV_ARGS(&warpAdapter))) ||
                    FAILED(::D3D12CreateDevice(warpAdapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device)))) {
                    ::MessageBoxW(window, L"Failed to create a Direct3D 12 device.", L"ReZeroGui",
                                  MB_OK | MB_ICONERROR);
                    return false;
                }
            }

            D3D12_COMMAND_QUEUE_DESC queueDescription{};
            queueDescription.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
            queueDescription.Flags = D3D12_COMMAND_QUEUE_FLAG_NONE;
            if (FAILED(device->CreateCommandQueue(&queueDescription, IID_PPV_ARGS(&queue)))) {
                ::MessageBoxW(window, L"Failed to create a Direct3D 12 command queue.", L"ReZeroGui",
                              MB_OK | MB_ICONERROR);
                return false;
            }

            DXGI_SWAP_CHAIN_DESC1 description{};
            description.Width = width;
            description.Height = height;
            description.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            description.SampleDesc.Count = 1;
            description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            description.BufferCount = 2;
            description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;

            Microsoft::WRL::ComPtr<IDXGISwapChain1> swapChain1;
            if (FAILED(factory->CreateSwapChainForHwnd(queue.Get(), window, &description, nullptr, nullptr,
                                                       &swapChain1))) {
                ::MessageBoxW(window, L"Failed to create the swap chain.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }
            if (FAILED(swapChain1.As(&swapChain))) {
                ::MessageBoxW(window, L"Failed to reach IDXGISwapChain3.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }

            renderer.initialize(device.Get(), queue.Get(), swapChain.Get());
            return true;
        }

        void resize(std::uint32_t width, std::uint32_t height) {
            // The backend drops its RTVs in resize(); the swap chain is ours, so ResizeBuffers is too.
            renderer.resize(width, height);
            swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
        }

        void render(ReZeroGui::Context &context) {
            // The backend clears, draws and waits; presenting is the host's job.
            renderer.renderDrawData(context.drawItems());
            swapChain->Present(1u, 0u);
        }

        void shutdown() { renderer.shutdown(); }

      private:
        Microsoft::WRL::ComPtr<ID3D12Device> device;
        Microsoft::WRL::ComPtr<ID3D12CommandQueue> queue;
        Microsoft::WRL::ComPtr<IDXGISwapChain3> swapChain;
        ExampleHost::Allocator allocator;
        ReZeroGui::Dx12Renderer renderer;
    };

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    Dx12Backend backend;
    return ExampleHost::run(instance, windowClassName, L"ReZeroGui - Direct3D 12 example", 1280, 800,
                            showCommand, backend, showExample);
}
