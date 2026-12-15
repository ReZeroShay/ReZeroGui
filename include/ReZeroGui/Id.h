#pragma once
#include <ReZeroGui/ReZeroLib.h>

namespace ReZeroGui {
    // 控件的唯一标识符。
    //
    // 控件每帧重新创建，跨帧需要保留的状态（动画、焦点、滚动、弹窗、鼠标属主等）
    // 都按 Id 索引，因此 Id 必须稳定，但和控件的显示内容无关。
    //
    // 身份有两种来源：
    //   * 显式身份：控件写 .id("name")（或直接用 Id），标签文本不再参与 Id；
    //   * 结构化身份：没写显式身份时，按"父节点 + 在兄弟中的序号"自动生成，
    //     改显示文本不会丢状态，但增删同级节点会改变后面节点的身份。
    //
    // 需要被外部引用的节点（弹窗锚点、attachTo、测试里 findNode）用显式身份；
    // 其余控件直接用自动身份即可。
    using Id = std::uint32_t;
    // 无效控件 ID。
    constexpr Id InvalidId = std::numeric_limits<Id>::max();
} // namespace ReZeroGui
