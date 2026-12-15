#include "app/folder_edit.h"

#include <QDir>
#include <QDirListing>
#include <QFileInfo>
#include <QKeyEvent>
#include <QMimeData>
#include <QPromise>
#include <QTextBlock>
#include <QThreadPool>

#include "app/theme.h"
#include "app/widgets.h"

QString expandedFolder(const QString& text)
{
    const QString path = QDir::fromNativeSeparators(text);
    if (path.isEmpty()) return {};
    if (path == "~") return QDir::homePath();
    if (path.startsWith("~/")) return QDir::homePath() + path.mid(1);
    if (QDir::isAbsolutePath(path)) return path;
    return QDir::home().filePath(path);
}

FolderMatch matchFolder(const QString& text)
{
    const QString path = expandedFolder(text);
    if (path.isEmpty()) return {};
    const int offset = int(path.size() - text.size());
    if (QFileInfo(path).isDir()) return {int(text.size()), int(text.size())};

    // Walk back to the nearest existing parent, then inspect only its children.
    int end = int(path.size());
    while (end > 0) {
        const int start = int(path.lastIndexOf('/', end - 1)) + 1;
        if (!start) return {};
        const QString parent = path.left(start);
        if (QFileInfo(parent).isDir()) {
            QString component = path.mid(start, end - start);
            int existing = 0, matching = 0;
#ifdef Q_OS_WIN
            component = component.toLower();
#endif
            using Flag = QDirListing::IteratorFlag;
            for (const auto& entry : QDirListing(parent, Flag::DirsOnly | Flag::IncludeHidden | Flag::ResolveSymlinks)) {
                QString name = entry.fileName();
#ifdef Q_OS_WIN
                name = name.toLower();
#endif
                int n = 0;
                while (n < component.size() && n < name.size() && component[n] == name[n]) ++n;
                if (n && component[n - 1].isHighSurrogate()) --n;
                matching = qMax(matching, n);
                if (n == name.size()) existing = qMax(existing, n);
            }
            return {qMax(0, start + existing - offset), qMax(0, start + matching - offset)};
        }
        end = start - 1;
    }
    return {};
}

FolderEdit::FolderEdit(QWidget* parent, Lookup lookup)
    : QPlainTextEdit(parent), lookup_(std::move(lookup))
{
    setAccessibleName("Folder (remembered)");
    setFont(ui::monoFont(12));
    setLineWrapMode(NoWrap);
    setTabChangesFocus(true);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    document()->setDocumentMargin(0);
    setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    setFixedHeight(fontMetrics().height() + 14);
    connect(this, &QPlainTextEdit::textChanged, this, &FolderEdit::requestMatch);
    connect(&watcher_, &QFutureWatcherBase::finished, this, [this] {
        busy_ = false;
        if (pending_) {
            requestMatch();
            return;
        }
        match_ = watcher_.result();
        applyColors();
    });
    connect(&Theme::instance(), &Theme::changed, this, &FolderEdit::applyColors);
}

void FolderEdit::requestMatch()
{
    match_ = {};
    document()->firstBlock().layout()->clearFormats();
    viewport()->update();
    // One lookup in flight. A newer edit supersedes its result even if the
    // user returns to the same text. Never join a filesystem worker here.
    pending_ = busy_;
    if (busy_ || document()->isEmpty()) return;
    busy_ = true;
    QPromise<FolderMatch> promise;
    promise.start();
    watcher_.setFuture(promise.future());
    QThreadPool::globalInstance()->start([promise = std::move(promise), lookup = lookup_, text = toPlainText()]() mutable {
        promise.addResult(lookup(text));
        promise.finish();
    });
}

void FolderEdit::applyColors()
{
    if (busy_) return;
    const auto& colors = Theme::tokens();
    QList<QTextLayout::FormatRange> ranges;
    const auto add = [&](int from, int to, const QColor& color) {
        if (from >= to) return;
        QTextCharFormat format;
        format.setForeground(color);
        ranges.append({from, to - from, format});
    };
    add(0, match_.existing, colors.folderExists);
    add(match_.existing, match_.matching, colors.folderPrefix);
    add(match_.matching, document()->characterCount() - 1, colors.folderMissing);
    document()->firstBlock().layout()->setFormats(ranges);
    viewport()->update();
}

void FolderEdit::setFolder(const QString& path)
{
    saved_ = path;
    const QString display = ui::tildePath(path);
    if (toPlainText() != display) setPlainText(display);
    else requestMatch();
}

bool FolderEdit::commit()
{
    const QString text = toPlainText();
    if (text.isEmpty()) return false;
    const QString path = QDir::cleanPath(expandedFolder(text));
    if (path != saved_) emit folderCommitted(path);
    return true;
}

void FolderEdit::keyPressEvent(QKeyEvent* event)
{
    switch (event->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter: commit(); return;
    case Qt::Key_Escape: setFolder(saved_); return;
    default: QPlainTextEdit::keyPressEvent(event);
    }
}

void FolderEdit::focusOutEvent(QFocusEvent* event)
{
    QPlainTextEdit::focusOutEvent(event);
    if (event->reason() != Qt::PopupFocusReason) commit();
}

void FolderEdit::focusInEvent(QFocusEvent* event)
{
    QPlainTextEdit::focusInEvent(event);
    requestMatch();
}

void FolderEdit::insertFromMimeData(const QMimeData* data)
{
    insertPlainText(data->text().section('\n', 0, 0).section('\r', 0, 0));
}
