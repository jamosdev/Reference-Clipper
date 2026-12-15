#pragma once

#include <QFutureWatcher>
#include <QPlainTextEdit>
#include <functional>

// Exclusive offsets in the user's text, before home expansion.
struct FolderMatch {
    int existing = 0;
    int matching = 0;
};

QString expandedFolder(const QString& text);
FolderMatch matchFolder(const QString& text);

class FolderEdit : public QPlainTextEdit {
    Q_OBJECT
public:
    using Lookup = std::function<FolderMatch(const QString&)>;
    explicit FolderEdit(QWidget* parent = nullptr, Lookup lookup = matchFolder);
    void setFolder(const QString& path);
    bool commit();
    void requestMatch();

signals:
    void folderCommitted(const QString& path);

protected:
    void keyPressEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    void insertFromMimeData(const QMimeData* data) override;

private:
    void applyColors();

    QString saved_;
    Lookup lookup_;
    QFutureWatcher<FolderMatch> watcher_;
    bool busy_ = false;
    bool pending_ = false;
    FolderMatch match_;
};
