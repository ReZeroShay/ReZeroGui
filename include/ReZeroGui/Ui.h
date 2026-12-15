#pragma once
#include <concepts>
#include <initializer_list>
#include <new>
#include <utility>
#include <ReZeroGui/Context.h>
#include <ReZeroGui/Format.h>
#include <ReZeroGui/State.h>
#include <ReZeroGui/Style.h>

// 控件 API（flex 版）
//
//   * 尺寸统一用 Sizing：Fit / Grow / Fixed / Percent；
//   * 控件只画自己：slider / input / combo / keybind 不再自带标签，标签/说明由调用方
//     用 row / column + ui.text() 组合；需要身份时写 .id()，显示文字不参与身份；
//   * 交互在帧末求解之后发生，主路径是 onClick / onChange / onCommit 回调；
//   * 容器（row / column）决定子控件的位置，控件自己不再计算 x/y。

namespace ReZeroGui {

    struct WidgetOptions {
        Sizing width = Sizing::fit();
        Sizing height = Sizing::fit();
        float maxWidth = 0.0f;
        bool disabled = false;
    };

    struct LayoutOptions {
        Sizing width = Sizing::fit();
        Sizing height = Sizing::fit();
        float maxWidth = 0.0f;
        Padding padding{};
        /// < 0 表示用 style.itemSpacing 对应轴。
        float gap = -1.0f;
        Align alignX = Align::Start;
        Align alignY = Align::Start;
        bool clip = false;
        /// 最小尺寸 / 宽高比（Clay 的 CLAY_SIZING_FIT(.min = ...) 与 aspectRatio）。
        float minWidth = 0.0f;
        float minHeight = 0.0f;
        float aspectRatio = 0.0f;
        /// 浮动：脱离父容器的流式排版，按 attach 规则贴到父节点 / attachTo 节点上。
        bool floating = false;
        Id attachTo = InvalidId;
        AttachPoint attachElement = AttachPoint::LeftTop;
        AttachPoint attachTarget = AttachPoint::LeftTop;
        Vector2 offset{0.0f, 0.0f};
        std::int32_t zIndex = 0;
        /// 节点身份：浮动元素用 attachTo 找到目标、滚动条按 id 查询矩形都靠它。
        Id id = InvalidId;
    };


    struct FrameOptions {
        bool background = false;
        Pixel color{0.0f, 0.0f, 0.0f, 0.0f};
        Pixel border{0.0f, 0.0f, 0.0f, 0.0f};
        float borderSize = 0.0f;
        float rounding = 0.0f;
        /// 按钮专用的悬停 / 按下底色；alpha 为 0 表示沿用 color（不换色）。
        /// background 留 false 时也能靠这两档画出"平时透明、悬停才亮"的行。
        Pixel hoveredColor{0.0f, 0.0f, 0.0f, 0.0f};
        Pixel activeColor{0.0f, 0.0f, 0.0f, 0.0f};
    };

    struct ScrollOptions {
        Sizing width = Sizing::grow();
        Sizing height = Sizing::fixed(160.0f);
        bool scrollbar = true;
    };

    enum class SliderGrabShape : std::uint8_t { Circle, Rectangle };
    enum class ValuePlacement : std::uint8_t { InsideTrack, Hidden };


    class ButtonBuilder;
    class MarkBuilder;
    template <typename T> class SliderBuilder;
    class TextInputBuilder;
    class ProgressBarBuilder;
    class ComboBuilder;
    class KeyBindBuilder;
    class TextBuilder;
    class ImageBuilder;
    class Box;
    class Popup;
    class ScrollArea;
    class WindowScope;

    namespace detail {

        template <typename T, typename... Args> auto arenaNew(FrameArena &arena, Args &&...args) noexcept -> T * {
            void *memory = arena.allocate(sizeof(T), alignof(T));
            if (memory == nullptr) {
                return nullptr;
            }
            return std::construct_at(static_cast<T *>(memory), std::forward<Args>(args)...);
        }

        inline void paintFrame(Context &ctx, const Rect &rect, Pixel fill, Pixel border, float rounding,
                               bool hasBorder) noexcept {
            DrawList &list = ctx.drawList();
            list.addRectFilled(rect.position(), rect.maxPoint(), fill, rounding);
            if (hasBorder && ctx.style().frameBorderSize > 0.0f) {
                list.addRect(rect.position(), rect.maxPoint(), border, rounding, DrawCorner::All,
                             ctx.style().frameBorderSize);
            }
        }

        inline auto textColor(const Context &ctx, bool disabled) noexcept -> Pixel {
            return ctx.style().pixel(disabled ? PixelIndex::TextDisabled : PixelIndex::Text);
        }

        /// 自定义标题栏的拖动行为：按住并拖动这个容器会移动它所在的窗口（见 Box::windowDrag）。
        inline void interactWindowDrag(Context &ctx, Node &node) noexcept;

        inline auto buttonColor(const Context &ctx, InteractionSnapshot state, bool disabled) noexcept -> Pixel {
            if (disabled) {
                return ctx.style().pixel(PixelIndex::Button) * 0.55f;
            }
            if (state.held) {
                return ctx.style().pixel(PixelIndex::ButtonActive);
            }
            if (state.hovered) {
                return ctx.style().pixel(PixelIndex::ButtonHovered);
            }
            return ctx.style().pixel(PixelIndex::Button);
        }

        inline auto frameColor(const Context &ctx, InteractionSnapshot state, bool disabled, bool active) noexcept
            -> Pixel {
            if (disabled) {
                return ctx.style().pixel(PixelIndex::FrameBackground) * 0.55f;
            }
            if (active) {
                return ctx.style().pixel(PixelIndex::FrameBackgroundActive);
            }
            if (state.hovered) {
                return ctx.style().pixel(PixelIndex::FrameBackgroundHovered);
            }
            return ctx.style().pixel(PixelIndex::FrameBackground);
        }

        //===--------------------------------------------------------------===//
        // builder 公共部分
        //===--------------------------------------------------------------===//

        /// 所有控件 builder 的公共部分：构造函数里只记配置，语句结束（析构）时 build() 一次。
        struct BuilderBase {
            explicit BuilderBase(Ui &ui) noexcept : ui(ui) {}
            BuilderBase(const BuilderBase &) = delete;
            BuilderBase &operator=(const BuilderBase &) = delete;

            /// 显式身份：不写时由 Context 按节点在树中的位置自动生成。
            auto &&id(this auto &&self, u8StringView identity) noexcept {
                self.ExplicitId = self.ui.ctx().id(identity);
                return std::forward<decltype(self)>(self);
            }
            auto &&id(this auto &&self, Id identity) noexcept {
                self.ExplicitId = identity;
                return std::forward<decltype(self)>(self);
            }

            /// build() 的第一行：已经构建过就返回 false。
            auto beginBuild() noexcept -> bool {
                if (Built) {
                    return false;
                }
                Built = true;
                return true;
            }

            Ui &ui;
            Id ExplicitId = InvalidId;
            bool Built = false;
        };

        /// 带尺寸选项的 builder：width / height / maxWidth / disabled 都写进 Options。
        struct WidgetBase : BuilderBase {
            using BuilderBase::id;
            explicit WidgetBase(Ui &ui) noexcept : BuilderBase(ui) {}

            auto &&width(this auto &&self, Sizing value) noexcept {
                self.Options.width = value;
                return std::forward<decltype(self)>(self);
            }
            auto &&height(this auto &&self, Sizing value) noexcept {
                self.Options.height = value;
                return std::forward<decltype(self)>(self);
            }
            auto &&maxWidth(this auto &&self, float value) noexcept {
                self.Options.maxWidth = value;
                return std::forward<decltype(self)>(self);
            }
            auto &&disabled(this auto &&self, bool value = true) noexcept {
                self.Options.disabled = value;
                return std::forward<decltype(self)>(self);
            }

            WidgetOptions Options;
        };

        /// 一行控件内容的默认高度：字号 + 上下内边距。
        inline auto controlHeight(const Style &style) noexcept -> float {
            return style.fontSize + style.framePadding.y * 2.0f;
        }

        /// 默认为 Grow 的控件（slider / input / combo / progressBar）自报的最小内在宽度。
        /// 父容器是 Fit 时靠它撑开；没有这个值，独立控件会把自适应窗口压成 0 宽。
        inline auto controlDefaultWidth(const Style &style) noexcept -> float { return style.fontSize * 8.0f; }

        /// 单行文本编辑行为，保持原实现。
        inline auto textInputBehavior(Context &ctx, const Rect &rect, Id id, Span<char8_t> buffer) noexcept -> bool;
        inline auto cursorOffsetFromX(Context &ctx, Span<char8_t> buffer, float textX, float mouseX) noexcept
            -> std::size_t;
        inline auto dragBehavior(Context &ctx, const Rect &rect, Id id, float value, float minimum, float maximum,
                                 float grabWidth, bool enabled = true) noexcept -> DragResult;

        inline auto animate(Context &ctx, Id id, float target, float tau) noexcept -> float {
            return ctx.persistentState().animations.advance(id, target, tau, ctx.deltaTime(), ctx.frame());
        }

        /// 整块可点区的状态（挂在容器的 FramePaintData 上）。
        struct ToggleAreaData {
            Id id = InvalidId;
            bool *checked = nullptr;
            int *selected = nullptr;
            int option = 0;
            bool disabled = false;
            Pixel hover{0.0f, 0.0f, 0.0f, 0.0f};
            float rounding = 4.0f;
            Function<void(Ui &)> onChange;
            InteractionSnapshot state;
        };
        struct FramePaintData {
            bool background = false;
            Pixel color{0.0f, 0.0f, 0.0f, 0.0f};
            Pixel border{0.0f, 0.0f, 0.0f, 0.0f};
            float borderSize = 0.0f;
            float rounding = 0.0f;
            /// 非空表示这块容器同时是一个整块可点的开关（Box::toggle）。
            ToggleAreaData *toggle = nullptr;
        };

        inline void paintFrameData(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<FramePaintData *>(node.data);
            if (data == nullptr) {
                return;
            }
            DrawList &list = ctx.drawList();
            if (data->background) {
                list.addRectFilled(node.rect.position(), node.rect.maxPoint(), data->color, data->rounding);
            }
            // 整块可点区：悬停时叠一层淡底色，提示"这一整行都能点"。
            if (data->toggle != nullptr && data->toggle->state.hovered && data->toggle->hover.a > 0.0f) {
                list.addRectFilled(node.rect.position(), node.rect.maxPoint(), data->toggle->hover,
                                   data->toggle->rounding);
            }
            if (data->borderSize > 0.0f) {
                list.addRect(node.rect.position(), node.rect.maxPoint(), data->border, data->rounding, DrawCorner::All,
                             data->borderSize);
            }
        }

        //===--------------------------------------------------------------===//
        // 按钮
        //===--------------------------------------------------------------===//

        struct ButtonData {
            Id id = InvalidId;
            Function<void(Ui &)> onClick;
            /// 悬停期间每帧在帧末调用（用来驱动悬停展开菜单等外部状态）。
            Function<void(Ui &)> onHover;
            bool disabled = false;
            /// 调用方用 .frame() 指定了外观：不再画主题按钮色。
            bool customFrame = false;
            FrameOptions frame;
            InteractionSnapshot state;
        };

        inline void paintButton(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ButtonData *>(node.data);
            if (data == nullptr) {
                return;
            }
            if (!data->customFrame) {
                paintFrame(ctx, node.rect, buttonColor(ctx, data->state, data->disabled),
                           ctx.style().pixel(PixelIndex::Border), ctx.style().frameRounding,
                           ctx.style().frameBorderSize > 0.0f);
                return;
            }

            // 自定义外观：只画 .frame() 里写的东西，悬停 / 按下各自覆盖底色。
            // background 为 false 时依然可以在悬停时出底色，用于 Clay 那种列表行。
            const FrameOptions &frame = data->frame;
            Pixel fill = frame.background ? frame.color : Pixel(0.0f, 0.0f, 0.0f, 0.0f);
            if (data->state.hovered && frame.hoveredColor.a > 0.0f) {
                fill = frame.hoveredColor;
            }
            if (data->state.held && frame.activeColor.a > 0.0f) {
                fill = frame.activeColor;
            }

            DrawList &list = ctx.drawList();
            if (fill.a > 0.0f) {
                list.addRectFilled(node.rect.position(), node.rect.maxPoint(), fill, frame.rounding);
            }
            if (frame.borderSize > 0.0f) {
                list.addRect(node.rect.position(), node.rect.maxPoint(), frame.border, frame.rounding, DrawCorner::All,
                             frame.borderSize);
            }
        }

        inline void interactButton(Context &ctx, Node &node) noexcept;

        //===--------------------------------------------------------------===//
        // 开关：容器行为 + 指示器
        //===--------------------------------------------------------------===//
        //
        // flex 里"复选框 + 文字"不是控件的事：
        //   * `Box::toggle()` 把整块区域变成可点区（命中 + 悬停 + 状态绑定）；
        //   * `ui.checkboxMark() / radioMark() / switchMark()` 只是被动视图，负责画。
        // 想放图标、数值、快捷键，照常往容器里加子节点，位置由 row / column 决定。

        enum class MarkKind : std::uint8_t { Checkbox, Radio, Switch };

        /// 指示器：只读状态、只画，不参与命中。
        struct MarkData {
            MarkKind kind = MarkKind::Checkbox;
            bool *checked = nullptr;
            int *selected = nullptr;
            int option = 0;
            bool disabled = false;
            Pixel accent{0.0f, 0.0f, 0.0f, 0.0f};
            Pixel background{0.0f, 0.0f, 0.0f, 0.0f};
            Id animationId = InvalidId;
        };

        inline void paintToggleMark(Context &ctx, Node &node) noexcept;
        inline void interactToggleArea(Context &ctx, Node &node) noexcept;

        //===--------------------------------------------------------------===//
        // 滑块
        //===--------------------------------------------------------------===//

        struct SliderData {
            Id id = InvalidId;
            void *value = nullptr;
            bool isInteger = false;
            float minimum = 0.0f;
            float maximum = 1.0f;
            bool disabled = false;
            bool thin = false;
            SliderGrabShape shape = SliderGrabShape::Rectangle;
            ValuePlacement placement = ValuePlacement::InsideTrack;
            Function<void(Ui &)> onChange;
            InteractionSnapshot state;
        };

        inline auto sliderValue(const SliderData &data) noexcept -> float {
            if (data.value == nullptr) {
                return data.minimum;
            }
            return data.isInteger ? static_cast<float>(*static_cast<int *>(data.value))
                                  : *static_cast<float *>(data.value);
        }

        inline void storeSliderValue(SliderData &data, float value) noexcept {
            if (data.value == nullptr) {
                return;
            }
            if (data.isInteger) {
                *static_cast<int *>(data.value) = static_cast<int>(value + (value >= 0.0f ? 0.5f : -0.5f));
            } else {
                *static_cast<float *>(data.value) = value;
            }
        }

        inline void paintSliderTrack(Context &ctx, Node &node) noexcept;
        inline void interactSliderTrack(Context &ctx, Node &node) noexcept;

        //===--------------------------------------------------------------===//
        // 文本输入
        //===--------------------------------------------------------------===//

        struct InputData {
            Id id = InvalidId;
            Span<char8_t> buffer;
            u8StringView hint;
            bool disabled = false;
            Function<void(Ui &)> onCommit;
        };

        inline void paintInput(Context &ctx, Node &node) noexcept;
        inline void interactInput(Context &ctx, Node &node) noexcept;

        //===--------------------------------------------------------------===//
        // 进度条
        //===--------------------------------------------------------------===//

        struct ProgressData {
            float fraction = 0.0f;
            u8StringView overlay;
        };

        inline void paintProgress(Context &ctx, Node &node) noexcept;

        //===--------------------------------------------------------------===//
        // 下拉列表
        //===--------------------------------------------------------------===//

        struct ComboRowData {
            Id id = InvalidId;
            Span<const u8StringView> items;
            int index = 0;
            int *selected = nullptr;
            InteractionSnapshot state;
        };

        struct ComboData {
            Id id = InvalidId;
            Id popupId = InvalidId;
            Span<const u8StringView> items;
            int *selected = nullptr;
            bool disabled = false;
            InteractionSnapshot state;
        };

        inline void paintComboTrigger(Context &ctx, Node &node) noexcept;
        inline void interactComboTrigger(Context &ctx, Node &node) noexcept;
        inline void paintComboRow(Context &ctx, Node &node) noexcept;
        inline void interactComboRow(Context &ctx, Node &node) noexcept;

        //===--------------------------------------------------------------===//
        // 按键绑定
        //===--------------------------------------------------------------===//

        struct KeyBindData {
            Id id = InvalidId;
            Id popupId = InvalidId;
            Input::KeyCode *key = nullptr;
            bool disabled = false;
            Function<void(Ui &)> onPress;
            InteractionSnapshot state;
        };

        inline void paintKeyBindTrigger(Context &ctx, Node &node) noexcept;
        inline void interactKeyBindTrigger(Context &ctx, Node &node) noexcept;

        //===--------------------------------------------------------------===//
        // 分隔线
        //===--------------------------------------------------------------===//

        inline void paintSeparator(Context &ctx, Node &node) noexcept {
            const float thickness = maximum(1.0f, ctx.style().frameBorderSize);
            const float y = node.rect.center().y;
            ctx.drawList().addRectFilled(Vector2(node.rect.x, y - thickness * 0.5f),
                                         Vector2(node.rect.maxX(), y + thickness * 0.5f),
                                         ctx.style().pixel(PixelIndex::Separator), 0.0f);
        }

        //===--------------------------------------------------------------===//
        // 滚动条 / 弹窗
        //===--------------------------------------------------------------===//

    } // namespace detail

    class Ui {
      public:
        explicit Ui(Context &ctx) noexcept : Ctx(ctx) {}
        Ui(const Ui &) noexcept = delete;
        Ui &operator=(const Ui &) noexcept = delete;

        auto ctx() noexcept -> Context & { return Ctx; }

        template <class... Args> auto text(u8StringView format, const Args &...args) noexcept -> TextBuilder;
        auto image(TextureId texture) noexcept -> ImageBuilder;
        auto button(u8StringView label) noexcept -> ButtonBuilder;
        /// 指示器（被动视图）：只画标记，不参与命中；整块可点用 Box::toggle()。
        auto checkboxMark(bool *value) noexcept -> MarkBuilder;
        auto radioMark(int *selected, int optionValue) noexcept -> MarkBuilder;
        auto switchMark(bool *value) noexcept -> MarkBuilder;
        template <typename T> auto slider(T *value = nullptr) noexcept -> SliderBuilder<T>;
        auto inputText() noexcept -> TextInputBuilder;
        auto progressBar() noexcept -> ProgressBarBuilder;
        /// 分隔线没有可配置项，直接建节点，不需要 builder。
        void separator() noexcept;
        void separatorText(u8StringView text) noexcept;
        auto combo() noexcept -> ComboBuilder;
        auto keybind() noexcept -> KeyBindBuilder;

        auto row(const LayoutOptions &layout = {}, const FrameOptions &frame = {}) noexcept -> Box;
        auto column(const LayoutOptions &layout = {}, const FrameOptions &frame = {}) noexcept -> Box;

        auto scrollArea(Id id, const ScrollOptions &options = {}) noexcept -> ScrollArea;

        auto defaultGap(Axis axis) const noexcept -> float {
            return axis == Axis::Row ? Ctx.style().itemSpacing.x : Ctx.style().itemSpacing.y;
        }

      private:
        Context &Ctx;
    };

    /// 整块区域可点的开关：命中区就是容器的矩形，内容怎么排由 flex 决定。
    struct ToggleAreaOptions {
        /// 悬停时叠在容器上的一层颜色；alpha 0 表示不画。
        Pixel hover{1.0f, 1.0f, 1.0f, 0.05f};
        float rounding = 4.0f;
        bool disabled = false;
        /// 点击切换后回调（帧末执行）。
        Function<void(Ui &)> onChange{};
    };

    /// 容器作用域：构造时创建节点并压栈，析构时关闭。
    class Box {
      public:
        Box(Ui &ui, Axis axis, const LayoutOptions &layout = {}, const FrameOptions &frame = {}) noexcept;
        ~Box() noexcept { close(); }
        Box(const Box &) = delete;
        Box &operator=(const Box &) = delete;
        /// 允许 uto box = ui.row(...).toggle(...);：链式调用返回的是右值引用。
        Box(Box &&other) noexcept : ui(other.ui), node(other.node), closed(other.closed) { other.closed = true; }
        Box &operator=(Box &&) = delete;

        auto &&width(this auto &&self, Sizing value) noexcept {
            self.node->config.width = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&height(this auto &&self, Sizing value) noexcept {
            self.node->config.height = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&maxWidth(this auto &&self, float value) noexcept {
            self.node->config.maxWidth = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&gap(this auto &&self, float value) noexcept {
            self.node->config.gap = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&padding(this auto &&self, Padding value) noexcept {
            self.node->config.padding = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&align(this auto &&self, Align x, Align y) noexcept {
            self.node->config.alignX = x;
            self.node->config.alignY = y;
            return std::forward<decltype(self)>(self);
        }
        auto &&alignX(this auto &&self, Align value) noexcept {
            self.node->config.alignX = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&alignY(this auto &&self, Align value) noexcept {
            self.node->config.alignY = value;
            return std::forward<decltype(self)>(self);
        }
        /// 让这个容器承担当前窗口的拖动（自定义标题栏）：
        /// 通常配合 WindowScope::titleBar(false) 使用，按住容器并移动鼠标会移动窗口。
        /// 容器内的点击类控件与拖动会争用同一次按下，自定义标题栏里尽量只放被动内容。
        auto &&windowDrag(this auto &&self) noexcept {
            if (self.node != nullptr) {
                self.node->interact = &detail::interactWindowDrag;
            }
            return std::forward<decltype(self)>(self);
        }
        /// 把这整块容器变成开关：点区域任意位置翻转 \p value（或把 \p selected 设成 \p option）。
        /// 命中区身份就是容器自己的身份（自动或 .id() 指定的），文本不参与。
        auto &&toggle(this auto &&self, bool *value, ToggleAreaOptions options = {}) noexcept {
            self.attachToggle(self.node != nullptr ? self.node->config.id : InvalidId, value, nullptr, 0,
                              std::move(options));
            return std::forward<decltype(self)>(self);
        }
        auto &&toggle(this auto &&self, int *value, int option, ToggleAreaOptions options = {}) noexcept {
            self.attachToggle(self.node != nullptr ? self.node->config.id : InvalidId, nullptr, value, option,
                              std::move(options));
            return std::forward<decltype(self)>(self);
        }
        /// 给容器显式身份；需要在 .toggle() 或后续子节点创建之前调用。
        auto &&id(this auto &&self, u8StringView identity) noexcept {
            self.setId(self.ui.ctx().id(identity));
            return std::forward<decltype(self)>(self);
        }
        auto &&id(this auto &&self, Id identity) noexcept {
            self.setId(identity);
            return std::forward<decltype(self)>(self);
        }

        void close() noexcept;
        auto rect() const noexcept -> Rect { return node != nullptr ? node->rect : Rect(); }
        auto id() const noexcept -> Id { return node != nullptr ? node->config.id : InvalidId; }

      private:
        void attachToggle(Id id, bool *checked, int *selected, int option, ToggleAreaOptions &&options) noexcept;
        void setId(Id identity) noexcept {
            if (node != nullptr) {
                ui.ctx().registerNodeId(*node, identity);
            }
        }
        Ui &ui;
        Node *node = nullptr;
        bool closed = false;
    };

    /// 滚动区域：构造时进入滚动容器，析构时关闭。
    /// 内部是一个撑满宽度的列容器，内容直接声明在花括号作用域里即可。
    class ScrollArea {
      public:
        ScrollArea(Ui &ui, Id id, const ScrollOptions &options = {}) noexcept;
        ~ScrollArea() noexcept { close(); }
        ScrollArea(const ScrollArea &) = delete;
        ScrollArea &operator=(const ScrollArea &) = delete;

        void close() noexcept;
        auto rect() const noexcept -> Rect { return outer != nullptr ? outer->rect : Rect(); }
        auto id() const noexcept -> Id { return scrollId; }
        auto offset() const noexcept -> float { return ui.ctx().scrollOffsetOf(scrollId); }

      private:
        Ui &ui;
        Id scrollId = InvalidId;
        Node *outer = nullptr;
        bool opened = false;
    };

    /// 弹窗：只有当前帧可见时才执行 show() 的回调，内容由闭包声明。
    class Popup {
      public:
        Popup(Ui &ui, const PopupOptions &options) noexcept : ui(ui), options(options) {}
        Popup(const Popup &) = delete;
        Popup &operator=(const Popup &) = delete;

        /// 可见时声明内容并返回 true；隐藏时什么都不做。
        template <class F>
            requires std::invocable<F &, Ui &>
        auto show(F &&body) noexcept -> bool {
            if (!ui.ctx().beginPopup(options)) {
                return false;
            }
            std::invoke(std::forward<F>(body), ui);
            ui.ctx().endPopup();
            return true;
        }
        auto rect() const noexcept -> Rect { return ui.ctx().popupRect(options.id); }
        auto id() const noexcept -> Id { return options.id; }

      private:
        Ui &ui;
        PopupOptions options;
    };

    //===----------------------------------------------------------------------===//
    // 文本
    //===----------------------------------------------------------------------===//

    class TextBuilder : public detail::BuilderBase {
      public:
        TextBuilder(Ui &ui, u8StringView text) noexcept
            : BuilderBase(ui), Text(text), Pixel_(ui.ctx().style().pixel(PixelIndex::Text)), Font(ui.ctx().font()) {}
        ~TextBuilder() noexcept { build(); }
        TextBuilder(const TextBuilder &) = delete;
        TextBuilder &operator=(const TextBuilder &) = delete;

        auto &&width(this auto &&self, Sizing value) noexcept {
            self.Options.width = value;
            return std::forward<decltype(self)>(self);
        }
        /// 行内对齐（需要节点宽度大于文字宽度才看得出来）。
        auto &&align(this auto &&self, Align value) noexcept {
            self.Options.align = value;
            return std::forward<decltype(self)>(self);
        }
        /// 行高覆盖；<= 0 用字体自带行高。
        auto &&lineHeight(this auto &&self, float value) noexcept {
            self.Options.lineHeight = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&letterSpacing(this auto &&self, float value) noexcept {
            self.Options.letterSpacing = value;
            return std::forward<decltype(self)>(self);
        }
        TextBuilder &color(Pixel value) noexcept {
            Pixel_ = value;
            return *this;
        }
        TextBuilder &font(FontId value) noexcept {
            Font = value;
            return *this;
        }
        TextBuilder &alpha(float value) noexcept {
            Pixel_ = Pixel_.withAlpha(value);
            return *this;
        }
        auto rect() const noexcept -> Rect { return rect_; }

      private:
        void build() noexcept {
            if (!beginBuild()) {
                return;
            }
            Node &node = ui.ctx().textNode(Text, Pixel_, Font, Options);
            if (ExplicitId != InvalidId) {
                ui.ctx().registerNodeId(node, ExplicitId);
            }
            rect_ = node.rect;
        }

        u8StringView Text;
        Pixel Pixel_;
        FontId Font = InvalidFont;
        TextOptions Options{};
        Rect rect_;
    };

    template <class... Args> auto Ui::text(u8StringView format, const Args &...args) noexcept -> TextBuilder {
        if constexpr (sizeof...(Args) == 0) {
            return TextBuilder(*this, format);
        } else {
            const u8StringView formatted = ReZeroGui::detail::format(Ctx.arena(), format, args...);
            return TextBuilder(*this, formatted);
        }
    }

    //===----------------------------------------------------------------------===//
    // 图片
    //===----------------------------------------------------------------------===//

    class ImageBuilder : public detail::BuilderBase {
      public:
        ImageBuilder(Ui &ui, TextureId texture) noexcept : BuilderBase(ui), Texture(texture) {}
        ~ImageBuilder() noexcept { build(); }
        ImageBuilder(const ImageBuilder &) = delete;
        ImageBuilder &operator=(const ImageBuilder &) = delete;

        auto &&width(this auto &&self, Sizing value) noexcept {
            self.Options.width = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&height(this auto &&self, Sizing value) noexcept {
            self.Options.height = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&aspectRatio(this auto &&self, float value) noexcept {
            self.Options.aspectRatio = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&rounding(this auto &&self, float value) noexcept {
            self.Options.rounding = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&tint(this auto &&self, Pixel value) noexcept {
            self.Options.tint = value;
            return std::forward<decltype(self)>(self);
        }
        auto rect() const noexcept -> Rect { return rect_; }

      private:
        void build() noexcept {
            if (!beginBuild()) {
                return;
            }
            Node &node = ui.ctx().imageNode(Texture, Options);
            if (ExplicitId != InvalidId) {
                ui.ctx().registerNodeId(node, ExplicitId);
            }
            rect_ = node.rect;
        }

        TextureId Texture = InvalidTexture;
        ImageOptions Options{};
        Rect rect_;
    };

    //===----------------------------------------------------------------------===//
    // 按钮
    //===----------------------------------------------------------------------===//

    class ButtonBuilder : public detail::WidgetBase {
      public:
        ButtonBuilder(Ui &ui, u8StringView label) noexcept : WidgetBase(ui), Text(label) {}
        ~ButtonBuilder() noexcept { build(); }
        ButtonBuilder(const ButtonBuilder &) = delete;
        ButtonBuilder &operator=(const ButtonBuilder &) = delete;

        /// 覆盖主题按钮外观（Clay 那种灰底 / 透明行都靠它）。
        auto &&frame(this auto &&self, const FrameOptions &value) noexcept {
            self.HasFrame = true;
            self.Frame = value;
            return std::forward<decltype(self)>(self);
        }
        /// 覆盖 style.framePadding。
        auto &&padding(this auto &&self, Padding value) noexcept {
            self.HasPadding = true;
            self.Pad = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&textColor(this auto &&self, Pixel value) noexcept {
            self.HasTextColor = true;
            self.TextPixel = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&font(this auto &&self, FontId value) noexcept {
            self.HasFont = true;
            self.TextFont = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&letterSpacing(this auto &&self, float value) noexcept {
            self.TextLetterSpacing = value;
            return std::forward<decltype(self)>(self);
        }
        /// 按钮文字的横向对齐（按钮宽度大于文字时才有区别）。
        auto &&textAlign(this auto &&self, Align value) noexcept {
            self.TextAlign = value;
            return std::forward<decltype(self)>(self);
        }
        template <class F>
            requires std::invocable<F &, Ui &>
        auto &&onClick(this auto &&self, F &&callback) noexcept {
            self.Callback = Function<void(Ui &)>(std::forward<F>(callback));
            return std::forward<decltype(self)>(self);
        }
        /// 悬停期间每帧调用（帧末）；离开后就不再调用，调用方可按需在声明期清空自己的状态。
        template <class F>
            requires std::invocable<F &, Ui &>
        auto &&onHover(this auto &&self, F &&callback) noexcept {
            self.HoverCallback = Function<void(Ui &)>(std::forward<F>(callback));
            return std::forward<decltype(self)>(self);
        }

        void build() noexcept {
            if (!beginBuild()) {
                return;
            }
            const Style &style = ui.ctx().style();
            const Padding padding =
                HasPadding ? Pad
                           : Padding{style.framePadding.x, style.framePadding.x, style.framePadding.y,
                                     style.framePadding.y};
            NodeConfig config;
            config.id = ExplicitId;
            config.axis = Axis::Column;
            config.width = Options.width;
            config.height = Options.height.mode == Sizing::Mode::Fit
                                ? Sizing::fixed(style.fontSize + padding.top + padding.bottom)
                                : Options.height;
            config.maxWidth = Options.maxWidth;
            config.padding = padding;
            auto *data = detail::arenaNew<detail::ButtonData>(ui.ctx().arena());
            if (data != nullptr) {
                data->disabled = Options.disabled;
                data->customFrame = HasFrame;
                data->frame = Frame;
                data->onClick = std::move(Callback);
                data->onHover = std::move(HoverCallback);
            }
            Node &node = ui.ctx().newNode(config, &detail::paintButton, &detail::interactButton, data);
            if (data != nullptr) {
                data->id = node.config.id;
            }
            ui.ctx().pushContainer(node);
            if (!Text.empty()) {
                const Pixel color = HasTextColor ? TextPixel : detail::textColor(ui.ctx(), Options.disabled);
                TextOptions textOptions;
                textOptions.width = Sizing::grow();
                textOptions.letterSpacing = TextLetterSpacing;
                textOptions.align = TextAlign;
                ui.ctx().textNode(Text, color, HasFont ? TextFont : ui.ctx().font(), textOptions);
            }
            ui.ctx().popContainer();
        }

      private:
        u8StringView Text;
        FrameOptions Frame{};
        bool HasFrame = false;
        Padding Pad{};
        bool HasPadding = false;
        Pixel TextPixel{};
        bool HasTextColor = false;
        FontId TextFont = InvalidFont;
        bool HasFont = false;
        float TextLetterSpacing = 0.0f;
        Align TextAlign = Align::Start;
        Function<void(Ui &)> Callback;
        Function<void(Ui &)> HoverCallback;
    };

    //===----------------------------------------------------------------------===//
    // 复选 / 单选 / 开关
    //===----------------------------------------------------------------------===//

    /// 指示器（复选框 / 单选 / 开关）：只画标记，不参与命中（命中交给 Box::toggle）。
    /// 文字/图标由调用方用容器与 ui.text() 组合；标记的身份默认来自结构位置，需要时用 .id()。
    class MarkBuilder : public detail::BuilderBase {
      public:
        MarkBuilder(Ui &ui, detail::MarkKind kind, bool *value) noexcept
            : BuilderBase(ui), Kind(kind), Checked(value) {}
        MarkBuilder(Ui &ui, detail::MarkKind kind, int *selected, int option) noexcept
            : BuilderBase(ui), Kind(kind), Selected(selected), Option(option) {}
        ~MarkBuilder() noexcept { build(); }
        MarkBuilder(const MarkBuilder &) = delete;
        MarkBuilder &operator=(const MarkBuilder &) = delete;

        /// 指示器边长（开关用它当高度，宽度仍按 1.8 倍）；默认 style.fontSize。
        auto &&size(this auto &&self, float value) noexcept {
            self.Side = value;
            return std::forward<decltype(self)>(self);
        }
        /// 开关轨道尺寸（其它指示器用 size()）。
        auto &&trackSize(this auto &&self, float width, float height) noexcept {
            self.TrackWidth = width;
            self.TrackHeight = height;
            return std::forward<decltype(self)>(self);
        }
        /// 勾选 / 填充色，默认主题 CheckMark（开关默认 Button）。
        auto &&accent(this auto &&self, Pixel value) noexcept {
            self.Accent = value;
            return std::forward<decltype(self)>(self);
        }
        /// 复选框方块 / 开关关闭状态下轨道的底色，默认主题 FrameBackground。
        auto &&background(this auto &&self, Pixel value) noexcept {
            self.Background = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&disabled(this auto &&self, bool value = true) noexcept {
            self.Disabled = value;
            return std::forward<decltype(self)>(self);
        }

        void build() noexcept;

      private:
        detail::MarkKind Kind;
        bool *Checked = nullptr;
        int *Selected = nullptr;
        int Option = 0;
        float Side = 0.0f;
        float TrackWidth = 0.0f;
        float TrackHeight = 0.0f;
        Pixel Accent{0.0f, 0.0f, 0.0f, 0.0f};
        Pixel Background{0.0f, 0.0f, 0.0f, 0.0f};
        bool Disabled = false;
    };

    //===----------------------------------------------------------------------===//
    // 滑块
    //===----------------------------------------------------------------------===//

    template <typename T> class SliderBuilder : public detail::WidgetBase {
      public:
        SliderBuilder(Ui &ui, T *value = nullptr) noexcept : WidgetBase(ui), Value(value) {
            Options.width = Sizing::grow();
        }
        ~SliderBuilder() noexcept { build(); }
        SliderBuilder(const SliderBuilder &) = delete;
        SliderBuilder &operator=(const SliderBuilder &) = delete;

        SliderBuilder &value(T *target) noexcept {
            Value = target;
            return *this;
        }
        SliderBuilder &bind(T *target) noexcept { return value(target); }
        SliderBuilder &range(const T &minimum, const T &maximum) noexcept {
            Minimum = minimum;
            Maximum = maximum;
            return *this;
        }
        SliderBuilder &thin(bool enabled = true) noexcept {
            Thin = enabled;
            return *this;
        }
        SliderBuilder &grabShape(SliderGrabShape value) noexcept {
            Shape = value;
            return *this;
        }
        SliderBuilder &showValue(ValuePlacement value) noexcept {
            Placement = value;
            return *this;
        }

        template <class F>
            requires std::invocable<F &, Ui &>
        SliderBuilder &onChange(F &&callback) noexcept {
            Callback = Function<void(Ui &)>(std::forward<F>(callback));
            return *this;
        }

        void build() noexcept;

      private:
        T *Value = nullptr;
        T Minimum = T{};
        T Maximum = T{};
        SliderGrabShape Shape = SliderGrabShape::Rectangle;
        ValuePlacement Placement = ValuePlacement::InsideTrack;
        bool Thin = false;
        Function<void(Ui &)> Callback;
    };

    //===----------------------------------------------------------------------===//
    // 文本输入
    //===----------------------------------------------------------------------===//

    class TextInputBuilder : public detail::WidgetBase {
      public:
        explicit TextInputBuilder(Ui &ui) noexcept : WidgetBase(ui) { Options.width = Sizing::grow(); }
        ~TextInputBuilder() noexcept { build(); }
        TextInputBuilder(const TextInputBuilder &) = delete;
        TextInputBuilder &operator=(const TextInputBuilder &) = delete;

        TextInputBuilder &buffer(Span<char8_t> value) noexcept {
            Buffer = value;
            return *this;
        }
        template <std::size_t N> TextInputBuilder &buffer(char (&array)[N]) noexcept {
            Buffer = Span<char8_t>(array, N);
            return *this;
        }
        TextInputBuilder &hint(u8StringView value) noexcept {
            Hint = value;
            return *this;
        }
        template <class F>
            requires std::invocable<F &, Ui &>
        TextInputBuilder &onCommit(F &&callback) noexcept {
            Callback = Function<void(Ui &)>(std::forward<F>(callback));
            return *this;
        }
        auto text() const noexcept -> u8StringView {
            return u8StringView(Buffer.data(), textLength(Buffer));
        }

        void build() noexcept;

      private:
        Span<char8_t> Buffer;
        u8StringView Hint;
        Function<void(Ui &)> Callback;
    };

    //===----------------------------------------------------------------------===//
    // 进度条 / 分隔线
    //===----------------------------------------------------------------------===//

    class ProgressBarBuilder : public detail::WidgetBase {
      public:
        explicit ProgressBarBuilder(Ui &ui) noexcept : WidgetBase(ui) { Options.width = Sizing::grow(); }
        ~ProgressBarBuilder() noexcept { build(); }
        ProgressBarBuilder(const ProgressBarBuilder &) = delete;
        ProgressBarBuilder &operator=(const ProgressBarBuilder &) = delete;

        ProgressBarBuilder &fraction(float value) noexcept {
            Fraction = value;
            return *this;
        }
        ProgressBarBuilder &overlay(u8StringView value) noexcept {
            Overlay = value;
            return *this;
        }

        void build() noexcept;

      private:
        float Fraction = 0.0f;
        u8StringView Overlay;
    };

    //===----------------------------------------------------------------------===//
    // 下拉列表
    //===----------------------------------------------------------------------===//

    class ComboBuilder : public detail::WidgetBase {
      public:
        explicit ComboBuilder(Ui &ui) noexcept : WidgetBase(ui) { Options.width = Sizing::grow(); }
        ~ComboBuilder() noexcept { build(); }
        ComboBuilder(const ComboBuilder &) = delete;
        ComboBuilder &operator=(const ComboBuilder &) = delete;

        template <std::size_t N> ComboBuilder &items(const u8StringView (&values)[N]) noexcept {
            Items = Span<const u8StringView>(values, N);
            return *this;
        }
        ComboBuilder &items(std::initializer_list<u8StringView> values) noexcept {
            // initializer_list 的底层数组只活到这条语句结束，而 ComboData 要撑到帧末绘制，
            // 所以这里把它复制进帧 arena。数组重载仍然是零拷贝（调用方保证数组活过本帧）。
            u8StringView *copy = nullptr;
            if (values.size() > 0) {
                copy = static_cast<u8StringView *>(
                    ui.ctx().arena().allocate(sizeof(u8StringView) * values.size(), alignof(u8StringView)));
                if (copy != nullptr) {
                    std::size_t index = 0;
                    for (const u8StringView &value : values) {
                        copy[index] = value;
                        index += 1;
                    }
                }
            }
            Items = Span<const u8StringView>(copy, copy != nullptr ? values.size() : 0);
            return *this;
        }
        ComboBuilder &selected(int *value) noexcept {
            Value = value;
            return *this;
        }
        auto selectedIndex() const noexcept -> int { return Bound; }

        void build() noexcept;

      private:
        Span<const u8StringView> Items;
        int *Value = nullptr;
        int Bound = 0;
    };

    //===----------------------------------------------------------------------===//
    // 按键绑定
    //===----------------------------------------------------------------------===//

    class KeyBindBuilder : public detail::WidgetBase {
      public:
        explicit KeyBindBuilder(Ui &ui) noexcept : WidgetBase(ui) { Options.width = Sizing::fit(); }
        ~KeyBindBuilder() noexcept { build(); }
        KeyBindBuilder(const KeyBindBuilder &) = delete;
        KeyBindBuilder &operator=(const KeyBindBuilder &) = delete;

        KeyBindBuilder &key(Input::KeyCode *value) noexcept {
            Key = value;
            return *this;
        }
        template <class F>
            requires std::invocable<F &, Ui &>
        KeyBindBuilder &onPress(F &&callback) noexcept {
            Callback = Function<void(Ui &)>(std::forward<F>(callback));
            return *this;
        }
        KeyBindBuilder &iconSize(float value) noexcept {
            IconSize = value;
            return *this;
        }
        void build() noexcept;

      private:
        Input::KeyCode *Key = nullptr;
        float IconSize = 0.0f;
        Function<void(Ui &)> Callback;
    };

    //===----------------------------------------------------------------------===//
    // 窗口
    //===----------------------------------------------------------------------===//

    class WindowScope {
      public:
        WindowScope(Context &ctx, u8StringView title) noexcept : Ctx(ctx) { Params.title = title; }
        WindowScope(const WindowScope &) = delete;
        WindowScope &operator=(const WindowScope &) = delete;

        /// 显式窗口身份；不写时按窗口声明顺序自动生成。标题只用来显示。
        WindowScope &id(u8StringView identity) noexcept {
            Params.id = Ctx.id(identity);
            return *this;
        }
        WindowScope &id(Id identity) noexcept {
            Params.id = identity;
            return *this;
        }

        WindowScope &position(float x, float y) noexcept {
            Params.position = Vector2(x, y);
            Params.hasPosition = true;
            return *this;
        }
        WindowScope &size(float width, float height) noexcept {
            Params.size = Vector2(width, height);
            return *this;
        }
        WindowScope &width(float value) noexcept {
            Params.size.x = value;
            return *this;
        }
        WindowScope &height(float value) noexcept {
            Params.size.y = value;
            return *this;
        }
        WindowScope &maxHeight(float value) noexcept {
            Params.maxHeight = value;
            return *this;
        }
        WindowScope &padding(Vector2 value) noexcept {
            Params.padding = value;
            return *this;
        }
        WindowScope &titleBar(bool enabled = true) noexcept {
            Params.hasTitleBar = enabled;
            return *this;
        }
        WindowScope &movable(bool enabled = true) noexcept {
            Params.movable = enabled;
            return *this;
        }
        WindowScope &background(bool enabled = true) noexcept {
            Params.drawBackground = enabled;
            return *this;
        }
        /// 固定在给定位置（不随用户拖动改变）。
        WindowScope &pin() noexcept {
            Params.positionMode = PositionMode::Always;
            return *this;
        }

        auto id() const noexcept -> Id { return WindowId != InvalidId ? WindowId : Params.id; }
        auto rect() const noexcept -> Rect {
            const WindowDescription *window = Ctx.findWindow(id());
            return window != nullptr ? window->rect : Rect();
        }

        template <class F>
            requires std::invocable<F &, Ui &>
        void show(F &&closure) {
            if (!Ctx.beginWindow(Params)) {
                return;
            }
            WindowId = Ctx.currentWindowId();
            Ui ui(Ctx);
            std::invoke(std::forward<F>(closure), ui);
            Ctx.endWindow();
        }

      private:
        Context &Ctx;
        WindowParams Params;
        Id WindowId = InvalidId;
    };

    //===----------------------------------------------------------------------===//
    // detail 中的行为实现
    //===----------------------------------------------------------------------===//

    namespace detail {

        inline auto cursorOffsetFromX(Context &ctx, Span<char8_t> buffer, float textX, float mouseX) noexcept
            -> std::size_t {
            const float target = mouseX > textX ? mouseX - textX : 0.0f;
            const std::size_t length = textLength(buffer);
            const u8StringView bytes(reinterpret_cast<const char8_t *>(buffer.data()), length);

            std::size_t best = 0;
            float bestDistance = target;
            std::size_t offset = 0;
            while (offset < length) {
                const std::size_t next = unicode::nextCodepoint(bytes, offset);
                const float width = ctx.calculateTextSize(u8StringView(buffer.data(), next)).x;
                const float distance = width > target ? width - target : target - width;
                if (distance < bestDistance) {
                    bestDistance = distance;
                    best = next;
                }
                offset = next;
            }
            return best;
        }

        inline auto textInputBehavior(Context &ctx, const Rect &rect, Id id, Span<char8_t> buffer) noexcept -> bool {
            bool changed = false;
            if (buffer.size() < 2) {
                return false;
            }

            PersistentState &state = ctx.persistentState();
            const bool hovered = ctx.isMouseHoveringRect(rect, id);

            const bool clicked = ctx.io().isMouseClicked(Input::MouseButton::Left);
            if (hovered && clicked) {
                state.textEdit.focused = id;
                state.textEdit.caret = cursorOffsetFromX(ctx, buffer, rect.x + ctx.style().framePadding.x,
                                                         ctx.io().currentMousePosition().x);
            } else if (clicked && state.textEdit.focused == id) {
                state.textEdit.focused = InvalidId;
            }

            if (state.textEdit.focused != id) {
                return changed;
            }

            state.textEdit.frame = ctx.frame();
            const std::size_t length = textLength(buffer);
            if (state.textEdit.caret > length) {
                state.textEdit.caret = length;
            }

            ctx.captureKeyboard(true);
            const u8StringView bytes(reinterpret_cast<const char8_t *>(buffer.data()), length);

            for (const char32_t codepoint : ctx.io().currentCharacters()) {
                if (codepoint < 0x20 || codepoint == 0x7F) {
                    continue;
                }
                char encoded[4];
                const std::size_t count = unicode::encodeUtf8(static_cast<std::uint32_t>(codepoint), encoded);
                if (insertText(buffer, state.textEdit.caret, encoded, count)) {
                    state.textEdit.caret += count;
                    changed = true;
                }
            }

            if (ctx.io().isKeyPressed(Input::KeyCode::Backspace) && state.textEdit.caret > 0) {
                const std::size_t previous = unicode::previousCodepoint(bytes, state.textEdit.caret);
                if (eraseText(buffer, previous, state.textEdit.caret)) {
                    state.textEdit.caret = previous;
                    changed = true;
                }
            }
            if (ctx.io().isKeyPressed(Input::KeyCode::Delete) && state.textEdit.caret < length) {
                const std::size_t next = unicode::nextCodepoint(bytes, state.textEdit.caret);
                if (eraseText(buffer, state.textEdit.caret, next)) {
                    changed = true;
                }
            }
            if (ctx.io().isKeyPressed(Input::KeyCode::LeftArrow)) {
                state.textEdit.caret = unicode::previousCodepoint(bytes, state.textEdit.caret);
            }
            if (ctx.io().isKeyPressed(Input::KeyCode::RightArrow)) {
                state.textEdit.caret = unicode::nextCodepoint(bytes, state.textEdit.caret);
            }
            if (ctx.io().isKeyPressed(Input::KeyCode::Home)) {
                state.textEdit.caret = 0;
            }
            if (ctx.io().isKeyPressed(Input::KeyCode::End)) {
                state.textEdit.caret = length;
            }
            if (ctx.io().isKeyPressed(Input::KeyCode::Enter) || ctx.io().isKeyPressed(Input::KeyCode::Escape)) {
                state.textEdit.focused = InvalidId;
            }
            return changed;
        }

        inline auto dragBehavior(Context &ctx, const Rect &rect, Id id, float value, float minimum, float maximum,
                                 float grabWidth, bool enabled) noexcept -> DragResult {
            DragResult result;
            result.value = value;
            result.hovered = enabled && ctx.isMouseHoveringRect(rect, id);

            PersistentState &state = ctx.persistentState();
            if (result.hovered && ctx.io().isMouseClicked(Input::MouseButton::Left)) {
                ctx.claimMouse(id);
            }
            if (state.interaction.active != id) {
                return result;
            }
            if (!ctx.io().isMouseDown(Input::MouseButton::Left)) {
                ctx.releaseMouse();
                return result;
            }
            ctx.holdMouse(id);

            const float trackWidth = ReZeroGui::maximum(1.0f, rect.width - grabWidth);
            const float normalized =
                clampFloat((ctx.io().currentMousePosition().x - rect.x - grabWidth * 0.5f) / trackWidth, 0.0f, 1.0f);
            result.value = minimum + (maximum - minimum) * normalized;
            result.changed = true;
            return result;
        }

        inline void interactButton(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ButtonData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const InteractionResult result = ctx.clickBehavior(node.rect, data->id, !data->disabled);
            data->state = {result.hovered, result.held, result.clicked};
            if (result.hovered && data->onHover) {
                Ui ui(ctx);
                data->onHover(ui);
            }
            if (result.clicked && data->onClick) {
                Ui ui(ctx);
                data->onClick(ui);
            }
        }

        inline void interactWindowDrag(Context &ctx, Node &node) noexcept {
            WindowDescription *window = ctx.findWindow(ctx.currentWindowId());
            if (window == nullptr || !window->movable) {
                return;
            }
            // 和原生标题栏共用窗口的拖动状态：按下帧记录抓取点，之后按位移移动。
            const Id moveId = hashCombine(window->id, Id(0x9E3779B9u));
            const InteractionResult area = ctx.clickBehavior(node.rect, moveId, true);
            const Vector2 mouse = ctx.io().currentMousePosition();
            const InteractionState &interaction = ctx.persistentState().interaction;
            if (interaction.active != moveId) {
                window->dragging = false;
            }
            if (area.hovered && ctx.io().isMouseClicked(Input::MouseButton::Left)) {
                window->dragOffset = mouse - window->rect.position();
                window->dragging = true;
            }
            if (window->dragging && interaction.active == moveId) {
                if (ctx.io().isMouseDown(Input::MouseButton::Left)) {
                    window->rect.x = clampFloat(mouse.x - window->dragOffset.x, 32.0f - window->rect.width,
                                                maximum(0.0f, ctx.displaySize().x - 32.0f));
                    window->rect.y = clampFloat(mouse.y - window->dragOffset.y, 0.0f,
                                                maximum(0.0f, ctx.displaySize().y - 32.0f));
                } else {
                    window->dragging = false;
                }
            }
        }

        inline void paintToggleMark(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<MarkData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const Style &style = ctx.style();
            DrawList &list = ctx.drawList();
            const Rect rect = node.rect;
            Pixel accent = data->accent.a > 0.0f ? data->accent : style.pixel(PixelIndex::CheckMark);
            if (data->disabled) {
                accent = accent.withAlpha(0.45f);
            }

            if (data->kind == MarkKind::Checkbox) {
                const Pixel fill = data->background.a > 0.0f ? data->background
                                                             : style.pixel(PixelIndex::FrameBackground);
                const float rounding = maximum(2.0f, rect.width * 0.16f);
                list.addRectFilled(rect.position(), rect.maxPoint(), fill, rounding);
                list.addRect(rect.position(), rect.maxPoint(), style.pixel(PixelIndex::Border), rounding,
                             DrawCorner::All, maximum(1.0f, style.frameBorderSize));
                if (data->checked != nullptr && *data->checked) {
                    const float thickness = maximum(1.5f, rect.width * 0.14f);
                    const Vector2 start(rect.x + rect.width * 0.22f, rect.y + rect.height * 0.52f);
                    const Vector2 middle(rect.x + rect.width * 0.43f, rect.y + rect.height * 0.76f);
                    const Vector2 end(rect.x + rect.width * 0.79f, rect.y + rect.height * 0.26f);
                    list.addLine(start, middle, accent, thickness);
                    list.addLine(middle, end, accent, thickness);
                }
            } else if (data->kind == MarkKind::Radio) {
                const Vector2 center = rect.center();
                const float radius = rect.width * 0.5f;
                list.addCircle(center, radius - 0.5f, style.pixel(PixelIndex::Border), 0,
                               maximum(1.0f, style.frameBorderSize));
                if (data->selected != nullptr && *data->selected == data->option) {
                    list.addCircleFilled(center, radius * 0.5f, accent);
                }
            } else {
                const float target = (data->checked != nullptr && *data->checked) ? 1.0f : 0.0f;
                const float slide = animate(ctx, data->animationId, target, 0.08f);
                const float radius = rect.height * 0.5f;
                const Pixel off = data->background.a > 0.0f ? data->background
                                                            : style.pixel(PixelIndex::FrameBackground);
                const Pixel on = data->accent.a > 0.0f ? data->accent : style.pixel(PixelIndex::Button);
                list.addRectFilled(rect.position(), rect.maxPoint(), off.lerp(on, slide), radius, DrawCorner::All);
                const float knobRadius = maximum(1.0f, radius - 2.0f);
                const float knobX = rect.x + radius + (rect.width - rect.height) * slide;
                list.addCircleFilled(Vector2(knobX, rect.center().y), knobRadius,
                                     style.pixel(PixelIndex::SwitchToggleBlock));
            }
        }

        inline void interactToggleArea(Context &ctx, Node &node) noexcept {
            auto *frame = static_cast<FramePaintData *>(node.data);
            if (frame == nullptr || frame->toggle == nullptr) {
                return;
            }
            ToggleAreaData &data = *frame->toggle;
            if (data.disabled) {
                return;
            }
            const InteractionResult result = ctx.clickBehavior(node.rect, data.id, true);
            data.state = {result.hovered, result.held, result.clicked};
            if (!result.clicked) {
                return;
            }
            if (data.checked != nullptr) {
                *data.checked = !*data.checked;
            }
            if (data.selected != nullptr) {
                *data.selected = data.option;
            }
            if (data.onChange) {
                Ui ui(ctx);
                data.onChange(ui);
            }
        }

        inline void paintSliderTrack(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<SliderData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const Style &style = ctx.style();
            DrawList &list = ctx.drawList();
            const float rowHeight = style.fontSize + style.framePadding.y * 2.0f;
            const float trackHeight = data->thin ? maximum(1.0f, style.thinTrackThickness) : rowHeight;
            const Rect track(node.rect.x, node.rect.y + (node.rect.height - trackHeight) * 0.5f, node.rect.width,
                             trackHeight);
            paintFrame(ctx, track, style.pixel(PixelIndex::FrameBackground), style.pixel(PixelIndex::Border),
                       style.frameRounding, style.frameBorderSize > 0.0f);

            const float value = sliderValue(*data);
            const float span = data->maximum - data->minimum;
            const float normalized = span > 0.0f ? clampFloat((value - data->minimum) / span, 0.0f, 1.0f) : 0.0f;
            const float grabWidth = maximum(style.grabMinimumSize, rowHeight * 0.55f);
            const float fill = normalized * track.width;
            if (fill > 0.5f) {
                list.addRectFilled(track.position(), Vector2(track.x + fill, track.maxY()),
                                   style.pixel(PixelIndex::SliderFill), style.frameRounding);
            }
            const float grabX = track.x + normalized * (track.width - grabWidth) + grabWidth * 0.5f;
            const Pixel grab = (data->state.held || data->state.hovered) ? style.pixel(PixelIndex::SliderGrabActive)
                                                                        : style.pixel(PixelIndex::SliderGrab);
            if (data->shape == SliderGrabShape::Rectangle) {
                list.addRectFilled(Vector2(grabX - grabWidth * 0.5f, track.y),
                                   Vector2(grabX + grabWidth * 0.5f, track.maxY()), grab, style.frameRounding);
            } else {
                list.addCircleFilled(Vector2(grabX, track.center().y), grabWidth * 0.5f, grab);
            }

            if (data->placement == ValuePlacement::InsideTrack) {
                const auto text = ReZeroGui::detail::format(ctx.arena(), u8"{}", value);
                const Vector2 size = ctx.calculateTextSize(text);
                ctx.renderText(Vector2(node.rect.center().x - size.x * 0.5f, node.rect.center().y - size.y * 0.5f),
                               text, style.pixel(PixelIndex::Text), ctx.font(), 0.0f);
            }
        }

        inline void interactSliderTrack(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<SliderData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const float value = sliderValue(*data);
            const float grabWidth = maximum(ctx.style().grabMinimumSize,
                                            (ctx.style().fontSize + ctx.style().framePadding.y * 2.0f) * 0.55f);
            const DragResult drag =
                dragBehavior(ctx, node.rect, data->id, value, data->minimum, data->maximum, grabWidth, !data->disabled);
            data->state.hovered = drag.hovered;
            data->state.held = drag.changed;
            data->state.clicked = drag.changed;
            if (drag.changed) {
                storeSliderValue(*data, clampFloat(drag.value, data->minimum, data->maximum));
                if (data->onChange) {
                    Ui ui(ctx);
                    data->onChange(ui);
                }
            }
        }

        inline void paintInput(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<InputData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const Style &style = ctx.style();
            const bool focused = ctx.persistentState().textEdit.focused == data->id;
            paintFrame(ctx, node.rect, frameColor(ctx, InteractionSnapshot{}, data->disabled, focused),
                       style.pixel(PixelIndex::Border), style.frameRounding, style.frameBorderSize > 0.0f);

            const u8StringView content(data->buffer.data(), textLength(data->buffer));
            const Vector2 position =
                node.rect.position() + Vector2(style.framePadding.x, (node.rect.height - style.fontSize) * 0.5f);
            if (content.empty()) {
                if (!data->hint.empty()) {
                    ctx.renderText(position, data->hint, style.pixel(PixelIndex::TextDisabled), ctx.font(), 0.0f);
                }
            } else {
                ctx.renderText(position, content, textColor(ctx, data->disabled), ctx.font(), 0.0f);
            }
            if (focused) {
                const std::size_t caret = ctx.persistentState().textEdit.caret;
                const std::size_t offset = caret < content.size() ? caret : content.size();
                const u8StringView prefix(content.data(), offset);
                const float caretX = position.x + ctx.calculateTextSize(prefix).x + 1.0f;
                ctx.drawList().addLine(Vector2(caretX, node.rect.y + style.framePadding.y * 0.5f),
                                       Vector2(caretX, node.rect.maxY() - style.framePadding.y * 0.5f),
                                       style.pixel(PixelIndex::Text), 1.0f);
            }
        }

        inline void interactInput(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<InputData *>(node.data);
            if (data == nullptr || data->disabled) {
                return;
            }
            const bool focused = ctx.persistentState().textEdit.focused == data->id;
            const bool enter = focused && ctx.io().isKeyPressed(Input::KeyCode::Enter);
            textInputBehavior(ctx, node.rect, data->id, data->buffer);
            if (enter && data->onCommit) {
                Ui ui(ctx);
                data->onCommit(ui);
            }
        }

        inline void paintProgress(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ProgressData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const Style &style = ctx.style();
            DrawList &list = ctx.drawList();
            list.addRectFilled(node.rect.position(), node.rect.maxPoint(), style.pixel(PixelIndex::FrameBackground),
                               style.frameRounding);
            const float width = node.rect.width * clampFloat(data->fraction, 0.0f, 1.0f);
            if (width > 0.0f) {
                list.addRectFilled(node.rect.position(), Vector2(node.rect.x + width, node.rect.maxY()),
                                   style.pixel(PixelIndex::ProgressBar), style.frameRounding);
            }
            if (!data->overlay.empty()) {
                const Vector2 size = ctx.calculateTextSize(data->overlay);
                ctx.renderText(node.rect.center() - size * 0.5f, data->overlay, style.pixel(PixelIndex::Text),
                               ctx.font(), 0.0f);
            }
        }

        inline void paintComboTrigger(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ComboData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const Style &style = ctx.style();
            const bool opened = ctx.persistentState().openPopup == data->popupId;
            paintFrame(ctx, node.rect, frameColor(ctx, data->state, data->disabled, opened),
                       style.pixel(PixelIndex::Border), style.frameRounding, style.frameBorderSize > 0.0f);
            const int index = data->selected != nullptr && !data->items.empty()
                                  ? static_cast<int>(clampFloat(static_cast<float>(*data->selected), 0.0f,
                                                                static_cast<float>(data->items.size() - 1)))
                                  : 0;
            if (!data->items.empty()) {
                const u8StringView current = data->items[static_cast<std::size_t>(index)];
                const Vector2 size = ctx.calculateTextSize(current);
                ctx.renderText(Vector2(node.rect.x + style.framePadding.x,
                                       node.rect.y + (node.rect.height - size.y) * 0.5f),
                               current, textColor(ctx, data->disabled), ctx.font(), 0.0f);
            }
            const float arrow = style.fontSize * 0.22f;
            ctx.renderArrow(Vector2(node.rect.maxX() - style.framePadding.x - arrow, node.rect.center().y),
                            opened ? ArrowDirection::Up : ArrowDirection::Down, style.pixel(PixelIndex::Text), arrow);
        }

        inline void interactComboTrigger(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ComboData *>(node.data);
            if (data == nullptr || data->disabled) {
                return;
            }
            const InteractionResult result = ctx.clickBehavior(node.rect, data->id, true);
            data->state = {result.hovered, result.held, result.clicked};
            if (result.clicked) {
                Id &owner = ctx.persistentState().openPopup;
                owner = owner == data->popupId ? InvalidId : data->popupId;
            }
        }

        inline void paintComboRow(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ComboRowData *>(node.data);
            if (data == nullptr || data->index < 0 ||
                static_cast<std::size_t>(data->index) >= data->items.size()) {
                return;
            }
            const Style &style = ctx.style();
            if (data->selected != nullptr && *data->selected == data->index) {
                ctx.drawList().addRectFilled(node.rect.position(), node.rect.maxPoint(),
                                             style.pixel(PixelIndex::FrameBackgroundActive), 0.0f);
            } else if (data->state.hovered) {
                ctx.drawList().addRectFilled(node.rect.position(), node.rect.maxPoint(),
                                             style.pixel(PixelIndex::FrameBackgroundHovered), 0.0f);
            }
            const u8StringView item = data->items[static_cast<std::size_t>(data->index)];
            const Vector2 size = ctx.calculateTextSize(item);
            ctx.renderText(Vector2(node.rect.x + style.framePadding.x,
                                   node.rect.y + (node.rect.height - size.y) * 0.5f),
                           item, style.pixel(PixelIndex::Text), ctx.font(), 0.0f);
        }

        inline void interactComboRow(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<ComboRowData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const InteractionResult result = ctx.clickBehavior(node.rect, data->id, true);
            data->state = {result.hovered, result.held, result.clicked};
            if (result.clicked && data->selected != nullptr) {
                *data->selected = data->index;
                ctx.persistentState().openPopup = InvalidId;
                ctx.dismissPopup();
            }
        }

        inline auto keyName(Input::KeyCode key) noexcept -> u8StringView { return Input::keyCodeName(key); }

        inline void paintKeyBindTrigger(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<KeyBindData *>(node.data);
            if (data == nullptr) {
                return;
            }
            const Style &style = ctx.style();
            const bool listening = ctx.persistentState().keyBind.listening == data->id;
            paintFrame(ctx, node.rect,
                       frameColor(ctx, data->state, data->disabled, listening || ctx.persistentState().openPopup == data->popupId),
                       style.pixel(PixelIndex::Border), style.frameRounding, style.frameBorderSize > 0.0f);
            const u8StringView text = listening ? u8StringView(u8"press a key")
                                                : keyName(data->key != nullptr ? *data->key : Input::KeyCode::None);
            const Vector2 size = ctx.calculateTextSize(text);
            ctx.renderText(Vector2(node.rect.center().x - size.x * 0.5f,
                                   node.rect.center().y - size.y * 0.5f),
                           text, textColor(ctx, data->disabled), ctx.font(), 0.0f);
        }

        inline void interactKeyBindTrigger(Context &ctx, Node &node) noexcept {
            auto *data = static_cast<KeyBindData *>(node.data);
            if (data == nullptr || data->disabled) {
                return;
            }
            PersistentState &state = ctx.persistentState();
            if (state.keyBind.listening == data->id) {
                state.keyBind.frame = ctx.frame();
                ctx.captureKeyboard(true);
                for (std::size_t index = 1; index < Input::KeyCodeCount; ++index) {
                    const auto candidate = static_cast<Input::KeyCode>(index);
                    if (!ctx.io().isKeyPressed(candidate)) {
                        continue;
                    }
                    if (candidate == Input::KeyCode::Escape) {
                        state.keyBind.listening = InvalidId;
                        state.openPopup = InvalidId;
                        break;
                    }
                    const auto bound = candidate == Input::KeyCode::Backspace || candidate == Input::KeyCode::Delete
                                           ? Input::KeyCode::None
                                           : candidate;
                    if (data->key != nullptr) {
                        *data->key = bound;
                    }
                    if (data->onPress) {
                        Ui ui(ctx);
                        data->onPress(ui);
                    }
                    state.keyBind.listening = InvalidId;
                    state.openPopup = InvalidId;
                    ctx.dismissPopup();
                    break;
                }
                return;
            }
            const InteractionResult result = ctx.clickBehavior(node.rect, data->id, true);
            data->state = {result.hovered, result.held, result.clicked};
            if (result.clicked) {
                state.keyBind.listening = data->id;
                state.keyBind.frame = ctx.frame();
                state.openPopup = data->popupId;
            }
        }

        /// 判断 keybind 面板里的按钮是否应该显示（目前始终显示）。
    } // namespace detail

    //===----------------------------------------------------------------------===//
    // 控件构建
    //===----------------------------------------------------------------------===//

    inline void MarkBuilder::build() noexcept {
        if (!beginBuild()) {
            return;
        }
        const float fontSize = ui.ctx().style().fontSize;
        float height = TrackHeight > 0.0f ? TrackHeight : (Side > 0.0f ? Side : fontSize);
        float width = TrackWidth > 0.0f ? TrackWidth : (Kind == detail::MarkKind::Switch ? height * 1.8f : height);
        NodeConfig config;
        config.id = ExplicitId;
        config.width = Sizing::fixed(width);
        config.height = Sizing::fixed(height);
        auto *data = detail::arenaNew<detail::MarkData>(ui.ctx().arena());
        if (data != nullptr) {
            data->kind = Kind;
            data->checked = Checked;
            data->selected = Selected;
            data->option = Option;
            data->disabled = Disabled;
            data->accent = Accent;
            data->background = Background;
        }
        Node &node = ui.ctx().newNode(config, &detail::paintToggleMark, nullptr, data);
        if (data != nullptr) {
            // 指示器的滑动动画按节点身份存；默认就是结构位置。
            data->animationId = node.config.id;
        }
    }

    template <typename T> void SliderBuilder<T>::build() noexcept {
        if (!beginBuild()) {
            return;
        }
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::SliderData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->value = Value;
        data->isInteger = std::is_same_v<T, int>;
        data->minimum = static_cast<float>(Minimum);
        data->maximum = static_cast<float>(Maximum);
        data->disabled = Options.disabled;
        data->thin = Thin;
        data->shape = Shape;
        data->placement = Placement;
        data->onChange = std::move(Callback);

        NodeConfig config;
        config.id = ExplicitId;
        config.width = Options.width;
        config.height = Options.height.mode == Sizing::Mode::Fit
                            ? Sizing::fixed(detail::controlHeight(style))
                            : Options.height;
        config.maxWidth = Options.maxWidth;
        Node &node = ui.ctx().newNode(config, &detail::paintSliderTrack, &detail::interactSliderTrack, data);
        data->id = node.config.id;
        node.intrinsicWidth = detail::controlDefaultWidth(style);
    }

    inline void TextInputBuilder::build() noexcept {
        if (!beginBuild()) {
            return;
        }
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::InputData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->buffer = Buffer;
        data->hint = Hint;
        data->disabled = Options.disabled;
        data->onCommit = std::move(Callback);

        NodeConfig config;
        config.id = ExplicitId;
        config.width = Options.width;
        config.height = Options.height.mode == Sizing::Mode::Fit
                            ? Sizing::fixed(detail::controlHeight(style))
                            : Options.height;
        config.maxWidth = Options.maxWidth;
        Node &node = ui.ctx().newNode(config, &detail::paintInput, &detail::interactInput, data);
        data->id = node.config.id;
        const bool hasText = textLength(Buffer) > 0;
        const u8StringView shown = hasText ? u8StringView(reinterpret_cast<const char8_t *>(Buffer.data()),
                                                          textLength(Buffer))
                                           : Hint;
        node.intrinsicWidth = maximum(detail::controlDefaultWidth(style),
                                      ui.ctx().calculateTextSize(shown).x + style.framePadding.x * 2.0f);
    }

    inline void ProgressBarBuilder::build() noexcept {
        if (!beginBuild()) {
            return;
        }
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::ProgressData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->fraction = Fraction;
        data->overlay = Overlay;
        NodeConfig config;
        config.id = ExplicitId;
        config.width = Options.width;
        config.height = Sizing::fixed(style.fontSize + style.framePadding.y * 2.0f);
        Node &node = ui.ctx().newNode(config, &detail::paintProgress, nullptr, data);
        node.intrinsicWidth = maximum(detail::controlDefaultWidth(style),
                                      ui.ctx().calculateTextSize(Overlay).x + style.framePadding.x * 2.0f);
    }

    inline void Ui::separator() noexcept {
        NodeConfig config;
        config.width = Sizing::grow();
        config.height = Sizing::fixed(maximum(1.0f, Ctx.style().frameBorderSize));
        Ctx.newNode(config, &detail::paintSeparator, nullptr, nullptr);
    }

    inline void Ui::separatorText(u8StringView text) noexcept {
        NodeConfig config;
        config.width = Sizing::grow();
        config.height = Sizing::fit();
        config.gap = Ctx.style().itemInnerSpacing.y;
        Node &root = Ctx.newNode(config, nullptr, nullptr, nullptr);
        Ctx.pushContainer(root);
        Ctx.textNode(text, Ctx.style().pixel(PixelIndex::Text), Ctx.font(), Sizing::fit());
        NodeConfig line;
        line.width = Sizing::grow();
        line.height = Sizing::fixed(maximum(1.0f, Ctx.style().frameBorderSize));
        Ctx.newNode(line, &detail::paintSeparator, nullptr, nullptr);
        Ctx.popContainer();
    }

    inline void ComboBuilder::build() noexcept {
        if (!beginBuild()) {
            return;
        }
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::ComboData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->items = Items;
        data->selected = Value;
        data->disabled = Options.disabled;
        Bound = Value != nullptr ? *Value : 0;
        if (!Items.empty()) {
            Bound = static_cast<int>(clampFloat(static_cast<float>(Bound), 0.0f,
                                                static_cast<float>(Items.size() - 1)));
        }

        NodeConfig triggerConfig;
        triggerConfig.id = ExplicitId;
        triggerConfig.width = Options.width;
        triggerConfig.height = Options.height.mode == Sizing::Mode::Fit
                                   ? Sizing::fixed(detail::controlHeight(style))
                                   : Options.height;
        triggerConfig.maxWidth = Options.maxWidth;
        Node &trigger = ui.ctx().newNode(triggerConfig, &detail::paintComboTrigger, &detail::interactComboTrigger, data);
        const Id id = trigger.config.id;
        const Id popupId = hashCombine(id, Id(0x5C8033u));
        data->id = id;
        data->popupId = popupId;
        const u8StringView current =
            !Items.empty() && Value != nullptr
                ? Items[static_cast<std::size_t>(clampFloat(static_cast<float>(*Value), 0.0f,
                                                             static_cast<float>(Items.size() - 1)))]
                : u8StringView();
        trigger.intrinsicWidth = maximum(detail::controlDefaultWidth(style),
                                         ui.ctx().calculateTextSize(current).x + style.framePadding.x * 2.0f +
                                             style.fontSize * 0.5f);

        if (ui.ctx().persistentState().openPopup == popupId && !Items.empty()) {
            Popup popup(ui, {.id = popupId,
                             .trigger = id,
                             .anchor = Anchor::BottomLeft,
                             .offset = {0.0f, 2.0f},
                             .matchTriggerWidth = true,
                             .maxHeight = 240.0f,
                             .padding = Padding::all(2.0f),
                             .gap = 0.0f});
            popup.show([&](Ui &popupUi) {
                for (std::size_t index = 0; index < Items.size(); ++index) {
                    auto *rowData = detail::arenaNew<detail::ComboRowData>(popupUi.ctx().arena());
                    if (rowData == nullptr) {
                        continue;
                    }
                    rowData->id = hashCombine(popupId, static_cast<::ReZeroGui::Id>(index));
                    rowData->items = Items;
                    rowData->index = static_cast<int>(index);
                    rowData->selected = Value;
                    NodeConfig rowConfig;
                    rowConfig.id = rowData->id;
                    rowConfig.width = Sizing::grow();
                    rowConfig.height = Sizing::fixed(detail::controlHeight(style));
                    rowConfig.padding = {style.framePadding.x, style.framePadding.x, 0.0f, 0.0f};
                    popupUi.ctx().newNode(rowConfig, &detail::paintComboRow, &detail::interactComboRow, rowData);
                }
            });
        }
    }

    inline void KeyBindBuilder::build() noexcept {
        if (!beginBuild()) {
            return;
        }
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::KeyBindData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->key = Key;
        data->disabled = Options.disabled;
        data->onPress = std::move(Callback);

        const u8StringView name = Input::keyCodeName(Key != nullptr ? *Key : Input::KeyCode::None);
        const float defaultWidth = maximum(IconSize > 0.0f ? IconSize : style.fontSize * 1.6f,
                                           ui.ctx().calculateTextSize(name).x + style.framePadding.x * 2.0f);
        NodeConfig triggerConfig;
        triggerConfig.id = ExplicitId;
        triggerConfig.width =
            Options.width.mode == Sizing::Mode::Fit ? Sizing::fixed(defaultWidth) : Options.width;
        triggerConfig.height = Options.height.mode == Sizing::Mode::Fit
                                   ? Sizing::fixed(detail::controlHeight(style))
                                   : Options.height;
        triggerConfig.maxWidth = Options.maxWidth;
        triggerConfig.padding = {style.framePadding.x, style.framePadding.x, 0.0f, 0.0f};
        Node &trigger =
            ui.ctx().newNode(triggerConfig, &detail::paintKeyBindTrigger, &detail::interactKeyBindTrigger, data);
        const Id id = trigger.config.id;
        const Id popupId = hashCombine(id, Id(0x5C8034u));
        data->id = id;
        data->popupId = popupId;
        trigger.intrinsicWidth = defaultWidth;

        if (ui.ctx().persistentState().openPopup == popupId) {
            Popup popup(ui, {.id = popupId,
                             .trigger = id,
                             .anchor = Anchor::BottomLeft,
                             .offset = {0.0f, 2.0f},
                             .padding = Padding::all(style.framePadding.x)});
            popup.show([&](Ui &popupUi) {
                popupUi.ctx().textNode(u8"press a key", style.pixel(PixelIndex::Text), popupUi.ctx().font(),
                                       Sizing::fit());
            });
        }
    }

    //===----------------------------------------------------------------------===//
    // 容器 / 滚动 / UI 工厂
    //===----------------------------------------------------------------------===//

    inline auto Ui::row(const LayoutOptions &layout, const FrameOptions &frame) noexcept -> Box {
        return Box(*this, Axis::Row, layout, frame);
    }
    inline auto Ui::column(const LayoutOptions &layout, const FrameOptions &frame) noexcept -> Box {
        return Box(*this, Axis::Column, layout, frame);
    }
    inline auto Ui::button(u8StringView label) noexcept -> ButtonBuilder { return ButtonBuilder(*this, label); }
    inline auto Ui::image(TextureId texture) noexcept -> ImageBuilder { return ImageBuilder(*this, texture); }
    inline auto Ui::checkboxMark(bool *value) noexcept -> MarkBuilder {
        return MarkBuilder(*this, detail::MarkKind::Checkbox, value);
    }
    inline auto Ui::radioMark(int *selected, int optionValue) noexcept -> MarkBuilder {
        return MarkBuilder(*this, detail::MarkKind::Radio, selected, optionValue);
    }
    inline auto Ui::switchMark(bool *value) noexcept -> MarkBuilder {
        return MarkBuilder(*this, detail::MarkKind::Switch, value);
    }
    template <typename T> auto Ui::slider(T *value) noexcept -> SliderBuilder<T> {
        return SliderBuilder<T>(*this, value);
    }
    inline auto Ui::inputText() noexcept -> TextInputBuilder { return TextInputBuilder(*this); }
    inline auto Ui::progressBar() noexcept -> ProgressBarBuilder { return ProgressBarBuilder(*this); }
    inline auto Ui::combo() noexcept -> ComboBuilder { return ComboBuilder(*this); }
    inline auto Ui::keybind() noexcept -> KeyBindBuilder { return KeyBindBuilder(*this); }

    inline Box::Box(Ui &ui, Axis axis, const LayoutOptions &layout, const FrameOptions &frame) noexcept : ui(ui) {
        NodeConfig config;
        config.axis = axis;
        config.width = layout.width;
        config.height = layout.height;
        config.maxWidth = layout.maxWidth;
        config.padding = layout.padding;
        config.gap = layout.gap >= 0.0f ? layout.gap : ui.defaultGap(axis);
        config.alignX = layout.alignX;
        config.alignY = layout.alignY;
        config.clip = layout.clip;
        config.minWidth = layout.minWidth;
        config.minHeight = layout.minHeight;
        config.aspectRatio = layout.aspectRatio;
        config.floating = layout.floating;
        config.attachTo = layout.attachTo;
        config.attachElement = layout.attachElement;
        config.attachTarget = layout.attachTarget;
        config.offset = layout.offset;
        config.zIndex = layout.zIndex;
        config.id = layout.id;

        Node *nodePtr = nullptr;
        if (frame.background || frame.borderSize > 0.0f) {
            auto *data = detail::arenaNew<detail::FramePaintData>(ui.ctx().arena());
            if (data != nullptr) {
                data->background = frame.background;
                data->color = frame.color;
                data->border = frame.border;
                data->borderSize = frame.borderSize;
                data->rounding = frame.rounding;
            }
            nodePtr = &ui.ctx().newNode(config, &detail::paintFrameData, nullptr, data);
        } else {
            nodePtr = &ui.ctx().newNode(config, nullptr, nullptr, nullptr);
        }
        node = nodePtr;
        ui.ctx().pushContainer(*node);
    }

    inline void Box::attachToggle(Id id, bool *checked, int *selected, int option,
                                  ToggleAreaOptions &&options) noexcept {
        if (node == nullptr) {
            return;
        }
        auto *frame = static_cast<detail::FramePaintData *>(node->data);
        if (frame == nullptr) {
            frame = detail::arenaNew<detail::FramePaintData>(ui.ctx().arena());
            if (frame == nullptr) {
                return;
            }
            node->data = frame;
            node->paint = &detail::paintFrameData;
        }
        auto *area = detail::arenaNew<detail::ToggleAreaData>(ui.ctx().arena());
        if (area == nullptr) {
            return;
        }
        area->id = id;
        area->checked = checked;
        area->selected = selected;
        area->option = option;
        area->disabled = options.disabled;
        area->hover = options.hover;
        area->rounding = options.rounding;
        area->onChange = std::move(options.onChange);
        frame->toggle = area;
        node->interact = &detail::interactToggleArea;
        // 让这个区域本身也能按 id 被找到 / 当弹窗锚点。
        ui.ctx().registerNodeId(*node, id);
    }

    inline void Box::close() noexcept {
        if (!closed && node != nullptr) {
            closed = true;
            ui.ctx().popContainer();
        }
    }

    inline ScrollArea::ScrollArea(Ui &ui, Id id, const ScrollOptions &options) noexcept : ui(ui) {
        NodeConfig config;
        config.id = id;
        config.width = options.width;
        config.height = options.height;
        config.clip = true;
        Node &node = ui.ctx().newNode(config, nullptr, nullptr, nullptr);
        node.scroll = true;
        node.scrollbar = options.scrollbar;
        // id 传 InvalidId 时沿用节点自动生成的身份，滚动状态也按这个 id 保存。
        scrollId = node.config.id;
        node.scrollId = scrollId;
        outer = &node;

        // 构造即进入：外层滚动节点 + 内部的撑满宽度列。
        ui.ctx().pushContainer(node);
        NodeConfig innerConfig;
        innerConfig.axis = Axis::Column;
        innerConfig.width = Sizing::grow();
        innerConfig.height = Sizing::fit();
        innerConfig.gap = ui.ctx().style().itemSpacing.y;
        ui.ctx().pushContainer(ui.ctx().newNode(innerConfig, nullptr, nullptr, nullptr));
        opened = true;
    }

    inline void ScrollArea::close() noexcept {
        if (opened) {
            opened = false;
            ui.ctx().popContainer(); // inner
            ui.ctx().popContainer(); // outer
        }
    }

    inline auto Ui::scrollArea(Id id, const ScrollOptions &options) noexcept -> ScrollArea {
        return ScrollArea(*this, id, options);
    }

} // namespace ReZeroGui
