#include <chrono>
#include <ReZeroGui/ReZeroGui.h>

using namespace ReZeroGui;

inline static int clickCount = 0;
inline bool wireframe = true;
inline bool showGrid = false;
inline int shading = 1;
inline float exposure = 0.5f;
inline int samples = 8;
inline char8_t name[32] = u8"ReZero";
inline float progress = 0.35f;
inline Input::KeyCode duckKey = Input::KeyCode::None;

inline int labelIdLeftClicks = 0;
inline int labelIdRightClicks = 0;
inline float labelIdVolume = 0.5f;
inline bool labelIdEnabled = false;

inline const u8StringView shadingItems[] = {u8"Flat", u8"Smooth"};

inline const u8StringView longItems[] = {
    u8"item 0", u8"item 1", u8"item 2",  u8"item 3",  u8"item 4",  u8"item 5",  u8"item 6",  u8"item 7",
    u8"item 8", u8"item 9", u8"item 10", u8"item 11", u8"item 12", u8"item 13", u8"item 14", u8"item 15"};
inline int longItemIndex = 0;
inline int keybindPresses = 0;

// ---- 主题 ----------------------------------------------------------------
inline int themeIndex = 0;
inline int appliedTheme = -1;

inline void applyTheme(Context &ctx, int index) {
    Style &style = ctx.style();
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

inline void syncTheme(Context &ctx) {
    if (appliedTheme != themeIndex) {
        applyTheme(ctx, themeIndex);
    }
}

// 库只给两个原语：指示器（被动视图）+ 整块可点（容器行为）。
// “复选框 + 文字”这种组合由调用方按需拼；下面三个函数就是示例里的写法，复制出去即可。
inline void labeledCheckbox(Ui &ui, u8StringView label, bool *value) {
    auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(label, value);
    ui.checkboxMark(label, value);
    ui.text(labelText(label));
}

inline void labeledRadio(Ui &ui, u8StringView label, int *selected, int option) {
    auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(label, selected, option);
    ui.radioMark(label, selected, option);
    ui.text(labelText(label));
}

inline void labeledSwitch(Ui &ui, u8StringView label, bool *value) {
    auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(label, value);
    ui.switchMark(label, value);
    ui.text(labelText(label));
}

inline void drawDemo(Ui &ui) {
    ui.separatorText(u8"theme");
    {
        auto row = ui.row({.gap = 6.0f, .alignY = Align::Center});
        labeledRadio(ui, u8"Dark", &themeIndex, 0);
        labeledRadio(ui, u8"Light", &themeIndex, 1);
        labeledRadio(ui, u8"Mocha", &themeIndex, 2);
    }
    {
        auto row = ui.row({.gap = 6.0f, .alignY = Align::Center});
        labeledRadio(ui, u8"Macchiato", &themeIndex, 3);
        labeledRadio(ui, u8"Frappe", &themeIndex, 4);
        labeledRadio(ui, u8"Latte", &themeIndex, 5);
    }

    ui.separatorText(u8"button");
    ui.text(u8"clicks: {}", clickCount);
    ui.button(u8"Click me").onClick([](Ui &) { clickCount += 1; });
    ui.button(u8" ").width(Sizing::grow()).onClick([](Ui &) { clickCount += 1; });
    ui.button(u8"disabled").width(Sizing::grow()).disabled();

    ui.separatorText(u8"checkbox / switch");
    labeledCheckbox(ui, u8"Wireframe", &wireframe);
    labeledCheckbox(ui, u8"Show grid", &showGrid);
    labeledSwitch(ui, u8"Power", &labelIdEnabled);

    ui.separatorText(u8"combo");
    ui.combo(u8"Shading##combo").items(shadingItems).selected(&shading);
    ui.combo(u8"Disabled##comboDisabled").items(shadingItems).selected(&shading).disabled();
    ui.combo(u8"Scroll##comboScroll").items(longItems).selected(&longItemIndex);

    ui.separatorText(u8"keybind");
    ui.keybind(u8"Smooth1").key(&duckKey).onPress([](Ui &) { keybindPresses += 1; });
    ui.text(u8"keybind presses: {}", keybindPresses);

    ui.separatorText(u8"slider");
    ui.slider<float>(u8"Exposure").value(&exposure).range(0.0f, 2.0f);
    ui.slider<int>(u8"Samples").value(&samples).range(1, 16);
    {
        auto row = ui.row({.gap = 8.0f, .alignY = Align::Center});
        ui.slider<float>(u8"##halfA").value(&exposure).range(0.0f, 2.0f).width(Sizing::grow());
        ui.slider<float>(u8"##halfB").value(&progress).range(0.0f, 1.0f).width(Sizing::grow());
    }

    ui.separatorText(u8"input / progress");
    ui.inputText(u8"Name").buffer(name).hint(u8"type a name");
    ui.progressBar().fraction(progress).overlay(u8"35%");
}

inline void drawDemo2(Ui &ui) {
    ui.text(u8"hello world");
    ui.button(u8"Click me").width(Sizing::grow()).onClick([](Ui &) { clickCount += 1; });
    // 顺序就是声明顺序：先放文字、再放指示器，就是“文字在左”。
    {
        auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(u8"Power1##power", &labelIdEnabled);
        ui.text(u8"Power1");
        ui.switchMark(u8"Power1##power", &labelIdEnabled);
    }

    ui.separatorText(u8"scroll");
    {
        ScrollArea area(ui, ui.ctx().id(u8"##scrollDemo"), {.height = Sizing::fixed(140.0f)});
        if (area.begin()) {
            for (int index = 0; index < 40; ++index) {
                ui.text(u8"line {}", index);
            }
        }
    }

    // 标签在左、按钮在右：行容器负责分布，按钮不再需要手算剩余宽度。
    {
        auto row = ui.row({.gap = 8.0f, .alignX = Align::SpaceBetween, .alignY = Align::Center});
        ui.text(u8"reset");
        ui.button(u8"reset##resetButton").width(Sizing::fixed(90.0f)).onClick([](Ui &) { clickCount = 0; });
    }
}

inline void drawLabelIdDemo(Ui &ui) {
    ui.separatorText(u8"two controls, one visible name");
    ui.text(u8"left {}   right {}", labelIdLeftClicks, labelIdRightClicks);

    {
        auto row = ui.row({.gap = 8.0f});
        ui.button(u8"Reset##left").onClick([](Ui &) { labelIdLeftClicks += 1; });
        ui.button(u8"Reset##right").onClick([](Ui &) { labelIdRightClicks += 1; });
    }

    ui.separatorText(u8"the label may change, the identity may not");
    char8_t volumeLabel[32];
    std::snprintf(reinterpret_cast<char *>(volumeLabel), sizeof(volumeLabel), "Volume %.2f##volume",
                  static_cast<double>(labelIdVolume));
    ui.slider<float>(volumeLabel).value(&labelIdVolume).range(0.0f, 1.0f);
    ui.text(u8"volume {}", labelIdVolume);

    ui.separatorText(u8"other labelled controls work the same way");
    labeledCheckbox(ui, u8"Enabled##enabled", &labelIdEnabled);
    labeledSwitch(ui, u8"Power##power", &labelIdEnabled);
    ui.inputText(u8"Name##name").buffer(name).hint(u8"type a name");

    ui.separatorText(u8"content, not labels: ## is literal here");
    ui.text(u8"text() draws content, so ## shows up as typed");
    ui.text(u8"and formatting keeps it too: {} ## visible", 1);
}

inline auto lastTime = std::chrono::steady_clock::now();
inline float fps = 0.0f;

inline void showFPS(Context &ctx, uint32_t &frameCount) {
    const auto now = std::chrono::steady_clock::now();
    const auto elapsed = now - lastTime;
    if (elapsed >= std::chrono::seconds(1)) {
        fps = static_cast<float>(frameCount) / std::chrono::duration<float>(elapsed).count();
        frameCount = 0;
        lastTime = now;
    }
    const auto displaySize = ctx.displaySize();
    WindowScope panel(ctx, u8"FPS");
    panel.position(displaySize.x - 150.0f, 30.0f).titleBar(false).pin().show([](Ui &ui) {
        ui.text(u8"FPS: {}", fps);
    });
}

inline void showExample(Context &ctx) {
    syncTheme(ctx);

    WindowScope main(ctx, u8"ReZeroGui");
    main.position(40.0f, 40.0f).show(&drawDemo);

    // 这一个窗口演示"关掉圆角和边框"的外观；改完要恢复，别把样式漏给后面的窗口。
    const float savedRounding = ctx.style().frameRounding;
    const float savedFrameBorder = ctx.style().frameBorderSize;
    const float savedWindowBorder = ctx.style().windowBorderSize;
    ctx.style().frameRounding = 0.0f;
    ctx.style().frameBorderSize = 0.0f;
    ctx.style().windowBorderSize = 0.0f;
    WindowScope demo(ctx, u8"Demo");
    demo.position(400.0f, 400.0f).show(drawDemo2);
    ctx.style().frameRounding = savedRounding;
    ctx.style().frameBorderSize = savedFrameBorder;
    ctx.style().windowBorderSize = savedWindowBorder;

    WindowScope labels(ctx, u8"Labels##labels");
    labels.position(760.0f, 40.0f).show(drawLabelIdDemo);

    WindowScope log(ctx, u8"Log##logWindow");
    log.position(760.0f, 470.0f).maxHeight(240.0f).show([](Ui &ui) {
        for (int index = 0; index < 60; ++index) {
            ui.text(u8"entry {}", index);
        }
    });

    static uint32_t frameCount = 0;
    frameCount += 1;
    showFPS(ctx, frameCount);
}
