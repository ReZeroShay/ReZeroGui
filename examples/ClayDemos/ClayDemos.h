#pragma once
#include <ReZeroGui/ReZeroGui.h>
#include <cstdio>
#include <iterator>

#include "ClayDemosAssets.h"
#include "ClayDemosContent.h"

// Clay 示例的 ReZeroGui 移植版。
//
// Clay 的 examples/ 里有很多目录，但去掉后端/platform 之后，真正的布局只有下面这些；
// 其余的（GLES3 / SDL2 / SDL3 / sokol / raylib / win32_gdi / introducing / simple）
// 都是在不同后端上复用同一套 video demo，playdate 是它的缩小版，multi-context 是
// 宿主层把同一套布局画两遍。这里按"布局"而不是"后端目录"来移植。

namespace ClayDemos {

    using namespace ReZeroGui;

    inline const Pixel COLOR_LIGHT = Pixel::fromBytes(224, 215, 210);
    inline const Pixel COLOR_RED = Pixel::fromBytes(168, 66, 28);
    inline const Pixel COLOR_ORANGE = Pixel::fromBytes(225, 138, 50);
    inline const Pixel COLOR_BLUE = Pixel::fromBytes(111, 173, 162);
    inline const Pixel COLOR_DARK = Pixel::fromBytes(43, 41, 51);
    inline const Pixel COLOR_PANEL = Pixel::fromBytes(90, 90, 90);
    inline const Pixel COLOR_WHITE = Pixel::fromBytes(255, 255, 255);
    inline const Pixel COLOR_BLACK = Pixel::fromBytes(0, 0, 0);
    /// Clay video demo 的 header 按钮底（140,140,140）和 sidebar 选中 / 悬停底（120,120,120）。
    inline const Pixel COLOR_HEADER_BUTTON = Pixel::fromBytes(140, 140, 140);
    inline const Pixel COLOR_SELECTED = Pixel::fromBytes(120, 120, 120);

    struct Document {
        u8StringView title;
        u8StringView body;
    };

    inline const Document Documents[] = {
        {u8"Squirrels",
         u8"The Secret Life of Squirrels: Nature's Clever Acrobats\nSquirrels are often overlooked creatures, "
         u8"dismissed as mere park inhabitants or backyard nuisances. Yet, beneath their fluffy tails and twitching "
         u8"noses lies an intricate world of cunning, agility, and surviva]l tactics that are nothing short of "
         u8"fascinating. As one of the most common mammals in North America, squirrels have adapted to a wide range of "
         u8"environments from bustling urban centers to tranquil forests and have developed a variety of unique "
         u8"behaviors that continue to intrigue scientists and nature enthusiasts alike.\n\nMaster Tree Climbers\nAt "
         u8"the heart of a squirrel's skill set is its impressive ability to navigate trees with ease. Whether they're "
         u8"darting from branch to branch or leaping across wide gaps, squirrels possess an innate talent for "
         u8"acrobatics. Their powerful hind legs, which are longer than their front legs, give them remarkable jumping "
         u8"power. With a tail that acts as a counterbalance, squirrels can leap distances of up to ten times the "
         u8"length of their body, making them some of the best aerial acrobats in the animal kingdom.\nBut it's not "
         u8"just their agility that makes them exceptional climbers. Squirrels' sharp, curved claws allow them to grip "
         u8"tree bark with precision, while the soft pads on their feet provide traction on slippery surfaces. Their "
         u8"ability to run at high speeds and scale vertical trunks with ease is a testament to the evolutionary "
         u8"adaptations that have made them so successful in their arboreal habitats.\n\nFood Hoarders "
         u8"Extraordinaire\nSquirrels are often seen frantically gathering nuts, seeds, and even fungi in preparation "
         u8"for winter. While this behavior may seem like instinctual hoarding, it is actually a survival strategy "
         u8"that has been honed over millions of years. Known as \"scatter hoarding,\" squirrels store their food in a "
         u8"variety of hidden locations, often burying it deep in the soil or stashing it in hollowed-out tree "
         u8"trunks.\nInterestingly, squirrels have an incredible memory for the locations of their caches. Research "
         u8"has shown that they can remember thousands of hiding spots, often returning to them months later when food "
         u8"is scarce. However, they don't always recover every stash some forgotten caches eventually sprout into new "
         u8"trees, contributing to forest regeneration. This unintentional role as forest gardeners highlights the "
         u8"ecological importance of squirrels in their ecosystems.\n\nThe Great Squirrel Debate: Urban vs. "
         u8"Wild\nWhile squirrels are most commonly associated with rural or wooded areas, their adaptability has "
         u8"allowed them to thrive in urban environments as well. In cities, squirrels have become adept at finding "
         u8"food sources in places like parks, streets, and even garbage cans. However, their urban counterparts face "
         u8"unique challenges, including traffic, predators, and the lack of natural shelters. Despite these "
         u8"obstacles, squirrels in urban areas are often observed using human infrastructure such as buildings, "
         u8"bridges, and power lines as highways for their acrobatic escapades.\nThere is, however, a growing concern "
         u8"regarding the impact of urban life on squirrel populations. Pollution, deforestation, and the loss of "
         u8"natural habitats are making it more difficult for squirrels to find adequate food and shelter. As a "
         u8"result, conservationists are focusing on creating squirrel-friendly spaces within cities, with the goal of "
         u8"ensuring these resourceful creatures continue to thrive in both rural and urban landscapes.\n\nA Symbol of "
         u8"Resilience\nIn many cultures, squirrels are symbols of resourcefulness, adaptability, and preparation. "
         u8"Their ability to thrive in a variety of environments while navigating challenges with agility and grace "
         u8"serves as a reminder of the resilience inherent in nature. Whether you encounter them in a quiet forest, a "
         u8"city park, or your own backyard, squirrels are creatures that never fail to amaze with their endless "
         u8"energy and ingenuity.\nIn the end, squirrels may be small, but they are mighty in their ability to survive "
         u8"and thrive in a world that is constantly changing. So next time you spot one hopping across a branch or "
         u8"darting across your lawn, take a moment to appreciate the remarkable acrobat at work a true marvel of the "
         u8"natural world.\n"},
        {u8"Lorem Ipsum",
         u8"Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor incididunt ut labore et "
         u8"dolore magna aliqua. Ut enim ad minim veniam, quis nostrud exercitation ullamco laboris nisi ut aliquip ex "
         u8"ea commodo consequat. Duis aute irure dolor in reprehenderit in voluptate velit esse cillum dolore eu "
         u8"fugiat nulla pariatur. Excepteur sint occaecat cupidatat non proident, sunt in culpa qui officia deserunt "
         u8"mollit anim id est laborum."},
        {u8"Vacuum Instructions",
         u8"Chapter 3: Getting Started - Unpacking and Setup\n\nCongratulations on your new SuperClean Pro 5000 vacuum "
         u8"cleaner! In this section, we will guide you through the simple steps to get your vacuum up and running. "
         u8"Before you begin, please ensure that you have all the components listed in the \"Package Contents\" "
         u8"section on page 2.\n\n1. Unboxing Your Vacuum\nCarefully remove the vacuum cleaner from the box. Avoid "
         u8"using sharp objects that could damage the product. Once removed, place the unit on a flat, stable surface "
         u8"to proceed with the setup. Inside the box, you should find:\n\n    The main vacuum unit\n    A telescoping "
         u8"extension wand\n    A set of specialized cleaning tools (crevice tool, upholstery brush, etc.)\n    A "
         u8"reusable dust bag (if applicable)\n    A power cord with a 3-prong plug\n    A set of quick-start "
         u8"instructions\n\n2. Assembling Your Vacuum\nBegin by attaching the extension wand to the main body of the "
         u8"vacuum cleaner. Line up the connectors and twist the wand into place until you hear a click. Next, select "
         u8"the desired cleaning tool and firmly attach it to the wand's end, ensuring it is securely locked "
         u8"in.\n\nFor models that require a dust bag, slide the bag into the compartment at the back of the vacuum, "
         u8"making sure it is properly aligned with the internal mechanism. If your vacuum uses a bagless system, "
         u8"ensure the dust container is correctly seated and locked in place before use.\n\n3. Powering On\nTo start "
         u8"the vacuum, plug the power cord into a grounded electrical outlet. Once plugged in, locate the power "
         u8"switch, usually positioned on the side of the handle or body of the unit, depending on your model. Press "
         u8"the switch to the \"On\" position, and you should hear the motor begin to hum. If the vacuum does not "
         u8"power on, check that the power cord is securely plugged in, and ensure there are no blockages in the power "
         u8"switch.\n\nNote: Before first use, ensure that the vacuum filter (if your model has one) is properly "
         u8"installed. If unsure, refer to \"Section 5: Maintenance\" for filter installation instructions."},
        {u8"Article 4", u8"Article 4"},
        {u8"Article 5", u8"Article 5"},
    };

    struct DemoState {
        int selected = 0;
        int document = 0;
        bool fileMenu = false;
        /// 上一帧 File 按钮的悬停回调结果（按钮悬停每帧写 true，声明期消费并清空）。
        bool fileHovered = false;
        float time = 0.0f;

        // Settings demo
        int colorMode = 0;
        bool showBorders = true;
        float scrollSpeed = 1.0f;
        float volume = 0.6f;
    };

    inline DemoState State;

    namespace Detail {

        inline auto spacer(Ui &ui, Sizing width = Sizing::grow(), float height = 0.0f) -> Box {
            return ui.column({.width = width, .height = height > 0.0f ? Sizing::fixed(height) : Sizing::fit()});
        }

        inline auto card(Ui &ui, Pixel color, Padding padding, float gap) -> Box {
            return ui.column({.width = Sizing::grow(), .padding = padding, .gap = gap},
                             {.background = true, .color = color});
        }

        /// Clay 的 RenderHeaderButton：灰底、圆角 5、内边距 {16,16,8,8}、白字。
        /// 临时对象在整条语句结束时 build，所以按钮的先后顺序就是语句顺序。
        inline void headerButton(Ui &ui, u8StringView label) {
            ui.button(label)
                .frame({.background = true, .color = COLOR_HEADER_BUTTON, .rounding = 5.0f})
                .padding({16.0f, 16.0f, 8.0f, 8.0f})
                .textColor(COLOR_WHITE);
        }

        /// Clay 的 RenderDropdownMenuItem：没有底色，只有 16 的内边距和白字。
        inline void dropdownItem(Ui &ui, u8StringView label) {
            ui.button(label).width(Sizing::grow()).frame({}).padding(Padding::all(16.0f)).textColor(COLOR_WHITE);
        }

    } // namespace Detail

    //===----------------------------------------------------------------------===//
    // 1. shared-layouts/clay-video-demo.c
    //===----------------------------------------------------------------------===//

    inline void drawVideoDemo(Ui &ui) {
        auto outer =
            ui.column({.width = Sizing::grow(), .height = Sizing::grow(), .padding = Padding::all(16.0f), .gap = 16.0f},
                      {.background = true, .color = COLOR_DARK});

        // HeaderBar：File / Edit 靠左，Upload / Media / Support 靠右，中间是 grow 占位。
        {
            // 读取上一帧的悬停回调结果，并清空给本帧帧末的 onHover 重新写入。
            const bool fileHovered = State.fileHovered;
            State.fileHovered = false;
            auto header = ui.row({.width = Sizing::grow(),
                                  .height = Sizing::fixed(60.0f),
                                  .padding = {16.0f, 16.0f, 0.0f, 0.0f},
                                  .gap = 16.0f,
                                  .alignY = Align::Center},
                                 {.background = true, .color = COLOR_PANEL, .rounding = 8.0f});

            // File 必须在这里就建出来：它的 id 是下拉菜单的锚点。先存进一个 ButtonBuilder
            // 变量的话，build 会推迟到作用域结束，按钮就会跑到行尾去（Clay 里它是第一个）。
            const Id fileId = ui.ctx().id(u8"file");
            ui.button(u8"File")
                .id(fileId)
                .frame({.background = true, .color = COLOR_HEADER_BUTTON, .rounding = 5.0f})
                .padding({16.0f, 16.0f, 8.0f, 8.0f})
                .textColor(COLOR_WHITE)
                .onHover([](Ui &) { State.fileHovered = true; });
            Detail::headerButton(ui, u8"Edit");
            Detail::spacer(ui);
            Detail::headerButton(ui, u8"Upload");
            Detail::headerButton(ui, u8"Media");
            Detail::headerButton(ui, u8"Support");

            // FileMenu：Clay 是悬停展开的，挂在按钮左下角、留 8px 间隙。只要指针还在按钮上，
            // 或者还在面板（连同那条缝）里，就保持展开；离开即收起。
            const Id menuId = ui.ctx().id(u8"fileMenu");
            const Vector2 mouse = ui.ctx().io().currentMousePosition();
            const Rect menuRect = ui.ctx().popupRect(menuId);
            const Rect menuHoverArea(menuRect.x, menuRect.y - 8.0f, menuRect.width, menuRect.height + 8.0f);
            State.fileMenu = fileHovered || (menuRect.height > 0.0f && menuHoverArea.contains(mouse));

            Popup menu(ui, {.id = menuId,
                            .trigger = fileId,
                            .anchor = Anchor::BottomLeft,
                            .offset = {0.0f, 8.0f},
                            .modal = false,
                            .open = &State.fileMenu,
                            .padding = Padding::all(8.0f),
                            .gap = 0.0f,
                            .width = Sizing::fixed(200.0f)});
            menu.show([&](Ui &popupUi) {
                Detail::dropdownItem(popupUi, u8"New");
                Detail::dropdownItem(popupUi, u8"Open");
                Detail::dropdownItem(popupUi, u8"Close");
            });
        }

        // LowerContent：左侧固定 250 的 Sidebar，右侧吃满剩余宽高的文档区。
        {
            auto lower = ui.row({.width = Sizing::grow(), .height = Sizing::grow(), .gap = 16.0f});

            auto sidebar = ui.column(
                {.width = Sizing::fixed(250.0f), .height = Sizing::grow(), .padding = Padding::all(16.0f), .gap = 8.0f},
                {.background = true, .color = COLOR_PANEL});
            for (int index = 0; index < static_cast<int>(std::size(Documents)); ++index) {
                const bool selected = State.document == index;
                // Clay 的 sidebar 按钮：透明底、圆角 8、内边距 16、白字；选中的是 120 灰实底，
                // 未选中的只在悬停时出 120/255 的半透明底。
                FrameOptions frame;
                frame.background = selected;
                frame.color = COLOR_SELECTED;
                frame.hoveredColor = selected ? COLOR_SELECTED : COLOR_SELECTED.withAlpha(120.0f / 255.0f);
                frame.rounding = 8.0f;
                ui.button(Documents[index].title)
                    .width(Sizing::grow())
                    .frame(frame)
                    .padding(Padding::all(16.0f))
                    .textColor(COLOR_WHITE)
                    .onClick([index](Ui &) { State.document = index; });
            }
            sidebar.close();

            // MainContent：底色铺满整个视口（Clay 的 MainContent 是整块 90 灰），
            // 滚动区域自己不再画滚动条（Clay 这里只有 clip + 滚轮）。
            auto contentPanel = ui.column({.width = Sizing::grow(), .height = Sizing::grow()},
                                          {.background = true, .color = COLOR_PANEL});
            ScrollArea content(ui, ui.ctx().id(u8"videoMain"),
                               {.width = Sizing::grow(), .height = Sizing::grow(), .scrollbar = false});
            {
                auto column = ui.column({.width = Sizing::grow(), .padding = Padding::all(16.0f), .gap = 16.0f});
                const Document &document = Documents[State.document];
                ui.text(document.title).color(COLOR_WHITE).width(Sizing::grow());
                ui.text(document.body).color(COLOR_WHITE).width(Sizing::grow());
            }
            content.close();
            contentPanel.close();
        }
    }

    //===----------------------------------------------------------------------===//
    // 2. raylib-sidebar-scrolling-container
    //===----------------------------------------------------------------------===//

    inline void drawSidebarDemo(Ui &ui) {
        Context &ctx = ui.ctx();
        const Assets &assets = AssetState;
        const Id blob4 = ctx.id(u8"sidebarBlob4");

        auto outer =
            ui.row({.width = Sizing::grow(), .height = Sizing::grow(), .padding = Padding::all(16.0f), .gap = 16.0f},
                   {.background = true, .color = Pixel::fromBytes(200, 200, 200)});

        // SideBar：300 固定宽，浅紫底。
        {
            auto sidebar = ui.column({.width = Sizing::fixed(300.0f),
                                      .height = Sizing::grow(),
                                      .padding = Padding::all(16.0f),
                                      .gap = 16.0f},
                                     {.background = true, .color = Pixel::fromBytes(150, 150, 255)});

            auto profile =
                ui.row({.width = Sizing::grow(), .padding = Padding::all(8.0f), .gap = 8.0f, .alignY = Align::Center},
                       {.background = true, .color = Pixel::fromBytes(130, 130, 255)});
            ui.image(assets.profilePicture).width(Sizing::fixed(60.0f)).height(Sizing::fixed(60.0f));
            ui.text(SidebarProfileText)
                .font(assets.sidebarBody)
                .color(COLOR_BLACK)
                .align(Align::End)
                .width(Sizing::grow());
            profile.close();

            for (int index = 0; index < 4; ++index) {
                ui.column(
                    {.width = Sizing::grow(), .height = Sizing::fixed(50.0f), .id = index == 3 ? blob4 : InvalidId},
                    {.background = true, .color = Pixel::fromBytes(110, 110, 255)});
            }
            sidebar.close();
        }

        // RightPanel：顶栏 + 可滚动的正文。
        {
            auto right = ui.column({.width = Sizing::grow(), .height = Sizing::grow(), .gap = 16.0f});

            auto header =
                ui.row({.width = Sizing::grow(), .padding = Padding::all(8.0f), .gap = 8.0f, .alignX = Align::End},
                       {.background = true, .color = Pixel::fromBytes(180, 180, 180)});
            const u8StringView headerLabels[] = {u8"Header Item 1", u8"Header Item 2", u8"Header Item 3"};
            for (const u8StringView label : headerLabels) {
                // Clay 的 HeaderButtonStyle：蓝底，悬停变橙，16 号等宽字 + 5px 字间距。
                ui.button(label)
                    .frame({.background = true,
                            .color = Pixel::fromBytes(111, 173, 162),
                            .hoveredColor = Pixel::fromBytes(225, 138, 50)})
                    .padding(Padding{16.0f, 16.0f, 8.0f, 8.0f})
                    .font(assets.sidebarMono)
                    .letterSpacing(5.0f)
                    .textColor(Pixel::fromBytes(61, 26, 5));
            }
            header.close();

            auto contentPanel = ui.column({.width = Sizing::grow(), .height = Sizing::grow()},
                                          {.background = true, .color = Pixel::fromBytes(200, 200, 255)});
            ScrollArea content(ui, ctx.id(u8"sidebarMain"),
                               {.width = Sizing::grow(), .height = Sizing::grow(), .scrollbar = false});
            {
                auto column = ui.column({.width = Sizing::grow(), .padding = Padding::all(16.0f), .gap = 16.0f});

                // FloatingContainer：50% 宽、300 高、贴着滚动区顶部居中，浮在正文上面。
                {
                    auto floating = ui.column({.width = Sizing::percent(0.5f),
                                               .height = Sizing::fixed(300.0f),
                                               .padding = Padding::all(16.0f),
                                               .floating = true,
                                               .attachTo = content.id(),
                                               .attachElement = AttachPoint::CenterTop,
                                               .attachTarget = AttachPoint::CenterTop},
                                              {.background = true,
                                               .color = Pixel::fromBytes(140, 80, 200, 200),
                                               .border = Pixel::fromBytes(80, 80, 80),
                                               .borderSize = 2.0f});
                    ui.text(SidebarHeadingText).font(assets.sidebarBody).color(COLOR_WHITE).width(Sizing::grow());
                    floating.close();
                }

                ui.text(SidebarHeadingText).font(assets.sidebarBody).color(COLOR_BLACK).width(Sizing::grow());

                // Photos2：三张 120x120 的头像。
                {
                    auto photos = ui.row({.padding = Padding::all(16.0f), .gap = 16.0f},
                                         {.background = true, .color = Pixel::fromBytes(180, 180, 220)});
                    for (int index = 0; index < 3; ++index) {
                        ui.image(assets.profilePicture).width(Sizing::fixed(120.0f)).height(Sizing::fixed(120.0f));
                    }
                    photos.close();
                }

                ui.text(SidebarCenteredText)
                    .font(assets.sidebarBody)
                    .color(COLOR_BLACK)
                    .align(Align::Center)
                    .lineHeight(60.0f)
                    .width(Sizing::grow());

                ui.text(SidebarTwoParagraphs).font(assets.sidebarBody).color(COLOR_BLACK).width(Sizing::grow());

                // Photos：中间是带说明文字的头像，两边按宽高比拉伸的图片。
                {
                    auto pictures = ui.row({.width = Sizing::grow(),
                                            .padding = Padding::all(16.0f),
                                            .gap = 16.0f,
                                            .alignX = Align::Center,
                                            .alignY = Align::Center},
                                           {.background = true, .color = Pixel::fromBytes(180, 180, 220)});
                    ui.image(assets.profilePicture).width(Sizing::fixed(120.0f)).aspectRatio(0.5f);
                    {
                        auto caption = ui.column({.padding = Padding::all(8.0f), .alignX = Align::Center},
                                                 {.background = true, .color = Pixel::fromBytes(170, 170, 220)});
                        ui.image(assets.profilePicture).width(Sizing::fixed(60.0f)).height(Sizing::fixed(60.0f));
                        ui.text(u8"Image caption below").font(assets.sidebarBody).color(COLOR_BLACK);
                    }
                    ui.image(assets.profilePicture).width(Sizing::fixed(120.0f)).aspectRatio(2.0f);
                    pictures.close();
                }

                ui.text(SidebarLongText).font(assets.sidebarBody).color(COLOR_BLACK).width(Sizing::grow());

                // Clay 的自定义滚动条：12 宽、圆角 6、贴在滚动区右缘随滚动位置移动。
                const float scrollMax = ctx.scrollMaximumOf(content.id());
                const Rect viewport = ctx.scrollViewportOf(content.id());
                if (scrollMax > 0.0f && viewport.height > 0.0f) {
                    const float contentHeight = viewport.height + scrollMax;
                    const float thumbHeight = viewport.height * (viewport.height / contentHeight);
                    const float offsetY = -(ctx.scrollOffsetOf(content.id()) / contentHeight) * viewport.height;
                    ui.column({.width = Sizing::fixed(12.0f),
                               .height = Sizing::fixed(thumbHeight),
                               .floating = true,
                               .attachTo = content.id(),
                               .attachElement = AttachPoint::RightTop,
                               .attachTarget = AttachPoint::RightTop,
                               .offset = {0.0f, offsetY}},
                              {.background = true, .color = Pixel::fromBytes(120, 120, 160, 150), .rounding = 6.0f});
                }
                column.close();
            }
            content.close();
            contentPanel.close();
            right.close();
        }

        // Blob4Floating2：贴在 SidebarBlob4 左上角的滚动面板，里面还有一块 300 宽的紫色浮层。
        {
            const float panelWidth = ctx.calculateTextSize(SidebarDropdownText, assets.sidebarBody).x + 16.0f;
            auto panel = ui.column({.width = Sizing::fixed(panelWidth),
                                    .height = Sizing::fixed(200.0f),
                                    .floating = true,
                                    .attachTo = blob4});
            ScrollArea list(ui, ctx.id(u8"sidebarBlobScroll"),
                            {.width = Sizing::grow(), .height = Sizing::grow(), .scrollbar = false});
            {
                auto overlay = ui.column({.width = Sizing::fixed(300.0f),
                                          .height = Sizing::fixed(200.0f),
                                          .padding = Padding::all(16.0f),
                                          .floating = true,
                                          .attachTo = list.id()},
                                         {.background = true, .color = Pixel::fromBytes(140, 80, 200, 200)});
                ui.text(SidebarHeadingText).font(assets.sidebarBody).color(COLOR_WHITE).width(Sizing::grow());
                overlay.close();

                auto items = ui.column({.width = Sizing::grow(), .gap = 2.0f},
                                       {.background = true, .color = Pixel::fromBytes(160, 160, 160)});
                for (int index = 0; index < 100; ++index) {
                    auto item = ui.row({.width = Sizing::grow(), .padding = Padding{8.0f, 8.0f, 4.0f, 4.0f}},
                                       {.background = true, .color = Pixel::fromBytes(180, 180, 180)});
                    ui.text(SidebarDropdownText).font(assets.sidebarBody).color(COLOR_WHITE);
                    item.close();
                }
                items.close();
            }
            list.close();
            panel.close();
        }
    }

    //===----------------------------------------------------------------------===//
    // 3. clay-official-website
    //===----------------------------------------------------------------------===//

    /// Clay 的 LandingPageBlob：grow、max 480 的行卡片；左侧是 32x32 的 check 图标，
    /// 右侧文字用边框色，字号 32（这里落到 Quicksand 28）。
    inline void websiteFeatureCard(Ui &ui, Pixel border, u8StringView text, TextureId check) {
        auto card = ui.row({.width = Sizing::grow(),
                            .maxWidth = 480.0f,
                            .padding = Padding::all(16.0f),
                            .gap = 16.0f,
                            .alignY = Align::Center},
                           {.border = border, .borderSize = 2.0f, .rounding = 10.0f});
        ui.image(check).width(Sizing::fixed(32.0f)).aspectRatio(1.0f);
        ui.text(text).font(AssetState.body28).color(border);
        card.close();
    }

    inline void drawWebsiteDemo(Ui &ui) {
        const Assets &assets = AssetState;
        const float windowHeight = ui.ctx().displaySize().y;

        // 官网 main.c 自己的 COLOR_LIGHT / COLOR_LIGHT_HOVER 与文件顶部的 video demo 常量不同，
        // 所以用局部名字，不动公共常量。
        const Pixel light = Pixel::fromBytes(244, 235, 230);
        const Pixel lightHover = Pixel::fromBytes(224, 215, 210);
        const Pixel redHover = Pixel::fromBytes(148, 46, 8);
        const Pixel headerInk = Pixel::fromBytes(61, 26, 5);
        const Pixel blobBorders[5] = {
            Pixel::fromBytes(240, 189, 100), Pixel::fromBytes(236, 159, 70), Pixel::fromBytes(225, 138, 50),
            Pixel::fromBytes(203, 100, 44),  Pixel::fromBytes(168, 66, 28),
        };
        // Clay 从上到下是 BORDER_5 → BORDER_1（浅 → 深）。
        const Pixel topStripes[5] = {
            Pixel::fromBytes(240, 213, 137), Pixel::fromBytes(236, 189, 80), Pixel::fromBytes(225, 138, 50),
            Pixel::fromBytes(223, 110, 44),  Pixel::fromBytes(168, 66, 28),
        };

        // Clay 的 header / renderer 按钮高度 = 文本行高 + 内边距；ButtonBuilder 默认按
        // style.fontSize 算，这里按实际字体量一次。
        const float headerButtonHeight = ui.ctx().calculateTextSize(u8"Discord", assets.body24).y + 12.0f;
        const float rendererButtonHeight = ui.ctx().calculateTextSize(u8"HTML Renderer", assets.body28).y + 32.0f;

        // Clay 的 CLAY_SIZING_FIT(.min = windowHeight - X)：当前求解器不把 minHeight 用在
        // 列的子节点上，用 fixed 近似“至少一屏高”。
        const auto pageHeight = [windowHeight](float chrome) { return Sizing::fixed(windowHeight - chrome); };

        const auto divider = [&ui]() {
            ui.column({.width = Sizing::grow(), .height = Sizing::fixed(2.0f)},
                      {.background = true, .color = COLOR_RED});
        };
        // Clay 的 left/right 2px 边框；FrameOptions 只有整圈边框，这里用两条 2px 红条代替。
        const auto sideRule = [&ui]() {
            ui.column({.width = Sizing::fixed(2.0f), .height = Sizing::grow()},
                      {.background = true, .color = COLOR_RED});
        };

        const auto headerButton = [&](u8StringView label) {
            ui.button(label)
                .frame({.background = true,
                        .color = light,
                        .border = COLOR_RED,
                        .borderSize = 2.0f,
                        .rounding = 10.0f,
                        .hoveredColor = lightHover})
                .padding(Padding{16.0f, 16.0f, 6.0f, 6.0f})
                .height(Sizing::fixed(headerButtonHeight))
                .font(assets.body24)
                .textColor(headerInk);
        };

        // main.c 用 ACTIVE_RENDERER_INDEX 切换两个按钮的样式；这里只需要视觉状态。
        static int activeRenderer = 0;
        int *activeRendererPtr = &activeRenderer;
        const auto rendererButton = [&](u8StringView label, bool active, int index) {
            FrameOptions frame;
            frame.background = true;
            frame.color = active ? COLOR_RED : light;
            frame.border = COLOR_RED;
            frame.borderSize = active ? 0.0f : 2.0f;
            frame.rounding = 10.0f;
            frame.hoveredColor = active ? redHover : lightHover;
            ui.button(label)
                .width(Sizing::fixed(300.0f))
                .height(Sizing::fixed(rendererButtonHeight))
                .frame(frame)
                .padding(Padding::all(16.0f))
                .font(assets.body28)
                .textColor(active ? light : COLOR_RED)
                .onClick([activeRendererPtr, index](Ui &) { *activeRendererPtr = index; });
        };

        auto page = ui.column({.width = Sizing::grow(), .height = Sizing::grow(), .gap = 0.0f},
                              {.background = true, .color = light});

        // Header：Clay / Examples / Docs / Discord / Github
        {
            auto header = ui.row({.width = Sizing::grow(),
                                  .height = Sizing::fixed(50.0f),
                                  .padding = Padding{32.0f, 32.0f, 0.0f, 0.0f},
                                  .gap = 16.0f,
                                  .alignY = Align::Center});
            ui.text(u8"Clay").font(assets.body24).color(headerInk);
            Detail::spacer(ui);

            auto examples = ui.column({.padding = Padding{8.0f, 8.0f, 0.0f, 0.0f}});
            ui.text(u8"Examples").font(assets.body24).color(headerInk);
            examples.close();

            auto docs = ui.column({.padding = Padding{8.0f, 8.0f, 0.0f, 0.0f}});
            ui.text(u8"Docs").font(assets.body24).color(headerInk);
            docs.close();

            headerButton(u8"Discord");
            headerButton(u8"Github");
            header.close();
        }

        // 顶部五条色带（4px 高，宽度铺满）
        for (const Pixel stripe : topStripes) {
            ui.column({.width = Sizing::grow(), .height = Sizing::fixed(4.0f)}, {.background = true, .color = stripe});
        }

        ScrollArea scroll(ui, ui.ctx().id(u8"websiteScroll"),
                          {.width = Sizing::grow(), .height = Sizing::grow(), .scrollbar = true});
        {
            auto content = ui.column({.width = Sizing::grow(), .gap = 0.0f});

            // LandingPage1Desktop：左右 50 留白，55% 文字 + 45% 的 5 张 hero 卡片。
            {
                auto outer = ui.column({.width = Sizing::grow(),
                                        .height = pageHeight(70.0f),
                                        .padding = Padding{50.0f, 50.0f, 0.0f, 0.0f},
                                        .alignY = Align::Center,
                                        .id = ui.ctx().id(u8"LandingPage1Desktop")});
                auto framed = ui.row({.width = Sizing::grow(), .height = Sizing::grow(), .gap = 0.0f});
                sideRule();

                auto landing = ui.row({.width = Sizing::grow(),
                                       .height = Sizing::grow(),
                                       .padding = Padding::all(32.0f),
                                       .gap = 32.0f,
                                       .alignY = Align::Center,
                                       .id = ui.ctx().id(u8"LandingPage1")});
                auto leftText =
                    ui.column({.width = Sizing::percent(0.55f), .gap = 8.0f, .id = ui.ctx().id(u8"LandingLeftText")});
                ui.text(u8"Clay is a flex-box style UI auto layout library in C, with declarative syntax and "
                        u8"microsecond performance.")
                    .font(assets.title52)
                    .color(COLOR_RED);
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(32.0f)});
                ui.text(u8"Clay is laying out this webpage right now!").font(assets.title36).color(COLOR_ORANGE);
                leftText.close();

                auto hero = ui.column({.width = Sizing::grow(),
                                       .gap = 16.0f,
                                       .alignX = Align::Center,
                                       .id = ui.ctx().id(u8"HeroImageOuter")});
                websiteFeatureCard(ui, blobBorders[0], u8"High performance", assets.check[4]);
                websiteFeatureCard(ui, blobBorders[1], u8"Flexbox-style responsive layout", assets.check[3]);
                websiteFeatureCard(ui, blobBorders[2], u8"Declarative syntax", assets.check[2]);
                websiteFeatureCard(ui, blobBorders[3], u8"Single .h file for C/C++", assets.check[1]);
                websiteFeatureCard(ui, blobBorders[4], u8"Compile to 15kb .wasm", assets.check[0]);
                hero.close();

                landing.close();
                sideRule();
                framed.close();
                outer.close();
            }
            divider();

            // FeatureBlocksDesktop：左右各 50% 的两块，中间 2px 红分隔线。
            {
                auto outer = ui.column({.width = Sizing::grow(), .id = ui.ctx().id(u8"FeatureBlocksOuter")});
                auto inner = ui.row({.width = Sizing::grow(),
                                     .gap = 0.0f,
                                     .alignY = Align::Center,
                                     .id = ui.ctx().id(u8"FeatureBlocksInner")});
                auto hfile = ui.column({.width = Sizing::percent(0.5f),
                                        .padding = Padding{50.0f, 50.0f, 32.0f, 32.0f},
                                        .gap = 8.0f,
                                        .alignY = Align::Center});
                auto include = ui.row({.padding = Padding{8.0f, 8.0f, 4.0f, 4.0f}},
                                      {.background = true, .color = COLOR_RED, .rounding = 8.0f});
                ui.text(u8"#include clay.h").font(assets.body24).color(light);
                include.close();
                ui.text(u8"~2000 lines of C99.").font(assets.body24).color(COLOR_RED);
                ui.text(u8"Zero dependencies, including no C standard library.").font(assets.body24).color(COLOR_RED);
                hfile.close();

                ui.column({.width = Sizing::fixed(2.0f), .height = Sizing::grow()},
                          {.background = true, .color = COLOR_RED});

                auto rendererColumn = ui.column({.width = Sizing::grow(),
                                                 .padding = Padding{50.0f, 50.0f, 32.0f, 32.0f},
                                                 .gap = 8.0f,
                                                 .alignY = Align::Center,
                                                 .id = ui.ctx().id(u8"BringYourOwnRendererOuter")});
                ui.text(u8"Renderer agnostic.").font(assets.body24).color(COLOR_ORANGE);
                ui.text(u8"Layout with clay, then render with Raylib, WebGL Canvas or even as HTML.")
                    .font(assets.body24)
                    .color(COLOR_RED);
                ui.text(u8"Flexible output for easy compositing in your custom engine or environment.")
                    .font(assets.body24)
                    .color(COLOR_RED);
                rendererColumn.close();

                inner.close();
                outer.close();
            }
            divider();

            // DeclarativeSyntaxPageDesktop：左文字 + 右侧 declarative.png（1136x1194）。
            {
                auto outer = ui.column({.width = Sizing::grow(),
                                        .height = pageHeight(50.0f),
                                        .padding = Padding{50.0f, 50.0f, 0.0f, 0.0f},
                                        .alignY = Align::Center,
                                        .id = ui.ctx().id(u8"SyntaxPageDesktop")});
                auto framed = ui.row({.width = Sizing::grow(), .height = Sizing::grow(), .gap = 0.0f});
                sideRule();

                auto syntax = ui.row({.width = Sizing::grow(),
                                      .height = Sizing::grow(),
                                      .padding = Padding::all(32.0f),
                                      .gap = 32.0f,
                                      .alignY = Align::Center,
                                      .id = ui.ctx().id(u8"SyntaxPage")});
                auto syntaxText = ui.column({.width = Sizing::percent(0.5f), .gap = 8.0f});
                ui.text(u8"Declarative Syntax").font(assets.title52).color(COLOR_RED);
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(16.0f)});
                ui.text(u8"Flexible and readable declarative syntax with nested UI element hierarchies.")
                    .font(assets.body28)
                    .color(COLOR_RED);
                ui.text(u8"Mix elements with standard C code like loops, conditionals and functions.")
                    .font(assets.body28)
                    .color(COLOR_RED);
                ui.text(u8"Create your own library of re-usable components from UI primitives like text, images "
                        u8"and rectangles.")
                    .font(assets.body28)
                    .color(COLOR_RED);
                syntaxText.close();

                auto imageColumn = ui.column(
                    {.width = Sizing::grow(), .alignX = Align::Center, .id = ui.ctx().id(u8"SyntaxPageRightImage")});
                auto imageBox = ui.column({.width = Sizing::grow(), .maxWidth = 568.0f});
                ui.image(assets.declarative).width(Sizing::grow()).aspectRatio(1136.0f / 1194.0f);
                imageBox.close();
                imageColumn.close();

                syntax.close();
                sideRule();
                framed.close();
                outer.close();
            }
            divider();

            // HighPerformancePageDesktop：红底、左侧文案、右侧两块随 lerp 变宽变色的动画条。
            {
                auto outer = ui.row({.width = Sizing::grow(),
                                     .height = pageHeight(50.0f),
                                     .padding = Padding{82.0f, 82.0f, 32.0f, 32.0f},
                                     .gap = 64.0f,
                                     .alignY = Align::Center,
                                     .id = ui.ctx().id(u8"PerformanceOuter")},
                                    {.background = true, .color = COLOR_RED});
                auto performanceText = ui.column({.width = Sizing::percent(0.5f), .gap = 8.0f});
                ui.text(u8"High Performance").font(assets.title52).color(light);
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(16.0f)});
                ui.text(u8"Fast enough to recompute your entire UI every frame.").font(assets.body28).color(light);
                ui.text(u8"Small memory footprint (3.5mb default) with static allocation & reuse. No malloc / free.")
                    .font(assets.body28)
                    .color(light);
                ui.text(u8"Simplify animations and reactive UI design by avoiding the standard performance hacks.")
                    .font(assets.body28)
                    .color(light);
                performanceText.close();

                // main.c 的 animationLerpValue：-1..1 三角波再折成 0..1。
                const float cycle = State.time - 2.0f * static_cast<float>(static_cast<int>(State.time * 0.5f));
                const float lerp = cycle < 1.0f ? cycle : 2.0f - cycle;

                auto performanceImage = ui.column({.width = Sizing::grow(),
                                                   .alignX = Align::Center,
                                                   .id = ui.ctx().id(u8"PerformanceRightImageOuter")});
                auto animation =
                    ui.row({.width = Sizing::grow(), .height = Sizing::fixed(400.0f), .gap = 0.0f, .clip = true},
                           {.border = light, .borderSize = 2.0f});
                auto shrinking = ui.column({.width = Sizing::percent(0.3f + 0.4f * lerp),
                                            .height = Sizing::grow(),
                                            .padding = Padding::all(32.0f),
                                            .alignY = Align::Center},
                                           {.background = true, .color = COLOR_RED.lerp(COLOR_ORANGE, lerp)});
                ui.text(u8"Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor "
                        u8"incididunt ut labore et dolore magna aliqua.")
                    .font(assets.body24)
                    .color(light);
                shrinking.close();

                auto growing = ui.column({.width = Sizing::grow(),
                                          .height = Sizing::grow(),
                                          .padding = Padding::all(32.0f),
                                          .alignY = Align::Center},
                                         {.background = true, .color = COLOR_ORANGE.lerp(COLOR_RED, lerp)});
                ui.text(u8"Lorem ipsum dolor sit amet, consectetur adipiscing elit, sed do eiusmod tempor "
                        u8"incididunt ut labore et dolore magna aliqua.")
                    .font(assets.body24)
                    .color(light);
                growing.close();

                animation.close();
                performanceImage.close();
                outer.close();
            }
            divider();

            // RendererPageDesktop：左右 50%，右侧 HTML / Canvas 两个 300 宽按钮。
            {
                auto outer = ui.column({.width = Sizing::grow(),
                                        .height = pageHeight(50.0f),
                                        .padding = Padding{50.0f, 50.0f, 0.0f, 0.0f},
                                        .alignY = Align::Center,
                                        .id = ui.ctx().id(u8"RendererPageDesktop")});
                auto framed = ui.row({.width = Sizing::grow(), .height = Sizing::grow(), .gap = 0.0f});
                sideRule();

                auto rendererPage = ui.row({.width = Sizing::grow(),
                                            .height = Sizing::grow(),
                                            .padding = Padding::all(32.0f),
                                            .gap = 32.0f,
                                            .alignY = Align::Center,
                                            .id = ui.ctx().id(u8"RendererPage")});
                auto rendererText = ui.column({.width = Sizing::percent(0.5f), .gap = 8.0f});
                ui.text(u8"Renderer & Platform Agnostic").font(assets.title52).color(COLOR_RED);
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(16.0f)});
                ui.text(u8"Clay outputs a sorted array of primitive render commands, such as RECTANGLE, TEXT or IMAGE.")
                    .font(assets.body28)
                    .color(COLOR_RED);
                ui.text(u8"Write your own renderer in a few hundred lines of code, or use the provided examples "
                        u8"for Raylib, WebGL canvas and more.")
                    .font(assets.body28)
                    .color(COLOR_RED);
                ui.text(u8"There's even an HTML renderer - you're looking at it right now!")
                    .font(assets.body28)
                    .color(COLOR_RED);
                rendererText.close();

                auto rendererChoice = ui.column({.width = Sizing::grow(),
                                                 .gap = 16.0f,
                                                 .alignX = Align::Center,
                                                 .id = ui.ctx().id(u8"RendererRightText")});
                ui.text(u8"Try changing renderer!").font(assets.body28).color(COLOR_ORANGE);
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(32.0f)});
                if (activeRenderer == 0) {
                    rendererButton(u8"HTML Renderer", true, 0);
                    rendererButton(u8"Canvas Renderer", false, 1);
                } else {
                    rendererButton(u8"HTML Renderer", false, 0);
                    rendererButton(u8"Canvas Renderer", true, 1);
                }
                rendererChoice.close();

                rendererPage.close();
                sideRule();
                framed.close();
                outer.close();
            }
            divider();

            // DebuggerPageDesktop：红底 + debugger.png（1620x1474）。
            {
                auto outer = ui.row({.width = Sizing::grow(),
                                     .height = pageHeight(50.0f),
                                     .padding = Padding{82.0f, 82.0f, 32.0f, 32.0f},
                                     .gap = 64.0f,
                                     .alignY = Align::Center,
                                     .id = ui.ctx().id(u8"DebuggerDesktop")},
                                    {.background = true, .color = COLOR_RED});
                auto debuggerText = ui.column({.width = Sizing::percent(0.5f), .gap = 8.0f});
                ui.text(u8"Integrated Debug Tools").font(assets.title52).color(light);
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(16.0f)});
                ui.text(u8"Clay includes built in \"Chrome Inspector\"-style debug tooling.")
                    .font(assets.body28)
                    .color(light);
                ui.text(u8"View your layout hierarchy and config in real time.").font(assets.body28).color(light);
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(32.0f)});
                ui.text(u8"Press the \"d\" key to try it out now!").font(assets.title36).color(COLOR_ORANGE);
                debuggerText.close();

                auto debuggerImage = ui.column(
                    {.width = Sizing::grow(), .alignX = Align::Center, .id = ui.ctx().id(u8"DebuggerRightImageOuter")});
                auto debuggerImageBox = ui.column({.width = Sizing::grow(), .maxWidth = 558.0f});
                ui.image(assets.debugger).width(Sizing::grow()).aspectRatio(1620.0f / 1474.0f);
                debuggerImageBox.close();
                debuggerImage.close();

                outer.close();
            }

            content.close();
        }
        scroll.close();
        page.close();
    }

    //===----------------------------------------------------------------------===//
    // 4. cairo-pdf-rendering（A4 文档页）
    //===----------------------------------------------------------------------===//

    inline void drawDocumentDemo(Ui &ui) {
        const Assets &assets = AssetState;
        const Pixel pageBackground = Pixel::fromBytes(244, 235, 230);
        const Pixel accent = Pixel::fromBytes(250, 224, 212);
        const Pixel primary = Pixel::fromBytes(168, 66, 28);

        auto page = ui.column({.width = Sizing::grow(),
                               .height = Sizing::grow(),
                               .padding = Padding{70.0f, 70.0f, 50.0f, 50.0f},
                               .gap = 10.0f},
                              {.background = true, .color = pageBackground});

        ui.text(u8"Features Overview").font(assets.title36).color(primary).width(Sizing::grow());

        // Feature box：左边一列特性，右边是一张带边框的头像（Clay 的圆角 12 / 8 / 10 层级）。
        {
            auto featureBox = ui.row({.width = Sizing::grow(), .gap = 10.0f});

            auto bulletBox = ui.column({.width = Sizing::grow(), .padding = Padding::all(20.0f), .gap = 4.0f},
                                       {.background = true, .color = accent, .rounding = 12.0f});
            const u8StringView bullets[] = {
                u8"- High performance",         u8"- Declarative syntax",  u8"- Flexbox-style responsive layout",
                u8"- Single .h file for C/C++", u8"- And now with cairo!",
            };
            for (const u8StringView bullet : bullets) {
                ui.text(bullet).font(assets.body24).color(primary).width(Sizing::grow());
            }
            bulletBox.close();

            auto avatar = ui.column({.width = Sizing::fit(),
                                     .height = Sizing::grow(),
                                     .padding = Padding::all(10.0f),
                                     .gap = 4.0f,
                                     .alignX = Align::Center,
                                     .alignY = Align::Center},
                                    {.background = true, .color = accent, .rounding = 8.0f});
            auto avatarFrame = ui.column({.width = Sizing::fit(),
                                          .height = Sizing::grow(),
                                          .padding = Padding{30.0f, 30.0f, 0.0f, 0.0f},
                                          .alignX = Align::Center,
                                          .alignY = Align::Center},
                                         {.border = primary, .borderSize = 2.0f, .rounding = 10.0f});
            ui.image(assets.check[0]).width(Sizing::fixed(32.0f)).height(Sizing::fixed(32.0f));
            avatarFrame.close();
            avatar.close();
            featureBox.close();
        }

        ui.column({.width = Sizing::grow(), .height = Sizing::fixed(16.0f)});

        {
            auto section = ui.column({.width = Sizing::grow(), .height = Sizing::grow(), .gap = 10.0f});
            ui.text(u8"Cairo").font(assets.title36).color(primary).width(Sizing::grow());

            auto body = ui.column({.width = Sizing::grow(), .padding = Padding::all(10.0f)},
                                  {.background = true, .color = accent, .rounding = 10.0f});
            ui.text(
                  u8"Officiis quia quia qui inventore ratione voluptas et. Quidem sunt unde similique. Qui est et "
                  u8"exercitationem cumque harum illum. Numquam placeat aliquid quo voluptatem. Deleniti saepe nihil "
                  u8"exercitationem nemo illo. Consequatur beatae repellat provident similique. Provident qui "
                  u8"exercitationem deserunt sapiente. Quam qui dolor corporis odit. Assumenda corrupti sunt culpa "
                  u8"pariatur. Vero sit ut minima. In est consequatur minus et cum sint illum aperiam. Qui ipsa quas "
                  u8"nisi omnis aut quia nobis. Corporis deserunt eum mollitia modi rerum voluptas. Expedita non ab "
                  u8"esse. Sit voluptates eos voluptatem labore aspernatur quia eum. Modi cumque atque non. Sunt "
                  u8"officiis corrupti neque ut inventore excepturi rem minima. Possimus sed soluta qui ea aut ipsum "
                  u8"laborum fugit. Voluptate eum consectetur non. Quo autem voluptate soluta atque dolorum maxime. "
                  u8"Officiis inventore omnis eveniet beatae ipsa optio. Unde voluptatum ut autem quia sit sit et. Ut "
                  u8"inventore qui quia totam consequatur. Sit ea consequatur omnis rerum nulla aspernatur deleniti.")
                .font(assets.body24)
                .color(primary)
                .lineHeight(28.0f)
                .width(Sizing::grow());
            body.close();
            section.close();
        }
    }

    //===----------------------------------------------------------------------===//
    // 5. sokol-corner-radius
    //===----------------------------------------------------------------------===//

    inline void drawCornerRadiusDemo(Ui &ui) {
        // Clay 的原版是 6x6 半透明方块，每个方块的四个角和四条边各不相同。
        // ReZeroGui 只有统一圆角 / 统一边框宽度，这里取左上角圆角 + 轮换的边框宽度近似。
        const Pixel fill = Pixel::fromBytes(120, 140, 255, 128);
        const Pixel border = Pixel::fromBytes(120, 140, 255);
        const float borderWidths[] = {3.0f, 9.0f, 6.0f, 12.0f};

        auto outer = ui.column({.width = Sizing::grow(),
                                .height = Sizing::grow(),
                                .padding = Padding{0.0f, 0.0f, 20.0f, 20.0f},
                                .gap = 20.0f},
                               {.background = true, .color = COLOR_DARK});
        for (int row = 0; row < 6; ++row) {
            auto line = ui.row({.width = Sizing::grow(),
                                .height = Sizing::grow(),
                                .padding = Padding{20.0f, 20.0f, 0.0f, 0.0f},
                                .gap = 20.0f});
            for (int column = 0; column < 6; ++column) {
                const float rounding = static_cast<float>((row % 3) * 15);
                const float borderSize = borderWidths[column % 4];
                ui.column({.width = Sizing::grow(), .height = Sizing::grow()}, {.background = true,
                                                                                .color = fill,
                                                                                .border = border,
                                                                                .borderSize = borderSize,
                                                                                .rounding = rounding});
            }
            line.close();
        }
    }

    //===----------------------------------------------------------------------===//
    // 6. termbox2-demo（设置浮层）
    //===----------------------------------------------------------------------===//

    /// Clay 的 component_text_pair：左边 key、中间 grow 占位、右边 value，全白。
    inline void settingsRow(Ui &ui, u8StringView key, u8StringView value) {
        auto row = ui.row({.width = Sizing::grow(), .gap = 8.0f});
        ui.text(key).color(COLOR_WHITE).font(AssetState.body24);
        Detail::spacer(ui);
        ui.text(value).color(COLOR_WHITE).font(AssetState.body24);
        row.close();
    }

    inline void drawSettingsDemo(Ui &ui) {
        // Clay 的 termbox 设置面板：半透明深红底、1px 黑边、key/value 两列，浮在终端画面上方。
        // 对应的按键在 Clay 里是 c/C、b/B、i/I、t/T、r/R。
        static int colorMode = 0;
        static int borderMode = 0;
        static int borderChars = 0;
        static int imageMode = 0;
        static bool transparency = true;

        const u8StringView colorModes[] = {u8"TB_OUTPUT_NORMAL", u8"TB_OUTPUT_256", u8"TB_OUTPUT_216",
                                           u8"TB_OUTPUT_GRAYSCALE", u8"TB_OUTPUT_TRUECOLOR"};
        const u8StringView borderModes[] = {u8"CLAY_TB_BORDER_MODE_ROUND", u8"CLAY_TB_BORDER_MODE_MINIMUM"};
        const u8StringView borderCharsOptions[] = {u8"CLAY_TB_BORDER_CHARS_ASCII", u8"CLAY_TB_BORDER_CHARS_UNICODE",
                                                   u8"CLAY_TB_BORDER_CHARS_BLANK", u8"CLAY_TB_BORDER_CHARS_NONE"};
        const u8StringView imageModes[] = {u8"CLAY_TB_IMAGE_MODE_PLACEHOLDER", u8"CLAY_TB_IMAGE_MODE_BG",
                                           u8"CLAY_TB_IMAGE_MODE_ASCII_FG",    u8"CLAY_TB_IMAGE_MODE_ASCII_FG_FAST",
                                           u8"CLAY_TB_IMAGE_MODE_ASCII",       u8"CLAY_TB_IMAGE_MODE_ASCII_FAST",
                                           u8"CLAY_TB_IMAGE_MODE_UNICODE",     u8"CLAY_TB_IMAGE_MODE_UNICODE_FAST"};

        const auto cycle = [](int value, int count) { return (value + 1) % count; };
        if (ui.ctx().io().isKeyPressed(Input::KeyCode::C)) {
            colorMode = cycle(colorMode, static_cast<int>(std::size(colorModes)));
        }
        if (ui.ctx().io().isKeyPressed(Input::KeyCode::B)) {
            borderMode = cycle(borderMode, static_cast<int>(std::size(borderModes)));
        }
        if (ui.ctx().io().isKeyPressed(Input::KeyCode::R)) {
            borderChars = cycle(borderChars, static_cast<int>(std::size(borderCharsOptions)));
        }
        if (ui.ctx().io().isKeyPressed(Input::KeyCode::I)) {
            imageMode = cycle(imageMode, static_cast<int>(std::size(imageModes)));
        }
        if (ui.ctx().io().isKeyPressed(Input::KeyCode::T)) {
            transparency = !transparency;
        }

        auto outer = ui.column({.width = Sizing::grow(), .height = Sizing::grow()},
                               {.background = true, .color = Pixel::fromBytes(10, 10, 14)});

        // 终端画面之外的一点说明（Clay 的 termbox demo 里也有这么一段按键提示）。
        auto help = ui.column({.width = Sizing::grow(), .padding = Padding::all(16.0f), .gap = 4.0f});
        ui.text(u8"Clay + termbox2 demo: the settings overlay is ported, a real terminal is not.")
            .color(Pixel::fromBytes(150, 150, 160));
        ui.text(u8"c/C - Cycle through color modes").color(Pixel::fromBytes(120, 120, 130));
        ui.text(u8"b/B - Cycle through border modes").color(Pixel::fromBytes(120, 120, 130));
        ui.text(u8"r/R - Cycle through border chars").color(Pixel::fromBytes(120, 120, 130));
        ui.text(u8"i/I - Cycle through image modes").color(Pixel::fromBytes(120, 120, 130));
        ui.text(u8"t/T - Toggle transparency").color(Pixel::fromBytes(120, 120, 130));
        help.close();

        // 设置浮层：贴住父容器的顶部居中，padding 按 termbox 单元格（8x16）× 6 / 2。
        auto panel = ui.column(
            {.padding = Padding{48.0f, 48.0f, 32.0f, 32.0f},
             .floating = true,
             .attachElement = AttachPoint::CenterTop,
             .attachTarget = AttachPoint::CenterTop},
            {.background = true, .color = Pixel(0.5f, 0.0f, 0.0f, 0.5f), .border = COLOR_BLACK, .borderSize = 1.0f});
        settingsRow(ui, u8"Color mode", colorModes[colorMode]);
        settingsRow(ui, u8"Border mode", borderModes[borderMode]);
        settingsRow(ui, u8"Border chars", borderCharsOptions[borderChars]);
        settingsRow(ui, u8"Image mode", imageModes[imageMode]);
        settingsRow(ui, u8"Transparency", transparency ? u8"true" : u8"false");
        panel.close();
    }

    //===----------------------------------------------------------------------===//
    // 7. 作弊菜单（紧凑面板风格；只画 UI，不接任何功能）
    //===----------------------------------------------------------------------===//

    namespace Cheat {
        using namespace ReZeroGui;

        // 面板配色：深底 + 细边框，每个面板一个强调色。
        inline const Pixel shell = Pixel::fromBytes(11, 13, 18, 247);
        inline const Pixel raised = Pixel::fromBytes(20, 23, 30);
        inline const Pixel sunken = Pixel::fromBytes(6, 7, 10);
        inline const Pixel line = Pixel::fromBytes(31, 35, 44);
        inline const Pixel textDim = Pixel::fromBytes(138, 147, 162);
        inline const Pixel textBright = Pixel::fromBytes(232, 238, 248);
        inline const Pixel textFaint = Pixel::fromBytes(92, 100, 114);
        inline const Pixel green = Pixel::fromBytes(74, 235, 160);
        inline const Pixel cyan = Pixel::fromBytes(84, 200, 255);
        inline const Pixel violet = Pixel::fromBytes(180, 140, 255);
        inline const Pixel amber = Pixel::fromBytes(255, 176, 84);

        // 演示用状态（纯 UI，不接任何功能）。
        inline bool silentAim = true;
        inline bool aimEnable = true;
        inline bool espBox = true;
        inline bool espSkeleton = false;
        inline bool espHealth = true;
        inline bool ignoreTeam = false;
        inline bool visBox = true;
        inline bool visSkeleton = true;
        inline bool visHealth = false;
        inline bool visNames = true;
        inline bool bunnyHop = true;
        inline bool noRecoil = false;
        inline bool streamProof = false;
        inline bool noclip = true;
        inline bool godMode = false;

        // 两个面板的交互状态（纯 UI 状态，和游戏无关）。
        inline int tabIndex = 0;
        inline int quickIndex = 0;

        inline auto mono() -> FontId { return AssetState.sidebarMono; }

        /// 面板外壳：深底、细边框、小圆角。
        inline auto shellBox(Ui &ui, float width, Pixel accent, float padding = 9.0f, float gap = 5.0f) -> Box {
            return ui.column({.width = Sizing::fixed(width), .padding = Padding::all(padding), .gap = gap},
                             {.background = true,
                              .color = shell,
                              .border = accent.withAlpha(0.30f),
                              .borderSize = 1.0f,
                              .rounding = 7.0f});
        }

        /// 一行：左标签、右内容，两端对齐。
        inline auto rowLine(Ui &ui) -> Box {
            return ui.row(
                {.width = Sizing::grow(), .gap = 8.0f, .alignX = Align::SpaceBetween, .alignY = Align::Center});
        }

        inline void caption(Ui &ui, u8StringView text, Pixel color) { ui.text(text).font(mono()).color(color); }

        /// 分类小标题：大写 + 字间距。
        inline void section(Ui &ui, u8StringView text, Pixel accent) {
            ui.text(text).font(mono()).color(accent.withAlpha(0.85f)).letterSpacing(1.2f);
        }

        inline void divider(Ui &ui) {
            ui.column({.width = Sizing::grow(), .height = Sizing::fixed(1.0f)}, {.background = true, .color = line});
        }

        inline void vruler(Ui &ui, float height = 12.0f) {
            ui.column({.width = Sizing::fixed(1.0f), .height = Sizing::fixed(height)},
                      {.background = true, .color = line});
        }

        /// 进度条：轨道 + 填充（只画，不拖）。
        inline void bar(Ui &ui, float ratio, Pixel accent, float width = 52.0f) {
            auto track = ui.column({.width = Sizing::fixed(width), .height = Sizing::fixed(4.0f)},
                                   {.background = true, .color = raised, .rounding = 2.0f});
            ui.column({.width = Sizing::percent(ratio), .height = Sizing::fixed(4.0f)},
                      {.background = true, .color = accent, .rounding = 2.0f});
            track.close();
        }

        /// 键位 / 数值芯片。
        inline void chip(Ui &ui, u8StringView text, Pixel accent) {
            auto box = ui.row({.padding = Padding{5.0f, 5.0f, 1.0f, 1.0f}, .alignY = Align::Center},
                              {.background = true,
                               .color = raised,
                               .border = accent.withAlpha(0.28f),
                               .borderSize = 1.0f,
                               .rounding = 3.0f});
            ui.text(text).font(mono()).color(textBright);
            box.close();
        }

        /// 底部动作按钮：实心 / 描边两种。
        inline void action(Ui &ui, u8StringView label, Pixel accent, bool filled, Sizing width = Sizing::grow()) {
            ui.button(label)
                .width(width)
                .height(Sizing::fixed(21.0f))
                .padding(Padding{6.0f, 6.0f, 1.0f, 1.0f})
                .frame({.background = filled,
                        .color = accent.withAlpha(0.16f),
                        .border = accent.withAlpha(filled ? 0.85f : 0.30f),
                        .borderSize = 1.0f,
                        .rounding = 3.0f,
                        .hoveredColor = accent.withAlpha(0.10f)})
                .font(mono())
                .letterSpacing(1.0f)
                .textAlign(Align::Center)
                .textColor(filled ? accent : textDim);
        }

        /// 一整行可点的开关：容器负责命中（Box::toggle），指示器只画（switchMark）。
        /// id 是显式身份（稳定、可被外部引用），文字不参与；指示器自己用结构身份。
        inline void toggleRow(Ui &ui, u8StringView id, u8StringView label, bool *value, Pixel accent) {
            auto row = rowLine(ui).id(id).toggle(value);
            caption(ui, label, textDim);
            ui.switchMark(value).trackSize(26.0f, 14.0f).accent(accent);
        }

        inline void barRow(Ui &ui, u8StringView label, float ratio, u8StringView value, Pixel accent) {
            auto row = rowLine(ui);
            caption(ui, label, textDim);
            auto right = ui.row({.gap = 6.0f, .alignY = Align::Center});
            bar(ui, ratio, accent);
            if (!value.empty()) {
                caption(ui, value, accent);
            }
            right.close();
            row.close();
        }

        inline void chipRow(Ui &ui, u8StringView label, u8StringView key, Pixel accent) {
            auto row = rowLine(ui);
            caption(ui, label, textDim);
            chip(ui, key, accent);
            row.close();
        }

        inline void valueRow(Ui &ui, u8StringView label, u8StringView value, Pixel accent) {
            auto row = rowLine(ui);
            caption(ui, label, textDim);
            caption(ui, value, accent);
            row.close();
        }

        // -- A：经典 trainer 面板（单列：小节 + 开关 / 滑条 / 键位） --------------
        inline void trainerPanel(Ui &ui) {
            auto panel = shellBox(ui, 240.0f, green);

            auto title = rowLine(ui);
            auto name = ui.row({.gap = 6.0f, .alignY = Align::Center});
            ui.column({.width = Sizing::fixed(6.0f), .height = Sizing::fixed(6.0f)},
                      {.background = true, .color = green, .rounding = 3.0f});
            ui.text(u8"REZERO TRAINER").font(mono()).color(green).letterSpacing(1.0f);
            name.close();
            chip(ui, u8"INS", green);
            title.close();

            divider(ui);
            section(ui, u8"AIMBOT", green);
            toggleRow(ui, u8"enable", u8"Enable", &aimEnable, green);
            barRow(ui, u8"Smooth", 0.62f, u8"0.62", green);
            barRow(ui, u8"FOV", 0.45f, u8"120", green);
            chipRow(ui, u8"Key", u8"F1", green);

            divider(ui);
            section(ui, u8"VISUALS", green);
            toggleRow(ui, u8"boxEsp", u8"Box ESP", &espBox, green);
            toggleRow(ui, u8"skeleton", u8"Skeleton", &espSkeleton, green);
            toggleRow(ui, u8"healthBar", u8"Health bar", &espHealth, green);
            barRow(ui, u8"Distance", 0.55f, u8"250m", green);

            divider(ui);
            auto footer = ui.row({.width = Sizing::grow(), .gap = 6.0f});
            action(ui, u8"APPLY", green, true);
            action(ui, u8"RESET", green, false);
            footer.close();
            panel.close();
        }

        // -- B：带 tab 的面板（tab 可点，内容两列 + 子区块） ---------------------
        inline void tabbedPanel(Ui &ui) {
            const Pixel accent = cyan;
            const u8StringView tabs[] = {u8"AIM", u8"VIS", u8"MISC", u8"CFG"};

            auto panel = shellBox(ui, 372.0f, accent);

            auto tabRow = ui.row({.width = Sizing::grow(), .gap = 14.0f, .alignY = Align::Center});
            for (int index = 0; index < static_cast<int>(std::size(tabs)); ++index) {
                auto tabBox = ui.column({.gap = 3.0f});
                ui.button(tabs[index])
                    .padding(Padding{2.0f, 2.0f, 0.0f, 0.0f})
                    .height(Sizing::fixed(19.0f))
                    .frame({.rounding = 2.0f, .hoveredColor = accent.withAlpha(0.08f)})
                    .font(mono())
                    .letterSpacing(1.0f)
                    .textColor(tabIndex == index ? accent : textFaint)
                    .onClick([index](Ui &) { tabIndex = index; });
                ui.column({.width = Sizing::grow(), .height = Sizing::fixed(2.0f)},
                          {.background = tabIndex == index, .color = accent, .rounding = 1.0f});
                tabBox.close();
            }
            tabRow.close();

            divider(ui);

            if (tabIndex == 0) {
                section(ui, u8"AIMBOT", accent);
                auto columns = ui.row({.width = Sizing::grow(), .gap = 16.0f});
                auto left = ui.column({.width = Sizing::grow(), .gap = 4.0f});
                toggleRow(ui, u8"silentAim", u8"Silent aim", &silentAim, accent);
                barRow(ui, u8"Smooth", 0.35f, u8"0.35", accent);
                left.close();
                auto right = ui.column({.width = Sizing::grow(), .gap = 4.0f});
                chipRow(ui, u8"Aim key", u8"MOUSE2", accent);
                barRow(ui, u8"FOV", 0.30f, u8"90", accent);
                right.close();
                columns.close();

                auto target = ui.column({.width = Sizing::grow(), .padding = Padding::all(7.0f), .gap = 4.0f},
                                        {.background = true, .color = sunken, .rounding = 4.0f});
                section(ui, u8"TARGET", accent);
                valueRow(ui, u8"Priority", u8"Distance v", accent);
                valueRow(ui, u8"Hitbox", u8"Head v", accent);
                toggleRow(ui, u8"ignoreTeam", u8"Ignore team", &ignoreTeam, accent);
                target.close();
            } else if (tabIndex == 1) {
                section(ui, u8"ESP", accent);
                auto columns = ui.row({.width = Sizing::grow(), .gap = 16.0f});
                auto left = ui.column({.width = Sizing::grow(), .gap = 4.0f});
                toggleRow(ui, u8"visBox", u8"Box", &visBox, accent);
                toggleRow(ui, u8"visSkeleton", u8"Skeleton", &visSkeleton, accent);
                left.close();
                auto right = ui.column({.width = Sizing::grow(), .gap = 4.0f});
                toggleRow(ui, u8"visHealth", u8"Health", &visHealth, accent);
                toggleRow(ui, u8"visNames", u8"Names", &visNames, accent);
                right.close();
                columns.close();
                divider(ui);
                section(ui, u8"COLORS", accent);
                auto swatches = ui.row({.width = Sizing::grow(), .gap = 6.0f, .alignY = Align::Center});
                const Pixel palette[] = {green, cyan, violet, amber, Pixel::fromBytes(255, 96, 120)};
                for (const Pixel color : palette) {
                    ui.column({.width = Sizing::fixed(18.0f), .height = Sizing::fixed(12.0f)},
                              {.background = true,
                               .color = color.withAlpha(0.75f),
                               .border = color,
                               .borderSize = 1.0f,
                               .rounding = 3.0f});
                }
                swatches.close();
            } else if (tabIndex == 2) {
                section(ui, u8"MISC", accent);
                toggleRow(ui, u8"bunnyHop", u8"Bunny hop", &bunnyHop, accent);
                toggleRow(ui, u8"noRecoil", u8"No recoil", &noRecoil, accent);
                barRow(ui, u8"Speed", 0.72f, u8"1.8x", accent);
                barRow(ui, u8"FOV", 0.50f, u8"110", accent);
                chipRow(ui, u8"Panic", u8"F2", accent);
            } else {
                section(ui, u8"CONFIG", accent);
                valueRow(ui, u8"Profile", u8"legit.cfg", accent);
                valueRow(ui, u8"Autosave", u8"on", accent);
                toggleRow(ui, u8"streamProof", u8"Stream proof", &streamProof, accent);
                chipRow(ui, u8"Reload", u8"F5", accent);
            }

            divider(ui);
            auto footer = ui.row({.width = Sizing::grow(), .gap = 6.0f});
            action(ui, u8"APPLY", accent, true);
            action(ui, u8"SAVE CFG", accent, false);
            footer.close();
            panel.close();
        }

        // -- C：快捷面板（2x2 大按钮 + 两个快捷项） ------------------------------
        inline void quickChip(Ui &ui, u8StringView label, int index, Pixel accent) {
            const bool selected = quickIndex == index;
            ui.button(label)
                .width(Sizing::grow())
                .height(Sizing::fixed(32.0f))
                .padding(Padding{})
                .frame({.background = selected,
                        .color = accent.withAlpha(0.18f),
                        .border = accent.withAlpha(selected ? 0.80f : 0.22f),
                        .borderSize = 1.0f,
                        .rounding = 5.0f,
                        .hoveredColor = accent.withAlpha(0.10f)})
                .font(mono())
                .textAlign(Align::Center)
                .textColor(selected ? accent : textDim)
                .onClick([index](Ui &) { quickIndex = index; });
        }

        inline void quickPanel(Ui &ui) {
            const Pixel accent = violet;
            auto panel = shellBox(ui, 206.0f, accent);

            auto title = rowLine(ui);
            ui.text(u8"QUICK PANEL").font(mono()).color(accent).letterSpacing(1.0f);
            caption(ui, u8"2 x 2", textFaint);
            title.close();
            divider(ui);

            auto columns = ui.row({.width = Sizing::grow(), .gap = 5.0f});
            auto left = ui.column({.width = Sizing::grow(), .gap = 5.0f});
            quickChip(ui, u8"AIM", 0, accent);
            quickChip(ui, u8"MOVE", 2, accent);
            left.close();
            auto right = ui.column({.width = Sizing::grow(), .gap = 5.0f});
            quickChip(ui, u8"VIS", 1, accent);
            quickChip(ui, u8"CFG", 3, accent);
            right.close();
            columns.close();

            divider(ui);
            toggleRow(ui, u8"noclip", u8"noclip", &noclip, accent);
            barRow(ui, u8"speed", 0.72f, u8"1.8x", accent);
            action(ui, u8"PANIC", accent, true);
            panel.close();
        }

        // -- D：HUD 状态条 + 极简面板 -------------------------------------------
        inline void hudPanel(Ui &ui) {
            const Pixel accent = amber;

            auto column = ui.column({.gap = 10.0f, .alignX = Align::Start});

            auto hud = ui.row({.width = Sizing::fixed(420.0f),
                               .padding = Padding{10.0f, 10.0f, 5.0f, 5.0f},
                               .gap = 9.0f,
                               .alignY = Align::Center},
                              {.background = true,
                               .color = shell,
                               .border = accent.withAlpha(0.30f),
                               .borderSize = 1.0f,
                               .rounding = 6.0f});
            ui.column({.width = Sizing::fixed(6.0f), .height = Sizing::fixed(6.0f)},
                      {.background = true, .color = accent, .rounding = 3.0f});
            ui.text(u8"REZERO").font(mono()).color(textBright).letterSpacing(1.0f);
            vruler(ui);
            caption(ui, u8"F1 menu", textFaint);
            caption(ui, u8"F2 panic", textFaint);
            caption(ui, u8"INS", textFaint);
            Detail::spacer(ui);
            caption(ui, u8"60 FPS", accent);
            hud.close();

            auto minimal = shellBox(ui, 176.0f, accent);
            auto title = rowLine(ui);
            ui.text(u8"REZERO").font(mono()).color(accent).letterSpacing(1.0f);
            auto closeBox =
                ui.column({.width = Sizing::fixed(11.0f),
                           .height = Sizing::fixed(11.0f),
                           .alignX = Align::Center,
                           .alignY = Align::Center},
                          {.background = true, .color = raised, .border = line, .borderSize = 1.0f, .rounding = 2.0f});
            ui.column({.width = Sizing::fixed(5.0f), .height = Sizing::fixed(1.0f)},
                      {.background = true, .color = textFaint});
            closeBox.close();
            title.close();
            divider(ui);
            barRow(ui, u8"Speed", 0.70f, u8"", accent);
            barRow(ui, u8"Jump", 0.45f, u8"", accent);
            toggleRow(ui, u8"godMode", u8"God", &godMode, accent);
            action(ui, u8"SAVE", accent, true);
            minimal.close();

            column.close();
        }

        // -- E：横向快捷条（一排开关 chip + 两条滑条） --------------------------
        inline void hotbarChip(Ui &ui, u8StringView label, bool active, Pixel accent) {
            ui.button(label)
                .height(Sizing::fixed(24.0f))
                .padding(Padding{10.0f, 10.0f, 1.0f, 1.0f})
                .frame({.background = active,
                        .color = accent.withAlpha(0.16f),
                        .border = accent.withAlpha(active ? 0.80f : 0.25f),
                        .borderSize = 1.0f,
                        .rounding = 4.0f,
                        .hoveredColor = accent.withAlpha(0.10f)})
                .font(mono())
                .letterSpacing(0.5f)
                .textColor(active ? accent : textDim);
        }

        inline void hotbarPanel(Ui &ui) {
            const Pixel accent = Pixel::fromBytes(255, 104, 132);
            auto panel = shellBox(ui, 508.0f, accent);

            auto title = rowLine(ui);
            ui.text(u8"REZERO // HOTBAR").font(mono()).color(accent).letterSpacing(1.0f);
            chip(ui, u8"F1", accent);
            title.close();
            divider(ui);

            auto chips = ui.row({.width = Sizing::grow(), .gap = 5.0f});
            const u8StringView hotbarLabels[] = {u8"ESP", u8"AIM", u8"SPEED",
                                                 u8"GOD", u8"FLY", u8"NOCLIP"};
            const bool active[] = {true, true, false, false, true, false};
            for (int index = 0; index < static_cast<int>(std::size(hotbarLabels)); ++index) {
                hotbarChip(ui, hotbarLabels[index], active[index], accent);
            }
            chips.close();

            auto sliders = ui.row({.width = Sizing::grow(), .gap = 14.0f, .alignY = Align::Center});
            auto speed = ui.row({.width = Sizing::grow(), .gap = 6.0f, .alignY = Align::Center});
            caption(ui, u8"speed", textDim);
            bar(ui, 0.72f, accent, 64.0f);
            caption(ui, u8"1.8x", accent);
            speed.close();
            auto fov = ui.row({.width = Sizing::grow(), .gap = 6.0f, .alignY = Align::Center});
            caption(ui, u8"fov", textDim);
            bar(ui, 0.50f, accent, 64.0f);
            caption(ui, u8"110", accent);
            fov.close();
            action(ui, u8"RESET", accent, false, Sizing::fixed(80.0f));
            sliders.close();

            panel.close();
        }
    } // namespace Cheat

    inline void drawCheatMenusDemo(Ui &ui) {
        auto page = ui.column({.width = Sizing::grow(), .height = Sizing::grow()},
                              {.background = true, .color = Cheat::sunken});

        ScrollArea scroll(ui, ui.ctx().id(u8"cheatMenus"),
                          {.width = Sizing::grow(), .height = Sizing::grow(), .scrollbar = false});
        {
            auto content = ui.column({.width = Sizing::grow(), .padding = Padding::all(16.0f), .gap = 14.0f});

            auto header = ui.row({.width = Sizing::grow(), .gap = 10.0f, .alignY = Align::Center});
            ui.text(u8"CHEAT MENUS").font(AssetState.body24).color(Cheat::textBright).letterSpacing(2.0f);
            ui.text(u8"compact layouts / UI only").font(Cheat::mono()).color(Cheat::textFaint);
            header.close();

            auto firstRow = ui.row({.width = Sizing::grow(), .gap = 16.0f, .alignY = Align::Start});
            Cheat::trainerPanel(ui);
            Cheat::tabbedPanel(ui);
            Cheat::quickPanel(ui);
            firstRow.close();

            auto secondRow = ui.row({.width = Sizing::grow(), .gap = 16.0f, .alignY = Align::Start});
            Cheat::hudPanel(ui);
            Cheat::hotbarPanel(ui);
            secondRow.close();

            content.close();
        }
        scroll.close();
        page.close();
    }

    //===----------------------------------------------------------------------===//
    // 选择器
    //===----------------------------------------------------------------------===//

    inline const u8StringView DemoNames[] = {
        u8"1. Video demo",    u8"2. Sidebar & scrolling", u8"3. Official website", u8"4. Document (cairo)",
        u8"5. Corner radius", u8"6. Settings (termbox)",  u8"7. Cheat menus",
    };

    using DrawFunction = void (*)(Ui &);

    inline const DrawFunction DrawFunctions[] = {
        drawVideoDemo,        drawSidebarDemo,  drawWebsiteDemo,    drawDocumentDemo,
        drawCornerRadiusDemo, drawSettingsDemo, drawCheatMenusDemo,
    };

    inline void showClayDemos(Context &ctx) {
        const Vector2 display = ctx.displaySize();
        State.time += ctx.deltaTime();

        {
            WindowScope navigation(ctx, u8"Clay demos");
            navigation.id(u8"navigation").position(16.0f, 16.0f).width(230.0f).height(display.y - 32.0f).show([](Ui &ui) {
                ui.text(u8"Ported examples").width(Sizing::grow());
                ui.separator();
                for (int index = 0; index < static_cast<int>(std::size(DemoNames)); ++index) {
                    ui.button(DemoNames[index]).width(Sizing::grow()).onClick([index](Ui &) {
                        State.selected = index;
                        State.fileMenu = false;
                        State.fileHovered = false;
                    });
                }
                ui.separator();
                ui.text(u8"Backend: ReZeroGui Dx11").color(Pixel::fromBytes(150, 150, 160));
            });
        }

        {
            WindowScope demo(ctx, DemoNames[State.selected]);
            demo.id(u8"demo").position(262.0f, 16.0f).width(display.x - 278.0f).height(display.y - 32.0f).show([](Ui &ui) {
                DrawFunctions[State.selected](ui);
            });
        }
    }

} // namespace ClayDemos
