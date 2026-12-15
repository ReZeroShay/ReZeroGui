
#include <ReZeroGui/Renderer/Dx9Impl.h>
#include <wrl/client.h>

#include "../Example.h"
#include "../ExampleHost.h"

namespace {

    constexpr const wchar_t *windowClassName = L"ReZeroGuiDx9Example";

    class Dx9Backend {
      public:
        Dx9Backend() : renderer(ReZeroGui::AllocatorView(allocator)) {}

        auto create(HWND window, std::uint32_t width, std::uint32_t height) -> bool {
            direct3D.Attach(::Direct3DCreate9(D3D_SDK_VERSION));
            if (direct3D == nullptr) {
                ::MessageBoxW(window, L"Failed to reach Direct3D 9.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }

            // One back buffer plus DISCARD: the UI redraws every pixel of the frame.
            presentParameters.Windowed = TRUE;
            presentParameters.SwapEffect = D3DSWAPEFFECT_DISCARD;
            presentParameters.BackBufferFormat = D3DFMT_A8R8G8B8;
            presentParameters.BackBufferWidth = width;
            presentParameters.BackBufferHeight = height;
            presentParameters.BackBufferCount = 1;
            presentParameters.hDeviceWindow = window;
            presentParameters.EnableAutoDepthStencil = FALSE;
            presentParameters.PresentationInterval = D3DPRESENT_INTERVAL_ONE;

            struct DeviceAttempt {
                D3DDEVTYPE type;
                DWORD flags;
                D3DFORMAT format;
            };
            // Hardware, software vertex processing, then the reference rasterizer;
            // X8R8G8B8 is the fallback for adapters without an alpha channel.
            const DeviceAttempt attempts[] = {
                {D3DDEVTYPE_HAL, D3DCREATE_HARDWARE_VERTEXPROCESSING, D3DFMT_A8R8G8B8},
                {D3DDEVTYPE_HAL, D3DCREATE_SOFTWARE_VERTEXPROCESSING, D3DFMT_A8R8G8B8},
                {D3DDEVTYPE_HAL, D3DCREATE_HARDWARE_VERTEXPROCESSING, D3DFMT_X8R8G8B8},
                {D3DDEVTYPE_HAL, D3DCREATE_SOFTWARE_VERTEXPROCESSING, D3DFMT_X8R8G8B8},
                {D3DDEVTYPE_REF, D3DCREATE_SOFTWARE_VERTEXPROCESSING, D3DFMT_A8R8G8B8},
            };
            HRESULT result = E_FAIL;
            for (const DeviceAttempt &attempt : attempts) {
                presentParameters.BackBufferFormat = attempt.format;
                result = direct3D->CreateDevice(D3DADAPTER_DEFAULT, attempt.type, window, attempt.flags,
                                                &presentParameters, &device);
                if (SUCCEEDED(result)) {
                    break;
                }
            }
            if (FAILED(result)) {
                ::MessageBoxW(window, L"Failed to create a Direct3D 9 device.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }

            renderer.initialize(device.Get());
            return true;
        }

        void resize(std::uint32_t width, std::uint32_t height) {
            // Default-pool backend buffers block Reset; the device rebuilds its back buffer.
            renderer.resize(width, height);
            presentParameters.BackBufferWidth = width;
            presentParameters.BackBufferHeight = height;
            device->Reset(&presentParameters);
        }

        void render(ReZeroGui::Context &context) {
            // Direct3D 9 only draws inside BeginScene/EndScene: clear and UI share one scene.
            device->BeginScene();
            device->Clear(0, nullptr, D3DCLEAR_TARGET, D3DCOLOR_COLORVALUE(0.09f, 0.09f, 0.12f, 1.0f), 1.0f, 0);
            renderer.renderDrawData(context.drawItems());
            device->EndScene();
            device->Present(nullptr, nullptr, nullptr, nullptr);
        }

        void shutdown() { renderer.shutdown(); }

      private:
        Microsoft::WRL::ComPtr<IDirect3D9> direct3D;
        Microsoft::WRL::ComPtr<IDirect3DDevice9> device;
        D3DPRESENT_PARAMETERS presentParameters{};
        ExampleHost::Allocator allocator;
        ReZeroGui::Dx9Renderer renderer;
    };

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    Dx9Backend backend;
    return ExampleHost::run(instance, windowClassName, L"ReZeroGui - Direct3D 9 example", 1280, 800, showCommand,
                            backend, showExample);
}
