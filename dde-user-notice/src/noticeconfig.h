// SPDX-FileCopyrightText: 2026 UnionTech Software Technology Co., Ltd.
//
// SPDX-License-Identifier: GPL-3.0-or-later

#ifndef NOTICECONFIG_H
#define NOTICECONFIG_H

#include <DConfig>
#include <QFile>
#include <QString>
#include <QVariant>

// "用户须知"的配置项由 dde-session-ui 的 org.deepin.dde.session.ui schema 提供，
// 与 os-config 中的 override 使用同一套 key。
namespace UserNoticeConfig {

inline const QString AppId = QStringLiteral("org.deepin.dde.session.ui");
inline const QString KeyShowUserNotice = QStringLiteral("showUserNotice");
inline const QString KeyUserNoticePath = QStringLiteral("userNoticePath");

inline Dtk::Core::DConfig *config()
{
    static Dtk::Core::DConfig *cfg =
            Dtk::Core::DConfig::create(AppId, AppId, QString(), nullptr);
    return cfg;
}

enum class NoticeStatus {
    Ready,          // 配置有效且须知文件可读
    Hidden,         // showUserNotice 为 false
    InvalidConfig,  // DConfig 无效或创建失败
    InvalidPath,    // userNoticePath 为空
    UnreadableFile, // 文件不存在、为空或无法读取
};

struct NoticeResult {
    NoticeStatus status;
    QString path;
};

inline NoticeResult load()
{
    Dtk::Core::DConfig *cfg = config();
    if (!cfg || !cfg->isValid()) {
        return {NoticeStatus::InvalidConfig, {}};
    }

    if (!cfg->value(KeyShowUserNotice, false).toBool()) {
        return {NoticeStatus::Hidden, {}};
    }

    const QString path = cfg->value(KeyUserNoticePath, QString()).toString();
    if (path.isEmpty()) {
        return {NoticeStatus::InvalidPath, {}};
    }

    QFile file(path);
    if (!file.exists() || file.size() <= 0
            || !file.open(QIODevice::ReadOnly)) {
        return {NoticeStatus::UnreadableFile, path};
    }
    file.close();

    return {NoticeStatus::Ready, path};
}

} // namespace UserNoticeConfig

#endif // NOTICECONFIG_H
