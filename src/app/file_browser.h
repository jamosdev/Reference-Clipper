#pragma once

#include <QObject>

// Desktop integration is replaceable so UI tests never launch a real browser.
class FileBrowser : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    void reveal(const QString& output);

signals:
    void failed(const QString& message);

protected:
    virtual void selectFile(const QString& path);
    virtual bool openFolder(const QString& folder);
    void showParent(const QString& path);
};
