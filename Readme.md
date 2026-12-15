![Spotify Status](/assets/card.svg)

# ReZeroGui

A lightweight flex-first immediate-mode GUI library for embedders.

## Requirements
- A C++ compiler (MSVC, GCC or Clang)
- CMake 3.25 or newer

## Layout

布局是 **Clay 风格的 flex**：声明时只建立节点树，一帧的声明结束后统一求解、定位、绘制。
控件不计算自己的屏幕坐标；它只声明"要多大"，位置由容器决定。

```cpp
using namespace ReZeroGui;

// 一行：标签 + 占满剩余宽度的控件
auto row = ui.row({.gap = 8.0f, .alignY = Align::Center});
ui.text(u8"Volume").width(Sizing::fixed(80.0f));
ui.slider<float>(&volume).range(0.0f, 1.0f).width(Sizing::grow());
```

尺寸有四种模式（`Sizing`）：

| 模式 | 含义 |
|---|---|
| `Sizing::fit()` | 按内容收缩（文字换行后仍受父宽度限制） |
| `Sizing::grow()` | 在父容器里分剩余空间（两个 grow 子节点平分） |
| `Sizing::fixed(px)` | 固定像素 |
| `Sizing::percent(0..1)` | 父内容区的比例 |

### 显示内容与身份分开

控件只画自己，身份由 `.id()` 显式给出或按节点在树中的位置自动生成；
标签文本不再参与 id，`##` 也没有特殊含义：

- `ui.button(u8"Reset")` 的显示文字只用于按钮内容；两个同名按钮自动得到不同身份。
- 需要跨帧引用、当弹窗锚点或做 `attachTo` 目标的节点写显式身份：

```cpp
const Id triggerId = ui.ctx().id(u8"openPanel");
ui.button(u8"Open").id(triggerId);
```

- 自动身份是"父节点 + 在兄弟中的序号"：改显示文字不会丢状态，但增删同级节点会改变后面节点的身份。
  拖拽、输入焦点这类需要跨结构变化保持的状态，最好写 `.id("name")`。
- 容器同样可用 `.id()`（要在创建子节点之前调用）或 `LayoutOptions::id` 指定身份。

容器形式：

```cpp
{
    auto column = ui.column({.gap = 6.0f, .padding = Padding::all(12.0f)});
    // 开关 = 指示器（被动视图）+ 整块可点（容器行为）
    auto wire = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(&wireframe);
    ui.checkboxMark(&wireframe);
    ui.text(u8"Wireframe");

    auto buttons = ui.row({.gap = 8.0f, .alignX = Align::End});
    ui.button(u8"OK").width(Sizing::fixed(96.0f));
    ui.button(u8"Cancel").width(Sizing::fixed(96.0f));
}
```

对齐用 `alignX` / `alignY`（`Start` / `Center` / `End` / `SpaceBetween`）。没有 `sameLine`、
`setNextItemWidth`、`contentRegionWidth`：一行就是一个 `ui.row()`。

除了 `Sizing`，容器还支持 `minWidth` / `minHeight`（Clay 的 `CLAY_SIZING_FIT(.min = …)`）、
`aspectRatio`（宽 / 高，高度是 `Fit` 时按宽度算出来）和 **浮动**：

```cpp
// 50% 宽、300 高、贴在父容器顶部居中，浮在其它内容上面（不参与流式排版）
auto overlay = ui.column({.width = Sizing::percent(0.5f), .height = Sizing::fixed(300.0f),
                          .floating = true,
                          .attachElement = AttachPoint::CenterTop,
                          .attachTarget = AttachPoint::CenterTop},
                         {.background = true, .color = Pixel(0.5f, 0.3f, 0.8f, 0.8f), .rounding = 8.0f});
ui.text(u8"floating");
overlay.close();

// 也可以贴在指定 id 的控件上（Clay 的 CLAY_ATTACH_TO_ELEMENT_WITH_ID）：
// 目标节点创建时用 .id(ui.ctx().id(u8"sidebarBlob4")) 标出身份。
const Id sidebarId = ui.ctx().id(u8"sidebarBlob4");
ui.column({.floating = true, .attachTo = sidebarId}, {…});
```

## Widgets

```cpp
ui.text(u8"clicks: {}", count);
ui.button(u8"Click me").onClick([](Ui &) { count += 1; });
ui.checkboxMark(&enabled);                       // 指示器：只画
ui.radioMark(&theme, 0);                         // 指示器：只画
ui.switchMark(&enabled);                         // 指示器：只画
ui.slider<float>(&exposure).range(0.0f, 2.0f);
ui.inputText().buffer(name).hint(u8"type a name");
ui.progressBar().fraction(0.35f).overlay(u8"35%");
ui.separator();
ui.separatorText(u8"section");
ui.combo().items(items).selected(&index);
ui.keybind().key(&jumpKey);
```

slider / input / combo / keybind **不画标签**；标签用 `ui.text()` 放进同一行或上方，位置由容器决定：

```cpp
ui.text(u8"Shading");
ui.combo().items(items).selected(&index);

auto row = ui.row({.gap = 8.0f, .alignY = Align::Center});
ui.text(u8"Smooth1");
ui.keybind().key(&jumpKey);
```

需要被外部引用的控件用 `.id()`；默认宽度为 `Grow` 的 slider / input / combo 会自报一个
最小内在宽度（`style.fontSize * 8`），所以放在自适应（Fit）窗口里也不会被压成 0 宽。

### 开关类控件：指示器 + 整块可点

复选框 / 单选 / 开关拆成两个原语，不再把文字焊进控件：

- **指示器**：`checkboxMark` / `radioMark` / `switchMark` —— 被动视图，只读状态、只画；
- **整块可点**：容器的 `.toggle(&value)`（或 `.toggle(&index, option)`）——
  命中区就是容器矩形，悬停叠一层淡底色，点击翻转 / 选中。

文字、图标、数值、快捷键都由 flex 排，顺序就是声明顺序：

```cpp
auto row = ui.row({.gap = 8.0f, .alignY = Align::Center}).toggle(&aimbot);
ui.switchMark(&aimbot).trackSize(26.0f, 14.0f).accent(accent).background(offTrack);  // 指示器（background 控制关闭态轨道色）
ui.text(u8"Aimbot");                                            // 任意内容
auto filler = ui.column({.width = Sizing::grow()});             // 撑开剩余空间（没有 spacer 控件）
filler.close();
ui.text(u8"F1").color(dim);
```

“文字在左、方块在右”就是把两行顺序换过来；整行都能点，不需要额外的属性。
开关区域的身份是容器自己的身份；要用作弹窗锚点时写 `.id(u8"aim").toggle(&aimbot)`。

文字还能指定行内对齐、行高和字间距（Clay 的 `textAlignment` / `lineHeight` / `letterSpacing`）：

```cpp
ui.text(u8"居中标题").align(Align::Center).lineHeight(60.0f).letterSpacing(5.0f).width(Sizing::grow());
```

图片元素用纹理 id，`Context::createTexture(width, height, rgba)` 建纹理（像素要一直有效）：

```cpp
ui.image(textureIds.atlas).width(Sizing::grow()).aspectRatio(1136.0f / 1194.0f).rounding(8.0f);
```

字体不是只有一套：`ctx.fonts().addFont({.data, .size, .sizePixels, …})` 注册多套，每个字体各自
一张图集纹理，`ui.text(...).font(id)` / `ui.button(...).font(id)` 选用。`FontParams::subpixelBits`
控制栅格化质量（默认 4 = 16×16 超采样，最平滑也最慢；小字号用 2 就够）。

按钮默认走主题配色；要画 Clay 那种纯色块（或"平时透明、悬停才亮"的列表行），用
`frame()` / `padding()` / `textColor()` 覆盖（还可以用 `font()` / `letterSpacing()` / `textAlign()` 调字体和排版）：

```cpp
ui.button(u8"File")
    .frame({.background = true, .color = Pixel::fromBytes(140, 140, 140), .rounding = 5.0f})
    .padding({16.0f, 16.0f, 8.0f, 8.0f})
    .textColor(Pixel::fromBytes(255, 255, 255));

// background 留 false：不画底；hoveredColor 让悬停时浮出半透明底色。
ui.button(u8"Article 4")
    .frame({.hoveredColor = Pixel::fromBytes(120, 120, 120, 120), .rounding = 8.0f});
```

交互发生在帧末求解之后，只通过回调交给调用方：

- `onClick` / `onChange` / `onCommit`：帧末执行，改的状态供下一帧声明使用；
- 按钮 `onHover`：悬停期间每帧在帧末调用，不会在离开时自动触发"结束"回调；
  用它在声明期置一个标志，下一帧根据标志决定是否展开悬停菜单；
- 没有 `.clicked()` / `.hovered()` / `.pressed()` 这类返回上一帧结果的轮询 API。

> 回调在整个帧的声明结束之后才执行。回调里不要按引用捕获已经离开作用域的局部变量；
> 请捕获 `this`、全局状态，或保证对象活到帧末。

## Windows / Popups / Scrolling

```cpp
// show() 在闭包结束时就关窗口：连续声明多个窗口不需要再套 {}。
// 标题只用来显示，窗口身份用 .id() 指定；不写时按声明顺序自动生成。
WindowScope window(ctx, u8"Panel");
window.id(u8"panel").position(40.0f, 40.0f).show([](Ui &ui) {
    ui.text(u8"hello");
});

// 自定义标题栏：titleBar(false) 后，用 .windowDrag() 让任意 flex 容器负责拖动窗口。
// 标题栏里建议只放被动内容；窗口的其它交互控件照常放在下面。
WindowScope custom(ctx, u8"Custom");
custom.id(u8"custom").titleBar(false).show([](Ui &ui) {
    auto header = ui.row({.padding = Padding::all(8.0f)}).windowDrag();
    ui.text(u8"Custom title");
    header.close();
});

// 内容在构造的作用域里：ScrollArea 本身进入滚动容器，析构时关闭。
{
    ScrollArea area(ui, ui.ctx().id(u8"log"), {.height = Sizing::fixed(160.0f)});
    for (int line = 0; line < 100; ++line) {
        ui.text(u8"entry {}", line);
    }
}

// 弹窗：按触发控件定位，自动翻转 / 夹到屏幕内；点外部或 Esc 关闭。
// trigger 必须指向一个显式身份（这里是上面的 triggerId）。
ReZeroGui::Popup popup(ui, {.id = popupId, .trigger = triggerId, .open = &openState});
popup.show([](Ui &ui) {
    ui.button(u8"Rename");
    ui.button(u8"Delete");
});
```

窗口标题栏可拖动；自适应高度的窗口在内容超过屏幕剩余高度时自动在窗口内滚动（`maxHeight`
还可以限制更小的高度）。没有折叠 / 关闭按钮，也不需要手动 `beginWindow` / `endWindow`。
滚动条、滚轮与平滑滚动都由库内建；滚动区域参与 flex 布局，支持嵌套。

## Clay demos

`examples/ClayDemos` 把 Clay 仓库里 `examples/` 的布局移植到了 ReZeroGui（后端仍用
ReZeroGui 自己的 Dx11 宿主，不依赖 Clay 的 renderer）。启动后左侧可以切换：

| Demo | 来源 |
|---|---|
| 1. Video demo | `shared-layouts/clay-video-demo.c`（以及所有复用它的后端示例） |
| 2. Sidebar & scrolling | `raylib-sidebar-scrolling-container` / GLES3-SDL2 版本 |
| 3. Official website | `clay-official-website`（header / landing / features / syntax / performance / renderer） |
| 4. Document (cairo) | `cairo-pdf-rendering` 的 A4 页面布局 |
| 5. Corner radius | `sokol-corner-radius` |
| 6. Settings (termbox) | `termbox2-demo` 的设置面板 |
| 7. Cheat menus | 原创：五套紧凑的作弊菜单 / trainer 面板风格 UI（只做界面） |

Clay 的 examples 目录比这里多，但去掉后端/platform 之后大多复用同一套布局：
`introducing-clay-video-demo`、`GLES3-*`、`SDL2/SDL3-*`、`sokol-video-demo`、
`win32_gdi`、`raylib-multi-context` 都是 video demo 或它的两遍绘制；`playdate` 是
video demo 的缩小版；`cpp-project-example` 是构建示例。

引擎仍然做不到：逐角圆角、逐边边框宽度、`betweenChildren` 边框、flex-wrap、
grow 权重、文字两端对齐（详见 `HANDOFF.md` 的“已知缺口”）。

## Gallery
