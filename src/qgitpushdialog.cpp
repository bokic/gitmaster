// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qgitpushdialog.h"
#include "ui_qgitpushdialog.h"

#include <QHeaderView>
#include <QSignalBlocker>


QGitPushDialog::QGitPushDialog(QGitRepository *parent)
    : QDialog(parent)
    , ui(new Ui::QGitPushDialog)
{
    ui->setupUi(this);

    QGit *git = parent ? parent->git() : nullptr;

    ui->branches_tableWidget->setColumnCount(2);
    ui->branches_tableWidget->horizontalHeader()->setSectionResizeMode(0, QHeaderView::Stretch);
    ui->branches_tableWidget->horizontalHeader()->setSectionResizeMode(1, QHeaderView::ResizeToContents);

    if (git)
    {
        const auto remoteBranches = git->branches(GIT_BRANCH_REMOTE);
        for (const auto &rb : remoteBranches)
        {
            QString rbName = rb.name();
            if (rbName.startsWith(QStringLiteral("refs/remotes/")))
            {
                rbName = rbName.mid(13);
            }
            m_remoteBranchNames.insert(rbName);
        }

        const auto currentBranch = git->currentBranch();
        const auto localBranches = git->branches(GIT_BRANCH_LOCAL);

        const QSignalBlocker tableBlocker(ui->branches_tableWidget);
        ui->branches_tableWidget->setRowCount(static_cast<int>(localBranches.size()));

        for (int row = 0; row < localBranches.size(); ++row)
        {
            const auto &localBranch = localBranches.at(row);
            const QString branchName = localBranch.name();
            m_branchUpstreams.insert(branchName, git->branchUpstream(branchName));

            QTableWidgetItem *item = new QTableWidgetItem(branchName);
            item->setData(Qt::UserRole, branchName);
            item->setFlags((item->flags() & ~Qt::ItemIsEditable) | Qt::ItemIsUserCheckable);
            if (branchName == currentBranch)
            {
                QFont font = item->font();
                font.setBold(true);
                item->setFont(font);
                item->setCheckState(Qt::Checked);
            }
            else
            {
                item->setCheckState(Qt::Unchecked);
            }
            ui->branches_tableWidget->setItem(row, 0, item);

            QTableWidgetItem *statusItem = new QTableWidgetItem();
            statusItem->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable);
            statusItem->setTextAlignment(Qt::AlignRight | Qt::AlignVCenter);
            statusItem->setForeground(palette().color(QPalette::PlaceholderText));
            ui->branches_tableWidget->setItem(row, 1, statusItem);
        }

        const auto remotes = git->remotes();
        for (const auto &rem : remotes)
        {
            const int idx = ui->remote_comboBox->count();
            ui->remote_comboBox->addItem(rem.name, rem.url);
            ui->remote_comboBox->setItemData(idx, false, Qt::UserRole + 1);
        }
    }

    const int customIdx = ui->remote_comboBox->count();
    ui->remote_comboBox->addItem(tr("custom"));
    ui->remote_comboBox->setItemData(customIdx, true, Qt::UserRole + 1);

    updateBranchStatuses();
    updateUpstreamCheckboxState();
}

QGitPushDialog::~QGitPushDialog()
{
    delete ui;
}

bool QGitPushDialog::isCustomRemote() const
{
    return ui->remote_comboBox->currentData(Qt::UserRole + 1).toBool();
}

QString QGitPushDialog::remote() const
{
    if (isCustomRemote())
    {
        return ui->url_lineEdit->text();
    }
    return ui->remote_comboBox->currentText();
}

QStringList QGitPushDialog::branches() const
{
    QStringList ret;

    for (int row = 0; row < ui->branches_tableWidget->rowCount(); ++row)
    {
        auto *item = ui->branches_tableWidget->item(row, 0);
        if (item && item->checkState() == Qt::Checked)
        {
            const QString stored = item->data(Qt::UserRole).toString();
            ret.append(stored.isEmpty() ? item->text() : stored);
        }
    }

    return ret;
}

bool QGitPushDialog::tags() const
{
    return ui->pushAllTags_checkBox->isChecked();
}

bool QGitPushDialog::force() const
{
    return ui->forcePush_checkBox->isChecked();
}

bool QGitPushDialog::setUpstream() const
{
    return ui->setUpstream_checkBox->isEnabled() && ui->setUpstream_checkBox->isChecked();
}

void QGitPushDialog::updateBranchStatuses()
{
    const bool custom = isCustomRemote();
    const QString remName = ui->remote_comboBox->currentText();

    const QSignalBlocker tableBlocker(ui->branches_tableWidget);
    for (int row = 0; row < ui->branches_tableWidget->rowCount(); ++row)
    {
        auto *nameItem = ui->branches_tableWidget->item(row, 0);
        auto *statusItem = ui->branches_tableWidget->item(row, 1);
        if (!nameItem || !statusItem)
            continue;

        if (custom || remName.isEmpty())
        {
            statusItem->setText(QString());
            continue;
        }

        const QString branchName = nameItem->data(Qt::UserRole).toString();
        const QString remoteRef = remName + QLatin1Char('/') + branchName;
        const QString upstream = m_branchUpstreams.value(branchName);

        if (!m_remoteBranchNames.contains(remoteRef))
        {
            statusItem->setText(tr("local only \u2014 new on %1").arg(remName));
        }
        else if (upstream.isEmpty())
        {
            statusItem->setText(tr("untracked (%1 exists)").arg(remoteRef));
        }
        else
        {
            statusItem->setText(tr("tracks %1").arg(upstream));
        }
    }
}

void QGitPushDialog::updateUpstreamCheckboxState()
{
    const QSignalBlocker blocker(ui->setUpstream_checkBox);

    if (isCustomRemote())
    {
        ui->setUpstream_checkBox->setEnabled(false);
        ui->setUpstream_checkBox->setChecked(false);
        return;
    }

    ui->setUpstream_checkBox->setEnabled(true);
    if (m_userToggledSetUpstream)
        return;

    const QString remName = ui->remote_comboBox->currentText();
    bool needsUpstream = false;

    for (int row = 0; row < ui->branches_tableWidget->rowCount(); ++row)
    {
        auto *item = ui->branches_tableWidget->item(row, 0);
        if (!item || item->checkState() != Qt::Checked)
            continue;

        const QString branchName = item->data(Qt::UserRole).toString();
        const QString remoteRef = remName + QLatin1Char('/') + branchName;
        if (!m_remoteBranchNames.contains(remoteRef) || m_branchUpstreams.value(branchName).isEmpty())
        {
            needsUpstream = true;
            break;
        }
    }

    ui->setUpstream_checkBox->setChecked(needsUpstream);
}

void QGitPushDialog::on_selectAllBranches_checkBox_checkStateChanged(const Qt::CheckState &value)
{
    {
        const QSignalBlocker tableBlocker(ui->branches_tableWidget);
        if (value == Qt::Checked)
        {
            m_savedBranchStates.clear();
            m_savedBranchStates.reserve(ui->branches_tableWidget->rowCount());
            for (int row = 0; row < ui->branches_tableWidget->rowCount(); ++row)
            {
                auto *item = ui->branches_tableWidget->item(row, 0);
                m_savedBranchStates.append(item->checkState());
                item->setCheckState(Qt::Checked);
            }

            ui->branches_tableWidget->setEnabled(false);
        }
        else
        {
            for (int row = 0; row < ui->branches_tableWidget->rowCount(); ++row)
            {
                auto *item = ui->branches_tableWidget->item(row, 0);
                if (row < m_savedBranchStates.size())
                {
                    item->setCheckState(m_savedBranchStates.at(row));
                }
            }
            m_savedBranchStates.clear();

            ui->branches_tableWidget->setEnabled(true);
        }
    }

    updateUpstreamCheckboxState();
}

void QGitPushDialog::on_remote_comboBox_currentIndexChanged(int index)
{
    QString url;

    if (index >= 0)
    {
        url = ui->remote_comboBox->itemData(index).toString();
        ui->url_lineEdit->setText(url);
    }

    if (!url.isEmpty())
    {
        ui->url_lineEdit->setEnabled(false);
    }
    else
    {
        ui->url_lineEdit->setEnabled(true);
        ui->url_lineEdit->setFocus();
    }

    updateBranchStatuses();
    updateUpstreamCheckboxState();
}

void QGitPushDialog::on_branches_tableWidget_itemChanged(QTableWidgetItem *item)
{
    if (item && item->column() == 0)
    {
        updateUpstreamCheckboxState();
    }
}

void QGitPushDialog::on_setUpstream_checkBox_clicked()
{
    m_userToggledSetUpstream = true;
}
