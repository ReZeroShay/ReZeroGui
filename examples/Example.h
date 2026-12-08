#include "ReZeroGui/Context.h"
#include <chrono>
#include <ReZeroGui/ReZeroGui.h>
inline static int clickCount = 0;
inline bool wireframe = true;
inline bool showGrid = false;
inline int shading = 1;
inline float exposure = 0.5f;
inline int samples = 8;
inline char8_t name[32] = u8"ReZero";
inline float progress = 0.35f;
inline ReZeroGui::Input::KeyCode duckKey = ReZeroGui::Input::KeyCode::None;

// "##" 示例用的宿主状态：两个按钮看起来一模一样，但各自计数。
inline int labelIdLeftClicks = 0;
inline int labelIdRightClicks = 0;
inline float labelIdVolume = 0.5f;
inline bool labelIdEnabled = false;

// 下拉列表的条目表：u8StringView 是非拥有视图，数组得活得比使用它的那一帧久。
inline const ReZeroGui::u8StringView shadingItems[] = {u8"Flat", u8"Smooth"};

// 条目多到面板放不下时，下拉面板会限高并可滚动。
inline const ReZeroGui::u8StringView longItems[] = {
    u8"item 0", u8"item 1", u8"item 2",  u8"item 3",  u8"item 4",  u8"item 5",  u8"item 6",  u8"item 7",
    u8"item 8", u8"item 9", u8"item 10", u8"item 11", u8"item 12", u8"item 13", u8"item 14", u8"item 15"};
inline int longItemIndex = 0;
// keybind 的 onPress 回调计数。
inline int keybindPresses = 0;

// ---- 主题 ----------------------------------------------------------------
//
// 0 = 默认深色，1 = light()，2..5 = Catppuccin 的四种风格。
// 主题在每帧开头应用（见 showExample），所以点下按钮的下一帧生效。
inline int themeIndex = 0;
inline int appliedTheme = -1;

inline void applyTheme(ReZeroGui::Context &ctx, int index) {
    ReZeroGui::Style &style = ctx.style();
    switch (index) {
    case 1:
        style.light();
        break;
    case 2:
        style.catppuccinMocha();
        break;
    case 3:
        style.catppuccinMacchiato();
        break;
    case 4:
        style.catppuccinFrappe();
        break;
    case 5:
        style.catppuccinLatte();
        break;
    default:
        style.resetToDefault();
        break;
    }
    appliedTheme = index;
}

// 只在本帧还没应用过当前主题时换一次，别每帧都重置样式。
inline void syncTheme(ReZeroGui::Context &ctx) {
    if (appliedTheme != themeIndex) {
        applyTheme(ctx, themeIndex);
    }
}

inline void drawDemo(ReZeroGui::Ui &ui) {
    ui.separatorText(u8"theme");
    ui.radioButton(u8"Dark", 0).selected(&themeIndex);
    ui.sameLine();
    ui.radioButton(u8"Light", 1).selected(&themeIndex);
    ui.sameLine();
    ui.radioButton(u8"Mocha", 2).selected(&themeIndex);
    ui.radioButton(u8"Macchiato", 3).selected(&themeIndex);
    ui.sameLine();
    ui.radioButton(u8"Frappe", 4).selected(&themeIndex);
    ui.sameLine();
    ui.radioButton(u8"Latte", 5).selected(&themeIndex);
    ui.separatorText(u8"button");
    ui.text(u8"clicks: {}", clickCount);
    ui.button(u8"Click me").onClick([](auto &) { clickCount += 1; });
    ui.button(u8" ").fillWidth().onClick([](auto &) { clickCount += 1; });
    ui.button(u8"disabled").fillWidth().disabled();
    ui.separatorText(u8"checkbox");
    ui.checkbox(u8"Wireframe").checked(&wireframe);
    ui.checkbox(u8"Show grid").checked(&showGrid).alignment(ReZeroGui::HorizontalAlignment::End);
    ui.checkbox(u8"Show grid1").checked(&showGrid).alignment(ReZeroGui::HorizontalAlignment::SpaceBetween);
    ui.separatorText(u8"radiobutton");
    ui.radioButton(u8"Flat", 0).selected(&shading);
    ui.radioButton(u8"Smooth", 1).selected(&shading);
    ui.separatorText(u8"combo");
    // 下拉列表：点开、选一行，索引写回 shading（和上面两个单选按钮共用同一个变量）。
    ui.combo(u8"Shading##combo").items(shadingItems).selected(&shading);
    ui.combo(u8"Disabled##comboDisabled").items(shadingItems).selected(&shading).disabled();
    char8_t counter[48];
    std::snprintf((char *)counter, sizeof(counter), "clicks: %d", clickCount);
    // ui.text(counter);
    ui.separator();
    ui.separator();
    ui.separator();
    ui.text(u8"Shading");

    ui.separator();

    ui.keybind(u8"Smooth1").key(&duckKey).onPress([](auto &) { keybindPresses += 1; });
    // 无标签的 keybind：身份写在 "##" 后面，这一行只剩触发区；图标宽度可以自定义。
    ui.sameLine();
    ui.keybind(u8"##duckIcon").key(&duckKey).iconSize(28.0f);
    ui.text(u8"keybind presses: {}", keybindPresses);

    ui.slider<float>(u8"Exposure").value(&exposure).range(0.0f, 2.0f);
    ui.slider<int>(u8"Samples").value(&samples).range(1, 16);
    // 一行两个滑块：setNextItemWidth() 指定下一个控件宽度，sameLine() 接着排。
    const float halfWidth =
        (ui.ctx().contentRegionWidth() - ui.ctx().style().itemSpacing.x) * 0.5f;
    ui.ctx().setNextItemWidth(halfWidth);
    ui.slider<float>(u8"##halfA").value(&exposure).range(0.0f, 2.0f);
    ui.sameLine();
    ui.ctx().setNextItemWidth(halfWidth);
    ui.slider<float>(u8"##halfB").value(&progress).range(0.0f, 1.0f);
    // 也可以直接给控件定宽（不用管"下一个是谁"）。
    ui.combo(u8"Half##comboHalf").items(shadingItems).selected(&shading).width(halfWidth);
    ui.sameLine();
    ui.keybind(u8"##halfKey").key(&duckKey);
    ui.slider<int>(u8"Samples1").value(&samples).range(1, 16);
    ui.inputText(u8"Name").buffer(name).hint(u8"type a name");
    ui.progressBar().fraction(progress).overlay(u8"35%");
    ui.switchToggle(u8"toggle").checked(&wireframe);
}

inline void drawDemo2(ReZeroGui::Ui &ui) {
    ui.text(u8"hello world");
    if (ui.button(u8"Click me").fillWidth().onClick([](auto &) { clickCount += 1; }).clicked()) {
        std::fprintf(stderr, "button clicked\n");
    }
    ui.separatorText(u8"cool");
    ui.switchToggle(u8"Power1##power").checked(&labelIdEnabled).direction(ReZeroGui::LayoutDirection::Reverse);
    if (ui.keybind(u8"##duck").key(&duckKey).clicked()) {
        std::fprintf(stderr, "button clicked\n");
    }

    ui.combo(u8"Scroll##comboScroll").items(longItems).selected(&longItemIndex);
    ui.checkbox(u8"Wireframe11").checked(&wireframe);
    ui.separatorText(u8"scroll");
    // 滚动区域：内容比视口高，用滚轮或右侧滚动条查看。
    {
        ReZeroGui::ScrollArea area(ui, u8"##scrollDemo", 140.0f);
        if (area.begin()) {
            for (int index = 0; index < 40; ++index) {
                ui.text(u8"line {}", index);
            }
        }
    }
    // 同一行末尾再放一个控件：先给开关行一个宽度上限（SpaceBetween 于是不再撑满整行），
    // 再用 sameLine() 接着排。maxWidth 里减掉的是这一行与行尾控件之间的间距。
    const float tail = 90.0f;
    ui.switchToggle(u8"toggle1")
        .checked(&wireframe)
        .direction(ReZeroGui::LayoutDirection::Reverse)
        .alignment(ReZeroGui::HorizontalAlignment::SpaceBetween)
        .maxWidth(ui.ctx().contentRegionWidth() - tail - ui.ctx().style().itemSpacing.x);
    ui.sameLine();
    ui.button(u8"reset").width(tail);
}

// 标签里 "##" 的用法示例。
//
// 关键点：显示文本和控件身份是两回事。"##" 之前进界面，"##" 之后只进 ID 哈希。
inline void drawLabelIdDemo(ReZeroGui::Ui &ui) {
    ui.separatorText(u8"two controls, one visible name");
    ui.text(u8"left {}   right {}", labelIdLeftClicks, labelIdRightClicks);

    // 两个按钮显示的都是 "Reset"，但后缀不同，所以是各自独立的控件：点左边只加左边。
    // 如果两个都写成 u8"Reset"，它们会算出同一个 ID，点一个两个都响应。
    ui.button(u8"Reset##left").onClick([](auto &) { labelIdLeftClicks += 1; });
    ui.sameLine();
    ui.button(u8"Reset##right").onClick([](auto &) { labelIdRightClicks += 1; });

    ui.separatorText(u8"the label may change, the identity may not");
    // 标签里带上当前值：拖动时文字每帧都在变，但 "##volume" 让 ID 保持不变。
    // 去掉 "##volume" 的话，拖动过程中控件会"变成另一个控件"，值会断在半路。
    char8_t volumeLabel[32];
    std::snprintf(reinterpret_cast<char *>(volumeLabel), sizeof(volumeLabel), "Volume %.2f##volume",
                  static_cast<double>(labelIdVolume));
    ui.slider<float>(volumeLabel).value(&labelIdVolume).range(0.0f, 1.0f);
    ui.text(u8"volume {}", labelIdVolume);

    ui.separatorText(u8"other labelled controls work the same way");
    ui.checkbox(u8"Enabled##enabled").checked(&labelIdEnabled);
    ui.switchToggle(u8"Power##power").checked(&labelIdEnabled);
    ui.inputText(u8"Name##name").buffer(name).hint(u8"type a name");

    ui.separatorText(u8"content, not labels: ## is literal here");
    ui.text(u8"text() draws content, so ## shows up as typed");
    ui.text(u8"and formatting keeps it too: {} ## visible", 1);
}
auto lastTime = std::chrono::steady_clock::now();
float fps = 0.;

inline void showFPS(ReZeroGui::Context &ctx, uint32_t &frameCount) {

    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = now - lastTime;
    if (elapsed >= std::chrono::seconds(1)) {
        fps = static_cast<float>(frameCount) / std::chrono::duration<float>(elapsed).count();

        frameCount = 0;
        lastTime = now;
    }
    const auto displaySize = ctx.displaySize();
    ReZeroGui::WindowScope panel(ctx, (char8_t *)u8"FPS");
    panel.position(displaySize.x - 150.0f, 30.0f).titleBar(false).pin().show([](ReZeroGui::Ui &ui) {
        ui.text(u8"FPS: {}", fps);
    });
}

inline void showExample(ReZeroGui::Context &ctx) {
    // 主题在每帧开头应用：单选按钮改的是 themeIndex，下一帧换配色。
    syncTheme(ctx);
    {
        ReZeroGui::WindowScope panel(ctx, (char8_t *)u8"ReZeroGui");
        panel.position(40.0f, 40.0f).show(&drawDemo);
    }
    {
        // 只演示尺寸类样式项（圆角/边框），配色统一由上面的主题决定。
        ctx.style().frameRounding = 0;
        ctx.style().frameBorderSize = 0;
        ctx.style().windowBorderSize = 0;

        // ctx.style().pixel(PixelIndex index, Pixel value);
        ReZeroGui::WindowScope panel(ctx, (char8_t *)u8"Demo");
        panel.position(400.0f, 400.0f).show(drawDemo2);
    }
    {
        // 窗口标题也走 "##" 约定：标题栏显示的是 "Labels"，身份是 "labels"。
        // 把显示文本换成别的语言，窗口的位置、尺寸、折叠状态都还在。
        ReZeroGui::WindowScope panel(ctx, (char8_t *)u8"Labels##labels");
        panel.position(760.0f, 40.0f).show(drawLabelIdDemo);
    }
    {
        // 窗口滚动：内容高过 maxHeight 就截断，右侧出现滚动条，滚轮生效。
        ReZeroGui::WindowScope panel(ctx, (char8_t *)u8"Log##logWindow");
        panel.position(760.0f, 470.0f).maxHeight(240.0f).show([](ReZeroGui::Ui &ui) {
            for (int index = 0; index < 60; ++index) {
                ui.text(u8"entry {}", index);
            }
        });
    }
    static uint32_t frameCount = 0;
    frameCount += 1;
    showFPS(ctx, frameCount);
}
