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
//   * 标签位置是显式选项（Above / Inline），不再靠 maxWidth + alignment 手工拼；
//   * 交互在帧末求解之后发生：onClick / onChange / onCommit 是主路径，
//     clicked() / changed() 返回上一帧结果；
//   * 容器（row / column）决定子控件的位置，控件自己不再计算 x/y。

namespace ReZeroGui {

    struct LabelOptions {
        enum class Side : std::uint8_t { Above, Inline };
        Side side = Side::Above;
        Sizing width = Sizing::fit();
        /// 标签与控件之间的间距；< 0 表示用 style.itemInnerSpacing.x。
        float gap = -1.0f;
        /// Inline 时标签与控件在行内的分布（SpaceBetween 即"左右两端"）。
        Align align = Align::Start;
    };

    struct WidgetOptions {
        Sizing width = Sizing::fit();
        Sizing height = Sizing::fit();
        float maxWidth = 0.0f;
        bool disabled = false;
        LabelOptions label{};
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
    class CheckboxMarkBuilder;
    class RadioMarkBuilder;
    class SwitchMarkBuilder;
    template <typename T> class SliderBuilder;
    class TextInputBuilder;
    class ProgressBarBuilder;
    class SeparatorBuilder;
    class SeparatorTextBuilder;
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
            u8StringView label;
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

        inline auto scrollViewport(const Node &node) noexcept -> Rect {
            return Rect(node.rect.x, node.rect.y + node.config.padding.top, node.rect.width,
                        maximum(1.0f, node.rect.height - paddingHeight(node)));
        }

        struct PopupFrameData {
            Id id = InvalidId;
        };

        inline void paintPopupFrame(Context &ctx, Node &node) noexcept {
            DrawList &list = ctx.drawList();
            list.addRectFilled(node.rect.position(), node.rect.maxPoint(),
                               ctx.style().pixel(PixelIndex::PopupBackground), ctx.style().frameRounding);
            if (ctx.style().frameBorderSize > 0.0f) {
                list.addRect(node.rect.position(), node.rect.maxPoint(), ctx.style().pixel(PixelIndex::Border),
                             ctx.style().frameRounding, DrawCorner::All, ctx.style().frameBorderSize);
            }
        }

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
        /// 标签只用于身份（`##` 之后的 id），不画文字。
        auto checkboxMark(u8StringView label, bool *value) noexcept -> CheckboxMarkBuilder;
        auto radioMark(u8StringView label, int *selected, int optionValue) noexcept -> RadioMarkBuilder;
        auto switchMark(u8StringView label, bool *value) noexcept -> SwitchMarkBuilder;
        template <typename T> auto slider(u8StringView label) noexcept -> SliderBuilder<T>;
        auto inputText(u8StringView label) noexcept -> TextInputBuilder;
        auto progressBar() noexcept -> ProgressBarBuilder;
        auto separator() noexcept -> SeparatorBuilder;
        auto separatorText(u8StringView text) noexcept -> SeparatorTextBuilder;
        auto combo(u8StringView label) noexcept -> ComboBuilder;
        auto keybind(u8StringView label) noexcept -> KeyBindBuilder;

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
        /// 把这整块容器变成开关：点区域任意位置翻转 \p value（或把 \p selected 设成 \p option）。
        auto &&toggle(this auto &&self, u8StringView id, bool *value, ToggleAreaOptions options = {}) noexcept {
            self.attachToggle(self.ui.ctx().id(labelId(id)), value, nullptr, 0, std::move(options));
            return std::forward<decltype(self)>(self);
        }
        auto &&toggle(this auto &&self, u8StringView id, int *value, int option,
                      ToggleAreaOptions options = {}) noexcept {
            self.attachToggle(self.ui.ctx().id(labelId(id)), nullptr, value, option, std::move(options));
            return std::forward<decltype(self)>(self);
        }

        void close() noexcept;
        auto rect() const noexcept -> Rect { return node != nullptr ? node->rect : Rect(); }
        auto id() const noexcept -> Id { return node != nullptr ? node->config.id : InvalidId; }

      private:
        void attachToggle(Id id, bool *checked, int *selected, int option, ToggleAreaOptions &&options) noexcept;
        Ui &ui;
        Node *node = nullptr;
        bool closed = false;
    };

    /// 滚动区域：外层是滚动容器，内部是一个撑满宽度的列容器。
    class ScrollArea {
      public:
        ScrollArea(Ui &ui, Id id, const ScrollOptions &options = {}) noexcept;
        ~ScrollArea() noexcept { close(); }
        ScrollArea(const ScrollArea &) = delete;
        ScrollArea &operator=(const ScrollArea &) = delete;

        auto begin() noexcept -> bool;
        void close() noexcept;
        auto rect() const noexcept -> Rect { return outer != nullptr ? outer->rect : Rect(); }
        auto id() const noexcept -> Id { return scrollId; }
        auto offset() const noexcept -> float { return ui.ctx().scrollOffsetOf(scrollId); }

      private:
        Ui &ui;
        Id scrollId = InvalidId;
        Node *outer = nullptr;
        Node *inner = nullptr;
        bool opened = false;
    };

    /// 弹窗作用域：构造 + begin() 之后声明内容，析构时关闭。
    class Popup {
      public:
        Popup(Ui &ui, const PopupOptions &options) noexcept : ui(ui), options(options) {}
        ~Popup() noexcept { close(); }
        Popup(const Popup &) = delete;
        Popup &operator=(const Popup &) = delete;

        auto begin() noexcept -> bool {
            if (!opened) {
                opened = ui.ctx().beginPopup(options);
                visible = opened;
            }
            return opened;
        }
        void close() noexcept {
            if (opened) {
                ui.ctx().endPopup();
                opened = false;
            }
        }
        auto rect() const noexcept -> Rect { return ui.ctx().popupRect(options.id); }
        auto id() const noexcept -> Id { return options.id; }
        auto dismissed() const noexcept -> bool { return !visible; }

      private:
        Ui &ui;
        PopupOptions options;
        bool opened = false;
        bool visible = false;
    };

    //===----------------------------------------------------------------------===//
    // 文本
    //===----------------------------------------------------------------------===//

    class TextBuilder {
      public:
        TextBuilder(Ui &ui, u8StringView text) noexcept
            : ui(ui), Text(text), Pixel_(ui.ctx().style().pixel(PixelIndex::Text)), Font(ui.ctx().font()) {}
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
            if (Built) {
                return;
            }
            Built = true;
            Node &node = ui.ctx().textNode(Text, Pixel_, Font, Options);
            rect_ = node.rect;
        }

        Ui &ui;
        u8StringView Text;
        Pixel Pixel_;
        FontId Font = InvalidFont;
        TextOptions Options{};
        Rect rect_;
        bool Built = false;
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

    class ImageBuilder {
      public:
        ImageBuilder(Ui &ui, TextureId texture) noexcept : ui(ui), Texture(texture) {}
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
            if (Built) {
                return;
            }
            Built = true;
            Node &node = ui.ctx().imageNode(Texture, Options);
            rect_ = node.rect;
        }

        Ui &ui;
        TextureId Texture = InvalidTexture;
        ImageOptions Options{};
        Rect rect_;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 按钮
    //===----------------------------------------------------------------------===//

    class ButtonBuilder {
      public:
        ButtonBuilder(Ui &ui, u8StringView label) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Text(labelText(label)) {}
        ~ButtonBuilder() noexcept { build(); }
        ButtonBuilder(const ButtonBuilder &) = delete;
        ButtonBuilder &operator=(const ButtonBuilder &) = delete;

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

        auto state() const noexcept -> InteractionSnapshot { return ui.ctx().lastInteraction(Id); }
        auto clicked() const noexcept -> bool { return state().clicked; }
        auto hovered() const noexcept -> bool { return state().hovered; }
        auto pressed() const noexcept -> bool { return state().held; }
        auto id() const noexcept -> Id { return Id; }
        auto rect() const noexcept -> Rect { return rect_; }

        void build() noexcept {
            if (Built) {
                return;
            }
            Built = true;
            const Style &style = ui.ctx().style();
            const Padding padding =
                HasPadding ? Pad
                           : Padding{style.framePadding.x, style.framePadding.x, style.framePadding.y,
                                     style.framePadding.y};
            NodeConfig config;
            config.id = Id;
            config.axis = Axis::Column;
            config.width = Options.width;
            config.height = Options.height.mode == Sizing::Mode::Fit
                                ? Sizing::fixed(style.fontSize + padding.top + padding.bottom)
                                : Options.height;
            config.maxWidth = Options.maxWidth;
            config.padding = padding;
            auto *data = detail::arenaNew<detail::ButtonData>(ui.ctx().arena());
            if (data != nullptr) {
                data->id = Id;
                data->disabled = Options.disabled;
                data->customFrame = HasFrame;
                data->frame = Frame;
                data->onClick = std::move(Callback);
            }
            Node &node = ui.ctx().newNode(config, &detail::paintButton, &detail::interactButton, data);
            rect_ = node.rect;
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
        Ui &ui;
        Id Id;
        u8StringView Text;
        WidgetOptions Options;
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
        Rect rect_;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 复选 / 单选 / 开关
    //===----------------------------------------------------------------------===//

    /// 复选框指示器：只画标记，不参与命中（命中交给 Box::toggle）。
    /// 标签只用来做身份（`##` 之后的 id），不画文字。
    class CheckboxMarkBuilder {
      public:
        CheckboxMarkBuilder(Ui &ui, u8StringView label, bool *value) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Value(value) {}
        ~CheckboxMarkBuilder() noexcept { build(); }
        CheckboxMarkBuilder(const CheckboxMarkBuilder &) = delete;
        CheckboxMarkBuilder &operator=(const CheckboxMarkBuilder &) = delete;

        /// 指示器边长，默认 style.fontSize。
        auto &&size(this auto &&self, float value) noexcept {
            self.Size = value;
            return std::forward<decltype(self)>(self);
        }
        /// 勾选 / 填充色，默认主题 CheckMark。
        auto &&accent(this auto &&self, Pixel value) noexcept {
            self.Accent = value;
            return std::forward<decltype(self)>(self);
        }
        /// 方块底色，默认主题 FrameBackground。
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
        Ui &ui;
        Id Id = InvalidId;
        bool *Value = nullptr;
        float Size = 0.0f;
        Pixel Accent{0.0f, 0.0f, 0.0f, 0.0f};
        Pixel Background{0.0f, 0.0f, 0.0f, 0.0f};
        bool Disabled = false;
        bool Built = false;
    };

    /// 单选指示器：只画，不参与命中。
    class RadioMarkBuilder {
      public:
        RadioMarkBuilder(Ui &ui, u8StringView label, int *selected, int optionValue) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Value(selected), Option(optionValue) {}
        ~RadioMarkBuilder() noexcept { build(); }
        RadioMarkBuilder(const RadioMarkBuilder &) = delete;
        RadioMarkBuilder &operator=(const RadioMarkBuilder &) = delete;

        auto &&size(this auto &&self, float value) noexcept {
            self.Size = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&accent(this auto &&self, Pixel value) noexcept {
            self.Accent = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&disabled(this auto &&self, bool value = true) noexcept {
            self.Disabled = value;
            return std::forward<decltype(self)>(self);
        }

        void build() noexcept;

      private:
        Ui &ui;
        Id Id = InvalidId;
        int *Value = nullptr;
        int Option = 0;
        float Size = 0.0f;
        Pixel Accent{0.0f, 0.0f, 0.0f, 0.0f};
        bool Disabled = false;
        bool Built = false;
    };

    /// 开关指示器：轨道 + 滑块，带一点滑动动画。
    class SwitchMarkBuilder {
      public:
        SwitchMarkBuilder(Ui &ui, u8StringView label, bool *value) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Value(value) {}
        ~SwitchMarkBuilder() noexcept { build(); }
        SwitchMarkBuilder(const SwitchMarkBuilder &) = delete;
        SwitchMarkBuilder &operator=(const SwitchMarkBuilder &) = delete;

        /// 轨道尺寸，默认 style.fontSize * 1.8 x style.fontSize。
        auto &&trackSize(this auto &&self, float width, float height) noexcept {
            self.Width = width;
            self.Height = height;
            return std::forward<decltype(self)>(self);
        }
        /// 打开时的轨道色，默认主题 Button。
        auto &&accent(this auto &&self, Pixel value) noexcept {
            self.Accent = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&disabled(this auto &&self, bool value = true) noexcept {
            self.Disabled = value;
            return std::forward<decltype(self)>(self);
        }

        void build() noexcept;

      private:
        Ui &ui;
        Id Id = InvalidId;
        bool *Value = nullptr;
        float Width = 0.0f;
        float Height = 0.0f;
        Pixel Accent{0.0f, 0.0f, 0.0f, 0.0f};
        bool Disabled = false;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 滑块
    //===----------------------------------------------------------------------===//

    template <typename T> class SliderBuilder {
      public:
        SliderBuilder(Ui &ui, u8StringView label) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Text(labelText(label)) {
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
        auto &&width(this auto &&self, Sizing value) noexcept {
            self.Options.width = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&maxWidth(this auto &&self, float value) noexcept {
            self.Options.maxWidth = value;
            return std::forward<decltype(self)>(self);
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
        SliderBuilder &valueOnLabel(bool enabled = true) noexcept {
            Placement = enabled ? ValuePlacement::InsideTrack : ValuePlacement::Hidden;
            return *this;
        }
        SliderBuilder &labelSide(LabelOptions::Side value) noexcept {
            Options.label.side = value;
            return *this;
        }
        SliderBuilder &labelWidth(Sizing value) noexcept {
            Options.label.width = value;
            return *this;
        }
        SliderBuilder &disabled(bool value = true) noexcept {
            Options.disabled = value;
            return *this;
        }
        template <class F>
            requires std::invocable<F &, Ui &>
        SliderBuilder &onChange(F &&callback) noexcept {
            Callback = Function<void(Ui &)>(std::forward<F>(callback));
            return *this;
        }
        auto changed() const noexcept -> bool { return ui.ctx().lastInteraction(Id).held; }
        auto id() const noexcept -> Id { return Id; }

        void build() noexcept;

      private:
        Ui &ui;
        Id Id;
        u8StringView Text;
        T *Value = nullptr;
        T Minimum = T{};
        T Maximum = T{};
        bool hasMaximum = false;
        WidgetOptions Options;
        SliderGrabShape Shape = SliderGrabShape::Rectangle;
        ValuePlacement Placement = ValuePlacement::InsideTrack;
        bool Thin = false;
        Function<void(Ui &)> Callback;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 文本输入
    //===----------------------------------------------------------------------===//

    class TextInputBuilder {
      public:
        TextInputBuilder(Ui &ui, u8StringView label) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Text(labelText(label)) {
            Options.width = Sizing::grow();
        }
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
        auto &&width(this auto &&self, Sizing value) noexcept {
            self.Options.width = value;
            return std::forward<decltype(self)>(self);
        }
        TextInputBuilder &disabled(bool value = true) noexcept {
            Options.disabled = value;
            return *this;
        }
        TextInputBuilder &labelSide(LabelOptions::Side value) noexcept {
            Options.label.side = value;
            return *this;
        }
        template <class F>
            requires std::invocable<F &, Ui &>
        TextInputBuilder &onCommit(F &&callback) noexcept {
            Callback = Function<void(Ui &)>(std::forward<F>(callback));
            return *this;
        }
        auto id() const noexcept -> Id { return Id; }
        auto text() const noexcept -> u8StringView {
            return u8StringView(Buffer.data(), textLength(Buffer));
        }

        void build() noexcept;

      private:
        Ui &ui;
        Id Id;
        u8StringView Text;
        Span<char8_t> Buffer;
        u8StringView Hint;
        WidgetOptions Options;
        Function<void(Ui &)> Callback;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 进度条 / 分隔线
    //===----------------------------------------------------------------------===//

    class ProgressBarBuilder {
      public:
        explicit ProgressBarBuilder(Ui &ui) noexcept : ui(ui) {
            Options.width = Sizing::grow();
        }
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
        auto &&width(this auto &&self, Sizing value) noexcept {
            self.Options.width = value;
            return std::forward<decltype(self)>(self);
        }

        void build() noexcept;

      private:
        Ui &ui;
        float Fraction = 0.0f;
        u8StringView Overlay;
        WidgetOptions Options;
        bool Built = false;
    };

    class SeparatorBuilder {
      public:
        explicit SeparatorBuilder(Ui &ui) noexcept : ui(ui) {}
        ~SeparatorBuilder() noexcept { build(); }
        SeparatorBuilder(const SeparatorBuilder &) = delete;
        SeparatorBuilder &operator=(const SeparatorBuilder &) = delete;

        void build() noexcept;

      private:
        Ui &ui;
        bool Built = false;
    };

    class SeparatorTextBuilder {
      public:
        SeparatorTextBuilder(Ui &ui, u8StringView text) noexcept : ui(ui), Text(text) {}
        ~SeparatorTextBuilder() noexcept { build(); }
        SeparatorTextBuilder(const SeparatorTextBuilder &) = delete;
        SeparatorTextBuilder &operator=(const SeparatorTextBuilder &) = delete;

        void build() noexcept;

      private:
        Ui &ui;
        u8StringView Text;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 下拉列表
    //===----------------------------------------------------------------------===//

    class ComboBuilder {
      public:
        ComboBuilder(Ui &ui, u8StringView label) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Text(labelText(label)) {
            Options.width = Sizing::grow();
        }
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
        auto &&width(this auto &&self, Sizing value) noexcept {
            self.Options.width = value;
            return std::forward<decltype(self)>(self);
        }
        ComboBuilder &disabled(bool value = true) noexcept {
            Options.disabled = value;
            return *this;
        }
        ComboBuilder &labelSide(LabelOptions::Side value) noexcept {
            Options.label.side = value;
            return *this;
        }
        auto open() const noexcept -> bool {
            return ui.ctx().persistentState().openPopup == popupId();
        }
        auto selectedIndex() const noexcept -> int { return Bound; }
        auto changed() const noexcept -> bool { return ui.ctx().lastInteraction(Id).clicked; }
        auto id() const noexcept -> Id { return Id; }
        auto popupId() const noexcept -> Id { return hashCombine(Id, ::ReZeroGui::Id(0x5C8033u)); }

        void build() noexcept;

      private:
        Ui &ui;
        Id Id;
        u8StringView Text;
        Span<const u8StringView> Items;
        int *Value = nullptr;
        int Bound = 0;
        WidgetOptions Options;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 按键绑定
    //===----------------------------------------------------------------------===//

    class KeyBindBuilder {
      public:
        KeyBindBuilder(Ui &ui, u8StringView label) noexcept
            : ui(ui), Id(ui.ctx().id(labelId(label))), Text(labelText(label)) {
            Options.width = Sizing::fit();
            Options.label.side = LabelOptions::Side::Inline;
        }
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
        auto &&width(this auto &&self, Sizing value) noexcept {
            self.Options.width = value;
            return std::forward<decltype(self)>(self);
        }
        auto &&disabled(this auto &&self, bool value = true) noexcept {
            self.Options.disabled = value;
            return std::forward<decltype(self)>(self);
        }
        auto clicked() const noexcept -> bool { return ui.ctx().lastInteraction(Id).clicked; }
        auto listening() const noexcept -> bool {
            return ui.ctx().persistentState().keyBind.listening == Id;
        }
        auto id() const noexcept -> Id { return Id; }
        auto popupId() const noexcept -> Id { return hashCombine(Id, ::ReZeroGui::Id(0x5C8034u)); }

        void build() noexcept;

      private:
        Ui &ui;
        Id Id;
        u8StringView Text;
        Input::KeyCode *Key = nullptr;
        float IconSize = 0.0f;
        WidgetOptions Options;
        Function<void(Ui &)> Callback;
        bool Built = false;
    };

    //===----------------------------------------------------------------------===//
    // 窗口
    //===----------------------------------------------------------------------===//

    class WindowScope {
      public:
        WindowScope(Context &ctx, u8StringView title) noexcept : Ctx(ctx) { Params.title = title; }
        ~WindowScope() noexcept { close(); }
        WindowScope(const WindowScope &) = delete;
        WindowScope &operator=(const WindowScope &) = delete;

        WindowScope &position(float x, float y) noexcept {
            Params.position = Vector2(x, y);
            Params.hasPosition = true;
            return *this;
        }
        WindowScope &size(float width, float height) noexcept {
            Params.size = Vector2(width, height);
            Params.hasWidth = true;
            Params.hasHeight = true;
            return *this;
        }
        WindowScope &width(float value) noexcept {
            Params.size.x = value;
            Params.hasWidth = true;
            return *this;
        }
        WindowScope &height(float value) noexcept {
            Params.size.y = value;
            Params.hasHeight = true;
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
        WindowScope &collapsed(bool value) noexcept {
            Params.hasCollapsed = true;
            Params.collapsed = value;
            return *this;
        }
        WindowScope &open(const bool *openState) noexcept {
            Params.openState = openState;
            return *this;
        }
        /// 固定在给定位置（不随用户拖动改变）。
        WindowScope &pin() noexcept {
            Params.positionMode = PositionMode::Always;
            return *this;
        }

        auto begin() noexcept -> bool {
            if (!Opened) {
                Opened = true;
                Visible = Ctx.beginWindow(Params);
            }
            return Visible;
        }
        void close() noexcept {
            if (Visible) {
                Ctx.endWindow();
                Visible = false;
            }
        }
        auto rect() const noexcept -> Rect {
            const WindowDescription *window = Ctx.findWindow(Ctx.id(labelId(Params.title)));
            return window != nullptr ? window->rect : Rect();
        }

        template <class F>
            requires std::invocable<F &, Ui &>
        void show(F &&closure) {
            if (begin()) {
                Ui ui(Ctx);
                std::invoke(std::forward<F>(closure), ui);
            }
        }

      private:
        Context &Ctx;
        WindowParams Params;
        bool Opened = false;
        bool Visible = false;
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
            ctx.persistentState().interactions.set(data->id, data->state, ctx.frame());
            if (result.clicked && data->onClick) {
                Ui ui(ctx);
                data->onClick(ui);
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
                const Pixel off = style.pixel(PixelIndex::FrameBackground);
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
            ctx.persistentState().interactions.set(data.id, data.state, ctx.frame());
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
            ctx.persistentState().interactions.set(data->id, data->state, ctx.frame());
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

    inline void CheckboxMarkBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const float side = Size > 0.0f ? Size : ui.ctx().style().fontSize;
        NodeConfig config;
        config.width = Sizing::fixed(side);
        config.height = Sizing::fixed(side);
        auto *data = detail::arenaNew<detail::MarkData>(ui.ctx().arena());
        if (data != nullptr) {
            data->kind = detail::MarkKind::Checkbox;
            data->animationId = Id;
            data->checked = Value;
            data->disabled = Disabled;
            data->accent = Accent;
            data->background = Background;
        }
        ui.ctx().newNode(config, &detail::paintToggleMark, nullptr, data);
    }

    inline void RadioMarkBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const float side = Size > 0.0f ? Size : ui.ctx().style().fontSize;
        NodeConfig config;
        config.width = Sizing::fixed(side);
        config.height = Sizing::fixed(side);
        auto *data = detail::arenaNew<detail::MarkData>(ui.ctx().arena());
        if (data != nullptr) {
            data->kind = detail::MarkKind::Radio;
            data->animationId = Id;
            data->selected = Value;
            data->option = Option;
            data->disabled = Disabled;
            data->accent = Accent;
        }
        ui.ctx().newNode(config, &detail::paintToggleMark, nullptr, data);
    }

    inline void SwitchMarkBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const Style &style = ui.ctx().style();
        const float height = Height > 0.0f ? Height : style.fontSize;
        const float width = Width > 0.0f ? Width : height * 1.8f;
        NodeConfig config;
        config.width = Sizing::fixed(width);
        config.height = Sizing::fixed(height);
        auto *data = detail::arenaNew<detail::MarkData>(ui.ctx().arena());
        if (data != nullptr) {
            data->kind = detail::MarkKind::Switch;
            data->checked = Value;
            data->disabled = Disabled;
            data->accent = Accent;
            // 指示器没有交互，但它仍需要一个身份：滑动动画就是按这个 id 存的。
            // 同一个状态被两处显示时，调用方用 ## 区分（和任何别的控件一样）。
            data->animationId = Id;
        }
        ui.ctx().newNode(config, &detail::paintToggleMark, nullptr, data);
    }

    template <typename T> void SliderBuilder<T>::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::SliderData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->id = Id;
        data->value = Value;
        data->isInteger = std::is_same_v<T, int>;
        data->minimum = static_cast<float>(Minimum);
        data->maximum = static_cast<float>(Maximum);
        data->disabled = Options.disabled;
        data->thin = Thin;
        data->shape = Shape;
        data->placement = Placement;
        data->onChange = std::move(Callback);

        NodeConfig rootConfig;
        rootConfig.axis = Options.label.side == LabelOptions::Side::Inline && !Text.empty() ? Axis::Row : Axis::Column;
        rootConfig.width = Options.width;
        rootConfig.maxWidth = Options.maxWidth;
        rootConfig.height = Sizing::fit();
        rootConfig.gap = Options.label.side == LabelOptions::Side::Inline ? style.itemInnerSpacing.x
                                                                          : style.itemInnerSpacing.y;
        rootConfig.alignY = Align::Center;
        Node &root = ui.ctx().newNode(rootConfig, nullptr, nullptr, nullptr);
        ui.ctx().pushContainer(root);

        if (!Text.empty()) {
            NodeConfig labelConfig;
            labelConfig.width = Options.label.width;
            labelConfig.height = Sizing::fit();
            labelConfig.maxWidth = Options.width.mode == Sizing::Mode::Grow ? 0.0f : 0.0f;
            if (Options.label.side == LabelOptions::Side::Inline) {
                labelConfig.width = Options.label.width.mode == Sizing::Mode::Fit
                                        ? Sizing::fixed(ui.ctx().calculateTextSize(Text).x)
                                        : Options.label.width;
            }
            Node &label = ui.ctx().textNode(Text, detail::textColor(ui.ctx(), Options.disabled), ui.ctx().font(),
                                            labelConfig.width);
            (void)label;
        }

        NodeConfig trackConfig;
        trackConfig.id = Id;
        trackConfig.width = Sizing::grow();
        trackConfig.height = Sizing::fixed(style.fontSize + style.framePadding.y * 2.0f);
        ui.ctx().newNode(trackConfig, &detail::paintSliderTrack, &detail::interactSliderTrack, data);
        ui.ctx().popContainer();
    }

    inline void TextInputBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::InputData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->id = Id;
        data->buffer = Buffer;
        data->hint = Hint;
        data->label = Text;
        data->disabled = Options.disabled;
        data->onCommit = std::move(Callback);

        NodeConfig rootConfig;
        rootConfig.axis = Options.label.side == LabelOptions::Side::Inline && !Text.empty() ? Axis::Row : Axis::Column;
        rootConfig.width = Options.width;
        rootConfig.height = Sizing::fit();
        rootConfig.gap = Options.label.side == LabelOptions::Side::Inline ? style.itemInnerSpacing.x
                                                                          : style.itemInnerSpacing.y;
        rootConfig.alignY = Align::Center;
        Node &root = ui.ctx().newNode(rootConfig, nullptr, nullptr, nullptr);
        ui.ctx().pushContainer(root);
        if (!Text.empty()) {
            ui.ctx().textNode(Text, detail::textColor(ui.ctx(), Options.disabled), ui.ctx().font(),
                              Options.label.width);
        }
        NodeConfig boxConfig;
        boxConfig.id = Id;
        boxConfig.width = Sizing::grow();
        boxConfig.height = Sizing::fixed(style.fontSize + style.framePadding.y * 2.0f);
        ui.ctx().newNode(boxConfig, &detail::paintInput, &detail::interactInput, data);
        ui.ctx().popContainer();
    }

    inline void ProgressBarBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::ProgressData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->fraction = Fraction;
        data->overlay = Overlay;
        NodeConfig config;
        config.width = Options.width;
        config.height = Sizing::fixed(style.fontSize + style.framePadding.y * 2.0f);
        ui.ctx().newNode(config, &detail::paintProgress, nullptr, data);
    }

    inline void SeparatorBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        NodeConfig config;
        config.width = Sizing::grow();
        config.height = Sizing::fixed(maximum(1.0f, ui.ctx().style().frameBorderSize));
        ui.ctx().newNode(config, &detail::paintSeparator, nullptr, nullptr);
    }

    inline void SeparatorTextBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        NodeConfig config;
        config.width = Sizing::grow();
        config.height = Sizing::fit();
        config.gap = ui.ctx().style().itemInnerSpacing.y;
        Node &root = ui.ctx().newNode(config, nullptr, nullptr, nullptr);
        ui.ctx().pushContainer(root);
        ui.ctx().textNode(Text, ui.ctx().style().pixel(PixelIndex::Text), ui.ctx().font(), Sizing::fit());
        NodeConfig lineConfig;
        lineConfig.width = Sizing::grow();
        lineConfig.height = Sizing::fixed(maximum(1.0f, ui.ctx().style().frameBorderSize));
        ui.ctx().newNode(lineConfig, &detail::paintSeparator, nullptr, nullptr);
        ui.ctx().popContainer();
    }

    inline void ComboBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::ComboData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->id = Id;
        data->popupId = popupId();
        data->items = Items;
        data->selected = Value;
        data->disabled = Options.disabled;
        Bound = Value != nullptr ? *Value : 0;
        if (!Items.empty()) {
            Bound = static_cast<int>(clampFloat(static_cast<float>(Bound), 0.0f,
                                                static_cast<float>(Items.size() - 1)));
        }

        NodeConfig rootConfig;
        rootConfig.axis = Axis::Column;
        rootConfig.width = Options.width;
        rootConfig.height = Sizing::fit();
        rootConfig.gap = style.itemInnerSpacing.y;
        Node &root = ui.ctx().newNode(rootConfig, nullptr, nullptr, nullptr);
        ui.ctx().pushContainer(root);
        if (!Text.empty()) {
            ui.ctx().textNode(Text, detail::textColor(ui.ctx(), Options.disabled), ui.ctx().font(), Options.label.width);
        }

        NodeConfig triggerConfig;
        triggerConfig.id = Id;
        triggerConfig.width = Sizing::grow();
        triggerConfig.height = Sizing::fixed(style.fontSize + style.framePadding.y * 2.0f);
        Node &trigger = ui.ctx().newNode(triggerConfig, &detail::paintComboTrigger, &detail::interactComboTrigger, data);
        (void)trigger;

        if (ui.ctx().persistentState().openPopup == popupId() && !Items.empty()) {
            Popup popup(ui, {.id = popupId(),
                             .trigger = Id,
                             .anchor = Anchor::BottomLeft,
                             .offset = {0.0f, 2.0f},
                             .matchTriggerWidth = true,
                             .maxHeight = 240.0f,
                             .padding = Padding::all(2.0f),
                             .gap = 0.0f});
            if (popup.begin()) {
                for (std::size_t index = 0; index < Items.size(); ++index) {
                    auto *rowData = detail::arenaNew<detail::ComboRowData>(ui.ctx().arena());
                    if (rowData == nullptr) {
                        continue;
                    }
                    rowData->id = hashCombine(popupId(), static_cast<::ReZeroGui::Id>(index));
                    rowData->items = Items;
                    rowData->index = static_cast<int>(index);
                    rowData->selected = Value;
                    NodeConfig rowConfig;
                    rowConfig.id = rowData->id;
                    rowConfig.width = Sizing::grow();
                    rowConfig.height = Sizing::fixed(style.fontSize + style.framePadding.y * 2.0f);
                    rowConfig.padding = {style.framePadding.x, style.framePadding.x, 0.0f, 0.0f};
                    ui.ctx().newNode(rowConfig, &detail::paintComboRow, &detail::interactComboRow, rowData);
                }
                popup.close();
            }
        }

        ui.ctx().popContainer();
    }

    inline void KeyBindBuilder::build() noexcept {
        if (Built) {
            return;
        }
        Built = true;
        const Style &style = ui.ctx().style();
        auto *data = detail::arenaNew<detail::KeyBindData>(ui.ctx().arena());
        if (data == nullptr) {
            return;
        }
        data->id = Id;
        data->popupId = popupId();
        data->key = Key;
        data->disabled = Options.disabled;
        data->onPress = std::move(Callback);

        NodeConfig rootConfig;
        rootConfig.axis = Axis::Row;
        rootConfig.width = Options.width;
        rootConfig.height = Sizing::fit();
        rootConfig.gap = style.itemInnerSpacing.x;
        rootConfig.alignY = Align::Center;
        Node &root = ui.ctx().newNode(rootConfig, nullptr, nullptr, nullptr);
        ui.ctx().pushContainer(root);
        if (!Text.empty()) {
            ui.ctx().textNode(Text, detail::textColor(ui.ctx(), Options.disabled), ui.ctx().font(), Sizing::fit());
        }
        const u8StringView name = Input::keyCodeName(Key != nullptr ? *Key : Input::KeyCode::None);
        const float triggerWidth = maximum(IconSize > 0.0f ? IconSize : style.fontSize * 1.6f,
                                           ui.ctx().calculateTextSize(name).x + style.framePadding.x * 2.0f);
        NodeConfig triggerConfig;
        triggerConfig.id = Id;
        triggerConfig.width = Sizing::fixed(triggerWidth);
        triggerConfig.height = Sizing::fixed(style.fontSize + style.framePadding.y * 2.0f);
        triggerConfig.padding = {style.framePadding.x, style.framePadding.x, 0.0f, 0.0f};
        ui.ctx().newNode(triggerConfig, &detail::paintKeyBindTrigger, &detail::interactKeyBindTrigger, data);

        if (ui.ctx().persistentState().openPopup == popupId()) {
            Popup popup(ui, {.id = popupId(),
                             .trigger = Id,
                             .anchor = Anchor::BottomLeft,
                             .offset = {0.0f, 2.0f},
                             .maxHeight = 0.0f,
                             .padding = Padding::all(style.framePadding.x),
                             .gap = style.itemInnerSpacing.y});
            if (popup.begin()) {
                ui.ctx().textNode(u8"press a key", style.pixel(PixelIndex::Text), ui.ctx().font(), Sizing::fit());
                popup.close();
            }
        }

        ui.ctx().popContainer();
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
    inline auto Ui::checkboxMark(u8StringView label, bool *value) noexcept -> CheckboxMarkBuilder {
        return CheckboxMarkBuilder(*this, label, value);
    }
    inline auto Ui::radioMark(u8StringView label, int *selected, int optionValue) noexcept -> RadioMarkBuilder {
        return RadioMarkBuilder(*this, label, selected, optionValue);
    }
    inline auto Ui::switchMark(u8StringView label, bool *value) noexcept -> SwitchMarkBuilder {
        return SwitchMarkBuilder(*this, label, value);
    }
    template <typename T> auto Ui::slider(u8StringView label) noexcept -> SliderBuilder<T> {
        return SliderBuilder<T>(*this, label);
    }
    inline auto Ui::inputText(u8StringView label) noexcept -> TextInputBuilder {
        return TextInputBuilder(*this, label);
    }
    inline auto Ui::progressBar() noexcept -> ProgressBarBuilder { return ProgressBarBuilder(*this); }
    inline auto Ui::separator() noexcept -> SeparatorBuilder { return SeparatorBuilder(*this); }
    inline auto Ui::separatorText(u8StringView text) noexcept -> SeparatorTextBuilder {
        return SeparatorTextBuilder(*this, text);
    }
    inline auto Ui::combo(u8StringView label) noexcept -> ComboBuilder { return ComboBuilder(*this, label); }
    inline auto Ui::keybind(u8StringView label) noexcept -> KeyBindBuilder { return KeyBindBuilder(*this, label); }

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

    inline ScrollArea::ScrollArea(Ui &ui, Id id, const ScrollOptions &options) noexcept : ui(ui), scrollId(id) {
        NodeConfig config;
        config.id = id;
        config.width = options.width;
        config.height = options.height;
        config.clip = true;
        Node &node = ui.ctx().newNode(config, nullptr, nullptr, nullptr);
        node.scroll = true;
        node.scrollbar = options.scrollbar;
        node.scrollId = scrollId;
        outer = &node;
    }

    inline auto ScrollArea::begin() noexcept -> bool {
        if (opened) {
            return true;
        }
        ui.ctx().pushContainer(*outer);
        NodeConfig config;
        config.axis = Axis::Column;
        config.width = Sizing::grow();
        config.height = Sizing::fit();
        config.gap = ui.ctx().style().itemSpacing.y;
        Node &node = ui.ctx().newNode(config, nullptr, nullptr, nullptr);
        inner = &node;
        ui.ctx().pushContainer(node);
        opened = true;
        return true;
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
