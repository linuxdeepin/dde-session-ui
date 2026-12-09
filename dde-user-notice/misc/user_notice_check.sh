#!/bin/bash
# SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
# SPDX-License-Identifier: GPL-3.0-or-later
#
# 供 greeter 的 pre-greeter 调用：返回 0 表示需要显示"用户须知"
exec /usr/bin/dde-user-notice --check
