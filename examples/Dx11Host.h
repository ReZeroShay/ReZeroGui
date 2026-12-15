#pragma once

// Shared Direct3D 11 backend for the Dx11Example and ClayDemos hosts.

#include <cstdint>
#include <iterator>

#include <ReZeroGui/Renderer/Dx11Impl.h>
#include <wrl/client.h>

#include "ExampleHost.h"

namespace ExampleHost {

    /// D3D11 device, swap chain, back buffer view and ReZeroGui backend (host contract).
    class Dx11Backend {
      public:
        Dx11Backend() : renderer(ReZeroGui::AllocatorView(allocator)) {}
        auto create(HWND window, std::uint32_t width, std::uint32_t height) -> bool {
            UINT creationFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
            const D3D_FEATURE_LEVEL featureLevels[] = {
                D3D_FEATURE_LEVEL_11_0,
                D3D_FEATURE_LEVEL_10_1,
                D3D_FEATURE_LEVEL_10_0,
            };
            D3D_FEATURE_LEVEL featureLevel = D3D_FEATURE_LEVEL_10_0;
            HRESULT result = ::D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, creationFlags,
                                                 featureLevels, static_cast<UINT>(std::size(featureLevels)),
                                                 D3D11_SDK_VERSION, &device, &featureLevel, &deviceContext);
            if (FAILED(result) && (creationFlags & D3D11_CREATE_DEVICE_DEBUG) != 0) {
                // The debug layer is not installed: retry without it.
                creationFlags &= ~D3D11_CREATE_DEVICE_DEBUG;
                result = ::D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, creationFlags,
                                             featureLevels, static_cast<UINT>(std::size(featureLevels)),
                                             D3D11_SDK_VERSION, &device, &featureLevel, &deviceContext);
            }
            if (FAILED(result)) {
                ::MessageBoxW(window, L"Failed to create a Direct3D 11 device.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }

            // The backend only borrows the device and swap chain the host owns.
            Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
            Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
            Microsoft::WRL::ComPtr<IDXGIFactory> factory;
            if (FAILED(device.As(&dxgiDevice)) || FAILED(dxgiDevice->GetAdapter(&adapter)) ||
                FAILED(adapter->GetParent(IID_PPV_ARGS(&factory)))) {
                ::MessageBoxW(window, L"Failed to reach the DXGI factory.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }

            DXGI_SWAP_CHAIN_DESC description{};
            description.BufferCount = 2;
            description.BufferDesc.Width = width;
            description.BufferDesc.Height = height;
            description.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
            description.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
            description.OutputWindow = window;
            description.SampleDesc.Count = 1;
            description.Windowed = TRUE;
            description.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
            description.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
            if (FAILED(factory->CreateSwapChain(device.Get(), &description, &swapChain))) {
                ::MessageBoxW(window, L"Failed to create the swap chain.", L"ReZeroGui", MB_OK | MB_ICONERROR);
                return false;
            }

            renderer.initialize(device.Get(), swapChain.Get(), deviceContext.Get());
            createRenderTargetView();
            return true;
        }

        void resize(std::uint32_t width, std::uint32_t height) {
            // Drop both views before resizing; they are rebuilt from the new buffer.
            renderer.resize(width, height);
            renderTargetView.Reset();
            swapChain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
            createRenderTargetView();
        }

        void render(ReZeroGui::Context &context) {
            if (renderTargetView != nullptr) {
                const float clearColor[4] = {0.09f, 0.09f, 0.12f, 1.0f};
                deviceContext->ClearRenderTargetView(renderTargetView.Get(), clearColor);
            }
            renderer.renderDrawData(context.drawItems());
            swapChain->Present(1u, 0u);
        }

        void shutdown() { renderer.shutdown(); }

      private:
        auto createRenderTargetView() -> bool {
            Microsoft::WRL::ComPtr<ID3D11Texture2D> backbuffer;
            if (FAILED(swapChain->GetBuffer(0, IID_PPV_ARGS(&backbuffer)))) {
                return false;
            }
            return SUCCEEDED(device->CreateRenderTargetView(backbuffer.Get(), nullptr, &renderTargetView));
        }

        Microsoft::WRL::ComPtr<ID3D11Device> device;
        Microsoft::WRL::ComPtr<ID3D11DeviceContext> deviceContext;
        Microsoft::WRL::ComPtr<IDXGISwapChain> swapChain;
        Microsoft::WRL::ComPtr<ID3D11RenderTargetView> renderTargetView;
        Allocator allocator;
        ReZeroGui::Dx11Renderer renderer;
    };

} // namespace ExampleHost
