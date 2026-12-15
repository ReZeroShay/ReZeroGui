add_executable(ClayDemos WIN32 main.cpp ClayDemosAssets.cpp)

target_link_libraries(ClayDemos PRIVATE ReZero::ReZeroGui)

# stb_image：demo 里用来把 png 解码成 RGBA（实现放在 ClayDemosAssets.cpp）。
target_include_directories(ClayDemos PRIVATE ${CMAKE_SOURCE_DIR}/third_party/stb)

# 这个 demo 的 TU 里编进了整套字体光栅化（header-only）。Debug 默认的 /Od /RTC1 会让
# 预载几套字体慢到像卡死（Debug 5 秒 +，Release 不到 1 秒），所以只给这个目标开优化。
# /RTC1 和 /O2 互斥，先把 /RTC1 从本目录的 Debug 标志里摘掉。
if(MSVC)
    string(REPLACE "/RTC1" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Od" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    string(REPLACE "/Ob0" "" CMAKE_CXX_FLAGS_DEBUG "${CMAKE_CXX_FLAGS_DEBUG}")
    target_compile_options(ClayDemos PRIVATE /O2 /Ob2)
endif()

# 这个 demo 的 TU 里编进了整套字体光栅化（header-only），Debug 下预载几套字体会慢到像卡死；
# 单独给这个目标开优化，不改全局 build type。

# 资源跟着 exe 走，运行时不依赖源码树路径。
add_custom_command(TARGET ClayDemos POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory ${CMAKE_CURRENT_SOURCE_DIR}/assets
            $<TARGET_FILE_DIR:ClayDemos>/assets)

# The backend header pulls in d3dcompiler for runtime shader compilation.
target_link_libraries(ClayDemos PRIVATE d3d11.lib dxgi.lib d3dcompiler.lib)
