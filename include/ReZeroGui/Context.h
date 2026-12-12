#pragma once
#include <ReZeroGui/Allocator.h>
#include <ReZeroGui/ReZeroLib.h>
#include <ReZeroGui/Id.h>
#include <ReZeroGui/Draw.h>
#include <ReZeroGui/Font.h>
#include <ReZeroGui/Input.h>
#include <ReZeroGui/Layout.h>
#include <ReZeroGui/Renderer.h>
#include <ReZeroGui/Style.h>
#include <ReZeroGui/State.h>

// 声明 → 求解 → 绘制。
//
// 控件和容器在声明阶段只建立 Node 树（见 Layout.h），不画任何东西；一帧的声明结束后
// Context::endFrame() 统一做四件事：
//   1. 求解每个窗口 / 弹窗根节点的尺寸；
//   2. 处理滚动（滚轮、平滑、滚动条状态）；
//   3. 定位（把绝对矩形写回每个节点）；
//   4. 求解之后的交互（命中测试）与绘制。
//
// 这样父容器可以在子节点全部声明完之后再决定它们的位置和大小，也就是 Clay 的
// flex 语义；代价是控件的交互结果只能在帧末产生，.clicked() 这类轮询式查询
// 返回的是上一帧的结果，主路径是 onClick / onChange 回调。

namespace ReZeroGui {

    /// What a click-style interaction produced this frame.
    struct InteractionResult {
        bool hovered = false;
        bool held = false;
        bool clicked = false;
    };

    /// 文字排版选项（Clay 的 textConfig 里和布局相关的部分）。
    struct TextOptions {
        Sizing width = Sizing::fit();
        Align align = Align::Start;
        /// <= 0 用字体自带行高（Clay 的 lineHeight）。
        float lineHeight = 0.0f;
        /// 每个字形后面额外加的间距（Clay 的 letterSpacing）。
        float letterSpacing = 0.0f;
    };

    /// 图片元素的绘制参数（纹理由调用方用 Context::createTexture 建好）。
    struct ImageOptions {
        Sizing width = Sizing::fit();
        Sizing height = Sizing::fit();
        float aspectRatio = 0.0f;
        float rounding = 0.0f;
        /// 乘到采样结果上的颜色；默认白色 = 原样。
        Pixel tint{1.0f, 1.0f, 1.0f, 1.0f};
    };

    /// What dragging a value produced this frame.
    struct DragResult {
        bool hovered = false;
        bool changed = false;
        float value = 0.0f;
    };

    /// What a key bind item produced this frame.
    struct KeyBindResult {
        InteractionResult interaction;
        bool listening = false;
        bool changed = false;
        Input::KeyCode key = Input::KeyCode::None;
    };

    enum class ArrowDirection : std::uint8_t {
        Right,
        Down,
        Up,
    };

    enum class PositionMode : std::uint8_t {
        FirstUseEver,
        Once,
        Always,
    };

    /// 浮层（弹窗）相对触发元素 / 光标 / 屏幕的挂载点。
    enum class Anchor : std::uint8_t {
        BottomLeft,
        BottomRight,
        TopLeft,
        TopRight,
        RightCenter,
        LeftCenter,
        Cursor,
        WindowCenter,
        ScreenCenter,
    };

    struct PopupOptions {
        Id id = InvalidId;
        /// 触发控件的 id：等它布局完之后再取矩形，因此不需要调用方预估面板尺寸。
        Id trigger = InvalidId;
        /// trigger 无效时使用的显式锚点矩形。
        Rect triggerRect;
        Anchor anchor = Anchor::BottomLeft;
        Vector2 offset{0.0f, 4.0f};
        /// 下方放不下时翻转到上方。
        bool flip = true;
        /// 夹到 display 边界内。
        bool clamp = true;
        /// 打开期间吞掉面板外的鼠标输入。
        bool modal = true;
        bool dismissOnOutside = true;
        bool dismissOnEscape = true;
        /// 面板至少和触发区一样宽。
        bool matchTriggerWidth = false;
        /// 超过这个高度就滚动；<= 0 表示不限制。
        float maxHeight = 0.0f;
        /// 宿主提供的开关指针：点外部 / Esc 时由 Context 置 false。
        bool *open = nullptr;
        /// 面板内边距与子元素间距；空 gap 用 style.itemSpacing.y。
        Padding padding{};
        float gap = -1.0f;
        Sizing width = Sizing::fit();
    };

    inline constexpr std::size_t NoWindow = static_cast<std::size_t>(-1);

    struct WindowParams {
        u8StringView title;
        Vector2 position{0.0f, 0.0f};
        /// Negative means "not specified".
        Vector2 size{-1.0f, -1.0f};
        float maxHeight = -1.0f;
        bool hasPosition = false;
        PositionMode positionMode = PositionMode::FirstUseEver;
        Vector2 padding{-1.0f, -1.0f};
        bool hasWidth = false;
        bool hasHeight = false;
        bool hasTitleBar = true;
        bool movable = true;
        bool drawBackground = true;
        bool hasCollapsed = false;
        bool collapsed = false;
        const bool *openState = nullptr;
    };

    struct WindowDescription {
        Id id = 0;
        u8StringView title;
        Rect rect;
        Vector2 padding;
        Vector2 fixedSize{-1.0f, -1.0f};
        float maxHeight = -1.0f;
        bool hasTitleBar = true;
        bool movable = true;
        bool drawBackground = true;
        bool collapsed = false;
        bool skipItems = false;
        bool positionApplied = false;
        std::uint32_t drawnFrame = 0;

        float scrollOffset = 0.0f;
        float scrollMaximum = 0.0f;
        float scrollContentHeight = 0.0f;

        /// 拖动窗口时，从窗口左上角到按下点的偏移。按下那一帧记录，之后保持不变，
        /// 否则窗口会跳到指针位置（见 interactTitleBar）。
        Vector2 dragOffset{0.0f, 0.0f};
        bool dragging = false;

        /// 本帧的节点（只在本帧有效）。
        Node *root = nullptr;
        Node *titleBar = nullptr;
        Node *body = nullptr;
    };

    struct Context {
        Context(AllocatorView allocator) noexcept
            : Windows(allocator), WindowOrder(allocator), Roots(allocator), PopupRoots(allocator),
              IdNodes(allocator), PopupRecords(allocator), ScrollCandidates(allocator),
              BackgroundList(allocator), ForegroundList(allocator), OverlayList(allocator),
              textureList(allocator), Atlas(allocator), Arena(allocator) {}
        Context(const Context &) = delete;
        Context &operator=(const Context &) = delete;

        auto &&displaySize(this auto &&self, Vector2 size) noexcept {
            self.DisplaySize = size;
            return std::forward<decltype(self)>(self);
        }
        auto displaySize() const noexcept -> Vector2 { return DisplaySize; }

        auto io() noexcept -> Input & { return Input; }

        bool wantsKeyboardCapture() const noexcept { return keyboardCapture; }
        bool wantsMouseCapture() const noexcept { return state.interaction.active != InvalidId; }
        void captureKeyboard(bool capture = true) noexcept { keyboardCapture = capture; }

        //===------------------------------------------------------------------===//
        // 节点声明
        //===------------------------------------------------------------------===//

        /// 新建一个节点。若当前有打开的容器就挂到它下面，否则需要调用方自己当根。
        Node &newNode(const NodeConfig &config, void (*paint)(Context &, Node &) = nullptr,
                      void (*interact)(Context &, Node &) = nullptr, void *data = nullptr) noexcept {
            Node *node = Arena.create<Node>();
            if (node == nullptr) {
                // arena 耗尽时返回一个静态节点，至少不会崩。
                static Node fallback;
                fallback = Node{};
                return fallback;
            }
            node->config = config;
            node->paint = paint;
            node->interact = interact;
            node->data = data;
            if (OpenContainer != nullptr) {
                appendChild(*OpenContainer, *node);
            }
            if (config.id != InvalidId) {
                IdNodes.push_back(node);
            }
            return *node;
        }

        /// 打开一个容器节点：后续 newNode() 都会挂到它下面。
        void pushContainer(Node &node) noexcept { OpenContainer = &node; }
        void popContainer() noexcept {
            if (OpenContainer != nullptr) {
                OpenContainer = OpenContainer->parent;
            }
        }
        auto openContainer() noexcept -> Node * { return OpenContainer; }

        /// 新建一个独立根节点（窗口 / 弹窗），并把它设为当前容器。
        auto beginRoot(Node &root) noexcept -> Node & {
            Roots.push_back(&root);
            OpenContainer = &root;
            return root;
        }
        void endRoot() noexcept { OpenContainer = nullptr; }

        /// 文字节点：宽度默认 Fit（由父容器夹住并自动换行）。
        auto textNode(u8StringView text, Pixel color, FontId font, Sizing width = Sizing::fit()) noexcept -> Node & {
            TextOptions options;
            options.width = width;
            return textNode(text, color, font, options);
        }

        /// 文字节点：可指定对齐、行高与字间距。
        auto textNode(u8StringView text, Pixel color, FontId font, const TextOptions &options) noexcept -> Node & {
            NodeConfig config;
            config.width = options.width;
            config.height = Sizing::fit();
            auto *data = Arena.create<TextData>();
            if (data != nullptr) {
                data->context = this;
                data->text = text;
                data->color = color;
                data->font = font;
                data->align = options.align;
                data->lineHeight = options.lineHeight;
                data->letterSpacing = options.letterSpacing;
            }
            Node &node = newNode(config, &Context::paintText, nullptr, data);
            // 内在宽度也要带上字间距：否则按钮 / Fit 文本会按"没有字间距"的宽度排好，
            // 绘制时多出来的间距又把最后一个字挤到下一行。
            node.intrinsicWidth =
                calculateTextSize(text, font, 0.0f, options.lineHeight, options.letterSpacing).x;
            node.measureHeight = &Context::measureTextHeight;
            node.measureUser = data;
            return node;
        }

        /// 图片节点：纹理由调用方通过 createTexture() 建好（见 ClayDemos 的 stb_image 加载）。
        auto imageNode(TextureId texture, const ImageOptions &options) noexcept -> Node & {
            NodeConfig config;
            config.width = options.width;
            config.height = options.height;
            config.aspectRatio = options.aspectRatio;
            auto *data = Arena.create<ImageData>();
            if (data != nullptr) {
                data->texture = texture;
                data->tint = options.tint;
                data->rounding = options.rounding;
            }
            return newNode(config, &Context::paintImage, nullptr, data);
        }

        /// 建一张 RGBA8 纹理；像素数据要在渲染器上传之前一直有效。
        auto createTexture(std::uint32_t width, std::uint32_t height, const std::uint8_t *rgba) noexcept
            -> TextureId {
            return textureList.createTexture(width, height, rgba);
        }

        //===------------------------------------------------------------------===//
        // 窗口
        //===------------------------------------------------------------------===//

        auto beginWindow(const WindowParams &params) noexcept -> bool {
            if (params.openState != nullptr && !*params.openState) {
                return false;
            }
            if (WindowDepth != 0) {
                REZERO_ASSERT_MSG(false, "a window cannot be declared inside another window");
                return false;
            }

            const std::size_t index = findOrCreateWindow(id(labelId(params.title)));
            if (index == NoWindow) {
                REZERO_ASSERT_MSG(false, "beginWindow: no room for another window");
                return false;
            }
            WindowDescription &window = Windows[index];
            window.title = params.title;
            applyWindowPosition(window, params);
            window.fixedSize = params.size;
            window.hasTitleBar = params.hasTitleBar;
            window.movable = params.movable;
            window.drawBackground = params.drawBackground;
            window.maxHeight = params.maxHeight;
            window.padding = params.padding.x < 0.0f ? Style.windowPadding : params.padding;
            if (!window.hasTitleBar) {
                window.collapsed = false;
            } else if (params.hasCollapsed) {
                window.collapsed = params.collapsed;
            }

            // 根节点：宽度固定 / 自适应内容，高度自适应内容。
            NodeConfig rootConfig;
            rootConfig.id = window.id;
            rootConfig.axis = Axis::Column;
            rootConfig.width = (params.hasWidth && params.size.x >= 0.0f) ? Sizing::fixed(params.size.x) : Sizing::fit();
            rootConfig.height = Sizing::fit();
            rootConfig.clip = true;
            rootConfig.gap = 0.0f;

            auto *rootData = Arena.create<WindowPaintData>();
            if (rootData != nullptr) {
                rootData->windowId = window.id;
            }
            Node &root = newNode(rootConfig, &Context::paintWindow, &Context::interactWindow, rootData);
            Roots.push_back(&root);
            OpenContainer = &root;

            const float titleBarHeight = window.hasTitleBar ? Style.fontSize + Style.framePadding.y * 2.0f : 0.0f;
            if (window.hasTitleBar) {
                NodeConfig titleConfig;
                titleConfig.width = Sizing::grow();
                titleConfig.height = Sizing::fixed(titleBarHeight);
                Node &titleBar = newNode(titleConfig, &Context::paintTitleBar, &Context::interactTitleBar, rootData);
                window.titleBar = &titleBar;
            } else {
                window.titleBar = nullptr;
            }

            NodeConfig bodyConfig;
            bodyConfig.axis = Axis::Column;
            bodyConfig.width = Sizing::grow();
            bodyConfig.height = Sizing::fit();
            bodyConfig.padding = {window.padding.x, window.padding.x, window.padding.y, window.padding.y};
            bodyConfig.gap = Style.itemSpacing.y;
            bodyConfig.clip = true;
            Node &body = newNode(bodyConfig, nullptr, nullptr, nullptr);
            // 只有显式给了 maxHeight 的窗口才把 body 当滚动容器；固定高度的窗口
            // 让子节点用 Grow 填满窗口，而不是退化成"内容多高就多高"。
            body.scroll = params.maxHeight > 0.0f;
            body.scrollbar = true;
            body.scrollId = hashCombine(window.id, Id(0x5C7001u));
            window.body = &body;
            window.root = &root;
            window.drawnFrame = FrameIndex;

            pushContainer(body);
            WindowDepth = 1;
            CurrentWindowId = window.id;
            return true;
        }

        void endWindow() noexcept {
            if (WindowDepth == 0) {
                return;
            }
            WindowDepth = 0;
            CurrentWindowId = InvalidId;
            OpenContainer = nullptr;
        }

        //===------------------------------------------------------------------===//
        // 弹窗
        //===------------------------------------------------------------------===//

        /// 开始一个弹窗。返回 false 表示本帧不显示，调用方无需声明内容。
        auto beginPopup(const PopupOptions &options) noexcept -> bool {
            const bool requested = options.open == nullptr || *options.open;
            if (!requested) {
                if (state.popup.id == options.id) {
                    closePopup();
                }
                return false;
            }
            // 点外部关闭是在交互阶段处理的；这里只负责声明与定位。
            const Id trigger = options.trigger;
            if (state.popup.id != InvalidId && state.popup.id != options.id) {
                closePopup();
            }
            NodeConfig rootConfig;
            rootConfig.id = options.id;
            rootConfig.axis = Axis::Column;
            rootConfig.width = options.width;
            rootConfig.height = Sizing::fit();
            rootConfig.padding = options.padding.left == 0.0f && options.padding.top == 0.0f &&
                                         options.padding.right == 0.0f && options.padding.bottom == 0.0f
                                     ? Padding::all(Style.framePadding.x)
                                     : options.padding;
            rootConfig.gap = options.gap >= 0.0f ? options.gap : Style.itemSpacing.y;
            rootConfig.clip = true;

            auto *data = Arena.create<PopupPaintData>();
            if (data != nullptr) {
                data->id = options.id;
            }
            Node *savedContainer = OpenContainer;
            OpenContainer = nullptr;
            Node &root = newNode(rootConfig, &Context::paintPopup, &Context::interactPopup, data);
            root.scroll = options.maxHeight > 0.0f;
            root.scrollbar = true;
            root.scrollId = hashCombine(options.id, Id(0x5C9001u));

            // 保存用来定位的信息，帧末求解之后再算矩形。
            PopupRecord record;
            record.id = options.id;
            record.options = options;
            record.root = &root;
            record.trigger = trigger;
            record.savedContainer = savedContainer;
            PopupRoots.push_back(&root);
            PopupRecords.push_back(record);
            OpenContainer = &root;
            RefreshPopupState(options);
            return true;
        }

        void endPopup() noexcept {
            if (PopupRecords.size() == 0) {
                return;
            }
            OpenContainer = PopupRecords.back().savedContainer;
        }

        //===------------------------------------------------------------------===//
        // 帧
        //===------------------------------------------------------------------===//

        void beginFrame(float deltaTime = 0.0f) noexcept {
            REZERO_ASSERT_MSG(!frameOpen, "beginFrame() without a matching endFrame()");
            frameOpen = true;
            FrameIndex += 1;
            FrameDelta = clampFloat(deltaTime, 0.0f, 0.1f);

            BackgroundList.onFrameBegin();
            ForegroundList.onFrameBegin();
            OverlayList.onFrameBegin();
            BackgroundList.setDisplayRect(Rect(Vector2(), DisplaySize));
            ForegroundList.setDisplayRect(Rect(Vector2(), DisplaySize));
            OverlayList.setDisplayRect(Rect(Vector2(), DisplaySize));

            Input.onFrameBegin(deltaTime);
            ensureFontAtlas();

            Arena.reset();
            Roots.clear();
            PopupRoots.clear();
            PopupRecords.clear();
            IdNodes.clear();
            ScrollCandidates.clear();
            OpenContainer = nullptr;
            WindowDepth = 0;
            keyboardCapture = false;
            CurrentList = nullptr;
            CurrentRoot = nullptr;
            pointerRoot = nullptr;
            InteractClip = Rect(Vector2(), DisplaySize);

            // 上一帧的节点指针已经随 arena 失效。
            for (WindowDescription &window : Windows) {
                window.root = nullptr;
                window.titleBar = nullptr;
                window.body = nullptr;
            }

            // 用上一帧的窗口矩形决定"光标下是哪个窗口"，并按点击置顶。
            hoveredWindowId = InvalidId;
            for (const Id id : WindowOrder) {
                const WindowDescription *window = findWindow(id);
                if (window != nullptr && window->drawnFrame + 1 >= FrameIndex &&
                    window->rect.contains(Input.currentMousePosition())) {
                    hoveredWindowId = id;
                }
            }
            if (hoveredWindowId != InvalidId && Input.isMouseClicked(Input::MouseButton::Left)) {
                bringWindowToFront(hoveredWindowId);
            }
        }

        /// 浮动节点的 attachTo 是控件 id；定位之前要把它解析成节点指针。
        void resolveAttachments(Node &node) noexcept {
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                child->attachTargetNode = nullptr;
                if (child->config.floating && child->config.attachTo != InvalidId) {
                    child->attachTargetNode = findNode(child->config.attachTo);
                }
                resolveAttachments(*child);
            }
        }

        void endFrame() noexcept {
            REZERO_ASSERT_MSG(frameOpen, "endFrame() without a matching beginFrame()");
            frameOpen = false;

            // 1. 窗口：求解尺寸，算出窗口矩形与滚动上限。
            solveWindows();
            for (Node *root : Roots) {
                resolveAttachments(*root);
            }

            // 2. 窗口的滚动（滚轮归属用上一帧的视口矩形），然后定位。
            collectWindowScrollNodes();
            updateScrollRanges();
            updateScrollOffsets();
            for (const Id windowId : WindowOrder) {
                const WindowDescription *window = findWindow(windowId);
                if (window == nullptr || window->drawnFrame != FrameIndex || window->root == nullptr) {
                    continue;
                }
                positionSubtree(*window->root, window->rect.position());
                // 折叠时 body 高度为 0，子节点不再占据有效区域。
                if (window->body != nullptr) {
                    window->body->scrollOffset = window->scrollOffset;
                    window->body->scrollMax = window->scrollMaximum;
                }
            }

            // 3. 弹窗：此刻触发控件已经有本帧矩形，可以按锚点定位了。
            solvePopups();
            collectPopupScrollNodes();
            updateScrollRanges();
            updateScrollOffsets();
            for (Node *root : PopupRoots) {
                resolveAttachments(*root);
                positionSubtree(*root, root->rect.position());
            }

            // 4. 记录本帧视口，供下一帧判断滚轮归属。
            rememberScrollViewports();

            // 5. 求解之后的交互：窗口按堆叠顺序，弹窗最后（在最上面）。
            resolveInteraction();

            // 6. 绘制：窗口进 foreground，弹窗进 overlay。
            for (const Id windowId : WindowOrder) {
                const WindowDescription *window = findWindow(windowId);
                if (window == nullptr || window->drawnFrame != FrameIndex || window->root == nullptr) {
                    continue;
                }
                CurrentList = &ForegroundList;
                paintNode(*window->root);
            }
            for (Node *root : PopupRoots) {
                CurrentList = &OverlayList;
                paintNode(*root);
            }
            CurrentList = nullptr;

            updateFontTexture();

            drawData.background = &BackgroundList;
            drawData.foreground = &ForegroundList;
            drawData.overlay = &OverlayList;
            drawData.resourceCommands = textureList.span();
            drawData.displaySize = DisplaySize;
            drawData.valid = true;

            state.endFrame(FrameIndex);
            Input.onFrameEnd();
        }

        //===------------------------------------------------------------------===//
        // 交互
        //===------------------------------------------------------------------===//

        auto isMouseHoveringRect(const Rect &rect, Id id = InvalidId) const noexcept -> bool {
            const Vector2 mouse = Input.currentMousePosition();
            if (!rect.contains(mouse)) {
                return false;
            }
            // 弹窗打开时对鼠标是模态的：面板外的点击不落到下面的控件上。
            if (state.popup.id != InvalidId && state.popup.modal && !state.popup.bounds.contains(mouse)) {
                return false;
            }
            if (!InteractClip.contains(mouse)) {
                return false;
            }
            // 只有指针所在的根（最上层窗口 / 弹窗）能收到悬停；正在拖动的属主例外。
            if (state.interaction.active != id) {
                if (state.interaction.active != InvalidId) {
                    return false;
                }
                if (CurrentRoot != pointerRoot) {
                    return false;
                }
            }
            return true;
        }

        auto clickBehavior(const Rect &rect, Id id, bool enabled = true) noexcept -> InteractionResult {
            InteractionResult result;
            result.hovered = enabled && isMouseHoveringRect(rect, id);
            if (result.hovered && Input.isMouseClicked(Input::MouseButton::Left)) {
                claimMouse(id);
            }
            if (state.interaction.active == id) {
                if (Input.isMouseDown(Input::MouseButton::Left)) {
                    holdMouse(id);
                    result.held = true;
                } else {
                    result.clicked = rect.contains(Input.currentMousePosition());
                    releaseMouse();
                }
            }
            return result;
        }

        /// 上一帧解析出来的交互结果（供 .clicked() 这类轮询式查询）。
        auto lastInteraction(Id id) const noexcept -> InteractionSnapshot { return state.interactions.get(id); }

        void claimMouse(Id id) noexcept {
            state.interaction.active = id;
            state.interaction.frame = FrameIndex;
        }
        void holdMouse(Id id) noexcept {
            if (state.interaction.active == id) {
                state.interaction.frame = FrameIndex;
            }
        }
        void releaseMouse() noexcept { state.interaction.active = InvalidId; }

        auto isItemVisible(const Rect &rect) const noexcept -> bool {
            return CurrentList != nullptr && CurrentList->currentClipRect().overlaps(rect);
        }

        /// 弹窗打开时的屏幕矩形；关闭时为空。
        auto popupRect(Id popupId) const noexcept -> Rect {
            return state.popup.id == popupId ? state.popup.bounds : Rect();
        }

        /// 某个滚动容器当前的偏移（平滑之后）。
        auto scrollOffsetOf(Id scrollId) const noexcept -> float {
            const ScrollStates::Slot *slot = state.scroll.find(scrollId);
            return slot != nullptr ? slot->target : 0.0f;
        }

        /// 上一帧解出来的可滚动上限（自定义滚动条要用它算滑块高度）。
        auto scrollMaximumOf(Id scrollId) const noexcept -> float {
            const ScrollStates::Slot *slot = state.scroll.find(scrollId);
            return slot != nullptr ? slot->maximum : 0.0f;
        }

        /// 上一帧记录下来的滚动可视区域。
        auto scrollViewportOf(Id scrollId) const noexcept -> Rect {
            const ScrollStates::Slot *slot = state.scroll.find(scrollId);
            return slot != nullptr ? slot->viewport : Rect();
        }

        /// 请求关闭当前弹窗（内置控件选中一项时用）。
        void dismissPopup() noexcept { closePopup(); }

        //===------------------------------------------------------------------===//
        // 文字与绘制
        //===------------------------------------------------------------------===//

        /// 一行文字的排版结果。
        ///
        /// end 是这一行最后一个字符之后的位置（不含换行符，也不含断行处的空格），
        /// next 是下一行的起始位置（换行符 / 断行空格之后）。测量和绘制共用它，
        /// 两边的断行才不会各断各的。
        struct TextLine {
            std::size_t end = 0;
            std::size_t next = 0;
            float width = 0.0f;
        };

        /// 从 \p start 开始切出一行。
        ///
        /// 优先在空格处断行，和 Clay / 浏览器一致：一行放不下时退回到这一行最后一个空格，
        /// 空格本身留在行尾外面，下一行从空格后面开始。只有整行一个空格都没有
        ///（单个词自己就比行宽还长）时，才按字符硬断。
        ///
        /// \p maxWidth <= 0 表示不自动换行，只按 '\n' 断。
        auto nextTextLine(u8StringView text, std::size_t start, FontId font, float maxWidth,
                          float letterSpacing = 0.0f) const noexcept -> TextLine {
            TextLine line;
            line.end = text.size();
            line.next = text.size();

            std::size_t offset = start;
            std::size_t spaceStart = start;
            std::size_t spaceEnd = start;
            float widthBeforeSpace = 0.0f;
            bool hasSpace = false;
            float width = 0.0f;

            while (offset < text.size()) {
                const std::size_t characterStart = offset;
                auto codepoint = unicode::decodeUtf8(text, offset);
                if (!codepoint) {
                    break;
                }
                if (*codepoint == '\n') {
                    line.end = characterStart;
                    line.next = offset;
                    line.width = width;
                    return line;
                }
                // 字间距算在"每个字形的左侧"（第一个除外）：这样最后一个字形不会多出
                // 一份行尾间距，宽度正好等于 intrinsic 宽度，正好填满时不会莫名折行。
                const float spacing = width > 0.0f ? letterSpacing : 0.0f;
                const float advance = Atlas.glyphAdvance(font, *codepoint);
                if (maxWidth > 0.0f && width > 0.0f && width + spacing + advance > maxWidth) {
                    if (hasSpace && spaceStart > start) {
                        line.end = spaceStart;
                        line.next = spaceEnd;
                        line.width = widthBeforeSpace;
                    } else {
                        line.end = characterStart;
                        line.next = characterStart;
                        line.width = width;
                    }
                    return line;
                }
                if (*codepoint == ' ') {
                    hasSpace = true;
                    spaceStart = characterStart;
                    spaceEnd = offset;
                    widthBeforeSpace = width;
                }
                width += spacing + advance;
            }

            line.end = text.size();
            line.next = text.size();
            line.width = width;
            return line;
        }

        auto calculateTextSize(u8StringView text, FontId font = InvalidFont, float maxLineWidth = 0.0f,
                               float lineHeightOverride = 0.0f, float letterSpacing = 0.0f) const noexcept
            -> Vector2 {
            const FontId effectiveFont = resolveFont(font);
            if (effectiveFont == InvalidFont) {
                return Vector2();
            }

            const float lineHeight =
                lineHeightOverride > 0.0f ? lineHeightOverride : Atlas.lineHeight(effectiveFont);
            float maximumWidth = 0.0f;
            float lineCount = 0.0f;

            std::size_t offset = 0;
            for (;;) {
                const TextLine line = nextTextLine(text, offset, effectiveFont, maxLineWidth, letterSpacing);
                maximumWidth = maximum(maximumWidth, line.width);
                lineCount += 1.0f;
                // 文本以换行结尾时，换行符后面还有一个空行。
                const bool consumedNewline = line.next > offset && text[line.next - 1] == '\n';
                if (line.next >= text.size() && !consumedNewline) {
                    break;
                }
                // 防御：空行时也只前进一个字符，绝不能停在原地。
                offset = line.next > offset ? line.next : offset + 1;
            }
            return Vector2(maximumWidth, lineCount * lineHeight);
        }

        void renderTextToDrawList(DrawList &list, Vector2 position, u8StringView text, Pixel color, FontId font,
                                  float wrapWidth, Align align = Align::Start, float lineHeightOverride = 0.0f,
                                  float letterSpacing = 0.0f) noexcept {
            const FontId effectiveFont = resolveFont(font);
            const TextureId texture = fontTextureFor(effectiveFont);
            if (effectiveFont == InvalidFont || texture == InvalidTexture) {
                return;
            }

            const float lineHeight =
                lineHeightOverride > 0.0f ? lineHeightOverride : Atlas.lineHeight(effectiveFont);
            const float leftX = position.x;
            float baselineY = position.y + Atlas.ascent(effectiveFont);

            // 断行与 calculateTextSize() 走同一个 nextTextLine()，两边不会算出不同的行数。
            // 扫描阶段只读 hmtx（glyphAdvance），真正会栅格化字形的 getGlyphQuad() 只对
            // 落在行内的字符调用。
            std::size_t lineStart = 0;
            for (;;) {
                const TextLine line = nextTextLine(text, lineStart, effectiveFont, wrapWidth, letterSpacing);
                float startX = leftX;
                if (align == Align::Center) {
                    startX += (wrapWidth - line.width) * 0.5f;
                } else if (align == Align::End) {
                    startX += wrapWidth - line.width;
                }
                float penX = startX;
                std::size_t offset = lineStart;
                while (offset < line.end) {
                    auto codepoint = unicode::decodeUtf8(text, offset);
                    if (!codepoint) {
                        break;
                    }
                    float nextX = penX;
                    GlyphQuad quad{};
                    if (!Atlas.getGlyphQuad(effectiveFont, *codepoint, &nextX, &baselineY, quad)) {
                        continue;
                    }
                    if (letterSpacing != 0.0f) {
                        nextX += letterSpacing;
                    }
                    if (quad.uv0.x != quad.uv1.x && quad.uv0.y != quad.uv1.y) {
                        list.addTexturedQuad(quad.position0, quad.position1, quad.uv0, quad.uv1, color, texture);
                    }
                    penX = nextX;
                }
                baselineY += lineHeight;
                if (line.next >= text.size() || line.next <= lineStart) {
                    break;
                }
                lineStart = line.next;
            }
        }

        void renderText(Vector2 position, u8StringView text, Pixel color, FontId font, float wrapWidth,
                        Align align = Align::Start, float lineHeight = 0.0f, float letterSpacing = 0.0f) noexcept {
            if (CurrentList != nullptr) {
                renderTextToDrawList(*CurrentList, position, text, color, font, wrapWidth, align, lineHeight,
                                     letterSpacing);
            }
        }

        auto drawList() noexcept -> DrawList & { return CurrentList != nullptr ? *CurrentList : ForegroundList; }
        auto overlay() noexcept -> DrawList & { return OverlayList; }

        auto renderArrow(Vector2 center, ArrowDirection direction, Pixel color, float size) noexcept -> void {
            DrawList &list = drawList();
            if (direction == ArrowDirection::Down) {
                list.addTriangleFilled(Vector2(center.x - size, center.y - size * 0.5f),
                                       Vector2(center.x + size, center.y - size * 0.5f),
                                       Vector2(center.x, center.y + size * 0.5f), color);
            } else if (direction == ArrowDirection::Up) {
                list.addTriangleFilled(Vector2(center.x - size, center.y + size * 0.5f),
                                       Vector2(center.x + size, center.y + size * 0.5f),
                                       Vector2(center.x, center.y - size * 0.5f), color);
            } else {
                list.addTriangleFilled(Vector2(center.x - size * 0.5f, center.y - size),
                                       Vector2(center.x - size * 0.5f, center.y + size),
                                       Vector2(center.x + size * 0.5f, center.y), color);
            }
        }

        //===------------------------------------------------------------------===//
        // 滚动
        //===------------------------------------------------------------------===//

        struct ScrollbarParts {
            Rect track;
            Rect thumb;
            float travel = 0.0f;
        };

        auto scrollbarParts(const Rect &viewport, float offset, float maxOffset, float contentHeight) const noexcept
            -> ScrollbarParts {
            ScrollbarParts parts;
            const float thickness = maximum(1.0f, Style.scrollbarSize);
            const float inset = maximum(0.0f, Style.scrollbarInset);
            const float trackHeight = maximum(1.0f, viewport.height - inset * 2.0f);
            parts.track = Rect(viewport.maxX() - thickness - inset, viewport.y + inset, thickness, trackHeight);

            const float ratio = contentHeight > 0.0f ? clampFloat(viewport.height / contentHeight, 0.0f, 1.0f) : 1.0f;
            const float thumbHeight =
                clampFloat(trackHeight * ratio, minimum(Style.scrollbarMinThumb, trackHeight), trackHeight);
            parts.travel = maximum(0.0f, trackHeight - thumbHeight);
            const float t = maxOffset > 0.0f ? clampFloat(offset / maxOffset, 0.0f, 1.0f) : 0.0f;
            parts.thumb = Rect(parts.track.x, parts.track.y + parts.travel * t, thickness, thumbHeight);
            return parts;
        }

        void scrollbarBehavior(Id barId, const ScrollbarParts &parts, ScrollStates::Slot &slot, bool thumbHovered,
                               bool trackHovered) noexcept {
            if (Input.isMouseClicked(Input::MouseButton::Left)) {
                if (thumbHovered) {
                    claimMouse(barId);
                    slot.grabOffset = Input.currentMousePosition().y - parts.thumb.y;
                } else if (trackHovered) {
                    claimMouse(barId);
                    slot.grabOffset = parts.thumb.height * 0.5f;
                    scrollbarDrag(parts, slot);
                }
            }
            if (state.interaction.active == barId) {
                if (Input.isMouseDown(Input::MouseButton::Left)) {
                    holdMouse(barId);
                    scrollbarDrag(parts, slot);
                } else {
                    releaseMouse();
                }
            }
        }

        void scrollbarDrag(const ScrollbarParts &parts, ScrollStates::Slot &slot) noexcept {
            const float travel = maximum(1.0f, parts.travel);
            const float t = clampFloat((Input.currentMousePosition().y - parts.track.y - slot.grabOffset) / travel,
                                       0.0f, 1.0f);
            slot.target = t * slot.maximum;
        }

        void drawScrollbar(DrawList &list, const ScrollbarParts &parts, bool hovered, bool active) noexcept {
            const Pixel trackColor = Style.pixel(PixelIndex::ScrollbarBackground);
            if (trackColor.a > 0.0f) {
                list.addRectFilled(parts.track.position(), parts.track.maxPoint(), trackColor, Style.scrollbarRounding);
            }
            Pixel grab = Style.pixel(PixelIndex::ScrollbarGrab);
            if (active) {
                grab = Style.pixel(PixelIndex::ScrollbarGrabActive);
            } else if (hovered) {
                grab = Style.pixel(PixelIndex::ScrollbarGrabHovered);
            }
            list.addRectFilled(parts.thumb.position(), parts.thumb.maxPoint(), grab, Style.scrollbarRounding);
        }

        //===------------------------------------------------------------------===//
        // 杂项访问
        //===------------------------------------------------------------------===//

        auto drawItems() noexcept -> DrawData & { return drawData; }
        auto arena() noexcept -> FrameArena & { return Arena; }
        auto style() noexcept -> Style & { return Style; }
        auto style() const noexcept -> const Style & { return Style; }
        auto persistentState() noexcept -> PersistentState & { return state; }
        auto persistentState() const noexcept -> const PersistentState & { return state; }
        auto deltaTime() const noexcept -> float { return FrameDelta; }
        auto frame() const noexcept -> std::uint32_t { return FrameIndex; }
        auto fonts() noexcept -> FontAtlas & { return Atlas; }
        auto font() noexcept -> FontId { return fonts().defaultFont(); }

        /// 控件 id：标签哈希 + 当前窗口作用域。
        auto id(u8StringView seed) const noexcept -> Id { return hashCombine(idSeed(), hashString(seed)); }
        auto idSeed() const noexcept -> Id {
            if (WindowDepth != 0) {
                return CurrentWindowId;
            }
            return 2166136261u;
        }

        //===------------------------------------------------------------------===//
        // 窗口几何（保留原有行为）
        //===------------------------------------------------------------------===//

        struct WindowGeometry {
            float titleBarHeight = 0.0f;
            Rect titleBar;
            Rect collapseTriangle;
            Id collapseId = InvalidId;
            bool hasCollapseHandle = false;
            Rect body;
            Vector2 contentMin;
            Vector2 contentMax;
            bool skipItems = false;
        };

        auto windowGeometry(const WindowDescription &window) const noexcept -> WindowGeometry {
            WindowGeometry geometry;
            geometry.titleBarHeight = window.hasTitleBar ? Style.fontSize + Style.framePadding.y * 2.0f : 0.0f;
            geometry.titleBar = Rect(window.rect.x, window.rect.y, window.rect.width, geometry.titleBarHeight);
            const float triangleSize = Style.fontSize * 0.6f;
            geometry.collapseId = hashCombine(window.id, Id(0x85EBCA77u));
            geometry.collapseTriangle = Rect(geometry.titleBar.x + Style.framePadding.x,
                                             geometry.titleBar.y + geometry.titleBarHeight * 0.5f - triangleSize * 0.5f,
                                             triangleSize, triangleSize);
            geometry.hasCollapseHandle = window.hasTitleBar && window.drawBackground;
            geometry.body = Rect(window.rect.x, window.rect.y, window.rect.width, window.rect.height);
            geometry.contentMin =
                Vector2(window.rect.x + window.padding.x, window.rect.y + geometry.titleBarHeight + window.padding.y);
            geometry.contentMax =
                Vector2(maximum(geometry.contentMin.x, window.rect.x + window.rect.width - window.padding.x),
                        maximum(geometry.contentMin.y, window.rect.y + window.rect.height - window.padding.y));
            geometry.skipItems = window.collapsed;
            if (window.collapsed) {
                geometry.contentMax = geometry.contentMin;
            }
            return geometry;
        }

        auto findWindow(Id id) noexcept -> WindowDescription * {
            for (WindowDescription &window : Windows) {
                if (window.id == id) {
                    return &window;
                }
            }
            return nullptr;
        }
        auto findWindow(Id id) const noexcept -> const WindowDescription * {
            for (const WindowDescription &window : Windows) {
                if (window.id == id) {
                    return &window;
                }
            }
            return nullptr;
        }

        /// 本帧已声明节点里按 id 查找（弹窗锚点用）。
        /// 建好的节点补一个 id（Box::toggle 这类“后置行为”用）：
        /// 这样 findNode / 弹窗锚点也能按这个 id 找到它。
        void registerNodeId(Node &node, Id nodeId) noexcept {
            node.config.id = nodeId;
            IdNodes.push_back(&node);
        }

        auto findNode(Id nodeId) const noexcept -> Node * {
            for (Node *node : IdNodes) {
                if (node->config.id == nodeId) {
                    return node;
                }
            }
            return nullptr;
        }

        //===------------------------------------------------------------------===//
        // 字体（保留原有实现）
        //===------------------------------------------------------------------===//

        /// 每个字体一张图集纹理。Clay 的示例会同时用几套字体（标题 / 正文 / 等宽），
        /// 只画一种字号的实现没法还原，所以这里按字体分别建纹理。
        struct FontAtlasTexture {
            FontId font = InvalidFont;
            TextureId texture = InvalidTexture;
            std::uint32_t revision = 0;
        };

        auto fontTextureFor(FontId font) const noexcept -> TextureId {
            for (const FontAtlasTexture &entry : fontTextures) {
                if (entry.font == font) {
                    return entry.texture;
                }
            }
            if (font != Atlas.defaultFont()) {
                return fontTextureFor(Atlas.defaultFont());
            }
            return InvalidTexture;
        }

        void ensureFontAtlas() noexcept {
            const std::size_t count = Atlas.fontCount();
            for (std::size_t index = 0; index < count; index += 1) {
                const FontId font = static_cast<FontId>(index);
                bool hasTexture = false;
                for (const FontAtlasTexture &entry : fontTextures) {
                    hasTexture = hasTexture || entry.font == font;
                }
                if (hasTexture) {
                    continue;
                }
                const ReZeroTrueType::Image *image = Atlas.atlasImage(font);
                if (image == nullptr) {
                    // 字体还没 build()，下一帧再试。
                    continue;
                }
                const std::uint8_t *pixels = reinterpret_cast<const std::uint8_t *>(image->data());
                if (pixels == nullptr) {
                    continue;
                }
                FontAtlasTexture entry;
                entry.font = font;
                entry.texture = textureList.createTexture(image->width, image->height, pixels);
                entry.revision = Atlas.revision();
                fontTextures.push_back(entry);
            }
        }

        void updateFontTexture() noexcept {
            // 图集版本是全局的：任何字体加新字形都到这里，把没同步的纹理整张重传。
            const std::uint32_t revision = Atlas.revision();
            for (FontAtlasTexture &entry : fontTextures) {
                if (entry.texture == InvalidTexture || entry.revision == revision) {
                    continue;
                }
                const ReZeroTrueType::Image *image = Atlas.atlasImage(entry.font);
                if (image == nullptr) {
                    continue;
                }
                const std::uint8_t *pixels = reinterpret_cast<const std::uint8_t *>(image->data());
                if (pixels == nullptr) {
                    continue;
                }
                textureList.updateTexture(entry.texture, pixels, revision);
                entry.revision = revision;
            }
        }

      private:
        //===------------------------------------------------------------------===//
        // 帧内数据
        //===------------------------------------------------------------------===//

        struct TextData {
            Context *context = nullptr;
            u8StringView text;
            Pixel color;
            FontId font = InvalidFont;
            Align align = Align::Start;
            float lineHeight = 0.0f;
            float letterSpacing = 0.0f;
        };

        struct ImageData {
            TextureId texture = InvalidTexture;
            Pixel tint{1.0f, 1.0f, 1.0f, 1.0f};
            float rounding = 0.0f;
        };

        struct WindowPaintData {
            Id windowId = InvalidId;
        };

        struct PopupPaintData {
            Id id = InvalidId;
        };

        struct PopupRecord {
            Id id = InvalidId;
            PopupOptions options;
            Node *root = nullptr;
            Id trigger = InvalidId;
            Node *savedContainer = nullptr;
        };

        static auto measureTextHeight(void *user, float width) noexcept -> float {
            auto *data = static_cast<TextData *>(user);
            if (data == nullptr || data->context == nullptr) {
                return 0.0f;
            }
            return data->context
                ->calculateTextSize(data->text, data->font, width, data->lineHeight, data->letterSpacing)
                .y;
        }

        static void paintText(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<TextData *>(node.data);
            if (data == nullptr) {
                return;
            }
            if (ctx.isItemVisible(node.rect)) {
                ctx.renderText(node.rect.position(), data->text, data->color, data->font, node.rect.width,
                               data->align, data->lineHeight, data->letterSpacing);
            }
        }

        static void paintImage(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ImageData *>(node.data);
            if (data == nullptr || data->texture == InvalidTexture || node.rect.isEmpty()) {
                return;
            }
            ctx.drawList().addTexturedQuad(node.rect.position(), node.rect.maxPoint(), Vector2(0.0f, 0.0f),
                                           Vector2(1.0f, 1.0f), data->tint, data->texture);
        }

        //===------------------------------------------------------------------===//
        // 图元
        //===------------------------------------------------------------------===//

        auto findOrCreateWindow(Id windowId) noexcept -> std::size_t {
            for (std::size_t index = 0; index < Windows.size(); ++index) {
                if (Windows[index].id == windowId) {
                    return index;
                }
            }
            WindowDescription window;
            window.id = windowId;
            window.rect = Rect(Vector2(32.0f, 32.0f), Vector2(160.0f, 64.0f));
            if (!Windows.push_back(window)) {
                return NoWindow;
            }
            if (!WindowOrder.push_back(windowId)) {
                Windows.pop_back();
                return NoWindow;
            }
            return Windows.size() - 1;
        }

        void applyWindowPosition(WindowDescription &window, const WindowParams &params) noexcept {
            if (!params.hasPosition) {
                return;
            }
            if (params.positionMode == PositionMode::Always) {
                window.rect.x = params.position.x;
                window.rect.y = params.position.y;
                return;
            }
            if (window.positionApplied) {
                return;
            }
            window.rect.x = params.position.x;
            window.rect.y = params.position.y;
            window.positionApplied = true;
        }

        bool windowIsCovered(Id windowId, Vector2 point) const noexcept {
            for (std::size_t index = WindowOrder.size(); index > 0; --index) {
                const Id above = WindowOrder[index - 1];
                if (above == windowId) {
                    return false;
                }
                const WindowDescription *window = findWindow(above);
                if (window != nullptr && window->drawnFrame + 1 >= FrameIndex && window->rect.contains(point)) {
                    return true;
                }
            }
            return false;
        }

        void bringWindowToFront(Id windowId) noexcept {
            for (std::size_t index = 0; index < WindowOrder.size(); ++index) {
                if (WindowOrder[index] != windowId) {
                    continue;
                }
                for (std::size_t move = index; move + 1 < WindowOrder.size(); ++move) {
                    WindowOrder[move] = WindowOrder[move + 1];
                }
                WindowOrder.back() = windowId;
                return;
            }
        }

        auto resolveFont(FontId font) const noexcept -> FontId {
            if (!Atlas.isBuilt()) {
                return InvalidFont;
            }
            return font == InvalidFont ? Atlas.defaultFont() : font;
        }

        //===------------------------------------------------------------------===//
        // 求解
        //===------------------------------------------------------------------===//

        /// 内容在主轴上的总长度（不含 padding），用于滚动上限。此时子节点尺寸已分配。
        static auto contentExtent(const Node &node) noexcept -> Vector2 {
            float main = 0.0f;
            float cross = 0.0f;
            int count = 0;
            for (const Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                const float childMain = node.config.axis == Axis::Row ? child->size.x : child->size.y;
                const float childCross = node.config.axis == Axis::Row ? child->size.y : child->size.x;
                main += childMain;
                cross = maximum(cross, childCross);
                count += 1;
            }
            if (count > 1) {
                main += node.config.gap * static_cast<float>(count - 1);
            }
            return node.config.axis == Axis::Row ? Vector2(main, cross) : Vector2(cross, main);
        }

        void solveWindows() noexcept {
            for (WindowDescription &window : Windows) {
                if (window.drawnFrame != FrameIndex || window.root == nullptr) {
                    continue;
                }
                Node &root = *window.root;
                solveSize(root, DisplaySize);

                const float titleBarHeight =
                    window.hasTitleBar ? Style.fontSize + Style.framePadding.y * 2.0f : 0.0f;
                Node *body = window.body;

                float width = window.fixedSize.x >= 0.0f ? window.fixedSize.x : root.size.x;
                width = maximum(Style.windowMinimumSize.x, width);
                // 最小宽度改变了根宽度时，重新分配一次，避免子节点还按旧宽度换行。
                if (width > root.size.x + 0.5f) {
                    root.config.width = Sizing::fixed(width);
                    solveSize(root, DisplaySize);
                }
                root.size.x = width;

                if (body != nullptr) {
                    if (window.collapsed) {
                        body->size.y = 0.0f;
                    } else if (window.fixedSize.y >= 0.0f) {
                        body->size.y = maximum(0.0f, window.fixedSize.y - titleBarHeight);
                    } else if (window.maxHeight > 0.0f && body->size.y > window.maxHeight) {
                        body->size.y = window.maxHeight;
                    }
                    if (!body->scroll) {
                        refreshChildrenHeights(*body);
                    }
                }

                if (window.collapsed) {
                    root.size.y = titleBarHeight;
                } else if (window.fixedSize.y >= 0.0f) {
                    root.size.y = maximum(window.fixedSize.y, Style.windowMinimumSize.y);
                } else {
                    root.size.y = maximum(Style.windowMinimumSize.y,
                                          titleBarHeight + (body != nullptr ? body->size.y : 0.0f));
                }

                window.rect.width = root.size.x;
                window.rect.height = root.size.y;
                window.rect.x =
                    clampFloat(window.rect.x, 32.0f - root.size.x, maximum(0.0f, DisplaySize.x - 32.0f));
                window.rect.y = clampFloat(window.rect.y, 0.0f, maximum(0.0f, DisplaySize.y - 32.0f));

                if (body != nullptr) {
                    const Vector2 extent = contentExtent(*body);
                    window.scrollContentHeight = extent.y + paddingHeight(*body);
                    window.scrollMaximum = maximum(
                        0.0f, window.scrollContentHeight - maximum(0.0f, body->size.y - paddingHeight(*body)));
                    if (window.collapsed) {
                        window.scrollMaximum = 0.0f;
                    }
                    body->scrollMax = window.scrollMaximum;
                    body->contentSize = extent;
                }
                root.rect = Rect(window.rect.position(), root.size);
            }
        }

        /// 弹窗锚点：按挂载点把 \p size 摆到 \p trigger 旁边。
        auto popupAnchorPosition(const PopupOptions &options, const Rect &trigger, Vector2 size) const noexcept
            -> Vector2 {
            const Vector2 offset = options.offset;
            switch (options.anchor) {
            case Anchor::BottomRight:
                return Vector2(trigger.maxX() - size.x - offset.x, trigger.maxY() + offset.y);
            case Anchor::TopLeft:
                return Vector2(trigger.x + offset.x, trigger.y - size.y - offset.y);
            case Anchor::TopRight:
                return Vector2(trigger.maxX() - size.x - offset.x, trigger.y - size.y - offset.y);
            case Anchor::RightCenter:
                return Vector2(trigger.maxX() + offset.x, trigger.center().y - size.y * 0.5f + offset.y);
            case Anchor::LeftCenter:
                return Vector2(trigger.x - size.x - offset.x, trigger.center().y - size.y * 0.5f + offset.y);
            case Anchor::Cursor:
                return Input.currentMousePosition() + offset;
            case Anchor::WindowCenter: {
                const WindowDescription *window = findWindow(CurrentWindowId);
                const Rect area = window != nullptr ? window->rect : Rect(Vector2(), DisplaySize);
                return area.center() - size * 0.5f + offset;
            }
            case Anchor::ScreenCenter:
                return DisplaySize * 0.5f - size * 0.5f + offset;
            case Anchor::BottomLeft:
            default:
                return Vector2(trigger.x + offset.x, trigger.maxY() + offset.y);
            }
        }

        void solvePopups() noexcept {
            for (PopupRecord &record : PopupRecords) {
                if (record.root == nullptr) {
                    continue;
                }
                Node &root = *record.root;
                Rect trigger = record.options.triggerRect;
                if (record.trigger != InvalidId) {
                    if (const Node *node = findNode(record.trigger)) {
                        trigger = node->rect;
                    }
                }

                solveSize(root, DisplaySize);
                if (record.options.matchTriggerWidth && trigger.width > root.size.x) {
                    root.config.width = Sizing::fixed(trigger.width);
                    solveSize(root, DisplaySize);
                }
                if (record.options.maxHeight > 0.0f && root.size.y > record.options.maxHeight) {
                    root.size.y = record.options.maxHeight;
                }

                Vector2 position = popupAnchorPosition(record.options, trigger, root.size);
                // 下方放不下就翻到上方。
                if (record.options.flip && position.y + root.size.y > DisplaySize.y &&
                    trigger.y - root.size.y - record.options.offset.y >= 0.0f) {
                    position.y = trigger.y - root.size.y - record.options.offset.y;
                }
                if (record.options.clamp) {
                    position.x = clampFloat(position.x, 0.0f, maximum(0.0f, DisplaySize.x - root.size.x));
                    position.y = clampFloat(position.y, 0.0f, maximum(0.0f, DisplaySize.y - root.size.y));
                }
                root.rect = Rect(position, root.size);

                if (root.scroll) {
                    const Vector2 extent = contentExtent(root);
                    root.scrollMax = maximum(
                        0.0f, extent.y + paddingHeight(root) -
                                  maximum(0.0f, root.size.y - paddingHeight(root)));
                    root.contentSize = extent;
                }

                if (state.popup.id == record.id) {
                    state.popup.bounds = root.rect;
                    state.popup.frame = FrameIndex;
                }
            }
        }

        auto scrollSlot(Node &node) noexcept -> ScrollStates::Slot & {
            return state.scroll.slot(node.scrollId, FrameIndex);
        }

        void collectWindowScrollNodes() noexcept {
            ScrollCandidates.clear();
            for (WindowDescription &window : Windows) {
                if (window.drawnFrame == FrameIndex && window.body != nullptr) {
                    collectScrollNodes(*window.body);
                }
            }
        }

        void collectPopupScrollNodes() noexcept {
            ScrollCandidates.clear();
            for (Node *root : PopupRoots) {
                collectScrollNodes(*root);
            }
        }

        /// 根据本帧分配好的子节点尺寸重算每个滚动容器的可滚动距离。
        void updateScrollRanges() noexcept {
            for (Node *node : ScrollCandidates) {
                if (node->config.axis != Axis::Column) {
                    continue;
                }
                const Vector2 extent = contentExtent(*node);
                node->contentSize = extent;
                const float inner = maximum(0.0f, node->size.y - paddingHeight(*node));
                node->scrollMax = maximum(0.0f, extent.y - inner);
            }
        }

        void updateScrollOffsets() noexcept {            // 1. 每帧重新算上限。
            for (Node *node : ScrollCandidates) {
                ScrollStates::Slot &slot = scrollSlot(*node);
                slot.maximum = node->scrollMax;
            }

            // 2. 滚轮归属：光标下最内层、且确实能滚的那个。
            Node *target = nullptr;
            for (Node *node : ScrollCandidates) {
                ScrollStates::Slot &slot = scrollSlot(*node);
                if (slot.viewportValid && slot.viewport.contains(Input.currentMousePosition()) && slot.maximum > 0.0f) {
                    target = node;
                }
            }
            if (target != nullptr) {
                ScrollStates::Slot &slot = scrollSlot(*target);
                const float wheel = Input.currentMouseWheel();
                if (wheel != 0.0f) {
                    slot.target = clampFloat(slot.target - wheel * Style.scrollWheelStep, 0.0f, slot.maximum);
                }
            }

            // 3. 钳制 + 平滑 + 写回节点。
            for (Node *node : ScrollCandidates) {
                ScrollStates::Slot &slot = scrollSlot(*node);
                slot.target = clampFloat(slot.target, 0.0f, slot.maximum);
                const float displayed = state.animations.advance(
                    hashCombine(node->scrollId, Id(0x5C8011u)), slot.target, Style.scrollSmoothing, FrameDelta,
                    FrameIndex);
                node->scrollOffset = clampFloat(displayed, 0.0f, slot.maximum);
                node->scrollMax = slot.maximum;
            }
        }

        void collectScrollNodes(Node &root) noexcept {
            if (root.scroll) {
                ScrollCandidates.push_back(&root);
            }
            for (Node *child = root.firstChild; child != nullptr; child = child->nextSibling) {
                collectScrollNodes(*child);
            }
        }

        //===------------------------------------------------------------------===//
        // 定位之后的交互
        //===------------------------------------------------------------------===//

        /// 布局结束后，为每个滚动容器补上"本帧视口"，供下一帧判断滚轮归属。
        void rememberScrollViewports() noexcept {
            for (WindowDescription &window : Windows) {
                if (window.drawnFrame != FrameIndex || window.body == nullptr) {
                    continue;
                }
                rememberScrollViewport(*window.body);
                window.scrollOffset = window.body->scrollOffset;
                window.scrollMaximum = window.body->scrollMax;
                window.scrollContentHeight = window.body->contentSize.y + paddingHeight(*window.body);
            }
            for (Node *root : PopupRoots) {
                rememberScrollViewport(*root);
            }
        }

        void bodyRemember(Node &node) noexcept {
            ScrollStates::Slot &slot = scrollSlot(node);
            slot.viewport = node.rect;
            slot.viewportValid = true;
        }

        void rememberScrollViewport(Node &node) noexcept {
            if (node.scroll) {
                bodyRemember(node);
            }
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                rememberScrollViewport(*child);
            }
        }

        auto computePointerRoot() noexcept -> Node * {
            const Vector2 mouse = Input.currentMousePosition();
            for (Node *root : PopupRoots) {
                if (state.popup.id != InvalidId && root->rect.contains(mouse)) {
                    return root;
                }
            }
            for (std::size_t index = WindowOrder.size(); index > 0; --index) {
                const WindowDescription *window = findWindow(WindowOrder[index - 1]);
                if (window != nullptr && window->drawnFrame == FrameIndex && window->rect.contains(mouse)) {
                    return window->root;
                }
            }
            return nullptr;
        }

        void resolveInteraction() noexcept {
            rememberScrollViewports();
            pointerRoot = computePointerRoot();

            InteractClip = Rect(Vector2(), DisplaySize);

            // 窗口按堆叠顺序，弹窗最后（在最上面）。
            for (std::size_t index = 0; index < WindowOrder.size(); ++index) {
                WindowDescription *window = findWindow(WindowOrder[index]);
                if (window == nullptr || window->drawnFrame != FrameIndex || window->root == nullptr) {
                    continue;
                }
                CurrentRoot = window->root;
                CurrentWindowId = window->id;
                WindowDepth = 1;
                interactNode(*window->root);
                WindowDepth = 0;
            }

            for (Node *root : PopupRoots) {
                CurrentRoot = root;
                interactPopupDismissal(*root);
                interactNode(*root);
            }

            pointerRoot = nullptr;
            CurrentRoot = nullptr;
            CurrentWindowId = InvalidId;
        }

        void interactNode(Node &node) noexcept {
            if (!node.rect.overlaps(InteractClip)) {
                return;
            }
            const bool clipped = node.config.clip;
            const Rect savedClip = InteractClip;
            if (clipped) {
                InteractClip = InteractClip.intersected(node.rect);
            }
            if (node.scroll && node.scrollbar && node.scrollMax > 0.0f) {
                interactScrollbar(node);
            }
            if (node.interact != nullptr) {
                node.interact(*this, node);
            }
            // 浮动子节点在上面：命中测试也先给它，避免被下面的兄弟抢走。
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (!child->config.floating) {
                    continue;
                }
                interactNode(*child);
            }
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                interactNode(*child);
            }
            if (clipped) {
                InteractClip = savedClip;
            }
        }

        /// 滚动容器的可视区域（去掉 padding），滚动条和滚轮判定都以它为准。
        static auto scrollViewport(const Node &node) noexcept -> Rect {
            return Rect(node.rect.x, node.rect.y + node.config.padding.top, node.rect.width,
                        maximum(1.0f, node.rect.height - paddingHeight(node)));
        }

        void interactScrollbar(Node &node) noexcept {
            const Vector2 mouse = Input.currentMousePosition();
            const Rect viewport = scrollViewport(node);
            const float contentHeight = viewport.height + node.scrollMax;
            const ScrollbarParts parts = scrollbarParts(viewport, node.scrollOffset, node.scrollMax, contentHeight);
            const Id barId = hashCombine(node.scrollId, Id(0x5C8022u));
            const bool inside = InteractClip.contains(mouse);
            const bool thumbHovered = inside && parts.thumb.contains(mouse) && isMouseHoveringRect(parts.thumb, barId);
            const bool trackHovered = inside && parts.track.contains(mouse) && isMouseHoveringRect(parts.track, barId);
            ScrollStates::Slot &slot = scrollSlot(node);
            scrollbarBehavior(barId, parts, slot, thumbHovered, trackHovered);
        }

        void interactPopupDismissal(Node &root) noexcept {
            (void)root;
            if (state.popup.id == InvalidId) {
                return;
            }
            const Vector2 mouse = Input.currentMousePosition();
            if (state.popup.dismissOnEscape && Input.isKeyPressed(Input::KeyCode::Escape)) {
                closePopup();
                return;
            }
            if (state.popup.dismissOnOutside && Input.isMouseClicked(Input::MouseButton::Left) &&
                !state.popup.bounds.contains(mouse)) {
                closePopup();
            }
        }

        void closePopup() noexcept {
            if (state.popup.open != nullptr) {
                *state.popup.open = false;
            }
            state.openPopup = InvalidId;
            state.popup.id = InvalidId;
            state.popup.bounds = Rect();
            state.popup.open = nullptr;
        }

        void RefreshPopupState(const PopupOptions &options) noexcept {
            state.popup.id = options.id;
            state.popup.open = options.open;
            state.popup.modal = options.modal;
            state.popup.dismissOnOutside = options.dismissOnOutside;
            state.popup.dismissOnEscape = options.dismissOnEscape;
            state.popup.frame = FrameIndex;
        }

        //===------------------------------------------------------------------===//
        // 绘制
        //===------------------------------------------------------------------===//

        void paintNode(Node &node) noexcept {
            if (!node.rect.overlaps(drawList().currentClipRect())) {
                return;
            }
            const bool clipped = node.config.clip;
            if (clipped) {
                drawList().pushClipRect(node.rect);
            }
            if (node.paint != nullptr) {
                node.paint(*this, node);
            }
            // 浮动子节点画在普通子节点之上（Clay 里它们排在普通内容之后）。
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                paintNode(*child);
            }
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (!child->config.floating) {
                    continue;
                }
                paintNode(*child);
            }
            if (node.scroll && node.scrollbar && node.scrollMax > 0.0f && Style.scrollbarSize > 0.0f) {
                paintScrollbar(node);
            }
            if (clipped) {
                drawList().popClipRect();
            }
        }

        void paintScrollbar(Node &node) noexcept {
            const Rect viewport = scrollViewport(node);
            const float contentHeight = viewport.height + node.scrollMax;
            const ScrollbarParts parts = scrollbarParts(viewport, node.scrollOffset, node.scrollMax, contentHeight);
            const Id barId = hashCombine(node.scrollId, Id(0x5C8022u));
            const bool hovered = parts.thumb.contains(Input.currentMousePosition());
            drawScrollbar(drawList(), parts, hovered, state.interaction.active == barId);
        }

        //===------------------------------------------------------------------===//
        // 窗口 / 弹窗的绘制与交互
        //===------------------------------------------------------------------===//

        static void paintWindow(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<WindowPaintData *>(node.data);
            if (data == nullptr) {
                return;
            }
            WindowDescription *window = ctx.findWindow(data->windowId);
            if (window == nullptr || !window->drawBackground) {
                return;
            }
            DrawList &list = ctx.drawList();
            list.addRectFilled(node.rect.position(), node.rect.maxPoint(),
                               ctx.Style.pixel(PixelIndex::WindowBackground), ctx.Style.windowRounding);
            if (ctx.Style.windowBorderSize > 0.0f) {
                list.addRect(node.rect.position(), node.rect.maxPoint(), ctx.Style.pixel(PixelIndex::WindowBorder),
                             ctx.Style.windowRounding, DrawCorner::All, ctx.Style.windowBorderSize);
            }
        }

        static void paintTitleBar(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<WindowPaintData *>(node.data);
            if (data == nullptr) {
                return;
            }
            WindowDescription *window = ctx.findWindow(data->windowId);
            if (window == nullptr || !window->drawBackground || !window->hasTitleBar) {
                return;
            }
            const bool active = ctx.hoveredWindowId == window->id;
            Pixel titleColor = ctx.Style.pixel(PixelIndex::TitleBackground);
            if (window->collapsed) {
                titleColor = ctx.Style.pixel(PixelIndex::TitleBackgroundCollapsed);
            } else if (active) {
                titleColor = ctx.Style.pixel(PixelIndex::TitleBackgroundActive);
            }
            DrawList &list = ctx.drawList();
            list.addRectFilled(node.rect.position(), node.rect.maxPoint(), titleColor, ctx.Style.windowRounding,
                               DrawCorner::Top);

            const WindowGeometry geometry = ctx.windowGeometry(*window);
            ctx.renderArrow(geometry.collapseTriangle.center(),
                            window->collapsed ? ArrowDirection::Right : ArrowDirection::Down,
                            ctx.Style.pixel(PixelIndex::Text), geometry.collapseTriangle.width * 0.4f);

            const u8StringView title = labelText(window->title);
            const Vector2 titleSize = ctx.calculateTextSize(title);
            const float available = node.rect.width - geometry.collapseTriangle.width -
                                    ctx.Style.framePadding.x * 2.0f - ctx.Style.itemInnerSpacing.x;
            const float titleX = node.rect.x + ctx.Style.framePadding.x + geometry.collapseTriangle.width +
                                 ctx.Style.itemInnerSpacing.x +
                                 maximum(0.0f, (available - titleSize.x) * ctx.Style.windowTitleAlignX);
            const float titleY = node.rect.y + ctx.Style.framePadding.y;
            ctx.renderText(Vector2(titleX, titleY), title, ctx.Style.pixel(PixelIndex::Text), ctx.font(), 0.0f);
        }

        static void interactWindow(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<WindowPaintData *>(node.data);
            if (data == nullptr) {
                return;
            }
            WindowDescription *window = ctx.findWindow(data->windowId);
            if (window == nullptr) {
                return;
            }
            // 置顶在 beginFrame() 里按上一帧矩形处理：那里改 WindowOrder 不会和本帧的
            // 遍历顺序打架。
            (void)window;
        }

        static void interactTitleBar(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<WindowPaintData *>(node.data);
            if (data == nullptr) {
                return;
            }
            WindowDescription *window = ctx.findWindow(data->windowId);
            if (window == nullptr) {
                return;
            }
            const WindowGeometry geometry = ctx.windowGeometry(*window);
            if (geometry.hasCollapseHandle) {
                const InteractionResult collapse =
                    ctx.clickBehavior(geometry.collapseTriangle, geometry.collapseId, true);
                if (collapse.clicked) {
                    window->collapsed = !window->collapsed;
                    return;
                }
            }
            if (!window->movable) {
                return;
            }
            const Id moveId = hashCombine(window->id, Id(0x9E3779B9u));
            const InteractionResult titleInteraction = ctx.clickBehavior(node.rect, moveId, true);
            const Vector2 mouse = ctx.Input.currentMousePosition();

            if (ctx.state.interaction.active != moveId) {
                window->dragging = false;
            }
            // 抓取点必须在**按下的那一帧**记录：clickBehavior 的 clicked 是松手帧才为真，
            // 拿它当起点会让窗口先跳到指针上（按下时偏移还是 0）。
            if (titleInteraction.hovered && ctx.Input.isMouseClicked(Input::MouseButton::Left)) {
                window->dragOffset = mouse - window->rect.position();
                window->dragging = true;
            }
            if (window->dragging && ctx.state.interaction.active == moveId) {
                if (ctx.Input.isMouseDown(Input::MouseButton::Left)) {
                    window->rect.x = clampFloat(mouse.x - window->dragOffset.x, 32.0f - window->rect.width,
                                                maximum(0.0f, ctx.DisplaySize.x - 32.0f));
                    window->rect.y = clampFloat(mouse.y - window->dragOffset.y, 0.0f,
                                                maximum(0.0f, ctx.DisplaySize.y - 32.0f));
                } else {
                    window->dragging = false;
                }
            }
        }

        static void paintPopup(Context &ctx, Node &node) noexcept {
            DrawList &list = ctx.drawList();
            list.addRectFilled(node.rect.position(), node.rect.maxPoint(),
                               ctx.Style.pixel(PixelIndex::PopupBackground), ctx.Style.frameRounding);
            if (ctx.Style.frameBorderSize > 0.0f) {
                list.addRect(node.rect.position(), node.rect.maxPoint(), ctx.Style.pixel(PixelIndex::Border),
                             ctx.Style.frameRounding, DrawCorner::All, ctx.Style.frameBorderSize);
            }
        }

        static void interactPopup(Context &ctx, Node &node) noexcept {
            (void)ctx;
            (void)node;
        }

        //===------------------------------------------------------------------===//
        // 数据
        //===------------------------------------------------------------------===//

      public:
        ArrayList<WindowDescription> Windows;
        ArrayList<Id> WindowOrder;

      private:
        ArrayList<Node *> Roots;
        ArrayList<Node *> PopupRoots;
        ArrayList<Node *> IdNodes;
        ArrayList<PopupRecord> PopupRecords;
        ArrayList<Node *> ScrollCandidates;

        DrawList BackgroundList;
        DrawList ForegroundList;
        DrawList OverlayList;
        DrawList *CurrentList = nullptr;

        textureCommandList textureList;
        FontAtlas Atlas;
        FrameArena Arena;

        Style Style;
        PersistentState state;
        Input Input;
        DrawData drawData;

        Vector2 DisplaySize{1280.0f, 720.0f};
        std::uint32_t FrameIndex = 0;
        float FrameDelta = 0.0f;

        Node *OpenContainer = nullptr;
        Node *CurrentRoot = nullptr;
        Node *pointerRoot = nullptr;
        Rect InteractClip;
        Id CurrentWindowId = InvalidId;
        Id hoveredWindowId = InvalidId;
        std::size_t WindowDepth = 0;

        bool frameOpen = false;
        bool keyboardCapture = false;

        InplaceVector<FontAtlasTexture, 8> fontTextures;

        TextData *MeasuringText = nullptr;


        friend class Ui;
    };

} // namespace ReZeroGui
