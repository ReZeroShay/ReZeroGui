
#include "../Dx11Host.h"
#include "../Example.h"
#include "../ExampleHost.h"

namespace {
    constexpr const wchar_t *windowClassName = L"ReZeroGuiDx11Example";
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    ExampleHost::Dx11Backend backend;
    return ExampleHost::run(instance, windowClassName, L"ReZeroGui - Direct3D 11 example", 1280, 800, showCommand,
                            backend, showExample, [](ReZeroGui::Context &ctx) {
                                auto &font = ctx.fonts();
                                font.loadDefaultFont();
                                font.build();
                            });
}
