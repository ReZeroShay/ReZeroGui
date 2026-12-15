#include <cstdio>
#include <string>

#include "../Dx11Host.h"
#include "../ExampleHost.h"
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
    constexpr const wchar_t *windowClassName = L"ReZeroGuiClayDemos";
} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int showCommand) {
    ExampleHost::Dx11Backend backend;
    return ExampleHost::run(
        instance, windowClassName, L"ReZeroGui - Clay demos", 1400, 860, showCommand, backend,
        ClayDemos::showClayDemos, [](ReZeroGui::Context &ctx) {
            auto &font = ctx.fonts();
            font.loadDefaultFont(ReZeroGui::defaultFontSizePixels, 2u);
            ClayDemos::loadAssetsFromDefaultPaths(ctx);
            font.build();
        });
}
