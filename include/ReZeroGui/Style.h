#pragma once

#include <cstdint>
#include <cstddef>
#include <ReZeroGui/ReZeroLib.h>

namespace ReZeroGui {
    enum class PixelIndex : std::uint8_t {
        Text,
        TextDisabled,
        WindowBackground,
        WindowBorder,
        TitleBackground,
        TitleBackgroundActive,
        TitleBackgroundCollapsed,
        Border,
        BorderShadow,
        FrameBackground,
        FrameBackgroundHovered,
        FrameBackgroundActive,
        Button,
        ButtonHovered,
        ButtonActive,
        CheckMark,
        SliderFill,
        SliderGrab,
        SliderGrabActive,
        Separator,
        TextSelectionBackground,
        ProgressBar,
        SwitchToggleBlock,
        ScrollbarBackground,
        ScrollbarGrab,
        ScrollbarGrabHovered,
        ScrollbarGrabActive,
        /// 弹出面板（下拉列表、keybind 面板）的底色。
        ///
        /// 必须和 WindowBackground 区分开：面板就压在窗口上面，同色的话只剩一圈边框，
        /// 看不出哪一层是浮起来的。这里通常也用不透明色，免得下面的文字透上来。
        PopupBackground,
        Count,
    };

    constexpr std::size_t ColorIndexCount = static_cast<std::size_t>(PixelIndex::Count);

    struct Style {
        // Window
        Vector2 windowPadding{10.0f, 10.0f};
        Vector2 windowMinimumSize{0.0f, 0.0f};
        float windowRounding = 6.0f;
        float windowBorderSize = 1.0f;
        float windowTitleAlignX = 0.0f;

        // Frame (buttons, sliders, inputs)
        Vector2 framePadding{8.0f, 5.0f};
        float frameRounding = 4.0f;
        float frameBorderSize = 1.0f;

        float thinTrackThickness = 4.0f;

        // Layout
        Vector2 itemSpacing{8.0f, 6.0f};
        Vector2 itemInnerSpacing{6.0f, 4.0f};
        float indentSpacing = 20.0f;
        float grabMinimumSize = 12.0f;

        // Scrolling
        float scrollbarSize = 8.0f;
        float scrollbarInset = 2.0f;
        float scrollbarMinThumb = 20.0f;
        float scrollbarRounding = 4.0f;
        /// 滚轮每"格"滚动的像素数。
        float scrollWheelStep = 60.0f;
        /// 滚动位置向目标靠拢的时间常数（秒）；0 表示立即到位。
        float scrollSmoothing = 0.08f;

        // Text
        float fontSize = 20.0f;
        Vector2 buttonTextAlign{0.5f, 0.5f};

        // Misc
        float dpiScale = 1.0f;

        Pixel colors[ColorIndexCount];

        constexpr Style() noexcept { resetToDefault(); }

        constexpr void resetToDefault() noexcept {
            colors[static_cast<std::size_t>(PixelIndex::Text)] = Pixel::fromRgba(0xFFFFFFFF);
            colors[static_cast<std::size_t>(PixelIndex::TextDisabled)] = Pixel::fromRgba(0x9A9A9AFF);
            colors[static_cast<std::size_t>(PixelIndex::WindowBackground)] = Pixel::fromRgba(0x14161AEE);
            colors[static_cast<std::size_t>(PixelIndex::WindowBorder)] = Pixel::fromRgba(0x2C313AFF);
            colors[static_cast<std::size_t>(PixelIndex::TitleBackground)] = Pixel::fromRgba(0x1C2029FF);
            colors[static_cast<std::size_t>(PixelIndex::TitleBackgroundActive)] = Pixel::fromRgba(0x2A4C78FF);
            colors[static_cast<std::size_t>(PixelIndex::TitleBackgroundCollapsed)] = Pixel::fromRgba(0x181B21FF);
            colors[static_cast<std::size_t>(PixelIndex::Border)] = Pixel::fromRgba(0x3A414DFF);
            colors[static_cast<std::size_t>(PixelIndex::BorderShadow)] = Pixel::fromRgba(0x00000055);
            colors[static_cast<std::size_t>(PixelIndex::FrameBackground)] = Pixel::fromRgba(0x22262EFF);
            colors[static_cast<std::size_t>(PixelIndex::FrameBackgroundHovered)] = Pixel::fromRgba(0x2B303AFF);
            colors[static_cast<std::size_t>(PixelIndex::FrameBackgroundActive)] = Pixel::fromRgba(0x36404FFF);
            colors[static_cast<std::size_t>(PixelIndex::Button)] = Pixel::fromRgba(0x2F6FB2FF);
            colors[static_cast<std::size_t>(PixelIndex::ButtonHovered)] = Pixel::fromRgba(0x3A83CFFF);
            colors[static_cast<std::size_t>(PixelIndex::ButtonActive)] = Pixel::fromRgba(0x245FA0FF);
            colors[static_cast<std::size_t>(PixelIndex::CheckMark)] = Pixel::fromRgba(0x6FC3FFFF);
            colors[static_cast<std::size_t>(PixelIndex::SliderGrab)] = Pixel::fromRgba(0x8A93A6FF);
            colors[static_cast<std::size_t>(PixelIndex::SliderGrabActive)] = Pixel::fromRgba(0xC7D1E5FF);
            colors[static_cast<std::size_t>(PixelIndex::SliderFill)] = Pixel::fromRgba(0x2F6FB2FF);
            colors[static_cast<std::size_t>(PixelIndex::SwitchToggleBlock)] = Pixel::fromRgba(0xE8ECF5FF);
            colors[static_cast<std::size_t>(PixelIndex::Separator)] = Pixel::fromRgba(0x3A414DFF);
            colors[static_cast<std::size_t>(PixelIndex::TextSelectionBackground)] = Pixel::fromRgba(0x2F6FB299);
            colors[static_cast<std::size_t>(PixelIndex::ProgressBar)] = Pixel::fromRgba(0x2F6FB2FF);
            // 滚动条：轨道留空（滚动区域里已经有一层底），手柄三态和滑块手柄同一套灰。
            colors[static_cast<std::size_t>(PixelIndex::ScrollbarBackground)] = Pixel::fromRgba(0x00000000);
            colors[static_cast<std::size_t>(PixelIndex::ScrollbarGrab)] = Pixel::fromRgba(0x8A93A6FF);
            colors[static_cast<std::size_t>(PixelIndex::ScrollbarGrabHovered)] = Pixel::fromRgba(0x9AA4B8FF);
            colors[static_cast<std::size_t>(PixelIndex::ScrollbarGrabActive)] = Pixel::fromRgba(0xC7D1E5FF);
            // 弹出面板：比窗口底亮一档、并且不透明，压在窗口上时一眼看得出是浮层。
            colors[static_cast<std::size_t>(PixelIndex::PopupBackground)] = Pixel::fromRgba(0x1B2028FF);
        }

        constexpr void light() noexcept {

            colors[static_cast<std::size_t>(PixelIndex::TitleBackground)] = Pixel(0.96f, 0.96f, 0.96f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::TitleBackgroundActive)] = Pixel(0.82f, 0.82f, 0.82f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::TitleBackgroundCollapsed)] = Pixel(1.00f, 1.00f, 1.00f, 0.51f);

            colors[static_cast<std::size_t>(PixelIndex::Text)] = Pixel(0.00f, 0.00f, 0.00f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::TextDisabled)] = Pixel(0.60f, 0.60f, 0.60f, 1.00f);

            colors[static_cast<std::size_t>(PixelIndex::WindowBackground)] = Pixel(0.94f, 0.94f, 0.94f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::WindowBorder)] = Pixel(0.00f, 0.00f, 0.00f, 0.30f);
            colors[static_cast<std::size_t>(PixelIndex::SliderFill)] = Pixel::fromRgba(0x2F6FB2FF);
            colors[static_cast<std::size_t>(PixelIndex::FrameBackground)] = Pixel(1.00f, 1.00f, 1.00f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::FrameBackgroundHovered)] = Pixel(0.26f, 0.59f, 0.98f, 0.40f);
            colors[static_cast<std::size_t>(PixelIndex::FrameBackgroundActive)] = Pixel(0.26f, 0.59f, 0.98f, 0.67f);
            colors[static_cast<std::size_t>(PixelIndex::Button)] = Pixel(0.26f, 0.59f, 0.98f, 0.40f);
            colors[static_cast<std::size_t>(PixelIndex::ButtonHovered)] = Pixel(0.26f, 0.59f, 0.98f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::ButtonActive)] = Pixel(0.06f, 0.53f, 0.98f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::SwitchToggleBlock)] = Pixel(0.26f, 0.59f, 0.98f, 1.00f);
            colors[static_cast<std::size_t>(PixelIndex::CheckMark)] = Pixel(0.26f, 0.59f, 0.98f, 1.00f);

            colors[static_cast<std::size_t>(PixelIndex::SliderGrab)] = Pixel(0.26f, 0.59f, 0.98f, 0.78f);
            colors[static_cast<std::size_t>(PixelIndex::SliderGrabActive)] = Pixel(0.46f, 0.54f, 0.80f, 0.60f);

            colors[static_cast<std::size_t>(PixelIndex::ProgressBar)] = Pixel(0.26f, 0.59f, 0.98f, 0.78f);

            colors[static_cast<std::size_t>(PixelIndex::ScrollbarBackground)] = Pixel(0.00f, 0.00f, 0.00f, 0.00f);
            colors[static_cast<std::size_t>(PixelIndex::ScrollbarGrab)] = Pixel(0.26f, 0.59f, 0.98f, 0.50f);
            colors[static_cast<std::size_t>(PixelIndex::ScrollbarGrabHovered)] = Pixel(0.26f, 0.59f, 0.98f, 0.75f);
            colors[static_cast<std::size_t>(PixelIndex::ScrollbarGrabActive)] = Pixel(0.06f, 0.53f, 0.98f, 1.00f);

            // 弹出面板：纯白、不透明，和 0.94 的窗口底区分开。
            colors[static_cast<std::size_t>(PixelIndex::PopupBackground)] = Pixel(1.00f, 1.00f, 1.00f, 1.00f);
        }

        //===------------------------------------------------------------------===//
        // Catppuccin
        //===------------------------------------------------------------------===//
        //
        // 官方四种风格，由暗到亮：Mocha、Macchiato、Frappé、Latte（Latte 是唯一浅色）。
        //
        // 调色板按 0xRRGGBB 记，和 Catppuccin 文档上的写法保持一致；真正往 PixelIndex 上
        // 映射的是 applyCatppuccin()，所以多接一套风格只需要再加一行数据。
        // 这里只换颜色，不改圆角 / 间距 / 字号这些尺寸项——那是宿主自己的排版决定。

        struct CatppuccinPalette {
            Pixel32 base = 0;     // 窗口底色
            Pixel32 mantle = 0;   // 标题栏、更暗的面板底
            Pixel32 crust = 0;    // 最暗的一档
            Pixel32 surface0 = 0; // 控件底
            Pixel32 surface1 = 0; // 边框、悬停
            Pixel32 surface2 = 0; // 按下
            Pixel32 text = 0;
            Pixel32 subtext0 = 0; // 次要文字
            Pixel32 overlay1 = 0; // 滚动条按下的手柄
            Pixel32 accent = 0;   // 强调色（勾选、滑块、进度条、按钮）
        };

        static constexpr CatppuccinPalette CatppuccinMochaPalette{
            .base = 0x1E1E2E,
            .mantle = 0x181825,
            .crust = 0x11111B,
            .surface0 = 0x313244,
            .surface1 = 0x45475A,
            .surface2 = 0x585B70,
            .text = 0xCDD6F4,
            .subtext0 = 0xA6ADC8,
            .overlay1 = 0x7F849C,
            .accent = 0xCBA6F7,
        };

        static constexpr CatppuccinPalette CatppuccinMacchiatoPalette{
            .base = 0x24273A,
            .mantle = 0x1E2030,
            .crust = 0x181926,
            .surface0 = 0x363A4F,
            .surface1 = 0x494D64,
            .surface2 = 0x5B6078,
            .text = 0xCAD3F5,
            .subtext0 = 0xA5ADCB,
            .overlay1 = 0x8087A2,
            .accent = 0xC6A0F6,
        };

        static constexpr CatppuccinPalette CatppuccinFrappePalette{
            .base = 0x303446,
            .mantle = 0x292C3C,
            .crust = 0x232634,
            .surface0 = 0x414559,
            .surface1 = 0x51576D,
            .surface2 = 0x626880,
            .text = 0xC6D0F5,
            .subtext0 = 0xA5ADCE,
            .overlay1 = 0x838BA7,
            .accent = 0xCA9EE6,
        };

        static constexpr CatppuccinPalette CatppuccinLattePalette{
            .base = 0xEFF1F5,
            .mantle = 0xE6E9EF,
            .crust = 0xDCE0E8,
            .surface0 = 0xCCD0DA,
            .surface1 = 0xBCC0CC,
            .surface2 = 0xACB0BE,
            .text = 0x4C4F69,
            .subtext0 = 0x6C6F85,
            .overlay1 = 0x8C8FA1,
            .accent = 0x8839EF,
        };

        /// Catppuccin 调色板
        /// 角色对应关系：
        ///   窗口底 = base（WindowBg），标题栏 = mantle（TitleBg），
        ///   控件底 / 悬停 / 按下 = surface0 / 1 / 2（FrameBg 三态），
        ///   次要文字 = subtext0（TextDisabled），强调色 = accent（CheckMark、Slider、Plot）。
        constexpr void applyCatppuccin(const CatppuccinPalette &palette) noexcept {
            // 调色板是 0xRRGGBB，Pixel::fromRgba() 要的是 0xRRGGBBAA，这里补一个 alpha 字节。
            const auto rgb = [](Pixel32 value, std::uint8_t alpha = 0xFFu) {
                return Pixel::fromRgba((value << 8) | alpha);
            };
            const auto set = [this](PixelIndex index, Pixel value) { colors[static_cast<std::size_t>(index)] = value; };

            const Pixel base = rgb(palette.base);
            const Pixel crust = rgb(palette.crust);
            const Pixel surface0 = rgb(palette.surface0);
            const Pixel surface1 = rgb(palette.surface1);
            const Pixel surface2 = rgb(palette.surface2);
            const Pixel text = rgb(palette.text);
            const Pixel accent = rgb(palette.accent);

            set(PixelIndex::Text, text);
            set(PixelIndex::TextDisabled, rgb(palette.subtext0));

            // 窗口。折叠状态比标题栏再暗一档，保持默认风格里"折叠 = 更暗"的关系：
            // 参考主题的 TitleBgCollapsed 和 TitleBg 是同色，那样收起与展开就分不出来了。
            set(PixelIndex::WindowBackground, base);
            set(PixelIndex::WindowBorder, surface0);
            set(PixelIndex::TitleBackground, rgb(palette.mantle));
            set(PixelIndex::TitleBackgroundActive, surface0);
            set(PixelIndex::TitleBackgroundCollapsed, crust);

            set(PixelIndex::Border, surface1);
            set(PixelIndex::BorderShadow, Pixel::fromRgba(0x00000055u));

            // 控件底：静止 / 悬停 / 按下三档由 surface 系列承担。
            set(PixelIndex::FrameBackground, surface0);
            set(PixelIndex::FrameBackgroundHovered, surface1);
            set(PixelIndex::FrameBackgroundActive, surface2);
            set(PixelIndex::Separator, surface1);

            // 按钮用强调色。SwitchToggle 是靠 FrameBackground → Button 的插值表示开关状态的，
            // 所以按钮不能取 surface0：那样"关"的轨道和"开"的轨道会是一个颜色。
            // 悬停往文字色偏一点、按下往 crust 偏一点：三套暗色主题里是"更亮 / 更暗"，
            // 浅色的 Latte 恰好反过来（更暗 / 更亮，因为它的 crust 本身就是浅灰），
            // 但两个状态都明显区别于静止态，也就够用了。
            set(PixelIndex::Button, accent);
            set(PixelIndex::ButtonHovered, accent.lerp(text, 0.22f));
            set(PixelIndex::ButtonActive, accent.lerp(crust, 0.25f));
            set(PixelIndex::SwitchToggleBlock, text);

            // 强调色的其余用法与默认风格一致。
            set(PixelIndex::CheckMark, accent);
            set(PixelIndex::SliderFill, accent);
            set(PixelIndex::SliderGrab, accent);
            set(PixelIndex::SliderGrabActive, accent.lerp(text, 0.35f));
            set(PixelIndex::ProgressBar, accent);
            // 选中文字底色取强调色 35%，和参考主题的 TextSelectedBg 一致。
            set(PixelIndex::TextSelectionBackground, rgb(palette.accent, static_cast<std::uint8_t>(0x59u)));

            // 滚动条：轨道留空，手柄常态 surface1、悬停 surface2、按下 overlay1，
            // 和参考主题里 ScrollbarGrab 三态的角色对应。
            set(PixelIndex::ScrollbarBackground, Pixel::fromRgba(0x00000000u));
            set(PixelIndex::ScrollbarGrab, surface1);
            set(PixelIndex::ScrollbarGrabHovered, surface2);
            set(PixelIndex::ScrollbarGrabActive, rgb(palette.overlay1));

            // 弹出面板：和参考主题一样取 mantle，比窗口底（base）暗一档，浮层一眼分得出来。
            set(PixelIndex::PopupBackground, rgb(palette.mantle));
        }

        /// Catppuccin Mocha：最暗的一套。
        constexpr void catppuccinMocha() noexcept { applyCatppuccin(CatppuccinMochaPalette); }
        /// Catppuccin Macchiato：比 Mocha 略亮。
        constexpr void catppuccinMacchiato() noexcept { applyCatppuccin(CatppuccinMacchiatoPalette); }
        /// Catppuccin Frappé：中间调。
        constexpr void catppuccinFrappe() noexcept { applyCatppuccin(CatppuccinFrappePalette); }
        /// Catppuccin Latte：唯一的浅色风格。
        constexpr void catppuccinLatte() noexcept { applyCatppuccin(CatppuccinLattePalette); }

        constexpr Pixel pixel(PixelIndex index) const noexcept { return colors[static_cast<std::size_t>(index)]; }

        constexpr Style &pixel(PixelIndex index, Pixel value) noexcept {
            colors[static_cast<std::size_t>(index)] = value;
            return *this;
        }
        constexpr auto scaled(float scale) const noexcept -> Style {

            Style result = *this;
            result.windowPadding = windowPadding * scale;
            result.windowMinimumSize = windowMinimumSize * scale;
            result.windowRounding = windowRounding * scale;
            result.windowBorderSize = windowBorderSize * scale;
            result.framePadding = framePadding * scale;
            result.frameRounding = frameRounding * scale;
            result.frameBorderSize = frameBorderSize * scale;
            result.thinTrackThickness = thinTrackThickness * scale;
            result.itemSpacing = itemSpacing * scale;
            result.itemInnerSpacing = itemInnerSpacing * scale;
            result.indentSpacing = indentSpacing * scale;
            result.grabMinimumSize = grabMinimumSize * scale;
            result.scrollbarSize = scrollbarSize * scale;
            result.scrollbarInset = scrollbarInset * scale;
            result.scrollbarMinThumb = scrollbarMinThumb * scale;
            result.scrollbarRounding = scrollbarRounding * scale;
            result.scrollWheelStep = scrollWheelStep * scale;
            result.fontSize = fontSize * scale;
            result.dpiScale = scale;
            return result;
        }
    };
} // namespace ReZeroGui
