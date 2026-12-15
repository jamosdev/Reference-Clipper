#include "app/file_browser.h"

#include <QDesktopServices>
#include <QDir>
#include <QFileInfo>
#include <QUrl>
#ifdef Q_OS_LINUX
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#elif defined(Q_OS_WIN)
#include <QProcess>
#endif

void FileBrowser::reveal(const QString& output)
{
    const QFileInfo file(output);
    if (file.isFile()) selectFile(file.absoluteFilePath());
    else showParent(output);
}

void FileBrowser::selectFile(const QString& path)
{
#ifdef Q_OS_LINUX
    auto request = QDBusMessage::createMethodCall("org.freedesktop.FileManager1", "/org/freedesktop/FileManager1",
                                                  "org.freedesktop.FileManager1", "ShowItems");
    request << QStringList{QUrl::fromLocalFile(path).toString(QUrl::FullyEncoded)} << QString();
    auto* call = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(request), this);
    connect(call, &QDBusPendingCallWatcher::finished, this, [this, path](QDBusPendingCallWatcher* reply) {
        reply->deleteLater();
        if (reply->isError()) showParent(path);
    });
#elif defined(Q_OS_WIN)
    if (!QProcess::startDetached("explorer.exe", {"/select,", QDir::toNativeSeparators(path)}))
        showParent(path);
#else
    showParent(path);
#endif
}

void FileBrowser::showParent(const QString& path)
{
    const QString folder = QFileInfo(path).absolutePath();
    if (!QFileInfo(folder).isDir() || !openFolder(folder))
        emit failed(QString("Cannot open folder: %1").arg(QDir::toNativeSeparators(folder)));
}

bool FileBrowser::openFolder(const QString& folder)
{
    return QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}
