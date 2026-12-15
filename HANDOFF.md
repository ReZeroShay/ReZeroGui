# ReZeroGui 重构交接文档

> 生成时间：2026-12-14
> 用途：新会话继续 ReZeroGui 的布局重构 / Clay 示例移植工作。
> 两个仓库：`D:\ReZeroGui`（被重构的库）、`D:\clay-main`（Clay 上游，作为参考和示例来源）。

---

## 0. 一句话现状

ReZeroGui 的布局是 **Clay 风格的「声明 → 求解 → 绘制」flex**；控件 API 由 `Sizing` 驱动，
**显示内容与身份分开**（显式 `.id()` 或结构身份；没有 `##`），slider / input / combo / keybind
不再自带标签；开关类拆成「指示器（被动视图）+ 整块可点（容器行为）」；作用域改为
`show(闭包)` / RAII，不再暴露 begin/end。引擎已支持图片、多字体、文字对齐 / 行高 / 字间距、
浮动元素、宽高比、最小尺寸。`examples/ClayDemos` 里有 **7 个示例**（6 个 Clay 移植 +
1 个原创作弊菜单），用真实字体和贴图渲染。所有改动都在工作区分支 `refactor/simplify` 上
（未合并回 master）。

> **2026-12-12 第五轮做了整体简化**：布局求解器合并成一套「按轴」实现（-227 行），
> 控件 builder 抽公共基类 + 合并三个指示器 builder（-280 行），删掉一批 pre-flex 遗留
> （Renderer.h / 纹理销毁通道 / 窗口几何 / DrawList 重排 / 死成员），把 `Span`/`Array`
> 换成 `std::span`/`std::array`。
>
> **2026-12-14 第六轮把 API 语义改成 Flex 优先**：删掉标签身份、控件自带标签、
> 上一帧轮询 API、窗口折叠 / 打开状态与 UI 作用域的 begin/end。**先读第 17 节**
> （最新 API 与验证），第 1~16 节是历史记录；16.5 里的 `WindowGeometry` 缓存条目已在
> 第 17 轮随窗口折叠一起删除。
>
> 新会话先读：第 17 节 → 第 1~3 节（引擎 / 控件 / 弹窗）→ 第 6 节（待办），
> 然后按第 7 / 17 节命令跑一遍测试。

---

## 1. 布局引擎

### 1.1 架构

```
声明（控件只建 Node，不画）
  → endFrame:
      1. solveWindows()        窗口根尺寸、body/滚动上限
      2. scroll（滚轮 + 平滑）  用上一帧视口判断滚轮归属
      3. positionSubtree()     写绝对矩形
      4. solvePopups()         弹窗按触发控件本帧矩形定位（翻转/夹取）
      5. resolveInteraction()  求解之后的命中测试（窗口按堆叠顺序，弹窗最后）
      6. paint                窗口进 foreground，弹窗进 overlay
```

> 第五轮之后，第 0 步的 `solveSize()` 内部只有两遍：先宽度（`Axis::Row`），再高度（`Axis::Column`），
> 两遍走同一个 `solveAxis()`。以前单独的 `measureHeights()` 阶段已删除，详见 §16.3。

### 1.2 文件

| 文件 | 内容 |
|---|---|
| `include/ReZeroGui/Layout.h` | 新引擎：`Axis`、`Sizing`、`Align`、`Padding`、`NodeConfig`、`Node`、四段求解器（量宽 → 分宽 → 量高 → 分高）、`positionSubtree`、`refreshChildrenHeights` |
| `include/ReZeroGui/Context.h` | 节点声明、窗口根/弹窗根、求解、滚动、交互、延迟绘制、窗口拖拽/折叠、字体纹理（保留原实现） |
| `include/ReZeroGui/Ui.h` | 全部控件重写：`Box`（Row/Column）、`Text`、`Button`、`Checkbox`、`Radio`、`Switch`、`Slider`、`InputText`、`ProgressBar`、`Separator`、`SeparatorText`、`Combo`、`KeyBind`、`Popup`、`ScrollArea`、`WindowScope` |
| `include/ReZeroGui/State.h` | 新增 `InteractionStore`（上一帧交互结果）、滚动槽的上一帧视口、`openPopup` |
| `examples/Example.h` | 迁移到新 API（`sameLine` / `setNextItemWidth` / 手算宽度全部删除） |

### 1.3 已删除的旧 API

`LayoutContext`、`placeItem`、`sameLine`、`newLine`、`contentRegionWidth`、`setNextItemWidth`、
`itemWidth`、`pushLayoutArea`、布局区域栈、滚轮候选栈、`WindowFrames`、`reorderWindowGeometry`。

### 1.4 尺寸语义

| 模式 | 主轴 | 交叉轴 |
|---|---|---|
| `Sizing::fit()` | 内容尺寸，受可用宽度夹取（文字换行） | 内容尺寸 |
| `Sizing::grow()` | 分剩余空间（等权） | 填满父内容区 |
| `Sizing::fixed(px)` | 固定 | 固定 |
| `Sizing::percent(0..1)` | 父内容区比例（父需有确定尺寸） | 同 |

- Fit 父容器里的 Grow 子：测量时按 Fit，分配时吃父剩余；
- `Align::SpaceBetween` 只在主轴生效；
- 没有 flex-wrap，没有 min-width（`maxWidth` 有）。

---

## 2. 控件 API

```cpp
using namespace ReZeroGui;

auto row = ui.row({.gap = 8.0f, .alignY = Align::Center});
ui.text(u8"Volume").width(Sizing::fixed(80.0f));
ui.slider<float>(u8"##volume").value(&v).range(0.0f, 1.0f).width(Sizing::grow());

ui.button(u8"OK").width(Sizing::grow()).onClick([](Ui &) { apply(); });
ui.combo(u8"Shading").items(items).selected(&index);
ui.inputText(u8"Name").buffer(name).hint(u8"type...").onCommit([](Ui &) { save(); });
```

- 开关类拆成两半：**指示器**（`ui.checkboxMark(u8"##id", &v)` / `radioMark` / `switchMark`，
  被动视图，必须带 `##` 标签做身份）+ **整块可点**（容器的 `.toggle(id, &value)` /
  `.toggle(id, &index, option)`，命中区 = 容器矩形，悬停叠一层淡色）。没有“带文字的复选框”控件了，
  文字/图标/数值由 flex 排；`Example.h` 里的 `labeledCheckbox/labeledRadio/labeledSwitch` 是示例内写法；
- `LabelOptions` 现在只服务于 combo / input / keybind（`Above / Inline`、`labelWidth`）；
- `##` 标签/身份约定保留；指针绑定 `value/checked/selected/buffer` 保留；
- 交互在帧末：`onClick / onChange / onCommit` 本帧执行；`clicked() / hovered() / pressed()`
  返回**上一帧**结果；
- 回调在帧末执行，**不要按引用捕获已离开作用域的局部变量**；
- 图片：`ui.image(textureId).width(...).aspectRatio(...)`；多字体：`ctx.fonts().addFont(...)` +
  `.font(id)`；文字：`.align() / .lineHeight() / .letterSpacing()`。

---

## 3. 弹窗 / 滚动

- `Popup{id, trigger, anchor, offset, flip, clamp, modal, dismissOnOutside, dismissOnEscape, open, ...}`：
  按触发控件 id 定位，自动翻转/夹取，点外部或 Esc 关闭；
- 内置 combo / keybind 的弹窗晚一帧打开（点击在帧末写 `state.openPopup`）；
- `ScrollArea(ui, id, {.height = Sizing::fixed(160)})`：参与 flex，内建滚动条、滚轮、平滑、
  嵌套仲裁；
- 窗口 `maxHeight` 仍然内建滚动；**固定高度窗口（width/height）的 body 不再滚动**，
  子节点用 Grow 填满窗口（`refreshChildrenHeights` 负责重新分配高度）。

---

## 4. 示例（`examples/ClayDemos`）

| Demo | 来源 |
|---|---|
| 1. Video demo | `shared-layouts/clay-video-demo.c` |
| 2. Sidebar & scrolling | `raylib-sidebar-scrolling-container`（头像图 / 浮动紫块 / 自绘滚动条） |
| 3. Official website | `clay-official-website` 桌面分支（header、5 色带、landing hero 卡、feature blocks、syntax / performance / renderer / debugger 页） |
| 4. Document (cairo) | `cairo-pdf-rendering` 的 A4 页面 |
| 5. Corner radius | `sokol-corner-radius` |
| 6. Settings (termbox) | `termbox2-demo` 的 `component_termbox_settings` |
| 7. Cheat menus | 原创：5 套紧凑作弊菜单 / trainer 面板风格 UI（只做界面） |

资源：`examples/ClayDemos/assets/`（Roboto / RobotoMono / Quicksand / Calistoga + 头像、check、
官网截图），来源与许可见 `assets/NOTICE.md`；`stb_image` 在 `third_party/stb/`。
CMake 会把 `assets/` 拷到 exe 旁边，缺资源时 demo 静默退回默认字体（`demo_smoke` 就靠这个）。

仍然做不到（引擎缺口）：逐角圆角、逐边边框宽度、`betweenChildren` 边框、文字换行只有空格断行
（无连字符 / 两端对齐）、`Sizing` 没有 flex-wrap 与 grow 权重、termbox 的终端画面本身。

---

## 5. 验证

| 检查 | 结果 |
|---|---|
| `build/_check/layout_test.cpp` | 布局求解器断言全过 |
| `build/_check/headless_test.cpp` | 全过（窗口/行/列、grow、点击、整块可点的开关、按词断行、滚动/滚轮、combo、输入框、keybind、窗口拖动、同一状态两个视图…） |
| `build/_check/demo_smoke.cpp` | **7 个 demo** 各 3 帧都有几何 |
| `build/_verify` 全量构建 | 9/9：Dx9 / Dx11 / Dx12 / ClayDemos |
| 实机 | 4 个 app 各跑数秒无断言 / 崩溃；截图见 `build/_shots/` |

**注意**：`build/_verify` 的 Ninja 不跟踪头文件依赖（`.ninja_deps` 是空的），改完头文件要删掉
对应 `.obj` 或 `--clean-first`，否则会“no work to do”。

---

## 6. 待办（按优先级）

1. **combo / slider 语义**：`ComboBuilder::changed()` 已在第五轮修好（选中项变化那一帧为 true）；
   `SliderBuilder::changed()` 仍然是“正在拖动”，并且没有 `onCommit`（松手一次）——如果要补，
   建议和 `TextInputBuilder::onCommit` 用同一个语义。
2. **键盘焦点导航**：没有 Tab/Shift+Tab、Enter/Space 激活、焦点环、弹窗焦点陷阱；
   目前只有文本输入聚焦和 keybind 监听。
3. **引擎缺口**：逐角圆角 / 逐边边框 / flex-wrap / grow 权重 / 文字两端对齐。
4. **弹窗外观**：`PopupOptions` 还没有逐面板底色 / 圆角（现在取 `style.popupBackground` +
   `style.frameRounding`）。
5. **启动成本**：7 套字体按 4×4~8×8 超采样预载，优化后窗口约 2 秒内出现；如果要更快，
   可以按需预载（现在 demo 已经把 `subpixelBits` 降到 2/3）。
6. `Ui.h` 里仍有少量未用辅助（`detail::scrollViewport`）；`Context::Roots` 只写不读；
   `build/` 下旧的手工检查 `.cpp`（style_check 等）仍是旧 API，不在 CMake 里。
7. 官网 demo 的两处近似：`CLAY_SIZING_FIT(.min = windowHeight - N)` 用 `Sizing::fixed(...)`；
   百分比宽度按父内容区全宽算（Clay 先扣 childGap），两端差约 18px。

---

## 7. 构建 / 测试命令

### ReZeroGui（MSVC + Ninja）

```powershell
cmd /c "call ""C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"" >nul && cmake -S D:\ReZeroGui -B D:\ReZeroGui\build\_verify -G Ninja -DCMAKE_CXX_COMPILER=cl -DCMAKE_BUILD_TYPE=Debug -DREZEROGUI_BUILD_EXAMPLES=ON -DFETCHCONTENT_SOURCE_DIR_REZEROTRUETYPE=D:/ReZeroGui/build/_deps/rezerotruetype-src"
cmake --build D:\ReZeroGui\build\_verify
D:\ReZeroGui\build\_verify\examples\ClayDemos\ClayDemos.exe
```

```powershell
cd D:\ReZeroGui\build\_check
cmd /c "build.bat headless_test.cpp"
.\headless_test.exe
cmd /c "build.bat demo_smoke.cpp /I D:\ReZeroGui\examples\ClayDemos"
.\demo_smoke.exe
```

`build.bat` 已封装 vcvars + `/std:c++latest` + 两个 include 目录；`.exe/.obj/.pdb/.log` 都在被忽略的 `build/` 下。

### Clay 上游示例（D:\clay-main）

```powershell
cmd /c "call ""C:\Program Files\Microsoft Visual Studio\2022\Community\VC\Auxiliary\Build\vcvars64.bat"" >nul && cmake -S D:\clay-main -B D:\clay-main\build -G Ninja -DCMAKE_BUILD_TYPE=Release"
cmake --build D:\clay-main\build --parallel
```

- 首次 configure 会 FetchContent 拉 raylib 5.5 / SDL2 / SDL_ttf / SDL_image / sokol / fontstash，
  **非常慢**（这是上次全量构建被中断的原因）；网络可用，但建议后台跑。
- 已构建好、可直接运行：
  - `D:\clay-main\build-win32gdi\win32_gdi.exe`（video demo，无外部依赖，已验证启动）
  - `D:\clay-main\build-cppexample\clay_examples_cpp_project_example.exe`（无窗口）
- `D:\clay-main\build-sokol` 是上次中断留下的半成品；`build-configure.log` / `sokol-config.log`
  是遗留日志，可删。
- 根 CMake 在 MSVC 下不构建：website、terminal、SDL3；GLES3 / cairo / termbox2 / playdate
  需要各自目录单独构建（详见 Readme 或上次对话）。

---

## 8. 未提交改动 / 注意事项

`git status`（`D:\ReZeroGui`）：

```
 M CMakeLists.txt          # 增加 ClayDemos 子目录
 M Readme.md               # 新布局 / 控件 / 弹窗 / 滚动 / Clay demos 文档
 M examples/Example.h      # 迁移到新 API
 M include/ReZeroGui/Context.h
 M include/ReZeroGui/Layout.h
 M include/ReZeroGui/State.h
 M include/ReZeroGui/Ui.h
 M include/ReZeroGui/Font.h   # ← 这是本次工作之前就存在的未提交改动，没有动过
?? examples/ClayDemos/       # 新目录（ClayDemos.h / main.cpp / CMakeLists.txt）
```

- 没有执行 git commit（全部在工作区）；
- `Font.h` 也已经被本轮改过（多字体 / 栅格化质量），不要当成“上游未提交改动”revert；
- `.gitignore` 忽略 `build`、`docs`、`.vscode`；
- 环境：MSVC 14.44（VS 2022 Community）、CMake 4.5、Ninja、Clang 22 也在 PATH。

---

## 9. 新会话建议的第一步

1. 读本文件（**第 0 节 + 第 15 节**）+ `Readme.md` + `include/ReZeroGui/Layout.h`；
2. `cd build/_check` 跑 `headless_test` / `layout_test` / `demo_smoke`，确认基线；
3. 从第 6 节待办 1（combo.changed / slider onCommit）开始，改动小、语义清晰；
4. 改头文件后记得删对应 `.obj`（第 5 节），否则 Ninja 会说 no work to do；
5. `D:\clay-main` 是上游参考资料，**只读**（另一个会话可能还在用它构建）。

---

## 10. 2026-12-12 会话：video demo 对齐 Clay

> 只改了 `D:\ReZeroGui`。`D:\clay-main` 全程只读（另一个会话在那边跑 Clay 全量构建，
> 不要动 `D:\clay-main\build`）。

### 10.1 改动

| 文件 | 改动 |
|---|---|
| `Context.h` | 换行改为**按词断行**：新增 `nextTextLine()`，测量（`calculateTextSize`）和绘制（`renderTextToDrawList`）共用同一份断行结果；优先退到本行最后一个空格，单个词超宽才按字符硬断。之前是逐字符断行，`inhabitants` 会被拆成 `inhabitant` / `s`。 |
| `Context.h` | `Node::scrollbar` 以前只写不读：`paintScrollbar` / `interactScrollbar` 现在都检查它，`ScrollOptions::scrollbar = false` 才真的不画滚动条。 |
| `Ui.h` | `FrameOptions` 增加 `hoveredColor` / `activeColor`；`ButtonBuilder` 增加 `frame()` / `padding()` / `textColor()`，可以脱离主题画纯色块，以及“平时透明、悬停才亮”的列表行。 |
| `Ui.h` | 修掉一个潜伏的悬垂指针：`ComboBuilder::items(std::initializer_list<...>)` 原来把 span 指到 `initializer_list` 的临时数组（语句结束即失效，帧末绘制读到垃圾，settings demo 直接崩）。现在复制进帧 arena。 |
| `ClayDemos.h` | `drawVideoDemo` 按 `clay-video-demo.c` 重写：header 顺序（File/Edit 靠左，Upload/Media/Support 靠右）、去掉 Clay 里没有的 “Clay demo” 文本和 “Documents” 标题 / 橙色选中条、header 圆角 8、sidebar 90 灰底 + 120 灰选中行 + 悬停半透明、主内容底色铺满视口且无滚动条、File 菜单改成悬停展开（200 宽 / 16 内边距 / 8px 间隙）。 |
| `ClayDemos.h` | 5 篇文档正文换成 Clay 原文（原来被缩短过，行数和滚动量都对不上）。 |
| `Readme.md` | 补了按钮 `frame() / padding() / textColor()` 的用法。 |

**`ButtonBuilder` 的时序坑**：它是语句结束才 `build()` 的。
`ButtonBuilder fileButton = ui.button(u8"File##file");` 会把 build 推迟到作用域末尾，
按钮于是排到行尾（这就是之前 File 出现在最右边的直接原因）。要拿 id 又不打乱顺序，
就把整条链写成一条语句、末尾调 `.id()`，或者显式 `build()`。

### 10.2 验证

- `build/_check/headless_test.exe`：全部通过（新增“按词断行 / 超长词按字符断”断言）；
- `build/_check/layout_test.exe`：全部通过；
- `build/_check/demo_smoke.exe`：6 个 demo 各 3 帧都有几何；
- `build/_verify` 全量 clean build（Dx9 / Dx11 / Dx12 / ClayDemos）通过，运行无崩溃；
- 悬停 File 菜单、滚轮滚动、切 demo 都已手动验证；
- 截图与截图脚本在 `D:\ReZeroGui\build\_shots\`（`capture.ps1`：启动 → 置顶 →
  PrintWindow/屏幕双份截图，支持 `-MouseX/-MouseY`、`-WheelDown`、`-ClickX/-ClickY`）。
  `clay_video.png` 是 Clay `build-win32gdi/win32_gdi.exe`，`rez_video3.png` / `rez_menu.png`
  是 ReZeroGui，`compare.png` 是两者并排（`compare.py` 生成）。

> 注意：`build/_verify` 的 Ninja 不跟踪头文件依赖（`.ninja_deps` 是空的），
> 改完头文件要删掉对应的 `.obj` 或 `--clean-first`，否则会“no work to do”。

### 10.3 仍然不一致的（底层限制，不是这次没做）

- **字号只有一档**：Clay 的 header 16 / sidebar 20 / 正文 24，ReZeroGui 只有一张 atlas、
  一种字号（22px）。所以 header 按钮显得偏大，sidebar 里 “Vacuum Instructions” 会折成两行。
  多字号需要渲染层改成“每字体一张纹理”（现在 `Context::fontTexture` 只有一个）。
- **弹窗外观**：菜单底色 / 圆角来自 `style.popupBackground` + `style.frameRounding`
  （Clay 是 40 灰 + 圆角 8），`PopupOptions` 还没有逐面板外观。
- **宿主不同**：Clay 的 demo 直接铺满窗口，ReZeroGui 把它放进一个带标题栏的窗口里。

---

## 11. 2026-12-12 第二轮：拖动 Bug + 图片/多字体 + 六个示例按 Clay 重做

> 全程没动 `D:\clay-main`（那边另一个会话在跑 Clay 全量构建，只读了示例源码和资源）。

### 11.1 修掉的 Bug

| 问题 | 原因 | 改动 |
|---|---|---|
| 点窗口拖动时，按下瞬间窗口跳到鼠标上 | `interactTitleBar` 用 `clickBehavior().clicked`（**松手帧**才为真）去记录抓取偏移，按下的那一帧偏移还是 0 | 改成在按下的那一帧用 `hovered && isMouseClicked` 记录 `WindowDescription::dragOffset` / `dragging`，之后按“鼠标 - 偏移”移动；删掉了旧的 `windowDragActive/windowDragOffset`。`headless_test` 新增两条断言（按下不位移、拖动按位移量走） |
| `minWidth` / `minHeight` 在子节点上不生效 | 只写进了 `resolveWidth/resolveHeight`，而列 / 行里 Fit 子节点走的是 `assignChildrenWidths/Heights` | 两条路径都应用 min；`preferredWidth/Height` 也把它算进内在尺寸 |
| `ScrollOptions::scrollbar = false` 不生效 | `Node::scrollbar` 只写不读 | `paintScrollbar` / `interactScrollbar` 都检查它 |

### 11.2 新能力（都是 Clay 示例需要才加的）

- **图片**：`ui.image(textureId).width(...).height(...).aspectRatio(...)` +
  `Context::createTexture(w,h,rgba)`；贴图走已有的 `ResourceCmd` 通道，每张图一个纹理。
- **多字体**：`Context` 里改成“每个 FontId 一张图集纹理”（`FontAtlasTexture`），
  `FontAtlas` 容量 3 → 8。`ui.text(...).font(id)` / `ui.button(...).font(id)` 选字体。
- **文字选项**：`TextOptions{width, align, lineHeight, letterSpacing}` →
  `.align(Align::Center/End)`、`.lineHeight(px)`、`.letterSpacing(px)`；测量与绘制共用。
- **浮动元素**：`LayoutOptions` 的 `floating / attachTo / attachElement / attachTarget / offset / zIndex`
  （Clay 的 `CLAY_ATTACH_TO_PARENT / ELEMENT_WITH_ID` + attach points）。浮动节点不参与流式排版、
  不影响父容器尺寸、不跟着滚动容器滚，绘制和命中测试都排在普通兄弟之后（在上层）。
- **宽高比 / 最小尺寸**：`LayoutOptions::aspectRatio / minWidth / minHeight`。
- **栅格化质量**：`FontAtlas::FontParams::subpixelBits`（默认 4 = 16×16 超采样；
  demo 里小字号用 2、大字号用 3），`loadDefaultFont(size, subpixelBits)` 也能指定。
  这是启动时间的主要开销：7 套字体全按默认质量预载要 25 秒，降到 2/3 后 ~5 秒（Debug），
  demo 目标再单开 `/O2` 后窗口 2 秒内出现。

### 11.3 示例（`examples/ClayDemos`）

- 资源：`assets/fonts`（Roboto / RobotoMono / Quicksand / Calistoga）+ `assets/images`
  （profile-picture、check_1..5、declarative、renderer、debugger），都从 Clay 仓库原样拷贝，
  来源和许可见 `assets/NOTICE.md`；`third_party/stb/stb_image.h`。
- `ClayDemosAssets.{h,cpp}`：加载字体 / 用 stb_image 解码 png 建纹理；缺资源时静默降级，
  所以 `demo_smoke`（无资源）照样能跑。
- **1. Video demo**：沿用上一轮的忠实移植。
- **2. Sidebar & scrolling**：按 `raylib-sidebar-scrolling-container/main.c` 重做——300 侧栏
  （头像图 + 右对齐简介 + 4 个 blob）、右顶栏三个等宽字按钮（悬停变橙）、MainContent 里
  50% 宽 300 高的浮动紫块、三张 120 图、居中 60 行高文字、按宽高比拉伸的 Photos 行、
  浮在 Blob4 上的 200 高滚动面板 + 300 宽紫色浮层、自绘 12 宽滚动条。
- **3. Official website**：按 `clay-official-website/main.c` 桌面分支重做（header、5 条色带、
  landing 五张 hero 卡带真图标、feature blocks、declarative syntax 大图、high performance
  动画条、renderer 页、debugger 页），整页一个 ScrollArea。
- **4. Document (cairo)**：按 `cairo-pdf-rendering` 重做（feature 盒 + 带边框头像 + Cairo 长正文，
  lineHeight 28）。
- **5. Corner radius**：改成 Clay 的半透明蓝方块 + 轮换边框宽度（逐角圆角 / 逐边边框仍不支持）。
- **6. Settings (termbox)**：按 `termbox2-demo` 的 `component_termbox_settings` 重做——
  半透明深红浮层、1px 黑边、5 行 key/value；按键 c/b/r/i/t 轮换值。
- 演示构建：CMake 把 `assets/` 拷到 exe 旁边；`ClayDemos` 目标单独 `/O2`（先摘掉 `/RTC1`）。

### 11.4 验证

- `headless_test`：全过（含拖动、按词断行、min 尺寸断言）；`layout_test`：全过；
  `demo_smoke`：6 个 demo 都有几何，退出码 0；`build/_verify` 全量构建通过（Dx9/Dx11/Dx12/ClayDemos）。
- GUI 实测：六个 demo 逐个截图（`build/_shots/d1_video.png` … `d6_settings.png`、
  `f_*.png`）；拖动窗口不再跳；滚轮能滚 video / website / sidebar。
- `build/_check/assets_probe.cpp`：无窗口加载真实字体/图片跑某个 demo 并打印节点树 / 滚动状态，
  排查布局问题很好用。
- `build/_shots/capture.ps1`：`-ClickX/-ClickY` 现在先点后滚（WM_MOUSEWHEEL 不带坐标，
  滚之前要先把光标移回目标位置，否则程序用旧位置判断滚轮归属）。

### 11.5 仍与 Clay 有差别的地方

- 逐角圆角、逐边边框宽度、`betweenChildren` 边框：引擎只有整圈圆角 / 统一边框宽度，
  demo 里用近似（取左上角圆角 / 红竖条分隔）。
- `CLAY_SIZING_FIT(.min = windowHeight - N)`：官网 demo 用 `Sizing::fixed(...)` 近似，
  因为 `displaySize` 是整块屏幕而不是浮动 demo 窗口，section 会比真实视口略高。
- 百分比宽度：ReZeroGui 按父内容区全宽算（Clay 会先扣 childGap），55/45、50/50 两端差约 18px。
- 字体号：官网 36/32 映射到 28/36 两档，个别文字偏小 4–8px；termbox 的等宽字用 Roboto 代替。
- termbox 的终端画面本身没移植（只复刻设置浮层 + 按键提示）。
- 内建滚动条样式和 Clay 自绘的不同（website 用内建 8px，sidebar 自绘 12px）。

---

## 12. 2026-12-12 第三轮：作弊菜单风格的 UI 示例

### 12.1 新增

- `ClayDemos.h` 新增第 7 个 demo「7. Cheat menus」：5 套紧凑的作弊菜单 / trainer 面板风格 UI
  （只画界面，不接任何作弊逻辑），全部用 16px 等宽字 + 自定义胶囊 / 进度条 / 芯片拼出来：
  - **A. REZERO TRAINER**（绿）：单列小节 + 开关胶囊 + 滑条 + 键位芯片 + APPLY/RESET；
  - **B. tab 面板**（青）：AIM / VIS / MISC / CFG 四个可点 tab（选中下划线），两列排版 + TARGET 子区块，
    VIS 页还有一排颜色 swatch；tab 内容真的会切换；
  - **C. QUICK PANEL**（紫）：2×2 大按钮，点击切换选中态 + noclip / speed + PANIC；
  - **D. HUD + 极简面板**（琥珀）：一条状态条（F1/F2/INS 提示 + FPS）+ 176 宽的小面板；
  - **E. REZERO // HOTBAR**（粉）：一排开关 chip（ESP/AIM/SPEED/GOD/FLY/NOCLIP）+ 两条滑条 + RESET。
- 所有按钮都带 `##id`（不同面板里同名的 AIM / VIS / APPLY / RESET 不会撞 ID）。
- `ButtonBuilder` 新增 `textAlign(Align)`（按钮文字居中 / 右对齐），`action()` 支持指定宽度。

### 12.2 顺手修的两个排版 Bug（都是这次做紧凑 UI 才暴露的）

1. **`letterSpacing` 不参与 intrinsic 宽度**：`textNode()` 里 `intrinsicWidth = calculateTextSize(...)`
   没传 `lineHeight/letterSpacing`，于是带字间距的文字按"没有字间距"的宽度排版，绘制时多出来的间距
   把最后一个字挤到下一行（按钮 / 小标题被折成两行）。→ 传参修正。
2. **字间距在行尾多算一份**：`nextTextLine()` 把 `letterSpacing` 加到每个字形的 advance 上，再在行尾
   减一次；正好填满宽度时最后一个字会判定放不下。→ 改成"字间距算在每个字形左侧（第一个除外）"，
   行宽不再需要减。

修完 `headless_test` / `layout_test` / `demo_smoke`（7 个 demo）全部通过。

### 12.3 怎么验证交互

`build/_shots/capture.ps1` 现在支持两次点击（`-ClickX/-ClickY`、`-ClickX2/-ClickY2`）：
先点左侧导航切 demo，再点面板里的 tab / chip，截图就能看到状态变化（`cheat_tab_vis2.png`、
`cheat_quick_vis.png`）。

---

## 13. 2026-12-12 第四轮：开关类控件改成「指示器 + 整块可点」

结论：把 checkbox / radio / switch 拆成两个原语，**不再把文字焊进控件**（没有加“带文字的糖”）。

### 13.1 新 API

```cpp
// 指示器（被动视图，只画不点）
ui.checkboxMark(&v).size(14.0f).accent(color);
ui.radioMark(&index, /*option=*/1).size(14.0f);
ui.switchMark(&v).trackSize(26.0f, 14.0f).accent(color);

// 整块可点（容器行为，命中区 = 容器矩形，悬停叠一层淡色）
auto row = ui.row({.gap = 8.0f, .alignY = Align::Center}).toggle(u8"aim", &v);
auto group = ui.row({...}).toggle(u8"mode", &index, 1);   // 单选：点击把 index 设成 1
```

- 文字/图标/数值由 flex 排，顺序就是声明顺序（“文字在左”= 先 text 后 mark）；
- `Box::toggle(id, ...)` 的 id 走 `labelId()`，支持 `u8"标签##id"`；区域节点会被注册进 `IdNodes`，
  所以 `findNode()` / 弹窗锚点都能用；
- `ToggleAreaOptions{hover, rounding, disabled, onChange}`（onChange 按值传、move 进区域）；
- 新增 `Box(Box &&)`：`auto row = ui.row(...).toggle(...)` 这种链式写法才能存进变量。

### 13.2 去掉的东西

- `CheckboxBuilder` / `RadioButtonBuilder` / `SwitchToggleBuilder`、`ui.checkbox/radioButton/switchToggle`；
- `ToggleKind` / `ToggleData` / `ToggleMarkerData` / `interactToggle` / `paintToggleMarker`；
- `LayoutDirection`（只被 switch 的“文字在前”用过，现在顺序由声明决定）；
- toggle 上那些假选项：`labelSide`（从没被读）、`labelAlign`（只认 SpaceBetween）、`label.width`。

### 13.3 调用点迁移

- `examples/Example.h`：加三个**示例内**的便捷函数 `labeledCheckbox / labeledRadio / labeledSwitch`
  （就是 `row{toggle, mark, text}` 四行，复制即用），所有调用点换成它们；
  `drawDemo2` 里演示“文字在前、开关在后”。
- `build/_check/headless_test.cpp`：改成整块可点区域，新增 4 条断言（点在文字一侧也能切换、
  单选区域写 option、开关区域切换）。
- `ClayDemos` 的作弊菜单：手搓的胶囊换成 `switchMark` + `.toggle()` 行，顺带全 demo 变成可交互的。
- `Readme.md`：新增“开关类控件：指示器 + 整块可点”一节。

### 13.4 验证

`headless_test`（含新断言）/ `layout_test` 全过；`demo_smoke` 7 个 demo 有几何；
`build/_verify` clean build 9/9；GUI 实测点“Skeleton”文字侧成功切换（`cheat_area_click.png`）。

---

## 14. 2026-12-12 修复：Dx11Example 直接运行崩溃（0x80000003 断言）

**现象**：运行 `Dx11Example.exe` 立刻退出，事件日志里 `ucrtbased.dll` + `0x80000003`，
stderr：`Assertion failed: (slot.lastFrame != frame) && ("two widgets share one id this frame"),
file State.h, line 43`。

**原因**：上一轮把开关动画键改成“绑定变量的地址”，但 `Example.h` 里 `Power` / `Power##power` /
`Power1` 是三处开关绑同一个 `labelIdEnabled`，三个被动视图同帧各推进一次同一个动画 id →
`AnimationState::advance` 认为“两个控件共用一个 id”。

**修法**：`Context::animationViewKey(const void *)` —— 按“本帧第几次用到这个变量”分配动画键
（`(pointer, occurrence)` 哈希），每帧开始清空。同一个状态被多个视图显示时各自独立动画，
顺序稳定的情况下也跨帧稳定。`switchMark` 改用它。

**顺手加的验证**：
- `build/_check/example_probe.cpp`：无窗口跑 4 帧 `showExample()`，之前第一帧就断言；
- `headless_test` 新增“同一个变量两个视图”用例；
- 四个示例 app（Dx9 / Dx11 / Dx12 / ClayDemos）各跑 4 秒，全部存活，事件日志无新崩溃。

> 教训：被动视图的跨帧状态不能只靠“绑定变量”做身份——同一变量可以有多个视图。

### 14.1 修正：改成「指示器也必须有 id」（按 ## 约定）

上一版用 `Context::animationViewKey(pointer)`（变量地址 + 本帧出现次序）给被动视图分配动画键，
能过测试但不对味：**身份应该来自 `##` 标签**，和库里所有别的控件一致，而不是隐式地从变量地址猜。
于是把这一套删掉，API 改成：

```cpp
ui.checkboxMark(u8"##wire", &wire);          // 标签只做身份，不画文字
ui.radioMark(u8"##modeDark", &mode, 0);
ui.switchMark(u8"##power", &power).trackSize(26.0f, 14.0f).accent(color);
```

- 标记节点的 id = `ctx.id(labelId(label))`（窗口作用域），滑动动画直接按它存，跨帧稳定；
- 同一个状态被两处显示时，调用方用 `##` 区分（`Power##settings` / `Power##hud`）——
  和“两个按钮同名要加 ##”是同一套规则，没有新概念；
- 标记节点不注册进 `IdNodes`（它没有交互，id 只用于动画），所以标记和它所在的
  `.toggle()` 行可以共用同一个标签而不冲突；
- `Context::animationViewKey` / `AnimationViewKey` / 每帧清空全部删除。

调用点：`Example.h` 的三个便捷函数把 label 同时传给区域和标记；`drawDemo2` 里是
`ui.switchMark(u8"Power1##power", &labelIdEnabled)`；作弊菜单的 `toggleRow` 把行 id 传给
`switchMark`；`headless_test` 的“同一变量两个视图”用例改成两个不同 id。

验证：`example_probe`（4 帧）通过、`headless_test` / `layout_test` / `demo_smoke` 全过、
Dx9/Dx11/Dx12/ClayDemos 各跑 4 秒存活、事件日志无新崩溃。

---

## 15. 本轮结束时的状态 / 下次从这里开始

### 15.1 这一轮做了什么

1. **video demo 对齐 Clay**：header 顺序、圆角、sidebar 扁平行、主内容铺满、File 菜单悬停展开。
2. **修拖动 Bug**：抓取偏移在按下帧记录（之前用松手帧的 `clicked`）。
3. **引擎补齐 Clay 语义**：图片元素、多字体（每字体一张图集纹理）、文字 align / lineHeight /
   letterSpacing、浮动元素（attach points）、宽高比、最小尺寸、按词断行、栅格化质量开关。
4. **六个示例按 Clay 源重做** + 原创第 7 个作弊菜单 demo（真实字体 / 图片）。
5. **开关类控件重构**：删掉 `checkbox/radioButton/switchToggle`，改为
   `checkboxMark/radioMark/switchMark`（**必须带 `##` 标签**，只画）+ `Box::toggle()`（整块可点）。
6. **修 Dx11 崩溃**：同一状态被多个视图显示时动画 id 撞车 → 现在由 `##` 标签区分。

### 15.2 文件地图

- 引擎：`include/ReZeroGui/Layout.h`（flex 求解）、`Context.h`（节点/窗口/弹窗/文字/图片/字体纹理）、
  `Ui.h`（全部控件 + `Box::toggle`）、`Font.h`（多字体、`subpixelBits`）、`State.h`。
- 示例：`examples/ClayDemos/{ClayDemos.h, ClayDemosContent.h, ClayDemosAssets.{h,cpp}, main.cpp}`、
  `assets/`；`examples/Example.h`（Dx 示例共用）。
- 资源：`third_party/stb/stb_image.h`。
- 工具：`build/_check/{headless_test,layout_test,demo_smoke,assets_probe,cheat_probe,example_probe,
  spacer_probe}.cpp`、`build/_shots/capture.ps1`（截图：`-ClickX/-ClickY`、`-ClickX2/-ClickY2`、
  `-MouseX/-MouseY`、`-WheelDown`；先点后滚，滚前会重新定位光标）。

### 15.3 常用命令

```powershell
# 构建（注意先删 obj，见第 5 节）
cmd /c "call ""C:\Program Files\Microsoft Visual Studio2\Community\VC\Auxiliary\Buildcvars64.bat"" >nul && cmake --build D:\ReZeroGuiuild\_verify"

# 测试
cd D:\ReZeroGuiuild\_check
cmd /c "build.bat headless_test.cpp /Fe:headless_test.exe" ; .\headless_test.exe
cmd /c "build.bat layout_test.cpp /Fe:layout_test.exe"   ; .\layout_test.exe
cmd /c "build.bat demo_smoke.cpp /I D:\ReZeroGui\examples\ClayDemos /Fe:demo_smoke.exe" ; .\demo_smoke.exe

# 跑 + 截图
D:\ReZeroGuiuild\_verify\examples\ClayDemos\ClayDemos.exe
& D:\ReZeroGuiuild\_shots\capture.ps1 -Path <exe> -Out <png> -Width 1400 -Height 860 -ClickX 136 -ClickY 319
```

### 15.4 踩过的坑（省点时间）

- **Ninja 不跟踪头文件依赖**：改 header 后必须删 `.obj` 或 `--clean-first`。
- **字体栅格化是大头**：默认 `subpixelBits=4`（16×16 超采样），7 套字体会让启动像卡死；
  demo 已降到 2/3，并给 `ClayDemos` 单独开 `/O2`（注意 `/RTC1` 和 `/O2` 互斥，要先把 `/RTC1` 从该目录的 flags 里摘掉）。
- **被动视图也必须有身份**：`##` 标签 → `ctx.id(...)`；不要拿“绑定变量地址”当 id（同一变量可以有多个视图）。
- **`letterSpacing` 要参与 intrinsic 宽度**，且行尾不能多算一份，否则“正好填满”时会莫名折行。
- **`Box` 有移动构造了**：`auto row = ui.row(...).toggle(...)` 才能存变量（链式返回右值引用）。
- **`Box::toggle` 会把区域节点注册进 `IdNodes`**（`findNode` / 弹窗锚点可用）。
- **弹窗/滚动细节**：`scrollbar = false` 才真的不画滚动条；滚动容器里**浮动子节点不跟随滚动**。

---

## 16. 2026-12-12 第五轮：整体简化（减少代码量 / 降低复杂度）

> 目标：代码量和复杂度都涨上来了，要**减**、要保持轻量。手法只有三条：
> ①同一件事只写一遍（轴参数化 / 公共基类）；②删掉没人用的 pre-flex 遗留；
> ③能用标准库的就不自己造。**行为不变**：布局 / 绘制输出逐字节一致（见 16.4）。
>
> 本轮所有改动在分支 `refactor/simplify` 上，一个基线提交 `5941853`（重构前），
> 之后每个主题一个提交，方便单独 review / revert。

### 16.1 改了什么

| 文件 | 之前 | 之后 | 变化 |
|---|---:|---:|---|
| `include/ReZeroGui/Layout.h` | 775 | 548 | **宽度 / 高度两套镜像代码合成一套「按轴」实现**；删掉整个 `measureHeights` 阶段（高度自顶向下求解，文字/宽高比在宽度定下来后现场量）；`attachPointPosition` + `attachSelfOffset` 合成一个 `attachFraction`；`positionChildren` 用主轴 / 交叉轴统一 |
| `include/ReZeroGui/Ui.h` | 2402 | 2180 | 13 个 builder 抽 `detail::BuilderBase` / `detail::WidgetBase`（`width/height/maxWidth/disabled` 只写一遍）；三个指示器 builder 合成一个 `MarkBuilder`；slider / input / combo / keybind 的「标签 + 控件」骨架合成 `beginLabeledControl()`；`separator` / `separatorText` 没有可配置项，直接建节点（不再是 builder） |
| `include/ReZeroGui/Context.h` | 1882 | 1803 | 删 `Renderer.h`、`destroyTexture` 通道、`WindowGeometry` 的死字段、`WindowDescription::titleBar/skipItems`、`WindowParams::hasWidth/hasHeight`、`PositionMode::Once`、`Context::beginRoot/endRoot/overlay/MeasuringText/windowIsCovered`、空的 `interactWindow/interactPopup`、`PopupPaintData`、`bodyRemember` |
| `include/ReZeroGui/ReZeroLib.h` | 1635 | 1463 | `Span` = `std::span`、`Array` = `std::array`（删掉两个手写容器）；删掉坏掉的 `REZERO_CHECK/TRY`、`REZERO_NODISCARD/LIKELY/UNLIKELY`、`memcmp`、`FrameArena::used/capacity`、`ArrayList::front/back/resize`、`Rect` 的 5 个没人用的构造助手、`StringView` 别名 |
| `include/ReZeroGui/Draw.h` | 654 | 625 | 删 `appendCommands` / `clearCommands` / `clipDepth`（窗口几何重排时代的遗留）、`pi` / `threeHalfPI`、`ResourceCmdType::DestroyTexture` |
| `include/ReZeroGui/Renderer.h` | 25 | 删除 | 从未被采用的 `RendererLike` concept（三个后端都不满足它） |
| `Renderer/Dx9|Dx11|Dx12Impl.h` | — | -11 行/个 | `destroyTexture` 分支（`destroyTexture()` 从来没人调用） |
| `examples/Example.h` | 239 | 238 | `WindowScope::show()` 自己关窗口，去掉 5 个 `{}` 作用域；删掉「stretch toggle」残留、`ui.button(u8" ")` 空标签 hack、全局改样式不恢复、stderr 调试打印 |
| `examples/ExampleHost.h`（新） | — | 179 | 四个示例共用的 Win32 宿主：DPI、窗口类、消息循环、`Context` + `Platform::Win32`、`WM_SIZE` 路由、帧计时、清理 |
| `examples/Dx11Host.h`（新） | — | 109 | Dx11Example 与 ClayDemos 共用的 D3D11 设备 / swap chain / RTV / resize / present |
| `examples/Dx{9,11,12}Example/main.cpp`、`ClayDemos/main.cpp` | 917 | 277 | 只留各自的后端 + 绘制回调；Dx9 / Dx12 各留一个小适配器（BeginScene/EndScene、自己的 swap chain） |

库内代码（`include/`）合计约 **-620 行**，`Layout.h` 少 29%，`Ui.h` 少 9%，`ReZeroLib.h` 少 11%；
`examples/` 的四个 main 从 917 行降到 277 行（-70%，公共宿主移到两个新头文件后仍净减 336 行）。

精确行数（不含 `ProggyForever-Regular.h` 的字模数据和 `assets/`）：

| 范围 | 重构前 | 重构后 | 变化 |
|---|---:|---:|---:|
| `include/`（库） | 12596 | 11809 | **-787（-6.2%）** |
| `examples/` | 2831 | 2491 | **-340（-12.0%）** |
| 合计 | 17100 | 15973 | **-1127（-6.6%）** |

`git diff 5941853 HEAD --stat`：20 个文件，+1043 / -2034。
删除的行里相当一部分是复制粘贴的求解器镜像、builder 样板和宿主样板，不是功能。

### 16.2 API / 行为变化（都是有意的）

1. **`ui.separator()` / `ui.separatorText()` 返回 `void`**。它们本来没有任何可配置项，
   `Builder` 只是形式主义；调用点写法不变（`ui.separator();`）。
2. **三个指示器合成一个 `MarkBuilder`**：`checkboxMark / radioMark / switchMark` 的名字和返回类型用法不变，
   但 `.size() / .trackSize() / .accent() / .background() / .disabled()` 现在三种指示器都能调
   （以前 `switchMark` 没有 `background()`、`checkboxMark` 没有 `trackSize()` 之类）。
   传错也安全：`size()` 是边长，`trackSize()` 只对开关有意义。
3. **builder 的尺寸选项统一**：`WidgetBase` 让 `width / height / maxWidth / disabled` 在
   所有走 `WidgetBase` 的控件上都能调（以前有的只有 `width`、有的只有 `disabled`）。
4. **`ComboBuilder::changed()` 名副其实了**：以前它读触发区的 clicked，而 combo 的触发区根本
   没往 `InteractionStore` 里写过 → 永远 `false`；现在点选中项的那一帧返回 `true`，
   触发区本身用 `open()` 查。`KeyBindBuilder::clicked()` 同理被修好。
5. **`labelSide(Inline)` 对 combo 生效了**（以前 build 里写死 `Axis::Column`，setter 是空操作）；
   `LabelOptions::gap / align` 两个从没被读过的字段删掉。
6. **`WindowScope::show()` 在闭包结束时 `close()`**：连续声明多个窗口不需要再套 `{}`；
   仍然保留手动 `begin() / close()` 的写法。
7. `Node::intrinsicWidth / intrinsicHeight` 明确为**叶子自报的内容尺寸**（文字宽度、外部塞进来的
   固定内容高度），容器不再往里写缓存；`detail::preferredWidth/Height` → `preferredSize(node, axis)`，
   `assignWidths/assignHeights/assignChildrenWidths/…` → `solveAxis/solveChildren`。
8. 删掉的公开小 API（确认 0 引用）：`Renderer.h`、`DrawList::{appendCommands,clearCommands,clipDepth}`、
   `WindowParams::{hasWidth,hasHeight}`、`PositionMode::Once`、`Context::{beginRoot,endRoot,overlay}`、
   `detail::scrollViewport`、`PopupFrameData/paintPopupFrame`、`SliderBuilder::hasMaximum`。
   如果你的下游还在用，直接从 `refactor/simplify` 的前一个提交里拷贝回去即可。

### 16.3 布局求解器现在长什么样

```cpp
solveSize(root, available):
  solveAxis(root, Axis::Row,    available.x);   // 宽度：主轴上 Fixed/Percent → Fit → Grow 分配
  solveAxis(root, Axis::Column, available.y);   // 高度：同一条代码路径，只是换了轴
```

`solveAxis` = `resolveSize`（自己多大）+ `solveChildren`（子节点怎么分）：
- `node.config.axis != axis` → 交叉轴，每个子节点独立按父内容尺寸求解；
- `node.scroll && axis == Column` → 子节点保持自然高度，超出交给滚动偏移；
- 否则主轴分配：Fixed / Percent 先占、Fit 次之、Grow 分剩余。

高度依赖宽度（文字换行 / 宽高比 / 文字行高），所以**必须先跑完宽度那一遍**；
这也是以前要单独 `measureHeights()` 的原因——现在 `intrinsicSize(node, axis)` 现场递归算，
一遍就够，顺序天然正确。`refreshChildrenHeights()` 仍然保留（窗口 body 高度被截断后重分配子节点）。

### 16.4 怎么验证「行为没变」

`build/_check/` 下新增三个快照工具（临时调试用，不在 CMake 里）：

- `layout_dump.cpp`：跑 7 个 demo 各 3 帧，按节点树打印 `rect / size / padding / gap / min / clip / scroll / contentSize`；
- `draw_dump.cpp`：打印 foreground + overlay 的每条 DrawCommand（clip / texture / indexRange）和每个顶点（pos / uv / color）；
- `widgets_dump.cpp`：专门覆盖 slider / combo / input / keybind / mark / progress / separator / image 等控件组合。

做法：`git worktree add build\_baseline_wt 5941853`，用同一个 `.cpp` 分别编 baseline 和当前头文件，
`Compare-Object` 两份输出。本轮三次改动后都是 **IDENTICAL**（布局、顶点、命令全一致；
最后一次在全量改动之后重跑，仍是 IDENTICAL）。
另外：`headless_test / layout_test / demo_smoke` 全过，`example_probe` 4 帧无断言；
`build/_final` 全量 Release 构建 9/9（Dx9 / Dx11 / Dx12 / ClayDemos），四个 app 各跑 4 秒存活。

> 注意：`build\_check\build.bat` 直接调 cl，不受 Ninja 头文件依赖问题影响；
> `build\_verify` 的 Ninja 仍然不跟踪头文件，全量验证要 `--clean-first`（见 §5）。

### 16.5 还能继续简化（按性价比排序，都没做）

1. **三个渲染后端共用纹理表 / 投影矩阵 / renderList**（`Dx9Impl.h` / `Dx11Impl.h` / `Dx12Impl.h`
   里约 220~260 行是复制粘贴）。抽一个 `Renderer/RendererCommon.h`：`projectionMatrix()`、
   `clipRectFor()`、`growCapacity()`、`compileBlob()`，纹理槽位用模板 `TextureTable<Record>`。
   风险：只能靠全量构建 + 实机跑验证，没有无头测试。
2. **`Context.h` 还是 1800 行的上帝对象**（窗口 / 弹窗 / 滚动 / 文字 / 字体图集 / 交互 / 绘制）。
   可以按子系统拆成 `Text.h` / `Scroll.h` / `Window.h` / `Popup.h` / `Interaction.h`
   （`inline` 成员函数移到各头文件，API 不变）。收益是可读性，总行数只减 ~100；
   如果目标只是“轻量”，不拆也合理——现在一个 `ReZeroGui.h` 就能用。
3. **`BasicStringView` → `std::u8string_view`、`Option` → `std::optional`、`Function` → 具体化**
   （`Function<void(Ui&)>` 是唯一实例化）。再省 ~250 行，但 `std::optional::value()` 在
   `/EHs-` 下是 abort（现在 `Font.h` 依赖 `.value()`），要逐个改 `has_value()` 判断。
4. **滚动上限三套公式合一套**（`solveWindows` / `solvePopups` / `updateScrollRanges` 现在
   padding 算法不一致，窗口和弹窗的滚动范围会差一个 padding）；顺手可以去掉
   `WindowDescription` 的 scroll 字段，修掉窗口滚动“慢一帧”的滞后。**这是行为修正，不是纯重构**，
   改完要重新截图对比。
5. **`WindowGeometry` 每帧建两次**：把 titleBarHeight / collapse rect 缓存到 `WindowDescription`，
   在 `solveWindows()` 里算一次。省 ~30 行 + 每窗口每帧几次哈希。
6. **ClayDemos 内容裁剪**：第 3 个官网 demo 有 3 页同样的 section 骨架、第 7 个作弊菜单有 5 套同样
   词汇的面板，删掉 2 页 / 2 套能省 ~250 行（纯内容，不影响引擎覆盖）。
7. ~~**示例宿主去重**~~（本轮已做）：四个 `main.cpp` 的 Win32/D3D 宿主代码原来重复约 380 行
   （Dx11 的 `main.cpp` 与 ClayDemos 的 79% 相同）。现在公共部分在
   `examples/ExampleHost.h` + `examples/Dx11Host.h`，四个 main 合计 917 → 277 行。
   验证：全量 Release 构建 9/9，四个 app 各跑 5 秒 + `MoveWindow` 缩放后仍存活；
   与重构前的主程序逐帧截图对比：Dx9 / Dx12 像素完全一致，Dx11 只差右上角 FPS 数字。

---

## 17. 2026-12-14 第六轮：去掉 ImGui 语义，改成 Flex 优先的 immediate-flex

> 方向由用户确认：**保留** 每帧声明 + 帧末求解的 Clay 式 immediate-flex，不改持久节点树。
> 本轮只改语义层 / 作用域层：显示内容与身份分开、控件不再自带标签、删上一帧轮询、
> 作用域闭包化 / RAII 化、删窗口折叠与打开状态。`Layout.h` 求解器与三个渲染后端没动。
> 仍在工作区分支 `refactor/simplify`，未 commit。

### 17.1 身份模型（Id）

- `Id.h` 只剩 `Id` / `InvalidId`；删除 `labelText` / `labelId` 与 `##` 约定。`##` 现在是普通文字。
- 身份两种来源：
  - 显式：builder / `Box` / `WindowScope` 的 `.id(u8StringView)` 或 `.id(Id)`。字符串 seed 走
    `ctx.id(seed)`（窗口作用域）；已有 Id 直接传。
  - 自动：`Context::newNode()` 用「父节点 id + 第几个子节点」生成；显式 id 节点也占一个序号。
    `Node` 新增 `autoChildCount`。窗口没写 `.id()` 时用声明顺序（`0x5A17C0DEu` 盐）。
- `newNode()` 现在把所有节点都放进 `IdNodes`（`registerNodeId` 会去重）：自动身份的节点也能
  当弹窗 `trigger` / `attachTo` 目标；`findNode(id)` 对所有节点可用。
- 自动身份是结构性的：**不动结构、只改显示文字**不会丢状态；增删同级节点会改变后面节点的身份。
  拖拽、输入焦点、动画这类需要跨结构变化保持的状态请写 `.id()`。
- `Box::toggle` 不再接收 id seed：命中区 id 就是容器自身 id。`mark` 用结构身份，不再和
  整行开关共享 id。要引用就 `.id(u8"aim").toggle(&v)`。
- 窗口标题不参与身份；`WindowScope::rect()`、`findWindow()` 都按显式 / 自动 id。
- `IdNodes` 现在包含每个节点（包括文本 / 按钮内部的文字），`findNode` 线性扫描，量级仍是每帧节点数。

### 17.2 控件 API

- 删 `LabelOptions` / `WidgetOptions::label`；slider / input / combo / keybind **不再自带标签**
  和内部 row/column，直接创建单个节点：

  ```cpp
  ui.slider<float>(&value).range(0.0f, 2.0f);
  ui.inputText().buffer(name).hint(u8"name");
  ui.combo().items(items).selected(&index);
  ui.keybind().key(&key);
  ui.checkboxMark(&value);
  ui.radioMark(&selected, option);
  ui.switchMark(&value);
  ```

  标签由调用方用 `ui.text()` 与 row / column 组合。`ui.button(u8"OK")` 仍把自己的文字当内容。
- 删 `LabelOptions` 相关 setter（`labelSide` / `labelWidth` / `valueOnLabel`）。
- 默认宽为 Grow 的控件现在会自报最小内在宽度，否则在 Fit 窗口里会被压成 0：
  `detail::controlDefaultWidth(style) = style.fontSize * 8`；input / combo / progressBar 还取
  文本 / 提示宽的最大值。progressBar 也补了 intrinsicWidth。
- 删除 builder 的 `clicked()/hovered()/pressed()/changed()/open()/listening()/state()` 等
  上一帧查询；删除 `InteractionStore`、`Context::lastInteraction()`。`InteractionSnapshot`
  只保留为帧内 interact→paint 的临时字段。
- 新增 `ButtonBuilder::onHover(callback)`：悬停期间每帧在帧末调用；**没有** onHoverEnd。
  ClayDemos 的 File 悬停菜单原来靠 `ctx.lastInteraction(fileId).hovered`，现在声明期消耗
  `State.fileHovered` 并清空，按钮的 onHover 在帧末置位——展开仍晚一帧，悬停进入菜单 / 离开
  两个条件不变。`hover_menu_probe` 覆盖了这条路径。
- 删 `ComboRowData::comboId`（只为已删的 `changed()` 存在）。

### 17.3 作用域 API

- `WindowScope`：只保留 `show(closure)`，删公开 `begin()/close()` 和析构关闭；
  `.id(seed/Id)`、`.rect()`、`.id()` getter 保留。窗口标题栏拖动 / 置顶 / `pin` 仍保留。
- `Popup`：只保留 `show(closure) -> bool`；删 `begin()/close()/dismissed()` 与析构。
  内部 combo / keybind 与 ClayDemos 的 File 菜单都改成闭包。
- `ScrollArea`：**构造即进入**（建外层滚动节点 + 内层列并压栈），析构关闭；删 `begin()`。
  `close()` 仍公开以便提前结束。`ui.scrollArea(id, opts)` 工厂还在。
  `id` 传 `InvalidId` 时自动沿用节点的结构身份（之前滚动状态会以 InvalidId 为键）。
- `Context::beginWindow/endWindow/beginPopup/endPopup` 内部仍在，但不再是 UI 作者 API。

### 17.4 窗口相关删除 / 修正

- 删折叠：`WindowParams::{hasCollapsed,collapsed}`、`WindowDescription::collapsed`、
  `WindowScope::{collapsed,open}`、`PixelIndex::TitleBackgroundCollapsed`、标题栏折叠箭头、
  `WindowGeometry` / `windowGeometry()` 及相关分支；`ArrowDirection::Right` 也删了。
  标题栏现在只画标题并支持拖动。
- 删 `WindowParams::openState`；隐藏窗口用调用方条件声明。
- **自动高度窗口现在是滚动容器**：`params.size.y < 0` 时 `body.scroll = true`。本轮把 Example
  的标签拆成独立节点后主窗口内容超过屏幕，原行为会把后面的 Fit 子节点压成 0 高、内容重叠；
  现在子节点保持自然高度、超出部分滚动。固定高度的窗口不滚动，子节点继续 Grow 填满。
- 窗口求解可用高度改成 `max(32, displaySize.y - window.y)`，避免贴底滚动条跑出屏幕；
  自动窗口高度会相应收紧。弹窗仍走原来的屏幕尺寸求解。
- 顺手修了第 16.5 节第 4 项里的 padding 不一致：`solveWindows` / `solvePopups` 的滚动上限
  从 `extent + padding - (size - padding)` 改成和 `updateScrollRanges` 一致的
  `extent - (size - padding)`。否则自动滚动窗口内容刚好放下时也会多出一层 padding 的滚动条
  （默认 20px）。这是行为修正；窗口内容尺寸没变，只是滚动上限正确了。
- 保留未删：标题栏 / 拖动 / 置顶、`movable`、`background`、`pin`/`PositionMode`、`maxHeight`、
  固定宽高。它们仍有调用点或用途。
- `Style::TitleBackgroundCollapsed` 删除后有自定义色表的代码需一起删这一项。

### 17.5 行数（不含字模与 assets）

| 文件 | 第 5 轮后 | 第 6 轮后 | 变化 |
|---|---:|---:|---:|
| `Context.h` | 1803 | 1760 | -43 |
| `Ui.h` | 2180 | 2112 | -68 |
| `State.h` | 336 | 278 | -58 |
| `Id.h` | 62 | 20 | -42 |
| `Style.h` | 341 | 336 | -5 |
| `Layout.h` | 548 | 553 | +5 |
| `include/` 合计（不含字模） | 11809 | 11598 | **-211** |

`git diff --stat`（库 + examples + CMake + Readme，不含 HANDOFF）：11 个文件，
+478 / -645，净 -167；本地被忽略的 `build/_check` 测试不计。`Ui.h` 的删除数包含折叠 / 轮询 /
标签骨架以及大量逐控件重复代码，换成了新的作用域和 ID 逻辑。

### 17.6 本地测试文件（被 .gitignore 忽略，但已迁移）

- `build/_check/headless_test.cpp`：显式 id、`ScrollArea` 无 begin、mark/toggle 无标签；
  还顺手修了窗口/按钮/滚动/combobox/input/keybind 的 id 来源。**注意** combo 测试仍用
  `hashCombine(windowId, hashString("..."))` 算显式 id。
- `build/_check/example_probe.cpp`：跑 `showExample()` 4 帧。
- `build/_check/assets_probe.cpp` / `cheat_probe.cpp` / `spacer_probe.cpp`：窗口查找从标题 id
  改成 `ctx.id(u8"demo")`（ClayDemos 的窗口现在显式 `.id("demo")`）。
- 还没迁移的旧手工检查：`build/_check/widgets_dump.cpp`、`build/_check/layout_dump.cpp`
  （依赖 5 轮前的 label API / 输出快照），以及 `build/` 根下的 `combo_check.cpp`、
  `itemwidth_check.cpp`、`keybind_*_check.cpp` 等。它们不在 CMake 里；要重新跑快照需先更新。
- `build/_check/build.bat` 的 `/Fd` 共用 `vc.pdb`，**不要并发跑多个 `build.bat`**；
  D 盘满时会出现 `LNK1116` / 链接挂起。本轮删掉了 `build/_check` 的旧 `.pdb` / `.ilk` 释放空间。

### 17.7 验证（本轮结束）

| 检查 | 结果 |
|---|---|
| `headless_test`（新 API） | 全过（窗口 / 按钮 / 开关 / 滚动 / combo / 输入 / keybind / 弹窗 / 拖动窗口） |
| `layout_test` | 全过 |
| `demo_smoke`（7 个 demo，每 demo 3 帧） | 全部有几何 |
| `example_probe`（4 帧） | 无断言 / 无崩溃 |
| `hover_menu_probe`（File 悬停菜单） | 悬停两帧后打开；移到菜单内保持；离开后关闭 |
| 全量 CMake Debug（examples ON） | Dx9 / Dx11 / Dx12 / ClayDemos 全部构建通过；四个 app 各跑 4 秒存活 |
| 截图 | `build/_shots/round6_final_dx11.png`、`round6_final_clay.png` |

> 全量构建在 `C:\Users\Shay\AppData\Local\Temp\rez_verify_20261214`（D 盘只剩几百 MB，
> 别在 D 上 clean build）。配置命令与第 7 节相同，只是 `-B` 换到 C 盘、`-S D:\ReZeroGui`。
> Ninja 不跟踪头文件（`/showIncludes` 是中文 locale，Ninja 认不出来），改 header 后
> `cmake --build ...` 会说 no work to do，要 `--clean-first`。

### 17.8 还没做 / 下一轮可做

1. **Context 还是上帝对象**（1760 行：窗口 / 弹窗 / 滚动 / 文字 / 字体图集 / 交互 / 绘制）。
   按子系统拆头文件（Text / Scroll / Window / Popup / Interaction）是 API 不变的纯整理，
   这轮没做；先做语义层，避免一次改太多。
2. **窗口管理器仍是核心内建**（标题栏、拖动、置顶、样式）。下一步可以把它降成
   「根 surface + 可组合的标题栏 / 拖动交互」——这会改 WindowScope 的外部用法，值得单独一轮。
3. 自动身份没有显式碰撞检测；同一作用域显式写两个相同 seed 仍会撞 id（和以前一样）。
   `findNode()` 现在扫描全部节点，节点多时是线性开销（当前量级没问题）。
4. 标签样式（同一控件文字 / 数值的内边距）现在完全由调用方的 flex 组合决定；
   如果以后提供便捷包装函数，应放在示例 / 扩展层，而不是核心控件里。
5. 窗口高度用 `display.y - window.y` 求解后，极大固定高度窗口仍可能超出屏幕（固定尺寸不裁剪）；
   自动高度窗口已不会。弹窗仍按 display 尺寸夹取。
