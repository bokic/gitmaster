#pragma once

#include "qgitdifffile.h"
#include "qgitcommit.h"
#include "qgitbranch.h"
#include "qgiterror.h"
#include "qgittag.h"
#include "qgitworktree.h"
#include "qgitrebasetodoitem.h"

#include <QStringList>
#include <QDateTime>
#include <QTimeZone>
#include <QObject>
#include <QString>
#include <QList>
#include <QMap>
#include <QDir>
#include <QUrl>
#include <QMutex>
#include <QMutexLocker>
#include <QFlags>
#include <QMetaObject>
#include <QThread>
#include <atomic>
#include <exception>
#include <type_traits>
#include <utility>


class QGitDiffWidgetLine
{
public:
    QByteArray content;
    int new_lineno = 0;
    int old_lineno = 0;
    int hunk_new_start = 0;
    int hunk_old_start = 0;
    char origin = '\0';
};

class QGitReflogEntry
{
public:
    QString commitHash;
    QString committerName;
    QString committerEmail;
    int64_t time = 0;
    QString message;
};

class QGitBlameHunk
{
public:
    // Range
    size_t linesInHunk = 0;      // Number of lines this hunk covers
    size_t finalStartLineNumber = 0; // 1-based line in the final file

    // Commit info
    QString commitHash;
    QString authorName;
    QString authorEmail;
    int64_t authorTime = 0;      // Unix timestamp
    QString summary;             // Commit summary (first line of message)

    // Original file
    QString origPath;            // Filename in the originating commit
    size_t origStartLineNumber = 0;
};

class QGitRemote
{
public:
    QString name;
    QString url;
};

class QGitSubmodule
{
public:
    QString name;
    QString path;
    QString url;
    QString branch;
    QString headId;
    QString indexId;
    QString wdId;
    uint32_t status = 0;
};

class QGit : public QObject
{
    Q_OBJECT
public:
    enum QGitFileStatus : int {
        QGIT_STATUS_NONE       = 0,
        QGIT_STATUS_NEW        = (1U << 0),
        QGIT_STATUS_MODIFIED   = (1U << 1),
        QGIT_STATUS_DELETED    = (1U << 2),
        QGIT_STATUS_RENAMED    = (1U << 3),
        QGIT_STATUS_TYPECHANGE = (1U << 4),
        QGIT_STATUS_IGNORED    = (1U << 5),
        QGIT_STATUS_CONFLICTED = (1U << 6),
        QGIT_STATUS_ALL        = -1,
    };
    enum QGitFileSort : uint8_t {
        QGIT_SORT_UNSORTED,
        QGIT_SORT_FILENAME,
        QGIT_SORT_FILEPATH,
        QGIT_SORT_STATUS,
        QGIT_SORT_CHECKED
    };

    enum class CleanOption : uint32_t {
        None              = 0,
        IncludeIgnored    = 1 << 0,
        RemoveDirectories = 1 << 1
    };
    Q_DECLARE_FLAGS(CleanOptions, CleanOption)
    Q_FLAG(CleanOptions)

    enum class BranchCreateOption : uint32_t {
        None     = 0,
        Checkout = 1 << 0,
        Force    = 1 << 1
    };
    Q_DECLARE_FLAGS(BranchCreateOptions, BranchCreateOption)
    Q_FLAG(BranchCreateOptions)

    enum class CommitOption : uint32_t {
        None     = 0,
        WithPush = 1 << 0,
        Amend    = 1 << 1
    };
    Q_DECLARE_FLAGS(CommitOptions, CommitOption)
    Q_FLAG(CommitOptions)

    enum class StashOption : uint32_t {
        None             = 0,
        KeepIndex        = 1 << 0,
        IncludeUntracked = 1 << 1,
        IncludeIgnored   = 1 << 2
    };
    Q_DECLARE_FLAGS(StashOptions, StashOption)
    Q_FLAG(StashOptions)

    enum class PushOption : uint32_t {
        None        = 0,
        Tags        = 1 << 0,
        Force       = 1 << 1,
        SetUpstream = 1 << 2
    };
    Q_DECLARE_FLAGS(PushOptions, PushOption)
    Q_FLAG(PushOptions)

    enum class PullOption : uint32_t {
        None              = 0,
        Rebase            = 1 << 0,
        RecurseSubmodules = 1 << 1
    };
    Q_DECLARE_FLAGS(PullOptions, PullOption)
    Q_FLAG(PullOptions)

    enum class FetchOption : uint32_t {
        None                 = 0,
        FetchFromAllRemotes  = 1 << 0,
        PurgeDeletedBranches = 1 << 1,
        FetchAllTags         = 1 << 2,
        RecurseSubmodules    = 1 << 3
    };
    Q_DECLARE_FLAGS(FetchOptions, FetchOption)
    Q_FLAG(FetchOptions)

    enum class MergeOption : uint32_t {
        None                          = 0,
        CommitImmediately             = 1 << 0,
        IncludeMessages               = 1 << 1,
        CreateCommitEvenIfFastForward = 1 << 2,
        DetectRenames                 = 1 << 3
    };
    Q_DECLARE_FLAGS(MergeOptions, MergeOption)
    Q_FLAG(MergeOptions)

    enum class SubmoduleRemoveOption : uint32_t {
        None                   = 0,
        RemoveWorkingDirectory = 1 << 0,
        RemoveGitDir           = 1 << 1,
        Force                  = 1 << 2
    };
    Q_DECLARE_FLAGS(SubmoduleRemoveOptions, SubmoduleRemoveOption)
    Q_FLAG(SubmoduleRemoveOptions)

    enum class ExportPatchOption : uint32_t {
        None          = 0,
        Numbered      = 1 << 0,
        DetectRenames = 1 << 1
    };
    Q_DECLARE_FLAGS(ExportPatchOptions, ExportPatchOption)
    Q_FLAG(ExportPatchOptions)

    enum class RepoStatusFlag : uint32_t {
        None             = 0,
        HasRemotes       = 1 << 0,
        HasCommitsToPush = 1 << 1
    };
    Q_DECLARE_FLAGS(RepoStatusFlags, RepoStatusFlag)
    Q_FLAG(RepoStatusFlags)

    explicit QGit(const QDir &path, QObject *parent = nullptr);
    explicit QGit(QObject *parent = nullptr);
    ~QGit() = default;

    bool setPath(const QDir &path);
    QDir path() const;
    QList<QGitRemote> remotes() const;
    bool hasCommitsToPush() const;
    QString currentBranch() const;
    QString currentBranchPushTarget() const;
    QString branchUpstream(const QString &localBranchName) const;
    QString headCommitId() const;
    QString headCommitMessage() const;
    bool isAncestor(const QString &ancestor, const QString &descendant) const;
    QString note(const QString &commitHash) const;
    QList<QGitReflogEntry> reflog(const QString &refName = QStringLiteral("HEAD")) const;
    QList<QGitBlameHunk> blameFile(const QString &filePath, const QString &commitId = QString()) const;
    QByteArray fileContent(const QString &filePath, const QString &commitId = QString()) const;
    QList<QGitBranch> branches(git_branch_t type) const;
    QList<QGitTag> tags() const;
    bool hasCommitId(const QString &commitId) const;
    QString configString(const QString &key, bool global = false) const;
    void setConfigString(const QString &key, const QString &value, bool global = false);
    void deleteConfigEntry(const QString &key, bool global = false);
    QMap<QString, QString> configEntries(bool global = false) const;
    bool hasConflicts() const;
    QStringList conflictedFiles() const;
    bool conflictContents(const QString &path, QString &ancestor, QString &ours, QString &theirs) const;
    void resolveConflict(const QString &path, const QString &resolvedContent);
    QList<QGitSubmodule> submodules() const;
    void addRemote(const QString &name, const QString &url);
    void deleteRemote(const QString &name);
    void renameRemote(const QString &oldName, const QString &newName);
    void setRemoteUrl(const QString &name, const QString &url, bool isPushUrl = false);
    QList<QGitWorktree> worktrees() const;
    QString commitSummary(const QString &commitId) const;
    QStringList commitParents(const QString &commitId) const;
    QList<QGitCommit> commitsForRebase(const QString &baseCommitId, const QString &target = QString()) const;
    QList<QGitCommit> commitList(const QStringList &commitIds) const;
    QList<QGitCommit> commitsFromCommitToHead(const QString &commitHash) const;
    QList<QGitCommit> lastNCommits(int count) const;
    QList<QGitCommit> commitsFromRevSpec(const QString &spec) const;
    git_repository_state_t repositoryState() const;
    QString repositoryStateDescription() const;
    static QString repositoryStateDescription(git_repository_state_t state);
    static QString currentBranchPushTarget(const QDir &path);

    void setCredentialHandler(QObject *handler) { m_credentialHandler.store(handler, std::memory_order_release); }
    QObject *credentialHandler() const { return m_credentialHandler.load(std::memory_order_acquire); }

    struct CredentialAttemptState {
        bool triedDefault = false;
        bool triedSshAgent = false;
        int sshKeyAttempts = 0;
        int userpassAttempts = 0;

        void reset() {
            triedDefault = false;
            triedSshAgent = false;
            sshKeyAttempts = 0;
            userpassAttempts = 0;
        }
    };
    CredentialAttemptState &credentialAttemptState() { return m_credentialAttemptState; }
    void resetCredentialAttemptState() { m_credentialAttemptState.reset(); }

    static QString branchNameFromPath(const QString &path);
    static std::pair<int, int> aheadBehindFromPath(const QString &path);
    static int createLocalRepository(const QDir &path);
    static bool isGitRepository(const QDir &path);
    static bool gitRepositoryDefaultSignature(const QDir &path, QString &name, QString &email);

    void createLocalBranchInternal(const QString &name, const QString &commit_id = QString(), BranchCreateOptions options = BranchCreateOption::None);
    void checkoutBranchInternal(const QString &name);
    void mergeInternal(const QString &branchName,
                       MergeOptions options = MergeOption::CommitImmediately,
                       int renameSimilarity = 50);
    void createTagInternal(const QString &name, const QString &targetObjectId, const QString &message, bool force);
    void deleteBranchesInternal(const QList<QGitBranch> &branches, bool force);
    void resetInternal(const QString &commitId, git_reset_t type);

public slots:
    void init();
    void signature();
    void updateSubmodule(const QString &name, bool recursive = false);
    void updateAllSubmodules(bool recursive = true);
    void initSubmodule(const QString &name);
    void syncSubmodule(const QString &name);
    void addSubmodule(const QString &url, const QString &path, const QString &branch = QString(), bool force = false);
    void removeSubmodule(const QString &name, SubmoduleRemoveOptions options = SubmoduleRemoveOption::RemoveWorkingDirectory);
    void setSubmodulePointer(const QString &name, const QString &targetRefOrCommit, const QString &branch = QString());
    void createLocalBranch(const QString &name, const QString &commit_id = QString(), BranchCreateOptions options = BranchCreateOption::None);
    void cherrypick(const QString &commitId);
    void revert(const QString &commitId);
    void reset(const QString &commitId, git_reset_t type);
    void addWorktree(const QString &name, const QString &path, const QString &branch, bool newBranch = false);
    void removeWorktree(const QString &name);
    void lockWorktree(const QString &name, bool lock);
    void deleteBranches(const QList<QGitBranch> &branches, bool force);
    void status();
    void listBranchesAndTags();
    void listStashes();
    void stashSave(const QString &name, StashOptions options = StashOption::None);
    void stashRemove(const QString &name);
    void stashApply(const QString &name);
    void stashPop(const QString &name);
    void listChangedFiles(int show, int sort, bool reversed);
    void commitDiff(const QString &commitId, bool ignoreWhitespace = false);
    void commitDiffContent(const QString &first, const QString &second, const QStringList &files, uint32_t context_lines, bool ignoreWhitespace = false);
    void diffBinaryContent(const QString &first, const QString &second, const QString &oldPath, const QString &newPath, const QByteArray &oldOid, const QByteArray &newOid, int maxBytes = 64 * 1024);
    void stageFiles(const QStringList &items);
    void unstageFiles(const QStringList &items);
    void stageFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines);
    void unstageFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines);
    void discardFiles(const QStringList &items);
    void discardFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines);
    void commit(const QString &message, CommitOptions options = CommitOption::None);
    void clone(const QUrl &url);
    void pull(const QString &remote, const QString &branch, PullOptions options = PullOption::None);
    void fetch(FetchOptions options = FetchOption::None);
    void fetchRemote(const QString &remote, FetchOptions options = FetchOption::None);
    void push(const QString &remote, const QStringList &branches, PushOptions options = PushOption::None);
    void listCommits(const QString &branchRef, int offset, int length);
    void searchCommits(const QString &text, const QString &type);
    void abortSearch();
    void checkoutBranch(const QString &name);
    void renameBranch(const QString &oldName, const QString &newName);
    void renameTag(const QString &oldName, const QString &newName);
    void deleteTag(const QString &name);
    void setUpstream(const QString &branchName, const QString &upstreamBranchName);
    void merge(const QString &branchName,
               MergeOptions options = MergeOption::CommitImmediately,
               int renameSimilarity = 50);
    void rebase(const QString &upstream, const QString &branch = "", const QString &onto = "");
    void interactiveRebase(const QString &baseCommitId, const QList<QGitRebaseTodoItem> &todoList);
    void createTag(const QString &name, const QString &targetObjectId, const QString &message, bool force);
    void clean(CleanOptions options = CleanOption::None);
    void applyPatch(const QString &patchPath);
    void applyPatches(const QStringList &patchPaths);
    void exportPatches(const QStringList &commitIds, const QString &outputDir, const QString &customFilePath = QString(), const QString &subjectPrefix = QString("PATCH"), ExportPatchOptions options = ExportPatchOptions(ExportPatchOption::Numbered) | ExportPatchOption::DetectRenames);
    void exportArchive(const QString &refOrCommit, const QString &outputFilePath, const QString &prefix = QString(), const QString &format = QStringLiteral("zip"));
    void continueOperation();
    void abortOperation();
    void skipRebase();
    void setNote(const QString &commitHash, const QString &note);
    void removeNote(const QString &commitHash);
    void setLastPushError(const QString &err);
    QString lastPushError() const;
    void clearLastPushError();

signals:
    void requestPassword(QString &password);
    void requestUserCredentials(const QString &url, const QString &usernameFromUrl, QString &username, QString &password);
    void initReply(const QGitError &error);
    void signatureReply(const QString &name, const QString &email, const QGitError &error);
    void updateSubmoduleReply(const QGitError &error);
    void updateAllSubmodulesReply(const QGitError &error);
    void initSubmoduleReply(const QGitError &error);
    void syncSubmoduleReply(const QGitError &error);
    void addSubmoduleReply(const QGitError &error);
    void removeSubmoduleReply(const QGitError &error);
    void setSubmodulePointerReply(const QGitError &error);
    void statusReply(const QMap<git_status_t, int> &items, const QGitError &error);
    void listBranchesAndTagsReply(const QList<QGitBranch> &branches, const QList<QGitTag> &tags, const QList<QGitSubmodule> &submodules, const QList<QGitWorktree> &worktrees, RepoStatusFlags statusFlags, const QGitError &error);
    void stashSaveReply(const QGitError &error);
    void stashRemoveReply(const QGitError &error);
    void stashApplyReply(const QGitError &error);
    void stashPopReply(const QGitError &error);
    void listStashesReply(const QStringList &stashes, const QGitError &error);
    void listChangedFilesReply(const QList<std::pair<QString, git_status_t>> &files, const QGitError &error);
    void uncommittedFilesCountReply(int count);
    void commitDiffReply(const QString &commit_id, const QGitCommit &diff, const QGitError &error);
    void commitDiffContentReply(const QString &first, const QString &second, const QList<QGitDiffFile> &files, const QGitError &error);
    void diffBinaryContentReply(const QString &first, const QString &second, const QString &filePath, const QByteArray &oldData, const QByteArray &newData, bool oldTruncated, bool newTruncated, quint64 oldTotalSize, quint64 newTotalSize, const QGitError &error);
    void stageFilesReply(const QGitError &error);
    void unstageFilesReply(const QGitError &error);
    void discardFilesReply(const QGitError &error);
    void commitReply(const QString &commit_id, const QGitError &error);
    void cloneReply(const QGitError &error);
    void cloneProgressReply(const QString &path, size_t completed_steps, size_t total_steps);
    void cloneTransferReply(unsigned int total_objects, unsigned int indexed_objects, unsigned int received_objects, unsigned int local_objects, unsigned int total_deltas, unsigned int indexed_deltas, size_t received_bytes);
    void pullReply(const QGitError &error);
    void fetchReply(const QGitError &error);
    void pushReply(const QGitError &error);
    void pushProgress(unsigned int current, unsigned int total, size_t bytes);
    void listCommitsReply(const QList<QGitCommit> &commits, const QGitError &error);
    void commitFound(const QGitCommit &commit);
    void searchFinished();
    void deleteBranchesReply(const QGitError &error);
    void checkoutBranchReply(const QGitError &error);
    void renameBranchReply(const QGitError &error);
    void renameTagReply(const QGitError &error);
    void createTagReply(const QGitError &error);
    void setUpstreamReply(const QGitError &error);
    void deleteTagReply(const QGitError &error);
    void mergeReply(const QGitError &error);
    void rebaseReply(const QGitError &error);
    void interactiveRebaseReply(const QGitError &error);
    void cleanReply(const QGitError &error);
    void applyPatchReply(const QGitError &error);
    void applyPatchesReply(const QStringList &appliedFiles, const QGitError &error);
    void exportPatchesReply(const QStringList &createdFiles, const QGitError &error);
    void exportArchiveReply(const QString &createdFile, const QGitError &error);
    void setNoteReply(const QGitError &error);
    void removeNoteReply(const QGitError &error);
    void cherrypickReply(const QGitError &error);
    void revertReply(const QGitError &error);
    void resetReply(const QGitError &error);
    void continueOperationReply(const QGitError &error);
    void abortOperationReply(const QGitError &error);
    void skipRebaseReply(const QGitError &error);
    void createLocalBranchReply(const QGitError &error);
    void addWorktreeReply(const QGitError &error);
    void removeWorktreeReply(const QGitError &error);
    void lockWorktreeReply(const QGitError &error);
    void repositoryStateReply(int state, const QString &headCommitId, const QString &headCommitMessage);

public:
    template <typename Fn>
    static auto invokeSync(QGit *git, Fn &&fn)
    {
        if (!git || !git->thread() || !git->thread()->isRunning() || git->thread() == QThread::currentThread()) {
            return fn();
        }
        using Ret = std::invoke_result_t<Fn>;
        std::exception_ptr eptr;
        if constexpr (std::is_void_v<Ret>) {
            QMetaObject::invokeMethod(git, [&]() {
                try {
                    fn();
                } catch (...) {
                    eptr = std::current_exception();
                }
            }, Qt::BlockingQueuedConnection);
            if (eptr) {
                std::rethrow_exception(eptr);
            }
        } else {
            Ret result{};
            QMetaObject::invokeMethod(git, [&]() {
                try {
                    result = fn();
                } catch (...) {
                    eptr = std::current_exception();
                }
            }, Qt::BlockingQueuedConnection);
            if (eptr) {
                std::rethrow_exception(eptr);
            }
            return result;
        }
    }

private:
    QString commitInternal(const QString &message, CommitOptions options = CommitOption::None);
    void rebaseInternal(const QString &upstream, const QString &branch = "", const QString &onto = "");

    mutable QMutex m_mutex;
    QDir m_path;
    std::atomic<bool> m_abortSearch{false};
    QString m_lastPushError;
    std::atomic<QObject*> m_credentialHandler{nullptr};
    CredentialAttemptState m_credentialAttemptState;
};

Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::CleanOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::BranchCreateOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::CommitOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::StashOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::PushOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::PullOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::FetchOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::MergeOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::SubmoduleRemoveOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::ExportPatchOptions)
Q_DECLARE_OPERATORS_FOR_FLAGS(QGit::RepoStatusFlags)
