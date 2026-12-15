#pragma once
#include <ReZeroGui/Id.h>
#include <ReZeroGui/ReZeroLib.h>

// Flex 布局模型（Clay 风格）：
//
//   声明时只建立节点树：每个节点声明自己的 Sizing（Fit / Grow / Fixed / Percent）、
//   内边距、子元素间距和对齐方式；控件只声明"我要多大"，不计算自己在屏幕上的位置。
//
//   求解分两遍，宽和高走同一套代码（只是 Axis 不同）：
//     1. 宽度：自顶向下求出每个节点的宽；主轴上按 Fixed/Percent → Fit → Grow 分配子节点；
//     2. 高度：宽度定下来之后同样自顶向下求解（文字这时才知道该在哪换行）。
//   最后 positionSubtree() 按对齐规则把矩形写到每个节点上。
//
//   节点从 Context 的帧 arena 分配，只在当前帧有效。

namespace ReZeroGui {

    struct Context;
    struct Node;

    enum class Axis : std::uint8_t {
        Row,    // 从左到右：主轴是 x
        Column, // 从上到下：主轴是 y
    };

    /// 一个轴上的尺寸模式。
    struct Sizing {
        enum class Mode : std::uint8_t { Fit, Grow, Fixed, Percent };

        Mode mode = Mode::Fit;
        /// Fixed: 像素；Percent: 0..1；Grow / Fit 不使用。
        float value = 0.0f;

        static constexpr Sizing fit() noexcept { return {}; }
        static constexpr Sizing grow() noexcept { return {Mode::Grow, 0.0f}; }
        static constexpr Sizing fixed(float pixels) noexcept { return {Mode::Fixed, pixels}; }
        static constexpr Sizing percent(float fraction) noexcept { return {Mode::Percent, fraction}; }
    };

    enum class Align : std::uint8_t {
        Start,
        Center,
        End,
        SpaceBetween, // 只在主轴生效
    };

    /// 浮动元素的附着点（Clay 的 CLAY_ATTACH_POINT_*）。
    enum class AttachPoint : std::uint8_t {
        LeftTop,
        CenterTop,
        RightTop,
        LeftCenter,
        Center,
        RightCenter,
        LeftBottom,
        CenterBottom,
        RightBottom,
    };

    struct Padding {
        float left = 0.0f;
        float right = 0.0f;
        float top = 0.0f;
        float bottom = 0.0f;

        constexpr Padding() noexcept = default;
        constexpr Padding(float l, float r, float t, float b) noexcept
            : left(l), right(r), top(t), bottom(b) {}

        static constexpr Padding all(float value) noexcept { return {value, value, value, value}; }
        static constexpr Padding symmetric(float horizontal, float vertical) noexcept {
            return {horizontal, horizontal, vertical, vertical};
        }
    };

    struct NodeConfig {
        /// 显式身份。InvalidId 表示由 Context 按节点在树中的位置自动生成。
        Id id = InvalidId;
        Axis axis = Axis::Column;
        Sizing width = Sizing::fit();
        Sizing height = Sizing::fit();
        /// Fit / Grow 宽度上限；0 表示不限制（没有 maxHeight）。
        float maxWidth = 0.0f;
        /// 最小宽 / 高（Clay 的 CLAY_SIZING_FIT(.min = ...)）；0 表示不限制。
        float minWidth = 0.0f;
        float minHeight = 0.0f;
        /// 宽高比 = width / height。> 0 且高度是 Fit 时，高度由宽度算出来（Clay 的 aspectRatio）。
        float aspectRatio = 0.0f;
        Padding padding;
        float gap = 0.0f;
        Align alignX = Align::Start;
        Align alignY = Align::Start;
        /// 子元素超出本节点时是否裁剪。
        bool clip = false;

        /// 浮动：不参与父容器的流式排版，按 attach 规则贴到目标（父节点或 attachTo 节点）上。
        bool floating = false;
        /// 浮动的目标节点；InvalidId 表示父节点（CLAY_ATTACH_TO_PARENT）。
        Id attachTo = InvalidId;
        /// 自身哪个点对齐到目标点上（CLAY_ATTACH_POINT_* 的 element 半）。
        AttachPoint attachElement = AttachPoint::LeftTop;
        /// 目标节点上的哪个点（CLAY_ATTACH_POINT_* 的 parent 半）。
        AttachPoint attachTarget = AttachPoint::LeftTop;
        Vector2 offset{0.0f, 0.0f};
        std::int32_t zIndex = 0;
    };

    /// 一个已求解出的布局节点。
    struct Node {
        Node *parent = nullptr;
        Node *firstChild = nullptr;
        Node *lastChild = nullptr;
        Node *nextSibling = nullptr;

        NodeConfig config;

        /// 求解后的绝对矩形。
        Rect rect = Rect();
        /// 求解出的尺寸（不含位置）。
        Vector2 size = Vector2();

        /// 叶子自报的内容尺寸（文字由 Context 写；外部也可以直接塞一个固定内容尺寸）。
        /// 容器不看这两个字段：它的内在尺寸由子节点算出来。
        float intrinsicWidth = 0.0f;
        float intrinsicHeight = 0.0f;

        /// 内容的实际范围（不含 padding）；滚动容器用它算可滚动距离。
        Vector2 contentSize = Vector2();

        /// 滚动：内容超出时由 Context 在布局之后填充。
        bool scroll = false;
        bool scrollbar = true;
        Id scrollId = InvalidId;
        float scrollOffset = 0.0f;
        float scrollMax = 0.0f;

        /// 绘制与交互回调（延迟到求解之后执行）。
        void (*paint)(Context &, Node &) = nullptr;
        void (*interact)(Context &, Node &) = nullptr;
        void *data = nullptr;

        /// 文字节点：给定宽度，返回换行后的高度（宽度要等求解之后才知道）。
        float (*measureHeight)(void *user, float width) = nullptr;
        void *measureUser = nullptr;

        /// 浮动节点解析出来的附着目标（由 Context 在定位前填好）。
        Node *attachTargetNode = nullptr;

        /// 自动身份用的子节点序号（本帧有效）：第 n 个子节点得到
        /// hashCombine(父节点 id, n)。显式写 .id() 的节点不参与它的语义，
        /// 但同样占一个序号，这样结构不变时后面兄弟的身份也稳定。
        std::uint32_t autoChildCount = 0;
    };

    /// 把 \p child 追加到 \p parent 的末尾。
    inline void appendChild(Node &parent, Node &child) noexcept {
        child.parent = &parent;
        child.nextSibling = nullptr;
        if (parent.lastChild != nullptr) {
            parent.lastChild->nextSibling = &child;
        } else {
            parent.firstChild = &child;
        }
        parent.lastChild = &child;
    }

    inline float paddingWidth(const Node &node) noexcept {
        return node.config.padding.left + node.config.padding.right;
    }
    inline float paddingHeight(const Node &node) noexcept {
        return node.config.padding.top + node.config.padding.bottom;
    }

    /// 节点内容区（padding 以内）的尺寸。
    inline Vector2 contentBoxSize(const Node &node) noexcept {
        return Vector2(maximum(0.0f, node.size.x - paddingWidth(node)),
                       maximum(0.0f, node.size.y - paddingHeight(node)));
    }

    /// 节点内容区的左上角。
    inline Vector2 contentBoxMin(const Node &node) noexcept {
        return Vector2(node.rect.x + node.config.padding.left, node.rect.y + node.config.padding.top);
    }

    namespace detail {

        /// 宽 / 高两个轴走同一套求解代码，这里只做"按轴取字段"。
        inline auto sizeOf(Node &node, Axis axis) noexcept -> float & {
            return axis == Axis::Row ? node.size.x : node.size.y;
        }
        inline auto sizeOf(const Node &node, Axis axis) noexcept -> float {
            return axis == Axis::Row ? node.size.x : node.size.y;
        }
        inline auto axisValue(const Vector2 &value, Axis axis) noexcept -> float {
            return axis == Axis::Row ? value.x : value.y;
        }
        inline auto axisValue(Vector2 &value, Axis axis) noexcept -> float & {
            return axis == Axis::Row ? value.x : value.y;
        }
        inline auto sizingOf(const Node &node, Axis axis) noexcept -> const Sizing & {
            return axis == Axis::Row ? node.config.width : node.config.height;
        }
        inline auto paddingOf(const Node &node, Axis axis) noexcept -> float {
            return axis == Axis::Row ? paddingWidth(node) : paddingHeight(node);
        }
        inline auto minimumOf(const Node &node, Axis axis) noexcept -> float {
            return axis == Axis::Row ? node.config.minWidth : node.config.minHeight;
        }
        inline auto maximumOf(const Node &node, Axis axis) noexcept -> float {
            return axis == Axis::Row ? node.config.maxWidth : 0.0f;
        }
        /// 节点内容区在该轴上的尺寸。
        inline auto innerSize(const Node &node, Axis axis) noexcept -> float {
            return maximum(0.0f, sizeOf(node, axis) - paddingOf(node, axis));
        }

        /// 交叉轴（另一个轴）。
        inline constexpr auto crossAxisOf(Axis axis) noexcept -> Axis {
            return axis == Axis::Row ? Axis::Column : Axis::Row;
        }

        inline auto intrinsicSize(Node &node, Axis axis) noexcept -> float;
        inline auto preferredSize(Node &node, Axis axis) noexcept -> float;

        /// 叶子自报的内容尺寸：文字宽度、按宽高比算出的高度、外部塞进来的内容高度。
        /// 高度依赖宽度，所以必须在宽度求解之后调用。
        inline auto ownContentSize(Node &node, Axis axis) noexcept -> float {
            if (axis == Axis::Row) {
                return node.intrinsicWidth;
            }
            if (node.config.aspectRatio > 0.0f) {
                return node.size.x / node.config.aspectRatio;
            }
            if (node.measureHeight != nullptr) {
                return node.measureHeight(node.measureUser, node.size.x);
            }
            return node.intrinsicHeight;
        }

        /// 内在尺寸（内容 + padding）：容器 = 子节点主轴求和（含 gap）/ 交叉轴取最大。
        inline auto intrinsicSize(Node &node, Axis axis) noexcept -> float {
            const float padding = paddingOf(node, axis);
            const float own = ownContentSize(node, axis);
            if (own > 0.0f || node.firstChild == nullptr) {
                return own + padding;
            }
            float main = 0.0f;
            float cross = 0.0f;
            int count = 0;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                const float childSize = preferredSize(*child, axis);
                main += childSize;
                cross = maximum(cross, childSize);
                count += 1;
            }
            const float gaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);
            return (node.config.axis == axis ? main + gaps : cross) + padding;
        }

        /// 父容器测量内在尺寸时，子节点贡献的尺寸：
        /// Fixed 用固定值，Percent 未知按 0，Grow / Fit 用内在尺寸（并至少满足 min）。
        inline auto preferredSize(Node &node, Axis axis) noexcept -> float {
            const Sizing &sizing = sizingOf(node, axis);
            switch (sizing.mode) {
            case Sizing::Mode::Fixed:
                return maximum(0.0f, sizing.value);
            case Sizing::Mode::Percent:
                return 0.0f;
            default:
                return maximum(intrinsicSize(node, axis), minimumOf(node, axis));
            }
        }

        /// 求出一个节点在该轴上的尺寸。
        /// \p growFills = false 时 Grow 按内容尺寸算（滚动容器里的子节点不抢空间）。
        inline auto resolveSize(Node &node, Axis axis, float available, bool growFills = true) noexcept -> float {
            const Sizing &sizing = sizingOf(node, axis);
            float size = 0.0f;
            switch (sizing.mode) {
            case Sizing::Mode::Fixed:
                size = sizing.value;
                break;
            case Sizing::Mode::Percent:
                size = available * sizing.value;
                break;
            case Sizing::Mode::Grow:
                size = growFills ? available : intrinsicSize(node, axis);
                break;
            case Sizing::Mode::Fit:
            default:
                size = intrinsicSize(node, axis);
                // Fit 同时受可用尺寸约束：窗口里的文字因此会换行，而不是把父容器撑宽。
                if (available > 0.0f) {
                    size = minimum(size, available);
                }
                break;
            }
            if (maximumOf(node, axis) > 0.0f) {
                size = minimum(size, maximumOf(node, axis));
            }
            return maximum(0.0f, maximum(size, minimumOf(node, axis)));
        }

        inline void solveAxis(Node &node, Axis axis, float available) noexcept;

        /// 主轴分配：Fixed / Percent 先占，Fit 次之，Grow 分剩余空间。
        inline void distributeMainAxis(Node &node, Axis axis, float inner) noexcept {
            int count = 0;
            int growCount = 0;
            float fixedTotal = 0.0f;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                count += 1;
                const Sizing &sizing = sizingOf(*child, axis);
                switch (sizing.mode) {
                case Sizing::Mode::Fixed:
                    sizeOf(*child, axis) = maximum(0.0f, sizing.value);
                    fixedTotal += sizeOf(*child, axis);
                    break;
                case Sizing::Mode::Percent:
                    sizeOf(*child, axis) = maximum(0.0f, inner) * sizing.value;
                    fixedTotal += sizeOf(*child, axis);
                    break;
                case Sizing::Mode::Grow:
                    growCount += 1;
                    break;
                default:
                    break;
                }
            }
            const float gaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);
            float remaining = maximum(0.0f, inner - gaps - fixedTotal);

            // Fit：按声明顺序吃剩余空间（先到先得，不超出自己的内在尺寸）。
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating || sizingOf(*child, axis).mode != Sizing::Mode::Fit) {
                    continue;
                }
                float size = minimum(preferredSize(*child, axis), remaining);
                if (maximumOf(*child, axis) > 0.0f) {
                    size = minimum(size, maximumOf(*child, axis));
                }
                size = maximum(size, minimumOf(*child, axis));
                sizeOf(*child, axis) = size;
                remaining = maximum(0.0f, remaining - size);
            }

            if (growCount > 0) {
                const float share = remaining / static_cast<float>(growCount);
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (child->config.floating || sizingOf(*child, axis).mode != Sizing::Mode::Grow) {
                        continue;
                    }
                    float size = share;
                    if (maximumOf(*child, axis) > 0.0f) {
                        size = minimum(size, maximumOf(*child, axis));
                    }
                    sizeOf(*child, axis) = maximum(size, minimumOf(*child, axis));
                }
            }
        }

        /// 在给定的内容区尺寸内求解子节点。
        inline void solveChildren(Node &node, Axis axis, float inner) noexcept {
            if (node.firstChild == nullptr) {
                return;
            }
            // 浮动子节点不参与流式排版：尺寸相对父内容区单独求解。
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    solveAxis(*child, axis, inner);
                }
            }

            if (node.config.axis != axis) {
                // 交叉轴：每个子节点独立相对父内容尺寸求解（行里的高度 / 列里的宽度）。
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (!child->config.floating) {
                        solveAxis(*child, axis, inner);
                    }
                }
                return;
            }

            if (node.scroll && axis == Axis::Column) {
                // 滚动容器：子节点保持自然高度，超出部分交给滚动偏移。
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (child->config.floating) {
                        continue;
                    }
                    const Sizing &sizing = sizingOf(*child, axis);
                    sizeOf(*child, axis) = sizing.mode == Sizing::Mode::Fixed ? maximum(0.0f, sizing.value)
                                          : sizing.mode == Sizing::Mode::Percent
                                              ? maximum(0.0f, inner) * sizing.value
                                              : preferredSize(*child, axis);
                    solveChildren(*child, axis, innerSize(*child, axis));
                }
                return;
            }

            distributeMainAxis(node, axis, inner);
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (!child->config.floating) {
                    solveChildren(*child, axis, innerSize(*child, axis));
                }
            }
        }

        inline void solveAxis(Node &node, Axis axis, float available) noexcept {
            sizeOf(node, axis) = resolveSize(node, axis, available);
            solveChildren(node, axis, innerSize(node, axis));
        }

        /// 附着点在矩形里的相对位置（0 / 0.5 / 1）。
        inline auto attachFraction(AttachPoint point) noexcept -> Vector2 {
            constexpr float low = 0.0f;
            constexpr float middle = 0.5f;
            constexpr float high = 1.0f;
            switch (point) {
            case AttachPoint::CenterTop:
                return Vector2(middle, low);
            case AttachPoint::RightTop:
                return Vector2(high, low);
            case AttachPoint::LeftCenter:
                return Vector2(low, middle);
            case AttachPoint::Center:
                return Vector2(middle, middle);
            case AttachPoint::RightCenter:
                return Vector2(high, middle);
            case AttachPoint::LeftBottom:
                return Vector2(low, high);
            case AttachPoint::CenterBottom:
                return Vector2(middle, high);
            case AttachPoint::RightBottom:
                return Vector2(high, high);
            case AttachPoint::LeftTop:
            default:
                return Vector2(low, low);
            }
        }

        inline void positionChildren(Node &node) noexcept {
            if (node.firstChild == nullptr) {
                node.contentSize = Vector2();
                return;
            }

            const Axis mainAxis = node.config.axis;
            const Axis crossAxis = crossAxisOf(mainAxis);
            const Vector2 inner = contentBoxSize(node);
            const float mainInner = axisValue(inner, mainAxis);
            const float crossInner = axisValue(inner, crossAxis);

            int count = 0;
            float mainUsed = 0.0f;
            float crossMax = 0.0f;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                mainUsed += sizeOf(*child, mainAxis);
                crossMax = maximum(crossMax, sizeOf(*child, crossAxis));
                count += 1;
            }
            const float baseGaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);
            const float leftover = maximum(0.0f, mainInner - (mainUsed + baseGaps));

            const Align mainAlign = mainAxis == Axis::Row ? node.config.alignX : node.config.alignY;
            float startOffset = 0.0f;
            float gap = node.config.gap;
            if (mainAlign == Align::Center) {
                startOffset = leftover * 0.5f;
            } else if (mainAlign == Align::End) {
                startOffset = leftover;
            } else if (mainAlign == Align::SpaceBetween && count > 1) {
                gap += leftover / static_cast<float>(count - 1);
            }

            const Align crossAlign = crossAxis == Axis::Row ? node.config.alignX : node.config.alignY;
            const Vector2 origin = contentBoxMin(node);
            float cursor = startOffset;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                float crossOffset = 0.0f;
                if (crossAlign == Align::Center) {
                    crossOffset = (crossInner - sizeOf(*child, crossAxis)) * 0.5f;
                } else if (crossAlign == Align::End) {
                    crossOffset = crossInner - sizeOf(*child, crossAxis);
                }

                Vector2 position = origin;
                axisValue(position, mainAxis) += cursor;
                axisValue(position, crossAxis) += crossOffset;
                child->rect = Rect(position, child->size);

                // 滚动容器：子节点整体上移，再递归定位它自己的子节点。
                if (node.scroll && mainAxis == Axis::Column && node.scrollOffset != 0.0f) {
                    child->rect.y -= node.scrollOffset;
                }
                positionChildren(*child);

                cursor += sizeOf(*child, mainAxis) + gap;
            }

            // 浮动子节点：不参与流式排版，按附着点贴在目标矩形上（目标是父节点矩形，
            // 不是内容区；滚动容器里的浮动元素也不跟着内容滚）。
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (!child->config.floating) {
                    continue;
                }
                const Rect target = child->attachTargetNode != nullptr
                                        ? child->attachTargetNode->rect
                                        : Rect(node.rect.position(), node.size);
                const Vector2 anchor = target.position() + target.size() * attachFraction(child->config.attachTarget);
                const Vector2 self = child->size * attachFraction(child->config.attachElement);
                child->rect = Rect(anchor.x - self.x + child->config.offset.x,
                                   anchor.y - self.y + child->config.offset.y, child->size.x, child->size.y);
                positionChildren(*child);
            }

            node.contentSize = mainAxis == Axis::Row ? Vector2(mainUsed + baseGaps, crossMax)
                                                     : Vector2(crossMax, mainUsed + baseGaps);
        }
    } // namespace detail

    /// 求解 \p root 的尺寸（宽高、内在尺寸），不写位置。
    inline void solveSize(Node &root, Vector2 available) noexcept {
        detail::solveAxis(root, Axis::Row, available.x);
        detail::solveAxis(root, Axis::Column, available.y);
    }

    /// 把 \p root 摆在 \p origin，递归写出所有子节点的绝对矩形。
    /// 调用前必须已经 solveSize() 并设置好 scrollOffset。
    inline void positionSubtree(Node &root, Vector2 origin) noexcept {
        root.rect = Rect(origin, root.size);
        detail::positionChildren(root);
    }

    /// 节点的宽度/高度在求解之后被外部改过时，重新分配一次子节点高度。
    /// （例如固定高度的窗口：body 的高度被截到窗口高度之后，Grow 子节点要重新计算。）
    inline void refreshChildrenHeights(Node &node) noexcept {
        detail::solveChildren(node, Axis::Column, detail::innerSize(node, Axis::Column));
    }

} // namespace ReZeroGui
