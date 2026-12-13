#pragma once

#include <QNetworkAccessManager>
#ifndef QT_NO_SSL
#include <QSslError>
#endif
#include <QListWidgetItem>
#include <QTreeWidgetItem>
#include <QThread>
#include <QWidget>
#include <QIcon>
#include <utility>

#include "qgit.h"
#include "qgitcommit.h"
#include "qgitbranch.h"
#include "qgittag.h"


namespace Ui {
class QGitRepository;
}

class QComboBoxGitDiffOptions;
class QGitFileStatusTreeWidget;

class QGitRepository : public QWidget
{
    Q_OBJECT

public:
    explicit QGitRepository(const QString &path, QWidget *parent);
    ~QGitRepository();
    void refreshData();
    void stash(const QString &name, QGit::StashOptions options = QGit::StashOption::None);
    void branchDialog();
    void worktreeDialog();
    void gitFlowDialog();
    void commit();
    void fetch();
    void pull();
    void push();
    void merge();
    void rebase();
    void interactiveRebase(const QString &baseCommitId = QString());
    void addSubmoduleDialog();
    void removeSubmoduleDialog(const QString &subName = QString());
    void submodulePointerDialog(const QString &subName = QString());
    void exportPatchDialog(const QString &commitHash = QString());
    void exportArchiveDialog(const QString &refOrCommit = QString());
    void applyPatchDialog();
    void applyPatchesPrompt(const QStringList &patchFiles);
    void continueOperation();
    void abortOperation();
    void skipRebase();
    void resolveActiveConflicts();
    void updateOperationBanner();
    git_repository_state_t repositoryState() const;
    QGit *git() const;
    void navigateToCommit(const QString &hash);
    bool hasRemotes() const { return m_hasRemotes; }
    bool hasCommitsToPush() const { return m_hasCommitsToPush; }
    bool hasStashableChanges() const { return m_hasStashableChanges; }
    QString repositoryPath() const { return m_path; }

signals:
    void localStash(const QString &name, QGit::StashOptions options);
    void repositoryPush(const QString &remote, const QStringList &branches, QGit::PushOptions options);
    void repositoryPull(const QString &remote, const QString &branch, QGit::PullOptions options = QGit::PullOption::None);
    void repositoryFetch(QGit::FetchOptions options = QGit::FetchOption::None);
    void repositoryFetchRemote(const QString &remote, QGit::FetchOptions options = QGit::FetchOption::None);
    void repositoryBranches();
    void repositoryStashes();
    void repositoryChangedFiles(int show, int sort, bool reversed);
    void repositoryStageFiles(const QStringList &items);
    void repositoryUnstageFiles(const QStringList &items);
    void repositoryCommit(const QString &message, QGit::CommitOptions options);
    void repositoryGetCommits(const QString &branchRef, int offset, int length);
    void repositorySearchCommits(const QString &text, const QString &type);
    void repositoryAbortSearch();
    void repositoryGetCommitDiff(const QString &commitId, bool ignoreWhitespace = false);
    void stageFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines);
    void unstageFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines);
    void repositoryDiscardFiles(const QStringList &items);
    void repositoryDiscardFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines);
    void deleteBranches(const QList<QGitBranch> &branches, bool force);
    void repositoryMerge(const QString &branchName,
                         QGit::MergeOptions options = QGit::MergeOption::CommitImmediately,
                         int renameSimilarity = 50);
    void repositoryRebase(const QString &upstream, const QString &branch = "", const QString &onto = "");
    void repositoryInteractiveRebase(const QString &baseCommitId, const QList<QGitRebaseTodoItem> &todoList);
    void repositoryRenameBranch(const QString &oldName, const QString &newName);
    void repositoryRenameTag(const QString &oldName, const QString &newName);
    void repositoryCreateTag(const QString &name, const QString &targetObjectId, const QString &message, bool force);
    void repositoryUpdateSubmodule(const QString &name, bool recursive = false);
    void repositoryUpdateAllSubmodules(bool recursive = true);
    void repositoryInitSubmodule(const QString &name);
    void repositorySyncSubmodule(const QString &name);
    void repositoryAddSubmodule(const QString &url, const QString &path, const QString &branch, bool force);
    void repositoryRemoveSubmodule(const QString &name, QGit::SubmoduleRemoveOptions options);
    void repositorySetSubmodulePointer(const QString &name, const QString &targetRefOrCommit, const QString &branch);
    void repositoryClean(QGit::CleanOptions options = QGit::CleanOption::None);
    void repositoryApplyPatch(const QString &patchPath);
    void repositoryApplyPatches(const QStringList &patchPaths);
    void repositoryExportPatches(const QStringList &commitIds, const QString &outputDir, const QString &customFilePath, const QString &subjectPrefix, QGit::ExportPatchOptions options = QGit::ExportPatchOption::Numbered | QGit::ExportPatchOption::DetectRenames);
    void repositoryExportArchive(const QString &refOrCommit, const QString &outputFilePath, const QString &prefix, const QString &format);
    void repositorySetNote(const QString &commitHash, const QString &note);
    void repositoryRemoveNote(const QString &commitHash);
    void repositoryCreateLocalBranch(const QString &name, const QString &commit_id, QGit::BranchCreateOptions options = QGit::BranchCreateOption::None);
    void repositoryCherrypick(const QString &commitId);
    void repositoryRevert(const QString &commitId);
    void repositoryReset(const QString &commitId, git_reset_t type);
    void repositoryAddWorktree(const QString &name, const QString &path, const QString &branch, bool newBranch);
    void repositoryRemoveWorktree(const QString &name);
    void repositoryLockWorktree(const QString &name, bool lock);
    void repositoryCheckoutBranch(const QString &name);
    void repositorySetUpstream(const QString &branchName, const QString &upstreamBranchName);
    void repositoryDeleteTag(const QString &name);
    void repositoryContinueOperation();
    void repositoryAbortOperation();
    void repositorySkipRebase();
    void repositoryStashApply(const QString &name);
    void repositoryStashPop(const QString &name);
    void repositoryStashRemove(const QString &name);
    void statusMessage(const QString &text);
    void clearStatusMessage();
    void openRepositoryRequested(const QString &path);
    void updateRemoteActionsRequested();
    void setStashEnabledRequested(bool enabled);
    void refreshRepositoryTreeRequested();

protected:
    void keyPressEvent(QKeyEvent *event) override;
    bool event(QEvent *event) override;

private slots:
    void gravatarImageDownloadFinished(QNetworkReply *reply);
#ifndef QT_NO_SSL
    void sslErrorsOccurred(QNetworkReply *reply, const QList<QSslError> &errors);
#endif
    void localStashSaveReply(const QGitError &error);
    void localStashRemoveReply(const QGitError &error);
    void repositoryFetchReply(const QGitError &error);
    void repositoryPullReply(const QGitError &error);
    void repositoryPushReply(const QGitError &error);
    void repositoryMergeReply(const QGitError &error);
    void repositoryRebaseReply(const QGitError &error);
    void repositoryInteractiveRebaseReply(const QGitError &error);
    void repositoryUpdateSubmoduleReply(const QGitError &error);
    void repositoryUpdateAllSubmodulesReply(const QGitError &error);
    void repositoryInitSubmoduleReply(const QGitError &error);
    void repositorySyncSubmoduleReply(const QGitError &error);
    void repositoryAddSubmoduleReply(const QGitError &error);
    void repositoryRemoveSubmoduleReply(const QGitError &error);
    void repositorySetSubmodulePointerReply(const QGitError &error);
    void repositoryCreateLocalBranchReply(const QGitError &error);
    void repositoryCherrypickReply(const QGitError &error);
    void repositoryRevertReply(const QGitError &error);
    void repositoryResetReply(const QGitError &error);
    void repositoryContinueOperationReply(const QGitError &error);
    void repositoryAbortOperationReply(const QGitError &error);
    void repositorySkipRebaseReply(const QGitError &error);
    void repositoryAddWorktreeReply(const QGitError &error);
    void repositoryRemoveWorktreeReply(const QGitError &error);
    void repositoryLockWorktreeReply(const QGitError &error);
    void repositoryBranchesAndTagsReply(const QList<QGitBranch> &branches, const QList<QGitTag> &tags, const QList<QGitSubmodule> &submodules, const QList<QGitWorktree> &worktrees, QGit::RepoStatusFlags statusFlags, const QGitError &error);
    void repositoryStashesReply(const QStringList &stashes, const QGitError &error);
    void repositoryChangedFilesReply(const QList<std::pair<QString, git_status_t>> &files, const QGitError &error);
    void uncommittedFilesCountReply(int count);
    void repositoryStageFilesReply(const QGitError &error);
    void repositoryUnstageFilesReply(const QGitError &error);
    void repositoryDiscardFilesReply(const QGitError &error);
    void repositoryCleanReply(const QGitError &error);
    void repositoryApplyPatchReply(const QGitError &error);
    void repositoryApplyPatchesReply(const QStringList &appliedFiles, const QGitError &error);
    void repositoryExportPatchesReply(const QStringList &createdFiles, const QGitError &error);
    void repositoryExportArchiveReply(const QString &createdFile, const QGitError &error);
    void repositorySetNoteReply(const QGitError &error);
    void repositoryRemoveNoteReply(const QGitError &error);
    void repositoryCommitReply(const QString &commit_id, const QGitError &error);
    void repositoryGetCommitsReply(const QList<QGitCommit> &commits, const QGitError &error);
    void repositoryGetCommitDiffReply(const QString &commitId, const QGitCommit &diff, const QGitError &error);
    void deleteBranchesReply(const QGitError &error);
    void historyTableSliderMoved(int pos);
    void selectedLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines);
    void on_logHistory_commits_currentCellChanged(int currentRow, int currentColumn, int previousRow, int previousColumn);
    void on_checkBox_StagedFiles_clicked();
    void on_checkBox_UnstagedFiles_clicked();
    void on_checkBox_amendCommit_clicked(bool checked);
    void on_treeWidget_staged_itemChanged(QTreeWidgetItem *item, int column);
    void on_treeWidget_unstaged_itemChanged(QTreeWidgetItem *item, int column);
    void on_treeWidget_staged_itemDoubleClicked(QTreeWidgetItem *item, int column);
    void on_treeWidget_unstaged_itemDoubleClicked(QTreeWidgetItem *item, int column);
    void on_pushButton_commit_clicked();
    void on_pushButton_commitCancel_clicked();
    void on_plainTextEdit_commitMessage_focus();
    void on_logHistory_files_itemSelectionChanged();
    void on_logHistory_files_customContextMenuRequested(const QPoint &pos);
    void on_treeWidget_staged_itemSelectionChanged();
    void on_treeWidget_staged_customContextMenuRequested(const QPoint &pos);
    void on_treeWidget_unstaged_itemSelectionChanged();
    void on_treeWidget_unstaged_customContextMenuRequested(const QPoint &pos);
    void on_checkBox_PendingFiles_clicked();
    void on_treeWidget_pending_itemChanged(QTreeWidgetItem *item, int column);
    void on_treeWidget_pending_itemDoubleClicked(QTreeWidgetItem *item, int column);
    void on_treeWidget_pending_itemSelectionChanged();
    void on_treeWidget_pending_customContextMenuRequested(const QPoint &pos);
    void on_comboBox_gitViewOptions_activated(int index);
    void on_branchesTreeView_itemClicked(QTreeWidgetItem *item, int column);
    void on_branchesTreeView_itemDoubleClicked(QTreeWidgetItem *item, int column);
    void on_branchesTreeView_customContextMenuRequested(const QPoint &pos);
    void stashApplyReply(const QGitError &error);
    void stashPopReply(const QGitError &error);
    void checkoutBranchReply(const QGitError &error);
    void renameBranchReply(const QGitError &error);
    void renameTagReply(const QGitError &error);
    void createTagReply(const QGitError &error);
    void setUpstreamReply(const QGitError &error);
    void deleteTagReply(const QGitError &error);
    void on_branchesTreeView_itemChanged(QTreeWidgetItem *item, int column);
    void on_comboBox_gitStatusFiles_itemClicked(int index);
    void on_comboBox_gitDiffOptions_optionsChanged();
    void on_comboBox_logDiffOptions_optionsChanged();
    void on_commit_diff_customContextMenuRequested(const QPoint &pos);
    void on_logHistory_commits_customContextMenuRequested(const QPoint &pos);
    void on_lineEdit_search_returnPressed();
    void on_comboBox_searchType_currentIndexChanged(int index);
    void on_toolButton_closeSearch_clicked();
    void onCommitFound(const QGitCommit &commit);
    void onSearchFinished();
    void on_pushButton_resolveConflicts_clicked();
    void on_pushButton_continueOperation_clicked();
    void on_pushButton_skipOperation_clicked();
    void on_pushButton_abortOperation_clicked();
    void repositoryStateReply(int state, const QString &headCommitId, const QString &headCommitMessage);

protected:
    void dragEnterEvent(QDragEnterEvent *event) override;
    void dragMoveEvent(QDragMoveEvent *event) override;
    void dropEvent(QDropEvent *event) override;

private:
    void fetchCommits();
    void refreshCommits();
    void refreshSearchCommits();
    void toggleSearchBar();
    void closeSearchBar();
    void startCommitSearch();
    void exitSearchMode();
    void applyDiffOptions(QComboBoxGitDiffOptions *source);
    void updateUncommittedChangesRow();
    void updateBottomPanelForCurrentRow();
    void updatePushCheckboxLabel();
    QString currentSearchType() const;
    void beginRepoRefreshOp(const QString &statusText);
    void endRepoRefreshOp(const QGitError &error, const QString &errorPrefix);
    void activateCommitOperation(bool activate);
    void fetchRepositoryChangedFiles();
    void showFileStatusContextMenu(QGitFileStatusTreeWidget *treeWidget, const QPoint &pos);
    Ui::QGitRepository *ui = nullptr;
    QNetworkAccessManager m_networkManager;
    QString m_path;
    bool m_allCommitsLoaded = false;
    QGitCommit m_stagedDiff;
    QGitCommit m_unstagedDiff;
    QGitCommit m_commitDiff;
    QThread m_thread;
    QIcon m_iconFileNew;
    QIcon m_iconFileClean;
    QIcon m_iconFileModified;
    QIcon m_iconFileRemoved;
    QIcon m_iconFileRenamed;
    QIcon m_iconFileConflict;
    QIcon m_iconFileIgnored;
    QIcon m_iconFileUnknown;
    QIcon m_iconTag;
    QIcon m_iconWhiteCheckbox;
    QIcon m_iconCurrentBranch;
    QIcon m_iconBranch;
    QIcon m_iconRemote;
    QIcon m_iconStash;
    QIcon m_iconRemoteBranch;
    QIcon m_iconSubmodule;
    QIcon m_iconWorktree;
    QString m_searchingCommitHash;
    QString m_pendingSelectCommitHash;
    QString m_draftCommitMessage;
    bool m_stageingFiles = true;
    bool m_searchingCommits = false;
    bool m_hasActiveSearch = false;
    bool m_refreshingSearch = false;
    bool m_inSearchMode = false;
    QList<QGitCommit> m_pendingSearchCommits;
    bool m_rewordingCommit = false;
    int m_logCommitsOffset = 0;
    bool m_refreshingLogCommits = false;
    bool m_logCommitsDirty = false;
    int m_uncommittedFilesCount = 0;
    bool m_uncommittedStatusKnown = false;
    bool m_initialSelectionDone = false;
    bool m_forceFileStatusPanel = false;
    QString m_lastRemote;
    QStringList m_lastBranches;
    QGit::PushOptions m_lastPushOptions = QGit::PushOption::None;
    QGit *m_git = nullptr;
    bool m_refreshing = false;
    int m_pendingRepoOps = 0;
    bool m_repoOpError = false;
    bool m_hasRemotes = false;
    bool m_hasCommitsToPush = false;
    bool m_hasStashableChanges = false;
    int m_layoutOption = 0;
    QList<QGitSubmodule> m_submodules;
    QList<std::pair<QString, git_status_t>> m_changedFiles;
    QString m_headCommitId;
    QString m_headCommitMessage;
    git_repository_state_t m_repositoryState = GIT_REPOSITORY_STATE_NONE;
    bool m_hasConflicts = false;
    void updateStatusViews();
    void updateCommitButtonState();
    void collectFilePaths(QTreeWidgetItem *item, QStringList &paths);
};
