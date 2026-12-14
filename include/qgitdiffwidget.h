#pragma once

#include "qgit.h"

#include <QWidget>
#include <QVector>
#include <QString>
#include <QRect>
#include <QList>
#include <QMap>


class QGitDiffWidgetPrivate;
class QGitDiffWidgetPrivateLine;

class QGitDiffWidget : public QWidget
{
    Q_OBJECT
    Q_PROPERTY( bool readonly READ readonly WRITE setReadonly DESIGNABLE true )
public:
    enum class InlineDiffMode {
        Off,
        CharacterLevel,
        WordLevel
    };

    enum class DiffViewMode {
        Unified,
        SideBySide
    };

    explicit QGitDiffWidget(QWidget *parent = nullptr);
    ~QGitDiffWidget() = default;

    void setGitDiff(const QString &first, const QString &second, const QStringList &files, const QMap<QString, git_status_t> &statuses = QMap<QString, git_status_t>());
    void setReadonly(bool readonly = true);
    void setIgnoreWhitespace(bool ignore);
    void setLinesOfContent(int lines);
    void setInlineDiffMode(InlineDiffMode mode);
    void setDiffViewMode(DiffViewMode mode);
    void setShowWhitespaceChars(bool show);
    void refresh();
    bool readonly() const;

    int hoverFile() const;
    int hoverHunk() const;
    int hoverLine() const;
    QVector<QGitDiffWidgetLine> linesAt(int fileIdx, int hunkIdx, int lineIdx, QString &fileName) const;

signals:
    void requestGitDiff(const QString &first, const QString &second, const QStringList &files, uint32_t context_lines, bool ignoreWhitespace);
    void requestBinaryContent(const QString &first, const QString &second, const QString &oldPath, const QString &newPath, const QByteArray &oldOid, const QByteArray &newOid, int maxBytes = 64 * 1024);
    void select(const QString &file, const QVector<QGitDiffWidgetLine> &lines);

public slots:
    void responseGitDiff(const QString &first, const QString &second, const QList<QGitDiffFile> &diff, const QGitError &error);
    void responseBinaryContent(const QString &first, const QString &second, const QString &filePath, const QByteArray &oldData, const QByteArray &newData, bool oldTruncated, bool newTruncated, quint64 oldTotalSize, quint64 newTotalSize, const QGitError &error);

protected:
    void paintEvent(QPaintEvent *event) override;
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void moveEvent(QMoveEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void initFonts();
    void updatePosition();
    void updateLayoutWidths();
    void relayoutFiles();

private:
    QGitDiffWidgetPrivate *m_private = nullptr;
    QString m_requestedFirst;
    QString m_requestedSecond;
    QStringList m_requestedFiles;
    QMap<QString, git_status_t> m_fileStatuses;
    QFont m_font;
    QFont m_uiFont;
    int m_fontHeight = 0;
    int m_fontAscent = 0;
    int m_hoverFile = -1;
    int m_hoverHunk = -1;
    int m_hoverLine = -1;
    int m_hoverSide = 0; // 0 = old (left), 1 = new (right), -1 = none
    int m_hoverHexFile = -1;
    bool m_readonly = false;
    int m_linesOfContent = 3;
    bool m_ignoreWhitespace = false;
    InlineDiffMode m_inlineDiffMode = InlineDiffMode::CharacterLevel;
    DiffViewMode m_diffViewMode = DiffViewMode::Unified;
    bool m_showWhitespaceChars = false;
};

