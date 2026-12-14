#pragma once

#include "qgitrepository.h"

#include <QStringList>
#include <QString>
#include <QDialog>
#include <QHash>
#include <QSet>
#include <QVector>


class QTableWidgetItem;

namespace Ui {
class QGitPushDialog;
}

class QGitPushDialog : public QDialog
{
    Q_OBJECT

public:
    explicit QGitPushDialog(QGitRepository *parent = nullptr);
    ~QGitPushDialog();

    QString remote() const;
    QStringList branches() const;
    bool tags() const;
    bool force() const;
    bool setUpstream() const;

private slots:
    void on_selectAllBranches_checkBox_checkStateChanged(const Qt::CheckState &value);
    void on_remote_comboBox_currentIndexChanged(int index);
    void on_branches_tableWidget_itemChanged(QTableWidgetItem *item);
    void on_setUpstream_checkBox_clicked();

private:
    bool isCustomRemote() const;
    void updateBranchStatuses();
    void updateUpstreamCheckboxState();

    Ui::QGitPushDialog *ui = nullptr;
    QVector<Qt::CheckState> m_savedBranchStates;
    QSet<QString> m_remoteBranchNames;
    QHash<QString, QString> m_branchUpstreams;
    bool m_userToggledSetUpstream = false;
};
