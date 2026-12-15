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

inline int resetLeftClicks = 0;
inline int resetRightClicks = 0;
inline float volumeValue = 0.5f;
inline bool powerEnabled = false;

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
// 开关区域和指示器都用容器内的结构位置做身份，显示文字与身份无关。
inline void labeledCheckbox(Ui &ui, u8StringView text, bool *value) {
    auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(value);
    ui.checkboxMark(value);
    ui.text(text);
}

inline void labeledRadio(Ui &ui, u8StringView text, int *selected, int option) {
    auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(selected, option);
    ui.radioMark(selected, option);
    ui.text(text);
}

inline void labeledSwitch(Ui &ui, u8StringView text, bool *value) {
    auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(value);
    ui.switchMark(value);
    ui.text(text);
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
    labeledSwitch(ui, u8"Power", &powerEnabled);

    ui.separatorText(u8"combo");
    ui.text(u8"Shading");
    ui.combo().items(shadingItems).selected(&shading);
    ui.text(u8"Disabled");
    ui.combo().items(shadingItems).selected(&shading).disabled();
    ui.text(u8"Scroll");
    ui.combo().items(longItems).selected(&longItemIndex);

    ui.separatorText(u8"keybind");
    {
        auto row = ui.row({.gap = 8.0f, .alignY = Align::Center});
        ui.text(u8"Smooth1");
        ui.keybind().key(&duckKey).onPress([](Ui &) { keybindPresses += 1; });
    }
    ui.text(u8"keybind presses: {}", keybindPresses);

    ui.separatorText(u8"slider");
    ui.text(u8"Exposure");
    ui.slider<float>(&exposure).range(0.0f, 2.0f);
    ui.text(u8"Samples");
    ui.slider<int>(&samples).range(1, 16);
    {
        auto row = ui.row({.gap = 8.0f, .alignY = Align::Center});
        ui.slider<float>(&exposure).range(0.0f, 2.0f).width(Sizing::grow());
        ui.slider<float>(&progress).range(0.0f, 1.0f).width(Sizing::grow());
    }

    ui.separatorText(u8"input / progress");
    ui.text(u8"Name");
    ui.inputText().buffer(name).hint(u8"type a name");
    ui.progressBar().fraction(progress).overlay(u8"35%");
}

inline void drawDemo2(Ui &ui) {
    ui.text(u8"hello world");
    ui.button(u8"Click me").width(Sizing::grow()).onClick([](Ui &) { clickCount += 1; });
    // 顺序就是声明顺序：先放文字、再放指示器，就是“文字在左”。
    {
        auto row = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(&powerEnabled);
        ui.text(u8"Power1");
        ui.switchMark(&powerEnabled);
    }

    ui.separatorText(u8"scroll");
    {
        ScrollArea area(ui, ui.ctx().id(u8"scrollDemo"), {.height = Sizing::fixed(140.0f)});
        for (int index = 0; index < 40; ++index) {
            ui.text(u8"line {}", index);
        }
    }

    // 标签在左、按钮在右：行容器负责分布，按钮不再需要手算剩余宽度。
    {
        auto row = ui.row({.gap = 8.0f, .alignX = Align::SpaceBetween, .alignY = Align::Center});
        ui.text(u8"reset");
        ui.button(u8"reset").width(Sizing::fixed(90.0f)).onClick([](Ui &) { clickCount = 0; });
    }
}

inline void drawIdentityDemo(Ui &ui) {
    ui.separatorText(u8"same visible name, independent controls");
    ui.text(u8"left {}   right {}", resetLeftClicks, resetRightClicks);

    // 两个按钮文字相同；身份来自它们在节点树里的位置，因此不会撞 id。
    {
        auto row = ui.row({.gap = 8.0f});
        ui.button(u8"Reset").onClick([](Ui &) { resetLeftClicks += 1; });
        ui.button(u8"Reset").onClick([](Ui &) { resetRightClicks += 1; });
    }

    ui.separatorText(u8"label and identity are separate");
    ui.text(u8"Volume {}", static_cast<double>(volumeValue));
    // 显示文字是独立的 ui.text()；控件只有身份（.id）和绑定值，不画标签。
    ui.slider<float>(&volumeValue).range(0.0f, 1.0f).id(u8"volume");

    ui.separatorText(u8"other controls compose the same way");
    labeledCheckbox(ui, u8"Enabled", &powerEnabled);
    labeledSwitch(ui, u8"Power", &powerEnabled);
    ui.text(u8"Name");
    ui.inputText().buffer(name).hint(u8"type a name");

    ui.separatorText(u8"text is content");
    ui.text(u8"text() draws content literally, including ##");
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
    panel.id(u8"fps").position(displaySize.x - 150.0f, 30.0f).titleBar(false).pin().show([](Ui &ui) {
        ui.text(u8"FPS: {}", fps);
    });
}

inline void showExample(Context &ctx) {
    syncTheme(ctx);

    WindowScope main(ctx, u8"ReZeroGui");
    main.id(u8"main").position(40.0f, 40.0f).show(&drawDemo);

    // 这一个窗口演示"关掉圆角和边框"的外观；改完要恢复，别把样式漏给后面的窗口。
    const float savedRounding = ctx.style().frameRounding;
    const float savedFrameBorder = ctx.style().frameBorderSize;
    const float savedWindowBorder = ctx.style().windowBorderSize;
    ctx.style().frameRounding = 0.0f;
    ctx.style().frameBorderSize = 0.0f;
    ctx.style().windowBorderSize = 0.0f;
    WindowScope demo(ctx, u8"Demo");
    demo.id(u8"demo").position(400.0f, 400.0f).show(drawDemo2);
    ctx.style().frameRounding = savedRounding;
    ctx.style().frameBorderSize = savedFrameBorder;
    ctx.style().windowBorderSize = savedWindowBorder;

    WindowScope labels(ctx, u8"Labels");
    labels.id(u8"labels").position(760.0f, 40.0f).show(drawIdentityDemo);

    WindowScope log(ctx, u8"Log");
    log.id(u8"logWindow").position(760.0f, 470.0f).maxHeight(240.0f).show([](Ui &ui) {
        for (int index = 0; index < 60; ++index) {
            ui.text(u8"entry {}", index);
        }
    });

    static uint32_t frameCount = 0;
    frameCount += 1;
    showFPS(ctx, frameCount);
}
