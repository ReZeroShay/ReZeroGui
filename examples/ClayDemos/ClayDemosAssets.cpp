#include "ClayDemosAssets.h"

#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

namespace ClayDemos {

    namespace {
        auto readFile(const std::string &path, std::vector<std::uint8_t> &out) -> bool {
            std::ifstream stream(path, std::ios::binary);
            if (!stream) {
                return false;
            }
            out.assign(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
            return !out.empty();
        }

        // 字体字节和贴图像素都要活到 Context 析构：FontAtlas 会按需回读字体，
        // 纹理上传命令则每帧重放，指向的像素必须一直有效。
        std::vector<std::uint8_t> fontBytes[8];
        std::vector<std::uint8_t> imagePixels[16];
        int imageCount = 0;
    } // namespace

    auto loadAssets(Context &ctx, const char *directory) -> bool {
        const std::string base = directory != nullptr ? directory : "";
        bool loadedAny = false;

        const auto addFont = [&](const char *file, float pixels, FontId &target, int slot) {
            std::vector<std::uint8_t> &bytes = fontBytes[slot];
            if (!readFile(base + file, bytes)) {
                return;
            }
            FontAtlas::FontParams params;
            params.data = bytes.data();
            params.size = bytes.size();
            params.sizePixels = pixels;
            params.atlasSide = pixels <= 28.0f ? 512u : 1024u;
            // 默认的 16×16 超采样太慢（7 套字体预载 ASCII 要十几秒）；小字号 4×4、大字号 8×8 足够。
            params.subpixelBits = pixels <= 28.0f ? 2u : 3u;
            target = ctx.fonts().addFont(params);
            loadedAny = loadedAny || target != InvalidFont;
        };

        addFont("fonts/Quicksand-Semibold.ttf", 24.0f, AssetState.body24, 0);
        addFont("fonts/Quicksand-Semibold.ttf", 28.0f, AssetState.body28, 1);
        addFont("fonts/Calistoga-Regular.ttf", 36.0f, AssetState.title36, 2);
        addFont("fonts/Calistoga-Regular.ttf", 52.0f, AssetState.title52, 3);
        addFont("fonts/Roboto-Regular.ttf", 24.0f, AssetState.sidebarBody, 4);
        addFont("fonts/RobotoMono-Medium.ttf", 16.0f, AssetState.sidebarMono, 5);

        ctx.fonts().build();

        const auto addImage = [&](const char *file, TextureId &target) -> void {
            std::vector<std::uint8_t> bytes;
            if (!readFile(base + file, bytes)) {
                return;
            }
            int width = 0;
            int height = 0;
            int channels = 0;
            stbi_uc *pixels = stbi_load_from_memory(bytes.data(), static_cast<int>(bytes.size()), &width, &height,
                                                    &channels, 4);
            if (pixels == nullptr || width <= 0 || height <= 0) {
                if (pixels != nullptr) {
                    stbi_image_free(pixels);
                }
                return;
            }
            std::vector<std::uint8_t> &rgba = imagePixels[imageCount % 16];
            imageCount += 1;
            rgba.assign(pixels, pixels + static_cast<std::size_t>(width) * static_cast<std::size_t>(height) * 4u);
            stbi_image_free(pixels);
            target = ctx.createTexture(static_cast<std::uint32_t>(width), static_cast<std::uint32_t>(height),
                                       rgba.data());
            loadedAny = loadedAny || target != InvalidTexture;
        };

        addImage("images/profile-picture.png", AssetState.profilePicture);
        addImage("images/check_1.png", AssetState.check[0]);
        addImage("images/check_2.png", AssetState.check[1]);
        addImage("images/check_3.png", AssetState.check[2]);
        addImage("images/check_4.png", AssetState.check[3]);
        addImage("images/check_5.png", AssetState.check[4]);
        addImage("images/declarative.png", AssetState.declarative);
        addImage("images/renderer.png", AssetState.renderer);
        addImage("images/debugger.png", AssetState.debugger);

        return loadedAny;
    }

} // namespace ClayDemos
