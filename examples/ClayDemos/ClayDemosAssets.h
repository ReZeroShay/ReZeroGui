#pragma once
#include <ReZeroGui/ReZeroGui.h>
#include <cstdint>

// Clay 示例用到的字体和贴图。
//
// 资源都放在 examples/ClayDemos/assets/ 下（来自 Clay 仓库的同名示例，见 assets/NOTICE.md）。
// 全部是"能加载就用，加载不到就退回默认字体 / 不画图"，所以没有资源的 demo_smoke 也能跑。

namespace ClayDemos {

    using namespace ReZeroGui;

    struct Assets {
        // 字体：Clay 的示例里标题 / 正文 / 等宽各用一套，字号也分好几档。
        FontId body24 = InvalidFont;      // Quicksand 24：小正文（也是默认字体）
        FontId body28 = InvalidFont;      // Quicksand 28：正文
        FontId title36 = InvalidFont;     // Calistoga 36：landing 大标题
        FontId title52 = InvalidFont;     // Calistoga 52：section 标题
        FontId sidebarBody = InvalidFont; // Roboto 24：sidebar demo 正文
        FontId sidebarMono = InvalidFont; // RobotoMono 16：sidebar demo 顶栏

        // 贴图
        TextureId profilePicture = InvalidTexture;
        TextureId check[5] = {InvalidTexture, InvalidTexture, InvalidTexture, InvalidTexture, InvalidTexture};
        TextureId declarative = InvalidTexture;
        TextureId renderer = InvalidTexture;
        TextureId debugger = InvalidTexture;
    };

    inline Assets AssetState;

    /// 从 \p directory 加载 assets/ 下的字体与图片。缺失的项静默跳过。
    auto loadAssets(Context &ctx, const char *directory) -> bool;

} // namespace ClayDemos
