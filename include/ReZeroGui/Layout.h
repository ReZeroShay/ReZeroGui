#pragma once
#include <ReZeroGui/ReZeroLib.h>
#include <ReZeroGui/Id.h>

// Flex 布局模型（Clay 风格）：
//
//   声明时只建立节点树：每个节点声明自己的 Sizing（Fit / Grow / Fixed / Percent）、
//   内边距、子元素间距和对齐方式；控件只声明"我要多大"，不计算自己在屏幕上的位置。
//
//   求解分四步：
//     1. 自底向上量出每个节点的"内在宽度"（文字不换行时的宽度、容器的子元素总宽）；
//     2. 自顶向下分配宽度（Grow 分剩余空间、Percent 取父内容区比例）；
//     3. 自底向上、按已分配的宽度量出高度（文字此时才知道该在哪换行）；
//     4. 自顶向下分配高度；
//   最后 positionSubtree() 按对齐规则把矩形写到每个节点上。
//
//   节点从 Context 的帧 arena 分配，只在当前帧有效。

namespace ReZeroGui {

    struct Context;
    struct Node;

    enum class Axis : std::uint8_t {
        Row,    // 从左到右
        Column, // 从上到下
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
        SpaceBetween,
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
        /// 可选：控件身份，用于命中测试与弹窗锚点查询。
        Id id = InvalidId;
        Axis axis = Axis::Column;
        Sizing width = Sizing::fit();
        Sizing height = Sizing::fit();
        /// Fit / Grow 宽度上限；0 表示不限制。
        float maxWidth = 0.0f;
        /// 最小宽度 / 高度（Clay 的 CLAY_SIZING_FIT(.min = ...)）；0 表示不限制。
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

        /// 分配阶段得到的尺寸。
        Vector2 size = Vector2();

        /// 内在尺寸（未换行文字 / 子元素总尺寸）。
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

        /// 文字节点：给定宽度，返回换行后的高度。
        float (*measureHeight)(void *user, float width) = nullptr;
        void *measureUser = nullptr;

        /// 浮动节点解析出来的附着目标（由 Context 在定位前填好）。
        Node *attachTargetNode = nullptr;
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

        inline float intrinsicWidthOf(Node &node) noexcept;
        inline float intrinsicHeightOf(Node &node) noexcept;

        /// 父容器测量内在尺寸时，子节点贡献的宽度：
        /// Fixed 用固定值，Percent 未知按 0，Grow / Fit 用内在宽度（并至少满足 minWidth）。
        inline float preferredWidth(Node &node) noexcept {
            switch (node.config.width.mode) {
            case Sizing::Mode::Fixed:
                return maximum(0.0f, node.config.width.value);
            case Sizing::Mode::Percent:
                return 0.0f;
            default:
                return maximum(intrinsicWidthOf(node), node.config.minWidth);
            }
        }

        inline float preferredHeight(Node &node) noexcept {
            switch (node.config.height.mode) {
            case Sizing::Mode::Fixed:
                return maximum(0.0f, node.config.height.value);
            case Sizing::Mode::Percent:
                return 0.0f;
            default:
                return maximum(intrinsicHeightOf(node), node.config.minHeight);
            }
        }

        inline float intrinsicWidthOf(Node &node) noexcept {
            if (node.intrinsicWidth > 0.0f) {
                return node.intrinsicWidth + paddingWidth(node);
            }
            if (node.firstChild == nullptr) {
                return paddingWidth(node);
            }
            float main = 0.0f;
            float cross = 0.0f;
            int count = 0;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                const float width = preferredWidth(*child);
                main += width;
                cross = maximum(cross, width);
                count += 1;
            }
            const float gaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);
            const float content = node.config.axis == Axis::Row ? main + gaps : cross;
            return content + paddingWidth(node);
        }

        /// 高度依赖宽度（文字换行 / 宽高比），所以必须先把宽度分配完再调用。
        inline float intrinsicHeightOf(Node &node) noexcept {
            if (node.config.aspectRatio > 0.0f) {
                node.intrinsicHeight = node.size.x / node.config.aspectRatio;
                return node.intrinsicHeight + paddingHeight(node);
            }
            if (node.measureHeight != nullptr) {
                node.intrinsicHeight = node.measureHeight(node.measureUser, node.size.x);
                return node.intrinsicHeight + paddingHeight(node);
            }
            if (node.firstChild == nullptr) {
                return node.intrinsicHeight + paddingHeight(node);
            }
            float main = 0.0f;
            float cross = 0.0f;
            int count = 0;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                const float height = preferredHeight(*child);
                main += height;
                cross = maximum(cross, height);
                count += 1;
            }
            const float gaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);
            const float content = node.config.axis == Axis::Column ? main + gaps : cross;
            return content + paddingHeight(node);
        }

        inline float resolveWidth(Node &node, float availableWidth) noexcept {
            float width = 0.0f;
            switch (node.config.width.mode) {
            case Sizing::Mode::Fixed:
                width = node.config.width.value;
                break;
            case Sizing::Mode::Percent:
                width = availableWidth * node.config.width.value;
                break;
            case Sizing::Mode::Grow:
                width = availableWidth;
                break;
            case Sizing::Mode::Fit:
            default:
                width = intrinsicWidthOf(node);
                // Fit 同时受可用宽度约束：窗口里的文字因此会换行，而不是把父容器撑宽。
                if (availableWidth > 0.0f) {
                    width = minimum(width, availableWidth);
                }
                break;
            }
            if (node.config.maxWidth > 0.0f) {
                width = minimum(width, node.config.maxWidth);
            }
            width = maximum(width, node.config.minWidth);
            return maximum(0.0f, width);
        }

        inline float resolveHeight(Node &node, float availableHeight) noexcept {
            float height = 0.0f;
            switch (node.config.height.mode) {
            case Sizing::Mode::Fixed:
                height = node.config.height.value;
                break;
            case Sizing::Mode::Percent:
                height = availableHeight * node.config.height.value;
                break;
            case Sizing::Mode::Grow:
                height = availableHeight;
                break;
            case Sizing::Mode::Fit:
            default:
                height = intrinsicHeightOf(node);
                if (availableHeight > 0.0f) {
                    height = minimum(height, availableHeight);
                }
                break;
            }
            height = maximum(height, node.config.minHeight);
            return maximum(0.0f, height);
        }

        inline void assignWidths(Node &node, float availableWidth) noexcept;
        inline void assignChildrenWidths(Node &node, float innerWidth) noexcept;

        /// 浮动子节点不参与流式排版，宽度相对父内容区单独求解（Grow = 整个内容宽度）。
        inline void assignFloatingChildWidths(Node &node, float innerWidth) noexcept {
            const float available = maximum(0.0f, innerWidth);
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (!child->config.floating) {
                    continue;
                }
                switch (child->config.width.mode) {
                case Sizing::Mode::Fixed:
                    child->size.x = maximum(0.0f, child->config.width.value);
                    break;
                case Sizing::Mode::Percent:
                    child->size.x = available * child->config.width.value;
                    break;
                case Sizing::Mode::Grow:
                    child->size.x = available;
                    break;
                default:
                    child->size.x = minimum(intrinsicWidthOf(*child), available);
                    break;
                }
                if (child->config.maxWidth > 0.0f) {
                    child->size.x = minimum(child->size.x, child->config.maxWidth);
                }
                child->size.x = maximum(child->size.x, child->config.minWidth);
                assignChildrenWidths(*child, contentBoxSize(*child).x);
            }
        }

        /// 在 \p innerWidth 内分配子节点的宽度，并按 Row/Column 语义处理。
        inline void assignChildrenWidths(Node &node, float innerWidth) noexcept {
            if (node.firstChild == nullptr) {
                return;
            }

            assignFloatingChildWidths(node, innerWidth);

            if (node.config.axis == Axis::Column) {
                // 列：交叉轴，每个子节点独立相对父内容宽度求解。
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (child->config.floating) {
                        continue;
                    }
                    assignWidths(*child, innerWidth);
                }
                return;
            }

            // 行：固定 / 百分比先占，Fit 次之，Grow 分剩余。
            int count = 0;
            float fixedTotal = 0.0f;
            int growCount = 0;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                count += 1;
                switch (child->config.width.mode) {
                case Sizing::Mode::Fixed:
                    child->size.x = maximum(0.0f, child->config.width.value);
                    fixedTotal += child->size.x;
                    break;
                case Sizing::Mode::Percent:
                    child->size.x = maximum(0.0f, innerWidth) * child->config.width.value;
                    fixedTotal += child->size.x;
                    break;
                case Sizing::Mode::Grow:
                    growCount += 1;
                    break;
                default:
                    break;
                }
            }
            const float gaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);

            float remaining = maximum(0.0f, innerWidth - gaps - fixedTotal);
            float fitTotal = 0.0f;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating || child->config.width.mode != Sizing::Mode::Fit) {
                    continue;
                }
                child->size.x = minimum(preferredWidth(*child), remaining);
                if (child->config.maxWidth > 0.0f) {
                    child->size.x = minimum(child->size.x, child->config.maxWidth);
                }
                // 最小宽度在本函数里也要生效：resolveWidth() 只管父节点自己。
                child->size.x = maximum(child->size.x, child->config.minWidth);
                remaining = maximum(0.0f, remaining - child->size.x);
                fitTotal += child->size.x;
            }

            if (growCount > 0) {
                const float share = maximum(0.0f, remaining) / static_cast<float>(growCount);
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (child->config.floating) {
                        continue;
                    }
                    if (child->config.width.mode == Sizing::Mode::Grow) {
                        child->size.x = share;
                        if (child->config.maxWidth > 0.0f) {
                            child->size.x = minimum(child->size.x, child->config.maxWidth);
                        }
                        child->size.x = maximum(child->size.x, child->config.minWidth);
                    }
                }
            }

            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                assignChildrenWidths(*child, contentBoxSize(*child).x);
            }
        }

        inline void assignWidths(Node &node, float availableWidth) noexcept {
            node.size.x = resolveWidth(node, availableWidth);
            assignChildrenWidths(node, contentBoxSize(node).x);
        }

        /// 高度：先给每个节点量出内在高度（此时宽度已定），再分配。
        inline void measureHeights(Node &node) noexcept {
            if (node.config.aspectRatio > 0.0f) {
                node.intrinsicHeight = node.size.x / node.config.aspectRatio;
                return;
            }
            if (node.measureHeight != nullptr) {
                node.intrinsicHeight = node.measureHeight(node.measureUser, node.size.x);
                return;
            }
            float main = 0.0f;
            float cross = 0.0f;
            int count = 0;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                measureHeights(*child);
                if (child->config.floating) {
                    continue;
                }
                const float height = preferredHeight(*child);
                main += height;
                cross = maximum(cross, height);
                count += 1;
            }
            const float gaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);
            const float content = node.config.axis == Axis::Column ? main + gaps : cross;
            node.intrinsicHeight = content + paddingHeight(node);
        }

        inline void assignHeights(Node &node, float availableHeight) noexcept;
        inline void assignChildrenHeights(Node &node, float innerHeight) noexcept;

        /// 浮动子节点不参与流式排版，高度相对父内容区单独求解（Grow = 整个内容高度）。
        inline void assignFloatingChildHeights(Node &node, float innerHeight) noexcept {
            const float available = maximum(0.0f, innerHeight);
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (!child->config.floating) {
                    continue;
                }
                switch (child->config.height.mode) {
                case Sizing::Mode::Fixed:
                    child->size.y = maximum(0.0f, child->config.height.value);
                    break;
                case Sizing::Mode::Percent:
                    child->size.y = available * child->config.height.value;
                    break;
                case Sizing::Mode::Grow:
                    child->size.y = available;
                    break;
                default:
                    child->size.y = minimum(preferredHeight(*child), available);
                    break;
                }
                child->size.y = maximum(child->size.y, child->config.minHeight);
                assignChildrenHeights(*child, contentBoxSize(*child).y);
            }
        }

        inline void assignChildrenHeights(Node &node, float innerHeight) noexcept {
            if (node.firstChild == nullptr) {
                return;
            }

            assignFloatingChildHeights(node, innerHeight);

            if (node.scroll && node.config.axis == Axis::Column) {
                // 滚动容器：子节点保持自己的自然高度，超出部分交给偏移量。
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (child->config.floating) {
                        continue;
                    }
                    switch (child->config.height.mode) {
                    case Sizing::Mode::Fixed:
                        child->size.y = maximum(0.0f, child->config.height.value);
                        break;
                    case Sizing::Mode::Percent:
                        child->size.y = maximum(0.0f, innerHeight) * child->config.height.value;
                        break;
                    default:
                        child->size.y = preferredHeight(*child);
                        break;
                    }
                    assignChildrenHeights(*child, contentBoxSize(*child).y);
                }
                return;
            }

            if (node.config.axis == Axis::Row) {
                // 行：交叉轴，Grow 填满父高，其余独立求解。
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (child->config.floating) {
                        continue;
                    }
                    assignHeights(*child, innerHeight);
                }
                return;
            }

            // 列：固定 / 百分比先占，Fit 次之，Grow 分剩余。
            int count = 0;
            float fixedTotal = 0.0f;
            int growCount = 0;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                count += 1;
                switch (child->config.height.mode) {
                case Sizing::Mode::Fixed:
                    child->size.y = maximum(0.0f, child->config.height.value);
                    fixedTotal += child->size.y;
                    break;
                case Sizing::Mode::Percent:
                    child->size.y = maximum(0.0f, innerHeight) * child->config.height.value;
                    fixedTotal += child->size.y;
                    break;
                case Sizing::Mode::Grow:
                    growCount += 1;
                    break;
                default:
                    break;
                }
            }
            const float gaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);

            float remaining = maximum(0.0f, innerHeight - gaps - fixedTotal);
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating || child->config.height.mode != Sizing::Mode::Fit) {
                    continue;
                }
                child->size.y = minimum(preferredHeight(*child), remaining);
                // 最小高度同理：列里的 Fit 子节点也要满足自己的 minHeight。
                child->size.y = maximum(child->size.y, child->config.minHeight);
                remaining = maximum(0.0f, remaining - child->size.y);
            }

            if (growCount > 0) {
                const float share = maximum(0.0f, remaining) / static_cast<float>(growCount);
                for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                    if (child->config.floating) {
                        continue;
                    }
                    if (child->config.height.mode == Sizing::Mode::Grow) {
                        child->size.y = share;
                        child->size.y = maximum(child->size.y, child->config.minHeight);
                    }
                }
            }

            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                assignChildrenHeights(*child, contentBoxSize(*child).y);
            }
        }

        inline void assignHeights(Node &node, float availableHeight) noexcept {
            node.size.y = resolveHeight(node, availableHeight);
            assignChildrenHeights(node, contentBoxSize(node).y);
        }

        inline Align mainAxisAlign(const Node &node) noexcept {
            return node.config.axis == Axis::Row ? node.config.alignX : node.config.alignY;
        }

        inline Align crossAxisAlign(const Node &node) noexcept {
            return node.config.axis == Axis::Row ? node.config.alignY : node.config.alignX;
        }

        /// 目标矩形上的附着点位置。
        inline Vector2 attachPointPosition(const Rect &rect, AttachPoint point) noexcept {
            switch (point) {
            case AttachPoint::CenterTop:
                return Vector2(rect.x + rect.width * 0.5f, rect.y);
            case AttachPoint::RightTop:
                return Vector2(rect.maxX(), rect.y);
            case AttachPoint::LeftCenter:
                return Vector2(rect.x, rect.y + rect.height * 0.5f);
            case AttachPoint::Center:
                return rect.center();
            case AttachPoint::RightCenter:
                return Vector2(rect.maxX(), rect.y + rect.height * 0.5f);
            case AttachPoint::LeftBottom:
                return Vector2(rect.x, rect.maxY());
            case AttachPoint::CenterBottom:
                return Vector2(rect.x + rect.width * 0.5f, rect.maxY());
            case AttachPoint::RightBottom:
                return Vector2(rect.maxX(), rect.maxY());
            case AttachPoint::LeftTop:
            default:
                return rect.position();
            }
        }

        /// 浮动元素自身对齐点相对它左上角的偏移。
        inline Vector2 attachSelfOffset(AttachPoint point, Vector2 size) noexcept {
            switch (point) {
            case AttachPoint::CenterTop:
                return Vector2(size.x * 0.5f, 0.0f);
            case AttachPoint::RightTop:
                return Vector2(size.x, 0.0f);
            case AttachPoint::LeftCenter:
                return Vector2(0.0f, size.y * 0.5f);
            case AttachPoint::Center:
                return Vector2(size.x * 0.5f, size.y * 0.5f);
            case AttachPoint::RightCenter:
                return Vector2(size.x, size.y * 0.5f);
            case AttachPoint::LeftBottom:
                return Vector2(0.0f, size.y);
            case AttachPoint::CenterBottom:
                return Vector2(size.x * 0.5f, size.y);
            case AttachPoint::RightBottom:
                return Vector2(size.x, size.y);
            case AttachPoint::LeftTop:
            default:
                return Vector2();
            }
        }

        inline void positionChildren(Node &node) noexcept {
            if (node.firstChild == nullptr) {
                node.contentSize = Vector2();
                return;
            }

            const Vector2 inner = contentBoxSize(node);
            const float mainInner = node.config.axis == Axis::Row ? inner.x : inner.y;
            const float crossInner = node.config.axis == Axis::Row ? inner.y : inner.x;

            int count = 0;
            float mainUsed = 0.0f;
            float crossMax = 0.0f;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                const float childMain = node.config.axis == Axis::Row ? child->size.x : child->size.y;
                const float childCross = node.config.axis == Axis::Row ? child->size.y : child->size.x;
                mainUsed += childMain;
                crossMax = maximum(crossMax, childCross);
                count += 1;
            }
            const float baseGaps = node.config.gap * static_cast<float>(count > 1 ? count - 1 : 0);
            const float totalMain = mainUsed + baseGaps;
            const float leftover = maximum(0.0f, mainInner - totalMain);
            const Align mainAlign = mainAxisAlign(node);
            float startOffset = 0.0f;
            float gap = node.config.gap;
            if (mainAlign == Align::Center) {
                startOffset = leftover * 0.5f;
            } else if (mainAlign == Align::End) {
                startOffset = leftover;
            } else if (mainAlign == Align::SpaceBetween && count > 1) {
                gap += leftover / static_cast<float>(count - 1);
            }

            float cursor = startOffset;
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (child->config.floating) {
                    continue;
                }
                const float childMain = node.config.axis == Axis::Row ? child->size.x : child->size.y;
                const float childCross = node.config.axis == Axis::Row ? child->size.y : child->size.x;
                float crossOffset = 0.0f;
                switch (crossAxisAlign(node)) {
                case Align::Center:
                    crossOffset = (crossInner - childCross) * 0.5f;
                    break;
                case Align::End:
                    crossOffset = crossInner - childCross;
                    break;
                default:
                    break;
                }

                const Vector2 origin = contentBoxMin(node);
                if (node.config.axis == Axis::Row) {
                    child->rect = Rect(origin.x + cursor, origin.y + crossOffset, child->size.x, child->size.y);
                } else {
                    child->rect = Rect(origin.x + crossOffset, origin.y + cursor, child->size.x, child->size.y);
                }

                // 滚动容器：子节点整体上移，再递归定位它自己的子节点。
                if (node.scroll && node.config.axis == Axis::Column && node.scrollOffset != 0.0f) {
                    child->rect.y -= node.scrollOffset;
                }
                positionChildren(*child);

                cursor += childMain + gap;
            }

            // 浮动子节点：不参与流式排版，按附着点贴在目标矩形上（目标是父节点矩形，
            // 不是内容区；滚动容器里的浮动元素也不跟着内容滚）。
            for (Node *child = node.firstChild; child != nullptr; child = child->nextSibling) {
                if (!child->config.floating) {
                    continue;
                }
                Rect target = Rect(node.rect.position(), node.size);
                if (child->attachTargetNode != nullptr) {
                    target = child->attachTargetNode->rect;
                }
                const Vector2 anchor = attachPointPosition(target, child->config.attachTarget);
                const Vector2 self = attachSelfOffset(child->config.attachElement, child->size);
                child->rect = Rect(anchor.x - self.x + child->config.offset.x,
                                   anchor.y - self.y + child->config.offset.y, child->size.x, child->size.y);
                positionChildren(*child);
            }

            node.contentSize = node.config.axis == Axis::Row
                                   ? Vector2(mainUsed + baseGaps, crossMax)
                                   : Vector2(crossMax, mainUsed + baseGaps);
        }
    } // namespace detail

    /// 求解 \p root 的尺寸（宽高、内在尺寸），不写位置。
    inline void solveSize(Node &root, Vector2 available) noexcept {
        detail::assignWidths(root, available.x);
        detail::measureHeights(root);
        detail::assignHeights(root, available.y);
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
        detail::assignChildrenHeights(node, contentBoxSize(node).y);
    }

} // namespace ReZeroGui
