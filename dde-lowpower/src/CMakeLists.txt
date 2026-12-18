# SPDX-FileCopyrightText: 2023 UnionTech Software Technology Co., Ltd.
#
# SPDX-License-Identifier: GPL-3.0-or-later

set(Lowpower_Name dde-lowpower)

find_package(Qt6 REQUIRED COMPONENTS WaylandClient)

# Qt 6.10 起，私有模块目标(如 Qt6::GuiPrivate)拆分为独立的 CMake 包，不再随主模块自动创建，需显式查找；
# 更早版本该目标由 Qt6GuiTargets.cmake 自动创建，无需额外处理
if(Qt6_VERSION VERSION_GREATER_EQUAL 6.10)
    find_package(Qt6 REQUIRED COMPONENTS GuiPrivate)
endif()

pkg_check_modules(WAYLAND_PROTOCOLS REQUIRED wayland-protocols>=1.43)
pkg_get_variable(WAYLAND_PROTOCOLS_DATADIR wayland-protocols pkgdatadir)

add_executable(${Lowpower_Name}
    ${Lowpower_SRCS}
    main.cpp
    images.qrc
    shortcutinhibition.cpp
    shortcutinhibition.h
    waylandoverlay.cpp
    waylandoverlay.h
)

qt_generate_wayland_protocol_client_sources(${Lowpower_Name}
    PRIVATE_CODE
    FILES
        ${WAYLAND_PROTOCOLS_DATADIR}/staging/xdg-toplevel-tag/xdg-toplevel-tag-v1.xml
        ${WAYLAND_PROTOCOLS_DATADIR}/stable/xdg-shell/xdg-shell.xml
        ${WAYLAND_PROTOCOLS_DATADIR}/unstable/keyboard-shortcuts-inhibit/keyboard-shortcuts-inhibit-unstable-v1.xml
)

target_include_directories(${Lowpower_Name} PUBLIC
    ${Lowpower_Includes}
)

target_link_libraries(${Lowpower_Name} PRIVATE
    ${Lowpower_Libraries}
    Qt6::GuiPrivate
    Qt6::WaylandClient
)

## bin
install(TARGETS ${Lowpower_Name} DESTINATION ${DAEMON_LIB_PATH})
