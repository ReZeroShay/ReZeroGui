![Spotify Status](/assets/card.svg)

# ReZeroGui

A lightweight immediate mode GUI library for embedders.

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
ui.slider<float>(u8"##volume").value(&volume).range(0.0f, 1.0f).width(Sizing::grow());
```

尺寸有四种模式（`Sizing`）：

| 模式 | 含义 |
|---|---|
| `Sizing::fit()` | 按内容收缩（文字换行后仍受父宽度限制） |
| `Sizing::grow()` | 在父容器里分剩余空间（两个 grow 子节点平分） |
| `Sizing::fixed(px)` | 固定像素 |
| `Sizing::percent(0..1)` | 父内容区的比例 |

容器形式：

```cpp
{
    auto column = ui.column({.gap = 6.0f, .padding = Padding::all(12.0f)});
    // 开关 = 指示器（被动视图）+ 整块可点（容器行为）
    auto wire = ui.row({.gap = 6.0f, .alignY = Align::Center}).toggle(u8"wire", &wireframe);
    ui.checkboxMark(u8"##wire", &wireframe);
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

// 也可以贴在指定 id 的控件上（Clay 的 CLAY_ATTACH_TO_ELEMENT_WITH_ID）
ui.column({.floating = true, .attachTo = ui.ctx().id(u8"sidebarBlob4")}, {…});
```

## Widgets

```cpp
ui.text(u8"clicks: {}", count);
ui.button(u8"Click me").onClick([](Ui &) { count += 1; });
ui.checkboxMark(u8"##enabled", &enabled);        // 指示器：只画
ui.radioMark(u8"##dark", &theme, 0);             // 指示器：只画
ui.switchMark(u8"##power", &enabled);            // 指示器：只画
ui.slider<float>(u8"Exposure").value(&exposure).range(0.0f, 2.0f);
ui.inputText(u8"Name").buffer(name).hint(u8"type a name");
ui.progressBar().fraction(0.35f).overlay(u8"35%");
ui.separator();
ui.separatorText(u8"section");
ui.combo(u8"Shading").items(items).selected(&index);
ui.keybind(u8"Jump").key(&jumpKey);
```

标签位置是显式选项：`labelSide(LabelOptions::Side::Inline)` 让标签和控件排在一行，
默认 `Above`（标签在控件上方）。按钮、下拉、滑块等控件本身也是用行 / 列容器搭出来的。

### 开关类控件：指示器 + 整块可点

复选框 / 单选 / 开关拆成两个原语，不再把文字焊进控件：

- **指示器**：`checkboxMark` / `radioMark` / `switchMark` —— 被动视图，只读状态、只画；
- **整块可点**：容器的 `.toggle(id, &value)`（或 `.toggle(id, &index, option)`）——
  命中区就是容器矩形，悬停叠一层淡底色，点击翻转 / 选中。

文字、图标、数值、快捷键都由 flex 排，顺序就是声明顺序：

```cpp
auto row = ui.row({.gap = 8.0f, .alignY = Align::Center}).toggle(u8"aimbot", &aimbot);
ui.switchMark(u8"##aimbot", &aimbot).trackSize(26.0f, 14.0f).accent(accent);  // 指示器
ui.text(u8"Aimbot");                                             // 任意内容
auto filler = ui.column({.width = Sizing::grow()});              // 撑开剩余空间（没有 spacer 控件）
filler.close();
ui.text(u8"F1").color(dim);
```

“文字在左、方块在右”就是把两行顺序换过来；整行都能点，不需要额外的属性。
`LabelOptions`（`labelSide` / `labelWidth`）服务于 slider / combo / input / keybind：这些控件的
“标签 + 输入区”是一起画出来的，标签位置只能由它们自己决定。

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

交互发生在帧末求解之后：

- `onClick` / `onChange` / `onCommit`：本帧执行（改状态给下一帧用）；
- `clicked()` / `hovered()` / `pressed()`：返回**上一帧**解析结果。

> 回调在整个帧的声明结束之后才执行。回调里不要按引用捕获已经离开作用域的局部变量；
> 请捕获 `this`、全局状态，或保证对象活到帧末。

## Windows / Popups / Scrolling

```cpp
// show() 在闭包结束时就关窗口：连续声明多个窗口不需要再套 {}。
WindowScope window(ctx, u8"Panel");
window.position(40.0f, 40.0f).show([](Ui &ui) {
    ui.text(u8"hello");
});

// 手动 begin() / close() 也行（需要往窗口里追加内容时）。
WindowScope log(ctx, u8"Log");
if (log.begin()) {
    Ui ui(ctx);
    ui.text(u8"world");
    log.close();
}

{
    ScrollArea area(ui, ui.ctx().id(u8"##log"), {.height = Sizing::fixed(160.0f)});
    if (area.begin()) {
        for (int line = 0; line < 100; ++line) {
            ui.text(u8"entry {}", line);
        }
    }
}

// 弹窗：按触发控件定位，自动翻转 / 夹到屏幕内；点外部或 Esc 关闭。
ReZeroGui::Popup popup(ui, {.id = popupId, .trigger = triggerId, .open = &openState});
if (popup.begin()) {
    ui.button(u8"Rename");
    ui.button(u8"Delete");
}
```

窗口、滚动条、滚轮与平滑滚动都由库内建；滚动区域参与 flex 布局，支持嵌套。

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
