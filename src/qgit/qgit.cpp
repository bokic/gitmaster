// SPDX-License-Identifier: LGPL-3.0-or-later
#include <qgit.h>
#include <qgitdifffile.h>
#include <qgitdiffhunk.h>
#include <qgitdiffline.h>
#include <qgiterror.h>
#include <git2/worktree.h>
#include <git2/email.h>
#include <git2/apply.h>
#include <zlib.h>
#include <ctime>

#include <QThread>
#include <QString>
#include <QVector>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <functional>
#include <limits>

#ifndef GIT_ERROR_INVALID
#define GIT_ERROR_INVALID GITERR_INVALID
#endif
#ifndef GIT_ERROR_NET
#define GIT_ERROR_NET GITERR_NET
#endif
#ifndef git_error_set_str
#define git_error_set_str giterr_set_str
#endif


struct GitRepository {
    GitRepository() = default;
    GitRepository(const GitRepository&) = delete;
    GitRepository& operator=(const GitRepository&) = delete;
    GitRepository(GitRepository&& other) noexcept : value(other.value) { other.value = nullptr; }
    GitRepository& operator=(GitRepository&& other) noexcept {
        if (this != &other) {
            if (value) git_repository_free(value);
            value = other.value;
            other.value = nullptr;
        }
        return *this;
    }
    operator git_repository*() { return value; }
    operator git_repository**() { if (value) { git_repository_free(value); value = nullptr; } return &value; }
    ~GitRepository() { if (value) { git_repository_free(value); value = nullptr; }}
    git_repository *value = nullptr;
};

struct GitReference {
    GitReference() = default;
    GitReference(const GitReference&) = delete;
    GitReference& operator=(const GitReference&) = delete;
    GitReference(GitReference&&) = delete;
    GitReference& operator=(GitReference&&) = delete;
    operator git_reference*() { return value; }
    operator git_reference**() { if (value) { git_reference_free(value); value = nullptr; } return &value; }
    ~GitReference() { if (value) { git_reference_free(value); value = nullptr; }}
    git_reference *value = nullptr;
};

struct GitSignature {
    GitSignature() = default;
    GitSignature(const GitSignature&) = delete;
    GitSignature& operator=(const GitSignature&) = delete;
    GitSignature(GitSignature&&) = delete;
    GitSignature& operator=(GitSignature&&) = delete;
    operator git_signature*() { return value; }
    operator git_signature**() { if (value) { git_signature_free(value); value = nullptr; } return &value; }
    ~GitSignature() { if (value) { git_signature_free(value); value = nullptr; }}
    git_signature *value = nullptr;
};

struct GitStatusList {
    GitStatusList() = default;
    GitStatusList(const GitStatusList&) = delete;
    GitStatusList& operator=(const GitStatusList&) = delete;
    GitStatusList(GitStatusList&&) = delete;
    GitStatusList& operator=(GitStatusList&&) = delete;
    operator git_status_list*() { return value; }
    operator git_status_list**() { if (value) { git_status_list_free(value); value = nullptr; } return &value; }
    ~GitStatusList() { if (value) { git_status_list_free(value); value = nullptr; }}
    git_status_list *value = nullptr;
};

struct GitBranchIterator {
    GitBranchIterator() = default;
    GitBranchIterator(const GitBranchIterator&) = delete;
    GitBranchIterator& operator=(const GitBranchIterator&) = delete;
    GitBranchIterator(GitBranchIterator&&) = delete;
    GitBranchIterator& operator=(GitBranchIterator&&) = delete;
    operator git_branch_iterator*() { return value; }
    operator git_branch_iterator**() { if (value) { git_branch_iterator_free(value); value = nullptr; } return &value; }
    ~GitBranchIterator() { if (value) { git_branch_iterator_free(value); value = nullptr; }}
    git_branch_iterator *value = nullptr;
};

struct GitTree {
    GitTree() = default;
    GitTree(const GitTree&) = delete;
    GitTree& operator=(const GitTree&) = delete;
    GitTree(GitTree&&) = delete;
    GitTree& operator=(GitTree&&) = delete;
    operator git_tree*() { return value; }
    operator git_tree**() { if (value) { git_tree_free(value); value = nullptr; } return &value; }
    ~GitTree() { if (value) { git_tree_free(value); value = nullptr; }}
    git_tree *value = nullptr;
};

struct GitCommit {
    GitCommit() = default;
    GitCommit(const GitCommit&) = delete;
    GitCommit& operator=(const GitCommit&) = delete;
    GitCommit(GitCommit&& other) noexcept : value(other.value) { other.value = nullptr; }
    GitCommit& operator=(GitCommit&& other) noexcept {
        if (this != &other) {
            if (value) { git_commit_free(value); value = nullptr; }
            value = other.value;
            other.value = nullptr;
        }
        return *this;
    }
    operator git_commit*() { return value; }
    operator const git_commit*() const { return value; }
    operator git_commit**() { if (value) { git_commit_free(value); value = nullptr; } return &value; }
    ~GitCommit() { if (value) { git_commit_free(value); value = nullptr; }}
    git_commit *value = nullptr;
};

struct GitDiff {
    GitDiff() = default;
    GitDiff(const GitDiff&) = delete;
    GitDiff& operator=(const GitDiff&) = delete;
    GitDiff(GitDiff&&) = delete;
    GitDiff& operator=(GitDiff&&) = delete;
    operator git_diff*() { return value; }
    operator git_diff**() { if (value) { git_diff_free(value); value = nullptr; } return &value; }
    ~GitDiff() { if (value) { git_diff_free(value); value = nullptr; }}
    git_diff *value = nullptr;
};

struct GitRemote {
    GitRemote() = default;
    GitRemote(const GitRemote&) = delete;
    GitRemote& operator=(const GitRemote&) = delete;
    GitRemote(GitRemote&&) = delete;
    GitRemote& operator=(GitRemote&&) = delete;
    operator git_remote*() { return value; }
    operator git_remote**() { if (value) { git_remote_free(value); value = nullptr; } return &value; }
    ~GitRemote() { if (value) { git_remote_free(value); value = nullptr; }}
    git_remote *value = nullptr;
};

struct GitObject {
    GitObject() = default;
    GitObject(const GitObject&) = delete;
    GitObject& operator=(const GitObject&) = delete;
    GitObject(GitObject&&) = delete;
    GitObject& operator=(GitObject&&) = delete;
    operator git_object*() { return value; }
    operator git_object**() { if (value) { git_object_free(value); value = nullptr; } return &value; }
    const git_commit* asCommit() const { return reinterpret_cast<const git_commit*>(value); }
    git_commit* asCommit() { return reinterpret_cast<git_commit*>(value); }
    ~GitObject() { if (value) { git_object_free(value); value = nullptr; }}
    git_object *value = nullptr;
};

struct GitPatch {
    GitPatch() = default;
    GitPatch(const GitPatch&) = delete;
    GitPatch& operator=(const GitPatch&) = delete;
    GitPatch(GitPatch&&) = delete;
    GitPatch& operator=(GitPatch&&) = delete;
    operator git_patch*() { return value; }
    operator git_patch**() { if (value) { git_patch_free(value); value = nullptr; } return &value; }
    ~GitPatch() { if (value) { git_patch_free(value); value = nullptr; }}
    git_patch *value = nullptr;
};

struct GitDescribeResult {
    GitDescribeResult() = default;
    GitDescribeResult(const GitDescribeResult&) = delete;
    GitDescribeResult& operator=(const GitDescribeResult&) = delete;
    GitDescribeResult(GitDescribeResult&&) = delete;
    GitDescribeResult& operator=(GitDescribeResult&&) = delete;
    operator git_describe_result*() { return value; }
    operator git_describe_result**() { if (value) { git_describe_result_free(value); value = nullptr; } return &value; }
    ~GitDescribeResult() { if (value) { git_describe_result_free(value); value = nullptr; }}
    git_describe_result *value = nullptr;
};

struct GitMailmap {
    GitMailmap() = default;
    GitMailmap(const GitMailmap&) = delete;
    GitMailmap& operator=(const GitMailmap&) = delete;
    GitMailmap(GitMailmap&&) = delete;
    GitMailmap& operator=(GitMailmap&&) = delete;
    operator git_mailmap*() { return value; }
    operator git_mailmap**() { if (value) { git_mailmap_free(value); value = nullptr; } return &value; }
    ~GitMailmap() { if (value) { git_mailmap_free(value); value = nullptr; }}
    git_mailmap *value = nullptr;
};

static void resolveMailmap(git_mailmap *mailmap, QString &name, QString &email)
{
    if (!mailmap)
        return;
    const QByteArray nameUtf8 = name.toUtf8();
    const QByteArray emailUtf8 = email.toUtf8();
    const char *resolved_name = nullptr;
    const char *resolved_email = nullptr;
    if (git_mailmap_resolve(&resolved_name, &resolved_email, mailmap, nameUtf8.constData(), emailUtf8.constData()) == 0)
    {
        if (resolved_name && resolved_name != nameUtf8.constData())
            name = QString::fromUtf8(resolved_name);
        if (resolved_email && resolved_email != emailUtf8.constData())
            email = QString::fromUtf8(resolved_email);
    }
}

static int resolveToCommitOid(git_oid &oid, git_repository *repo, const QString &spec)
{
    GitObject obj;
    int res = git_revparse_single(obj, repo, spec.toUtf8().constData());
    if (res == 0)
    {
        GitCommit peeled;
        if (git_object_peel((git_object **)&peeled.value, obj, GIT_OBJECT_COMMIT) == 0)
        {
            oid = *git_commit_id(peeled);
            return 0;
        }
        oid = *git_object_id(obj);
        return 0;
    }
    return git_oid_fromstr(&oid, spec.toUtf8().constData());
}

static bool isValidRefName(const QString &prefix, const QString &name)
{
    if (name.isEmpty())
        return false;
    int valid = 0;
    QString fullName = prefix + name;
    int res = git_reference_name_is_valid(&valid, fullName.toUtf8().constData());
    return (res == 0 && valid != 0);
}

static bool isValidRemoteName(const QString &name)
{
    if (name.isEmpty())
        return false;
    return git_remote_is_valid_name(name.toUtf8().constData()) != 0;
}

static bool isValidUrl(const QString &url)
{
    if (url.trimmed().isEmpty())
        return false;
    for (auto c : url) {
        if (c.isSpace() || c.unicode() < 32)
            return false;
    }
    return true;
}

struct GitIndex {
    GitIndex() = default;
    GitIndex(const GitIndex&) = delete;
    GitIndex& operator=(const GitIndex&) = delete;
    GitIndex(GitIndex&&) = delete;
    GitIndex& operator=(GitIndex&&) = delete;
    operator git_index*() { return value; }
    operator git_index**() { if (value) { git_index_free(value); value = nullptr; } return &value; }
    ~GitIndex() { if (value) { git_index_free(value); value = nullptr; }}
    git_index *value = nullptr;
};

struct GitConfig {
    GitConfig() = default;
    GitConfig(const GitConfig&) = delete;
    GitConfig& operator=(const GitConfig&) = delete;
    GitConfig(GitConfig&&) = delete;
    GitConfig& operator=(GitConfig&&) = delete;
    operator git_config*() { return value; }
    operator git_config**() { if (value) { git_config_free(value); value = nullptr; } return &value; }
    ~GitConfig() { if (value) { git_config_free(value); value = nullptr; }}
    git_config *value = nullptr;
};

struct GitConfigIterator {
    GitConfigIterator() = default;
    GitConfigIterator(const GitConfigIterator&) = delete;
    GitConfigIterator& operator=(const GitConfigIterator&) = delete;
    GitConfigIterator(GitConfigIterator&& other) noexcept : value(other.value) { other.value = nullptr; }
    GitConfigIterator& operator=(GitConfigIterator&& other) noexcept {
        if (this != &other) {
            if (value) git_config_iterator_free(value);
            value = other.value;
            other.value = nullptr;
        }
        return *this;
    }
    operator git_config_iterator*() { return value; }
    operator git_config_iterator**() { if (value) { git_config_iterator_free(value); value = nullptr; } return &value; }
    ~GitConfigIterator() { if (value) { git_config_iterator_free(value); value = nullptr; }}
    git_config_iterator *value = nullptr;
};

struct GitBuf {
    GitBuf() = default;
    GitBuf(const GitBuf&) = delete;
    GitBuf& operator=(const GitBuf&) = delete;
    GitBuf(GitBuf&&) = delete;
    GitBuf& operator=(GitBuf&&) = delete;
    operator git_buf*() { return &value; }
    ~GitBuf() { git_buf_dispose(&value); }
    git_buf value = GIT_BUF_INIT;
};

struct GitIndexConflictIterator {
    GitIndexConflictIterator() = default;
    GitIndexConflictIterator(const GitIndexConflictIterator&) = delete;
    GitIndexConflictIterator& operator=(const GitIndexConflictIterator&) = delete;
    GitIndexConflictIterator(GitIndexConflictIterator&&) = delete;
    GitIndexConflictIterator& operator=(GitIndexConflictIterator&&) = delete;
    operator git_index_conflict_iterator*() { return value; }
    operator git_index_conflict_iterator**() { if (value) { git_index_conflict_iterator_free(value); value = nullptr; } return &value; }
    ~GitIndexConflictIterator() { if (value) { git_index_conflict_iterator_free(value); value = nullptr; }}
    git_index_conflict_iterator *value = nullptr;
};

struct GitSubmodule {
    GitSubmodule() = default;
    GitSubmodule(const GitSubmodule&) = delete;
    GitSubmodule& operator=(const GitSubmodule&) = delete;
    GitSubmodule(GitSubmodule&&) = delete;
    GitSubmodule& operator=(GitSubmodule&&) = delete;
    operator git_submodule*() { return value; }
    operator git_submodule**() { if (value) { git_submodule_free(value); value = nullptr; } return &value; }
    ~GitSubmodule() { if (value) { git_submodule_free(value); value = nullptr; }}
    git_submodule *value = nullptr;
};

struct GitAnnotatedCommit {
    GitAnnotatedCommit() = default;
    GitAnnotatedCommit(const GitAnnotatedCommit&) = delete;
    GitAnnotatedCommit& operator=(const GitAnnotatedCommit&) = delete;
    GitAnnotatedCommit(GitAnnotatedCommit&&) = delete;
    GitAnnotatedCommit& operator=(GitAnnotatedCommit&&) = delete;
    operator git_annotated_commit*() { return value; }
    operator git_annotated_commit**() { if (value) { git_annotated_commit_free(value); value = nullptr; } return &value; }
    ~GitAnnotatedCommit() { if (value) { git_annotated_commit_free(value); value = nullptr; }}
    git_annotated_commit *value = nullptr;
};

struct GitBlob {
    GitBlob() = default;
    GitBlob(const GitBlob&) = delete;
    GitBlob& operator=(const GitBlob&) = delete;
    GitBlob(GitBlob&&) = delete;
    GitBlob& operator=(GitBlob&&) = delete;
    operator git_blob*() { return value; }
    operator git_blob**() { if (value) { git_blob_free(value); value = nullptr; } return &value; }
    ~GitBlob() { if (value) { git_blob_free(value); value = nullptr; }}
    git_blob *value = nullptr;
};

struct GitRevWalk {
    GitRevWalk() = default;
    GitRevWalk(const GitRevWalk&) = delete;
    GitRevWalk& operator=(const GitRevWalk&) = delete;
    GitRevWalk(GitRevWalk&&) = delete;
    GitRevWalk& operator=(GitRevWalk&&) = delete;
    operator git_revwalk*() { return value; }
    operator git_revwalk**() { if (value) { git_revwalk_free(value); value = nullptr; } return &value; }
    ~GitRevWalk() { if (value) { git_revwalk_free(value); value = nullptr; }}
    git_revwalk *value = nullptr;
};

struct GitNote {
    GitNote() = default;
    GitNote(const GitNote&) = delete;
    GitNote& operator=(const GitNote&) = delete;
    GitNote(GitNote&&) = delete;
    GitNote& operator=(GitNote&&) = delete;
    operator git_note*() { return value; }
    operator git_note**() { if (value) { git_note_free(value); value = nullptr; } return &value; }
    ~GitNote() { if (value) { git_note_free(value); value = nullptr; }}
    git_note *value = nullptr;
};

struct GitRebase {
    GitRebase() = default;
    GitRebase(const GitRebase&) = delete;
    GitRebase& operator=(const GitRebase&) = delete;
    GitRebase(GitRebase&&) = delete;
    GitRebase& operator=(GitRebase&&) = delete;
    operator git_rebase*() { return value; }
    operator git_rebase**() { if (value) { git_rebase_free(value); value = nullptr; } return &value; }
    ~GitRebase() { if (value) { git_rebase_free(value); value = nullptr; }}
    git_rebase *value = nullptr;
};

struct GitStrArray {
    GitStrArray() = default;
    GitStrArray(const GitStrArray&) = delete;
    GitStrArray& operator=(const GitStrArray&) = delete;
    GitStrArray(GitStrArray&&) = delete;
    GitStrArray& operator=(GitStrArray&&) = delete;
    operator git_strarray&() { return value; }
    operator git_strarray*() { return &value; }
    ~GitStrArray() {  git_strarray_dispose(&value); value = {nullptr, 0}; }
    git_strarray value = {nullptr, 0};
};

struct SafeGitStrArray {
    SafeGitStrArray() = default;

    static SafeGitStrArray fromQStringList(const QStringList &list) {
        SafeGitStrArray arr;
        if (list.isEmpty()) return arr;

        arr.value.count = static_cast<size_t>(list.size());
        arr.value.strings = static_cast<char **>(calloc(arr.value.count, sizeof(char *)));
        if (!arr.value.strings) {
            throw QGitError("malloc", -1, QObject::tr("Memory allocation failed"));
        }

        for (int i = 0; i < list.size(); ++i) {
            const QByteArray utf8 = list.at(i).toUtf8();
            const size_t len = static_cast<size_t>(utf8.size()) + 1;
            arr.value.strings[i] = static_cast<char *>(malloc(len));
            if (!arr.value.strings[i]) {
                throw QGitError("malloc", -1, QObject::tr("Memory allocation failed"));
            }
            memcpy(arr.value.strings[i], utf8.constData(), len);
        }
        return arr;
    }

    static SafeGitStrArray fromSingle(const QString &str) {
        return fromQStringList(QStringList{str});
    }

    static SafeGitStrArray fromSingle(const QByteArray &bytes) {
        SafeGitStrArray arr;
        arr.value.count = 1;
        arr.value.strings = static_cast<char **>(calloc(1, sizeof(char *)));
        if (!arr.value.strings) {
            throw QGitError("malloc", -1, QObject::tr("Memory allocation failed"));
        }
        const size_t len = static_cast<size_t>(bytes.size()) + 1;
        arr.value.strings[0] = static_cast<char *>(malloc(len));
        if (!arr.value.strings[0]) {
            throw QGitError("malloc", -1, QObject::tr("Memory allocation failed"));
        }
        memcpy(arr.value.strings[0], bytes.constData(), len);
        return arr;
    }

    ~SafeGitStrArray() {
        if (value.strings) {
            for (size_t i = 0; i < value.count; ++i) {
                if (value.strings[i]) {
                    free(value.strings[i]);
                }
            }
            free(value.strings);
        }
    }
    SafeGitStrArray(const SafeGitStrArray&) = delete;
    SafeGitStrArray& operator=(const SafeGitStrArray&) = delete;
    SafeGitStrArray(SafeGitStrArray&& other) noexcept {
        value = other.value;
        other.value = {nullptr, 0};
    }
    SafeGitStrArray& operator=(SafeGitStrArray&& other) noexcept {
        if (this != &other) {
            if (value.strings) {
                for (size_t i = 0; i < value.count; ++i) {
                    if (value.strings[i]) free(value.strings[i]);
                }
                free(value.strings);
            }
            value = other.value;
            other.value = {nullptr, 0};
        }
        return *this;
    }

    operator git_strarray&() { return value; }
    operator git_strarray*() { return &value; }

    git_strarray value = {nullptr, 0};
};


struct GitTag {
    GitTag() = default;
    GitTag(const GitTag&) = delete;
    GitTag& operator=(const GitTag&) = delete;
    GitTag(GitTag&&) = delete;
    GitTag& operator=(GitTag&&) = delete;
    operator git_tag*() { return value; }
    operator git_tag**() { if (value) { git_tag_free(value); value = nullptr; } return &value; }
    ~GitTag() { if (value) { git_tag_free(value); value = nullptr; }}
    git_tag *value = nullptr;
};

struct GitWorktree {
    GitWorktree() = default;
    GitWorktree(const GitWorktree&) = delete;
    GitWorktree& operator=(const GitWorktree&) = delete;
    GitWorktree(GitWorktree&&) = delete;
    GitWorktree& operator=(GitWorktree&&) = delete;
    operator git_worktree*() { return value; }
    operator git_worktree**() { if (value) { git_worktree_free(value); value = nullptr; } return &value; }
    ~GitWorktree() { if (value) { git_worktree_free(value); value = nullptr; }}
    git_worktree *value = nullptr;
};

#define LINE_END '\n'


static int gitCredentialCallback(
    git_credential **out, 
    const char *url, 
    const char *username_from_url, 
    unsigned int allowed_types, 
    void *payload)
{
    try {
        if (!out) return -1;
        if (QThread::currentThread()->isInterruptionRequested()) return -1;

        auto *_this = static_cast<QGit *>(payload);
        QGit::CredentialAttemptState localFallbackState;
        QGit::CredentialAttemptState &state = _this ? _this->credentialAttemptState() : localFallbackState;

        if ((allowed_types & GIT_CREDENTIAL_DEFAULT) && !state.triedDefault) {
            state.triedDefault = true;
            if (git_credential_default_new(out) == 0) {
                return 0;
            }
        }

        if (allowed_types & GIT_CREDENTIAL_SSH_KEY) {
            const char *username = (username_from_url && *username_from_url) ? username_from_url : "git";

            if (!state.triedSshAgent) {
                state.triedSshAgent = true;
                int agent_res = git_credential_ssh_key_from_agent(out, username);
                if (agent_res == 0) {
                    return 0;
                }
            }

            if (state.sshKeyAttempts < 2) {
                QString sshDir = QDir::homePath() + "/.ssh";
                QDir dir(sshDir);
                
                QStringList preferredKeys = {"id_ed25519", "id_ecdsa", "id_rsa", "id_dsa"};
                QFileInfo privkeyFileInfo;
                QFileInfo pubkeyFileInfo;
                bool found = false;

                for (const QString &keyName : preferredKeys) {
                    QFileInfo privKey(dir, keyName);
                    QFileInfo pubKey(dir, keyName + ".pub");
                    if (privKey.exists()) {
                        privkeyFileInfo = privKey;
                        if (pubKey.exists()) {
                            pubkeyFileInfo = pubKey;
                        }
                        found = true;
                        break;
                    }
                }

                if (!found) {
                    auto keys = dir.entryInfoList(QDir::Files);
                    for (const auto &fileInfo : keys) {
                        if (fileInfo.fileName().endsWith(".pub")) {
                            continue;
                        }
                        if (fileInfo.fileName().startsWith("id_")) {
                            privkeyFileInfo = fileInfo;
                            QFileInfo pubKey(dir, fileInfo.fileName() + ".pub");
                            if (pubKey.exists()) {
                                pubkeyFileInfo = pubKey;
                            }
                            found = true;
                            break;
                        }
                    }
                }

                if (found) {
                    if (QThread::currentThread()->isInterruptionRequested()) {
                        return -1;
                    }
                    QString pass;
                    if (_this) {
                        QObject *handler = _this->credentialHandler();
                        if (handler && !QThread::currentThread()->isInterruptionRequested()) {
                            const auto connType = (QThread::currentThread() == handler->thread())
                                                      ? Qt::DirectConnection
                                                      : Qt::BlockingQueuedConnection;
                            QMetaObject::invokeMethod(handler, "getPassword",
                                                      connType, Q_ARG(QString&, pass));
                        } else if (!handler) {
                            emit _this->requestPassword(pass);
                        }
                    }
                    if (QThread::currentThread()->isInterruptionRequested()) {
                        return -1;
                    }

                    // Avoid re-prompting on failure if no passphrase was provided (unencrypted key or cancelled).
                    state.sshKeyAttempts = pass.isEmpty() ? 2 : (state.sshKeyAttempts + 1);

                    auto privkeyPathname = privkeyFileInfo.absoluteFilePath().toUtf8();
                    QByteArray pubkeyPathname;
                    const char *pubkeyPtr = nullptr;
                    if (pubkeyFileInfo.exists()) {
                        pubkeyPathname = pubkeyFileInfo.absoluteFilePath().toUtf8();
                        pubkeyPtr = pubkeyPathname.constData();
                    }

                    const QByteArray passUtf8 = pass.toUtf8();
                    const char *passphrase = passUtf8.isEmpty() ? nullptr : passUtf8.constData();
                    int res = git_credential_ssh_key_new(out, username, pubkeyPtr, privkeyPathname.constData(), passphrase);
                    if (res == 0) {
                        return 0;
                    }
                } else {
                    state.sshKeyAttempts = 2;
                }
            }
        }

        if ((allowed_types & GIT_CREDENTIAL_USERPASS_PLAINTEXT) && state.userpassAttempts < 2) {
            if (QThread::currentThread()->isInterruptionRequested()) {
                return -1;
            }
            QString username = (username_from_url && *username_from_url) ? QString::fromUtf8(username_from_url) : QString();
            QString password;
            if (_this) {
                QString urlStr = url ? QString::fromUtf8(url) : QString();
                QString usernameFromUrlStr = username;
                QObject *handler = _this->credentialHandler();
                if (handler && !QThread::currentThread()->isInterruptionRequested()) {
                    const auto connType = (QThread::currentThread() == handler->thread())
                                              ? Qt::DirectConnection
                                              : Qt::BlockingQueuedConnection;
                    QMetaObject::invokeMethod(handler, "getUserCredentials",
                                              connType,
                                              Q_ARG(QString, urlStr),
                                              Q_ARG(QString, usernameFromUrlStr),
                                              Q_ARG(QString&, username),
                                              Q_ARG(QString&, password));
                } else if (!handler) {
                    emit _this->requestUserCredentials(urlStr, usernameFromUrlStr, username, password);
                }
            }
            if (QThread::currentThread()->isInterruptionRequested()) {
                return -1;
            }

            // Avoid re-prompting on failure if user cancelled or left password empty.
            state.userpassAttempts = password.isEmpty() ? 2 : (state.userpassAttempts + 1);

            if (!username.isEmpty() || !password.isEmpty()) {
                int res = git_credential_userpass_plaintext_new(out, username.toUtf8().constData(), password.toUtf8().constData());
                if (res == 0) {
                    return 0;
                }
            }
        }

    } catch (...) {
        return -1;
    }

    return -1;
}

static git_fetch_options makeFetchOptions(QGit *payload = nullptr)
{
    if (payload) {
        payload->resetCredentialAttemptState();
    }
    git_fetch_options opts = GIT_FETCH_OPTIONS_INIT;
    opts.callbacks.credentials = gitCredentialCallback;
    opts.callbacks.payload = payload;
    opts.callbacks.transfer_progress = [](const git_transfer_progress *, void *) -> int {
        return QThread::currentThread()->isInterruptionRequested() ? -1 : 0;
    };
    return opts;
}

static git_push_options makePushOptions(QGit *payload = nullptr)
{
    if (payload) {
        payload->resetCredentialAttemptState();
    }
    git_push_options opts = GIT_PUSH_OPTIONS_INIT;
    opts.callbacks.credentials = gitCredentialCallback;
    opts.callbacks.payload = payload;
    opts.callbacks.push_transfer_progress = [](unsigned int current, unsigned int total, size_t bytes, void *cbPayload) -> int
    {
        try {
            if (QThread::currentThread()->isInterruptionRequested()) {
                return -1;
            }
            if (cbPayload) {
                QGit *_this = static_cast<QGit *>(cbPayload);
                emit _this->pushProgress(current, total, bytes);
            }
            return 0;
        } catch (...) {
            return -1;
        }
    };
    opts.callbacks.push_update_reference = [](const char *refname, const char *status, void *cbPayload) -> int
    {
        try {
            if (status) {
                if (cbPayload) {
                    QGit *_this = static_cast<QGit *>(cbPayload);
                    _this->setLastPushError(QObject::tr("Push rejected for %1: %2").arg(refname ? QString::fromUtf8(refname) : QObject::tr("ref"), QString::fromUtf8(status)));
                }
                git_error_set_str(GIT_ERROR_NET, status);
                return -1;
            }
            return 0;
        } catch (...) {
            return -1;
        }
    };
    return opts;
}

static git_checkout_options makeCheckoutOptions(git_checkout_strategy_t strategy = GIT_CHECKOUT_SAFE)
{
    git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
    opts.checkout_strategy = strategy;
    return opts;
}


QGit::QGit(const QDir &path, QObject *parent)
    : QObject(parent)
    , m_path(path)
{
}

QGit::QGit(QObject *parent)
    : QObject(parent)
{
}

void QGit::setLastPushError(const QString &err)
{
    QMutexLocker locker(&m_mutex);
    m_lastPushError = err;
}

QString QGit::lastPushError() const
{
    QMutexLocker locker(&m_mutex);
    return m_lastPushError;
}

void QGit::clearLastPushError()
{
    QMutexLocker locker(&m_mutex);
    m_lastPushError.clear();
}

bool QGit::setPath(const QDir &path)
{
    QMutexLocker locker(&m_mutex);
    m_path = path;

    return true;
}

QDir QGit::path() const
{
    QMutexLocker locker(&m_mutex);
    return m_path;
}

static GitRepository openRepo(const QDir &dir)
{
    GitRepository repo;
    int res = git_repository_open(repo, dir.absolutePath().toUtf8().constData());
    if (res)
    {
        throw QGitError("git_repository_open", res);
    }
    return repo;
}

static void peelToCommitDetails(git_reference *ref, QString &outOidStr, git_time_t &outCommitTime)
{
    outOidStr.clear();
    outCommitTime = 0;

    GitObject obj;
    if (git_reference_peel(obj, ref, GIT_OBJ_COMMIT) != 0)
    {
        return;
    }

    const git_commit *commit = reinterpret_cast<const git_commit *>(obj.value);
    outCommitTime = git_commit_time(commit);

    char oid_str[GIT_OID_HEXSZ + 1];
    git_oid_tostr(oid_str, sizeof(oid_str), git_object_id(obj));
    outOidStr = QString::fromLatin1(oid_str);
}

QList<QGitRemote> QGit::remotes() const
{
    QList<QGitRemote> ret;

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return ret;
    }

    GitStrArray remotes;
    if (git_remote_list(remotes, repo) != 0)
    {
        return ret;
    }

    for(size_t c = 0; c < remotes.value.count; c++)
    {
        GitRemote remote;

        const char *remote_name = remotes.value.strings[c];

        if (git_remote_lookup(remote, repo, remote_name) < 0)
        {
            continue;
        }

        QGitRemote item;

        const char *remote_url = git_remote_url(remote);

        item.name = QString::fromUtf8(remote_name);
        item.url = QString::fromUtf8(remote_url);

        ret.append(item);
    }

    return ret;
}

static void ensureBranchUpstream(git_repository *repo,
                                 git_reference *localBranchRef,
                                 const QString &remoteName,
                                 const QString &remoteBranchShortName)
{
    if (!repo || !localBranchRef || remoteName.isEmpty() || remoteBranchShortName.isEmpty())
        return;

    const QString trackingShort = remoteName + QLatin1Char('/') + remoteBranchShortName;
    GitReference remoteTrackingRef;
    if (git_branch_lookup(remoteTrackingRef, repo, trackingShort.toUtf8().constData(), GIT_BRANCH_REMOTE) != 0)
    {
        const git_oid *targetOid = git_reference_target(localBranchRef);
        if (targetOid)
        {
            const QString fullTrackingRef = QStringLiteral("refs/remotes/") + trackingShort;
            GitReference createdRef;
            git_reference_create(createdRef,
                                 repo,
                                 fullTrackingRef.toUtf8().constData(),
                                 targetOid,
                                 1,
                                 "push: update remote tracking ref");
        }
    }

    git_branch_set_upstream(localBranchRef, trackingShort.toUtf8().constData());
}

static bool localBranchNeedsPush(git_repository *repo,
                                 git_reference *localRef,
                                 const git_strarray &remotesList,
                                 int *outAhead = nullptr,
                                 int *outBehind = nullptr)
{
    if (outAhead) *outAhead = 0;
    if (outBehind) *outBehind = 0;

    if (!repo || !localRef)
        return false;

    const git_oid *localOid = git_reference_target(localRef);
    if (!localOid)
        return false;

    GitReference upstreamRef;
    if (git_branch_upstream(upstreamRef, localRef) == 0 && git_reference_is_remote(upstreamRef))
    {
        const git_oid *upstreamOid = git_reference_target(upstreamRef);
        if (!upstreamOid)
            return false;

        size_t sizeAhead = 0;
        size_t sizeBehind = 0;
        if (git_graph_ahead_behind(&sizeAhead, &sizeBehind, repo, localOid, upstreamOid) == 0)
        {
            if (outAhead) *outAhead = static_cast<int>(qMin<size_t>(sizeAhead, INT_MAX));
            if (outBehind) *outBehind = static_cast<int>(qMin<size_t>(sizeBehind, INT_MAX));
            return sizeAhead > 0;
        }
        return false;
    }

    if (remotesList.count == 0)
        return false;

    const char *shortName = nullptr;
    if (git_branch_name(&shortName, localRef) != 0 || !shortName)
        return false;

    const QString branchShort = QString::fromUtf8(shortName);
    bool foundRemoteCounterpart = false;

    for (size_t r = 0; r < remotesList.count; ++r)
    {
        const QString remoteTrackingName = QString::fromUtf8(remotesList.strings[r]) + QLatin1Char('/') + branchShort;
        GitReference remoteRef;
        if (git_branch_lookup(remoteRef, repo, remoteTrackingName.toUtf8().constData(), GIT_BRANCH_REMOTE) == 0)
        {
            foundRemoteCounterpart = true;
            const git_oid *remoteOid = git_reference_target(remoteRef);
            if (!remoteOid)
                continue;

            size_t sizeAhead = 0;
            size_t sizeBehind = 0;
            if (git_graph_ahead_behind(&sizeAhead, &sizeBehind, repo, localOid, remoteOid) == 0)
            {
                if (sizeAhead > 0)
                    return true;
            }
        }
    }

    return !foundRemoteCounterpart;
}

static bool hasCommitsToPushHelper(git_repository *repo)
{
    GitStrArray remotesList;
    if (git_remote_list(remotesList, repo) != 0 || remotesList.value.count == 0)
    {
        return false;
    }

    GitBranchIterator it;
    int res = git_branch_iterator_new(it, repo, GIT_BRANCH_LOCAL);
    if (res)
    {
        return false;
    }

    git_branch_t type;

    forever
    {
        GitReference ref;
        res = git_branch_next(ref, &type, it);
        if (res == GIT_ITEROVER || res != 0)
        {
            break;
        }

        if (localBranchNeedsPush(repo, ref, remotesList.value))
        {
            return true;
        }
    }

    return false;
}

bool QGit::hasCommitsToPush() const
{
    if (path().absolutePath().isEmpty())
        return false;

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return false;
    }

    return hasCommitsToPushHelper(repo);
}

QString QGit::currentBranch() const
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return QString();
    }

    GitReference ref;
    res = git_repository_head(ref, repo);
    if (res)
    {
        return QString();
    }

    const char *branch = nullptr;
    res = git_branch_name(&branch, ref);
    if (res)
    {
        return QString();
    }

    return branch;
}

QString QGit::currentBranchPushTarget(const QDir &path)
{
    GitRepository repo;
    int res = git_repository_open(repo, path.absolutePath().toUtf8().constData());
    if (res)
    {
        return QString();
    }

    GitReference head;
    res = git_repository_head(head, repo);
    if (res)
    {
        return QString();
    }

    const char *branchName = nullptr;
    if (git_branch_name(&branchName, head) != 0 || !branchName)
    {
        return QString();
    }

    QString remoteName;
    QString remoteBranch;
    GitBuf upstreamRemote;
    const char *localRefName = git_reference_name(head);
    if (localRefName && git_branch_upstream_remote(upstreamRemote, repo, localRefName) == 0)
    {
        remoteName = QString::fromUtf8(upstreamRemote.value.ptr);
        if (remoteName == QStringLiteral("."))
        {
            remoteName.clear();
        }
        else
        {
            GitBuf upstreamRef;
            if (git_branch_upstream_merge(upstreamRef, repo, localRefName) == 0 && upstreamRef.value.ptr)
            {
                remoteBranch = QString::fromUtf8(upstreamRef.value.ptr);
                const QString headsPrefix = QStringLiteral("refs/heads/");
                if (remoteBranch.startsWith(headsPrefix))
                {
                    remoteBranch.remove(0, headsPrefix.size());
                }
            }
        }
    }

    if (remoteName.isEmpty())
    {
        GitStrArray remotes;
        if (git_remote_list(remotes, repo) != 0 || remotes.value.count == 0)
        {
            return QString();
        }

        const char *selectedRemote = remotes.value.strings[0];
        for (size_t i = 0; i < remotes.value.count; ++i)
        {
            if (strcmp(remotes.value.strings[i], "origin") == 0)
            {
                selectedRemote = remotes.value.strings[i];
                break;
            }
        }
        remoteName = QString::fromUtf8(selectedRemote);
    }

    if (remoteBranch.isEmpty())
    {
        remoteBranch = QString::fromUtf8(branchName);
    }

    return remoteName + QLatin1Char('/') + remoteBranch;
}

QString QGit::currentBranchPushTarget() const
{
    return currentBranchPushTarget(path());
}

QString QGit::branchUpstream(const QString &localBranchName) const
{
    if (localBranchName.isEmpty() || path().absolutePath().isEmpty())
        return QString();

    GitRepository repo;
    if (git_repository_open(repo, path().absolutePath().toUtf8().constData()) != 0)
        return QString();

    GitReference branchRef;
    if (git_branch_lookup(branchRef, repo, localBranchName.toUtf8().constData(), GIT_BRANCH_LOCAL) != 0)
        return QString();

    GitReference upstreamRef;
    if (git_branch_upstream(upstreamRef, branchRef) == 0 && git_reference_is_remote(upstreamRef))
    {
        const char *upName = nullptr;
        if (git_branch_name(&upName, upstreamRef) == 0 && upName)
            return QString::fromUtf8(upName);
    }

    return QString();
}

QString QGit::headCommitId() const
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return QString();
    }

    GitReference ref;
    res = git_repository_head(ref, repo);
    if (res)
    {
        return QString();
    }

    const git_oid *oid = git_reference_target(ref);
    if (oid)
    {
        return QString::fromUtf8(git_oid_tostr_s(oid));
    }
    return QString();
}

QString QGit::headCommitMessage() const
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return QString();
    }

    GitReference ref;
    res = git_repository_head(ref, repo);
    if (res)
    {
        return QString();
    }

    const git_oid *oid = git_reference_target(ref);
    if (!oid)
    {
        return QString();
    }

    GitCommit commit;
    res = git_commit_lookup(commit, repo, oid);
    if (res)
    {
        return QString();
    }

    const char *message = git_commit_message(commit);
    if (message)
    {
        return QString::fromUtf8(message);
    }
    return QString();
}

QString QGit::commitSummary(const QString &commitId) const
{
    if (commitId.isEmpty()) return QString();
    try {
        GitRepository repo = openRepo(path());
        git_oid oid;
        if (resolveToCommitOid(oid, repo, commitId) == 0) {
            GitCommit commit;
            if (git_commit_lookup(commit, repo, &oid) == 0) {
                const char *summary = git_commit_summary(commit);
                if (summary) return QString::fromUtf8(summary);
            }
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::commitSummary: %s", ex.what());
    } catch (...) {
        qWarning("QGit::commitSummary: unknown error");
    }
    return QString();
}

QStringList QGit::commitParents(const QString &commitId) const
{
    QStringList result;
    if (commitId.isEmpty()) return result;
    try {
        GitRepository repo = openRepo(path());
        git_oid oid;
        if (resolveToCommitOid(oid, repo, commitId) == 0) {
            GitCommit commit;
            if (git_commit_lookup(commit, repo, &oid) == 0) {
                unsigned int pcount = git_commit_parentcount(commit);
                for (unsigned int i = 0; i < pcount; ++i) {
                    const git_oid *pid = git_commit_parent_id(commit, i);
                    if (pid) {
                        result.append(QString::fromUtf8(git_oid_tostr_s(pid)));
                    }
                }
            }
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::commitParents: %s", ex.what());
    } catch (...) {
        qWarning("QGit::commitParents: unknown error");
    }
    return result;
}

QList<QGitCommit> QGit::commitsForRebase(const QString &baseCommitId, const QString &target) const
{
    QList<QGitCommit> commits;
    try
    {
        GitRepository repo = openRepo(path());
        GitRevWalk walker;
        int res = git_revwalk_new(walker, repo);
        if (res) throw QGitError("git_revwalk_new", res);

        git_revwalk_sorting(walker, GIT_SORT_TOPOLOGICAL | GIT_SORT_REVERSE);

        git_oid target_oid;
        if (!target.isEmpty()) {
            res = resolveToCommitOid(target_oid, repo, target);
            if (res) throw QGitError("resolveToCommitOid (target)", res);
        } else {
            GitReference head_ref;
            res = git_repository_head(head_ref, repo);
            if (res) throw QGitError("git_repository_head", res);
            const git_oid *h_oid = git_reference_target(head_ref);
            if (!h_oid) throw QGitError("git_reference_target (head)");
            target_oid = *h_oid;
        }

        res = git_revwalk_push(walker, &target_oid);
        if (res) throw QGitError("git_revwalk_push", res);

        if (!baseCommitId.isEmpty()) {
            git_oid base_oid;
            if (resolveToCommitOid(base_oid, repo, baseCommitId) == 0) {
                git_revwalk_hide(walker, &base_oid);
            }
        }

        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        git_oid oid;
        while (git_revwalk_next(&oid, walker) == 0) {
            GitCommit commit;
            if (git_commit_lookup(commit, repo, &oid) == 0) {
                QString commit_id = QByteArray(git_oid_tostr_s(&oid));
                QList<QGitCommitDiffParent> commit_parents;
                unsigned int pcount = git_commit_parentcount(commit);
                for (unsigned int p = 0; p < pcount; ++p) {
                    const git_oid *parent_oid = git_commit_parent_id(commit, p);
                    if (parent_oid) {
                        commit_parents.append(QGitCommitDiffParent(QByteArray(git_oid_tostr_s(parent_oid))));
                    }
                }

                auto time = git_commit_time(commit);
                auto timeOffset = git_commit_time_offset(commit);
                QDateTime commit_time = QDateTime::fromMSecsSinceEpoch(time * 1000);
                commit_time.setTimeZone(QTimeZone(timeOffset * 60));

                QString author_name = QString::fromUtf8(git_commit_author(commit)->name);
                QString author_email = QString::fromUtf8(git_commit_author(commit)->email);
                resolveMailmap(mailmap, author_name, author_email);
                QDateTime author_when = QDateTime::fromMSecsSinceEpoch(git_commit_author(commit)->when.time * 1000);
                author_when.setTimeZone(QTimeZone(git_commit_author(commit)->when.offset * 60));
                QGitSignature commit_author(author_name, author_email, author_when);

                QString commiter_name = QString::fromUtf8(git_commit_committer(commit)->name);
                QString commiter_email = QString::fromUtf8(git_commit_committer(commit)->email);
                resolveMailmap(mailmap, commiter_name, commiter_email);
                QDateTime commiter_when = QDateTime::fromMSecsSinceEpoch(git_commit_committer(commit)->when.time * 1000);
                commiter_when.setTimeZone(QTimeZone(git_commit_committer(commit)->when.offset * 60));
                QGitSignature commit_commiter(commiter_name, commiter_email, commiter_when);

                QString commit_message = QString::fromUtf8(git_commit_message(commit));

                commits.append(QGitCommit(commit_id, commit_parents, commit_time, commit_author, commit_commiter, commit_message));
            }
        }
    }
    catch (const QGitError &)
    {
    }
    return commits;
}

static QGitCommit commitFromGitCommit(git_commit *commit, const git_oid &oid, git_mailmap *mailmap)
{
    QString commit_id = QByteArray(git_oid_tostr_s(&oid));
    QList<QGitCommitDiffParent> commit_parents;
    unsigned int pcount = git_commit_parentcount(commit);
    for (unsigned int p = 0; p < pcount; ++p) {
        const git_oid *parent_oid = git_commit_parent_id(commit, p);
        if (parent_oid) {
            commit_parents.append(QGitCommitDiffParent(QByteArray(git_oid_tostr_s(parent_oid))));
        }
    }

    auto time = git_commit_time(commit);
    auto timeOffset = git_commit_time_offset(commit);
    QDateTime commit_time = QDateTime::fromMSecsSinceEpoch(time * 1000);
    commit_time.setTimeZone(QTimeZone(timeOffset * 60));

    QString author_name = QString::fromUtf8(git_commit_author(commit)->name);
    QString author_email = QString::fromUtf8(git_commit_author(commit)->email);
    if (mailmap) resolveMailmap(mailmap, author_name, author_email);
    QDateTime author_when = QDateTime::fromMSecsSinceEpoch(git_commit_author(commit)->when.time * 1000);
    author_when.setTimeZone(QTimeZone(git_commit_author(commit)->when.offset * 60));
    QGitSignature commit_author(author_name, author_email, author_when);

    QString commiter_name = QString::fromUtf8(git_commit_committer(commit)->name);
    QString commiter_email = QString::fromUtf8(git_commit_committer(commit)->email);
    if (mailmap) resolveMailmap(mailmap, commiter_name, commiter_email);
    QDateTime commiter_when = QDateTime::fromMSecsSinceEpoch(git_commit_committer(commit)->when.time * 1000);
    commiter_when.setTimeZone(QTimeZone(git_commit_committer(commit)->when.offset * 60));
    QGitSignature commit_commiter(commiter_name, commiter_email, commiter_when);

    QString commit_message = QString::fromUtf8(git_commit_message(commit));

    return QGitCommit(commit_id, commit_parents, commit_time, commit_author, commit_commiter, commit_message);
}

QList<QGitCommit> QGit::commitList(const QStringList &commitIds) const
{
    QList<QGitCommit> commits;
    try {
        GitRepository repo = openRepo(path());
        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        for (const QString &cid : commitIds) {
            git_oid oid;
            if (resolveToCommitOid(oid, repo, cid) == 0) {
                GitCommit commit;
                if (git_commit_lookup(commit, repo, &oid) == 0) {
                    commits.append(commitFromGitCommit(commit, oid, mailmap));
                }
            }
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::commitList: %s", ex.what());
    } catch (...) {
        qWarning("QGit::commitList: unknown error");
    }
    return commits;
}

QList<QGitCommit> QGit::commitsFromCommitToHead(const QString &commitHash) const
{
    QList<QGitCommit> commits;
    try {
        GitRepository repo = openRepo(path());
        GitRevWalk walker;
        int res = git_revwalk_new(walker, repo);
        if (res) return commits;

        git_revwalk_sorting(walker, GIT_SORT_TOPOLOGICAL | GIT_SORT_REVERSE);

        git_oid head_oid;
        if (resolveToCommitOid(head_oid, repo, "HEAD") != 0) return commits;
        git_revwalk_push(walker, &head_oid);

        if (!commitHash.isEmpty()) {
            git_oid target_oid;
            if (resolveToCommitOid(target_oid, repo, commitHash) == 0) {
                GitCommit target_commit;
                if (git_commit_lookup(target_commit, repo, &target_oid) == 0) {
                    unsigned int pcount = git_commit_parentcount(target_commit);
                    for (unsigned int p = 0; p < pcount; ++p) {
                        const git_oid *poid = git_commit_parent_id(target_commit, p);
                        if (poid) {
                            git_revwalk_hide(walker, poid);
                        }
                    }
                }
            }
        }

        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        git_oid oid;
        while (git_revwalk_next(&oid, walker) == 0) {
            GitCommit commit;
            if (git_commit_lookup(commit, repo, &oid) == 0) {
                commits.append(commitFromGitCommit(commit, oid, mailmap));
            }
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::commitsFromCommitToHead: %s", ex.what());
    } catch (...) {
        qWarning("QGit::commitsFromCommitToHead: unknown error");
    }
    return commits;
}

QList<QGitCommit> QGit::lastNCommits(int count) const
{
    QList<QGitCommit> commits;
    if (count <= 0) return commits;

    try {
        GitRepository repo = openRepo(path());
        GitRevWalk walker;
        int res = git_revwalk_new(walker, repo);
        if (res) return commits;

        git_revwalk_sorting(walker, GIT_SORT_TOPOLOGICAL);

        git_oid head_oid;
        if (resolveToCommitOid(head_oid, repo, "HEAD") != 0) return commits;
        git_revwalk_push(walker, &head_oid);

        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        git_oid oid;
        while (commits.size() < count && git_revwalk_next(&oid, walker) == 0) {
            GitCommit commit;
            if (git_commit_lookup(commit, repo, &oid) == 0) {
                commits.append(commitFromGitCommit(commit, oid, mailmap));
            }
        }
        std::reverse(commits.begin(), commits.end());
    } catch (const std::exception &ex) {
        qWarning("QGit::lastNCommits: %s", ex.what());
    } catch (...) {
        qWarning("QGit::lastNCommits: unknown error");
    }
    return commits;
}

QList<QGitCommit> QGit::commitsFromRevSpec(const QString &spec) const
{
    QList<QGitCommit> commits;
    if (spec.trimmed().isEmpty()) return commits;

    try {
        GitRepository repo = openRepo(path());
        git_revspec rev;
        int res = git_revparse(&rev, repo, spec.toUtf8().constData());
        if (res != 0) return commits;
        GitObject revFrom, revTo;
        revFrom.value = rev.from;
        revTo.value = rev.to;

        GitRevWalk walker;
        res = git_revwalk_new(walker, repo);
        if (res != 0) {
            return commits;
        }

        git_revwalk_sorting(walker, GIT_SORT_TOPOLOGICAL | GIT_SORT_REVERSE);

        if (rev.flags & GIT_REVSPEC_RANGE) {
            if (revTo.value) git_revwalk_push(walker, git_object_id(revTo));
            if (revFrom.value) git_revwalk_hide(walker, git_object_id(revFrom));
        } else if (rev.flags & GIT_REVSPEC_SINGLE) {
            if (revFrom.value) git_revwalk_push(walker, git_object_id(revFrom));
        }

        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        git_oid oid;
        while (git_revwalk_next(&oid, walker) == 0) {
            GitCommit commit;
            if (git_commit_lookup(commit, repo, &oid) == 0) {
                commits.append(commitFromGitCommit(commit, oid, mailmap));
            }
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::commitsFromRevSpec: %s", ex.what());
    } catch (...) {
        qWarning("QGit::commitsFromRevSpec: unknown error");
    }
    return commits;
}

git_repository_state_t QGit::repositoryState() const
{
    try {
        GitRepository repo = openRepo(path());
        return (git_repository_state_t)git_repository_state(repo);
    } catch (...) {
        return GIT_REPOSITORY_STATE_NONE;
    }
}

QString QGit::repositoryStateDescription(git_repository_state_t state)
{
    switch (state) {
    case GIT_REPOSITORY_STATE_MERGE:
        return tr("Merge in progress");
    case GIT_REPOSITORY_STATE_REVERT:
    case GIT_REPOSITORY_STATE_REVERT_SEQUENCE:
        return tr("Revert in progress");
    case GIT_REPOSITORY_STATE_CHERRYPICK:
    case GIT_REPOSITORY_STATE_CHERRYPICK_SEQUENCE:
        return tr("Cherry-pick in progress");
    case GIT_REPOSITORY_STATE_REBASE:
    case GIT_REPOSITORY_STATE_REBASE_INTERACTIVE:
    case GIT_REPOSITORY_STATE_REBASE_MERGE:
        return tr("Rebase in progress");
    case GIT_REPOSITORY_STATE_BISECT:
        return tr("Bisect in progress");
    case GIT_REPOSITORY_STATE_APPLY_MAILBOX:
    case GIT_REPOSITORY_STATE_APPLY_MAILBOX_OR_REBASE:
        return tr("Apply mailbox in progress");
    case GIT_REPOSITORY_STATE_NONE:
    default:
        return QString();
    }
}

QString QGit::repositoryStateDescription() const
{
    return repositoryStateDescription(repositoryState());
}

bool QGit::isAncestor(const QString &ancestor, const QString &descendant) const
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return false;
    }

    git_oid ancestor_oid, descendant_oid;
    res = resolveToCommitOid(ancestor_oid, repo, ancestor);
    if (res) return false;
    res = resolveToCommitOid(descendant_oid, repo, descendant);
    if (res) return false;

    // Returns 1 if descendant is a descendant of ancestor (meaning ancestor is an ancestor of descendant)
    return git_graph_descendant_of(repo, &descendant_oid, &ancestor_oid) == 1;
}

QList<QGitBranch> QGit::branches(git_branch_t type) const
{
    QList<QGitBranch> ret;

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return ret;
    }

    GitBranchIterator it;
    res = git_branch_iterator_new(it, repo, type);
    if (res)
    {
        return ret;
    }

    forever
    {
        git_branch_t branchType;

        GitReference ref;
        if (git_branch_next(ref, &branchType, it) != 0)
        {
            break;
        }

        const char *name = nullptr;
        res = git_branch_name(&name, ref);
        if (res)
        {
            return ret;
        }

        if (git_reference_type(ref) == GIT_REFERENCE_DIRECT)
        {
            QString oidStr;
            git_time_t commit_time = 0;
            peelToCommitDetails(ref, oidStr, commit_time);

            QGitBranch branch = QGitBranch(name, oidStr, commit_time, branchType);
            ret.append(branch);
        }
    }

    return ret;
}

QList<QGitTag> QGit::tags() const
{
    QList<QGitTag> ret;

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return ret;
    }

    GitStrArray tag_names;
    res = git_tag_list(tag_names, repo);
    if (res)
    {
        return ret;
    }

    for (size_t c = 0; c < tag_names.value.count; c++)
    {
        const char *tag_name = tag_names.value.strings[c];
        git_time_t tag_time = 0;
        GitReference tag_ref;

        QByteArray tagFullName = QByteArray("refs/tags/") + tag_name;

        res = git_reference_lookup(tag_ref, repo, tagFullName.constData());
        if (res == 0)
        {
            QString oidStr;
            peelToCommitDetails(tag_ref, oidStr, tag_time);
            QGitTag tag(QString::fromUtf8(tag_name), oidStr, tag_time);
            ret.append(tag);
        }
    }

    return ret;
}

bool QGit::hasCommitId(const QString &commitId) const
{
    GitRepository repo;
    GitObject obj;

    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res)
    {
        return false;
    }

    res = git_revparse_single(obj, repo, commitId.toUtf8().constData());
    if (res)
    {
        return false;
    }

    return true;
}

QString QGit::branchNameFromPath(const QString &path)
{
    QString ret;

    GitRepository repo;
    int res = git_repository_open(repo, path.toUtf8().constData());
    if (res)
    {
        return ret;
    }

    GitReference ref;
    res = git_repository_head(ref, repo);
    if (res)
    {
        return ret;
    }

    const char *branch = nullptr;
    res = git_branch_name(&branch, ref);
    if (res)
    {
        return ret;
    }

    return branch;
}

std::pair<int, int> QGit::aheadBehindFromPath(const QString &path)
{
    GitRepository repo;
    if (git_repository_open(repo, path.toUtf8().constData()) != 0)
        return {0, 0};

    GitReference ref;
    if (git_repository_head(ref, repo) != 0)
        return {0, 0};

    const git_oid *local_oid = git_reference_target(ref);
    if (!local_oid)
        return {0, 0};

    GitReference upstream;
    if (git_branch_upstream(upstream, ref) != 0)
        return {0, 0};

    const git_oid *upstream_oid = git_reference_target(upstream);
    if (!upstream_oid)
        return {0, 0};

    size_t ahead = 0;
    size_t behind = 0;
    if (git_graph_ahead_behind(&ahead, &behind, repo, local_oid, upstream_oid) != 0)
        return {0, 0};

    return {
        static_cast<int>(qMin<size_t>(ahead, INT_MAX)),
        static_cast<int>(qMin<size_t>(behind, INT_MAX))
    };
}

int QGit::createLocalRepository(const QDir &path)
{
    GitRepository repo;
    int res = git_repository_init(repo, path.absolutePath().toUtf8().constData(), 0);

    return res;
}

bool QGit::isGitRepository(const QDir &path)
{
    if (path.path().isEmpty())
    {
        return false;
    }

    GitRepository repo;
    int res = git_repository_open(repo, path.absolutePath().toUtf8().constData());
    if (res)
    {
        return false;
    }

    return true;
}

bool QGit::gitRepositoryDefaultSignature(const QDir &path, QString &name, QString &email)
{
    GitRepository repo;
    int res = git_repository_open(repo, path.absolutePath().toUtf8().constData());
    if (res)
    {
        return false;
    }

    GitSignature me;
    res = git_signature_default(me, repo);
    if (res)
    {
        return false;
    }

    name = me.value->name;
    email = me.value->email;

    return true;
}

void QGit::createLocalBranchInternal(const QString &name, const QString &commit_id, BranchCreateOptions options)
{
    const bool checkout = options.testFlag(BranchCreateOption::Checkout);
    const bool force = options.testFlag(BranchCreateOption::Force);

    if (!isValidRefName(QStringLiteral("refs/heads/"), name))
    {
        git_error_set_str(GIT_ERROR_INVALID, "Invalid branch name");
        throw QGitError("createLocalBranch");
    }

    GitRepository repo = openRepo(path());
    GitReference branch;
    GitCommit commit_obj;
    git_oid oid;
    int res = 0;

    QString effectiveCommitId = commit_id.isEmpty() ? QStringLiteral("HEAD") : commit_id;
    res = resolveToCommitOid(oid, repo, effectiveCommitId);
    if(res)
    {
        throw QGitError("resolveToCommitOid", res);
    }

    res = git_commit_lookup(commit_obj, repo, &oid);
    if(res)
    {
        throw QGitError("git_commit_lookup", res);
    }

    res = git_branch_create(branch, repo, name.toUtf8().constData(), commit_obj, force);
    if(res)
    {
        throw QGitError("git_branch_create", res);
    }

    if (!commit_id.isEmpty())
    {
        QString remoteBranchName = commit_id;
        if (remoteBranchName.startsWith(QStringLiteral("refs/remotes/")))
        {
            remoteBranchName.remove(0, 13);
        }

        GitReference remoteRef;
        if (git_branch_lookup(remoteRef, repo, remoteBranchName.toUtf8().constData(), GIT_BRANCH_REMOTE) == 0)
        {
            git_branch_set_upstream(branch, remoteBranchName.toUtf8().constData());
        }
    }

    if (checkout)
    {
        GitObject treeish;
        git_checkout_options opts = makeCheckoutOptions(GIT_CHECKOUT_SAFE);

        QString refName = "refs/heads/" + name;

        res = git_revparse_single(treeish, repo, refName.toUtf8().constData());
        if(res)
        {
            throw QGitError("git_revparse_single", res);
        }

        res = git_checkout_tree(repo, treeish, &opts);
        if(res)
        {
            throw QGitError("git_checkout_tree", res);
        }

        res = git_repository_set_head(repo, refName.toUtf8().constData());
        if(res)
        {
            throw QGitError("git_repository_set_head", res);
        }
    }
}

void QGit::createLocalBranch(const QString &name, const QString &commit_id, BranchCreateOptions options)
{
    QGitError error;
    try
    {
        createLocalBranchInternal(name, commit_id, options);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit createLocalBranchReply(error);
}

void QGit::cherrypick(const QString &commitId)
{
    QGitError error;
    try
    {
        GitRepository repo = openRepo(path());

        git_repository_state_t state = (git_repository_state_t)git_repository_state(repo);
        if (state != GIT_REPOSITORY_STATE_NONE)
        {
            throw QGitError(tr("Repository is not in a clean state. Please resolve or abort the active merge, rebase, or cherry-pick first."));
        }

        git_oid oid;
        int res = resolveToCommitOid(oid, repo, commitId);
        if (res)
        {
            throw QGitError("resolveToCommitOid", res);
        }

        GitCommit commit;
        res = git_commit_lookup(commit, repo, &oid);
        if (res)
        {
            throw QGitError("git_commit_lookup", res);
        }

        git_cherrypick_options opts = GIT_CHERRYPICK_OPTIONS_INIT;
        opts.checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;

        res = git_cherrypick(repo, commit, &opts);
        if (res)
        {
            throw QGitError("git_cherrypick", res);
        }

        GitIndex index;
        res = git_repository_index(index, repo);
        if (res)
        {
            throw QGitError("git_repository_index", res);
        }

        if (git_index_has_conflicts(index))
        {
            throw QGitError(tr("Cherry-pick completed with conflicts. Please resolve conflicts and commit manually."));
        }

        // No conflicts, auto-commit
        git_oid tree_id;
        res = git_index_write_tree(&tree_id, index);
        if (res)
        {
            throw QGitError("git_index_write_tree", res);
        }

        GitTree tree;
        res = git_tree_lookup(tree, repo, &tree_id);
        if (res)
        {
            throw QGitError("git_tree_lookup", res);
        }

        GitSignature committer;
        res = git_signature_default(committer, repo);
        if (res)
        {
            throw QGitError("git_signature_default", res);
        }

        const git_signature *author = git_commit_author(commit);
        const char *message = git_commit_message(commit);

        GitReference head_ref;
        res = git_repository_head(head_ref, repo);
        if (res)
        {
            throw QGitError("git_repository_head", res);
        }

        GitCommit parent;
        res = git_commit_lookup(parent, repo, git_reference_target(head_ref));
        if (res)
        {
            throw QGitError("git_commit_lookup (HEAD)", res);
        }

        git_oid new_commit_id;
        const git_commit *parents[] = { parent.value };
        res = git_commit_create(
            &new_commit_id,
            repo,
            "HEAD",
            author,
            committer,
            nullptr,
            message,
            tree,
            1,
            parents
        );
        if (res)
        {
            throw QGitError("git_commit_create", res);
        }

        git_repository_state_cleanup(repo);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit cherrypickReply(error);
}

void QGit::revert(const QString &commitId)
{
    QGitError error;
    try
    {
        GitRepository repo = openRepo(path());

        git_repository_state_t state = (git_repository_state_t)git_repository_state(repo);
        if (state != GIT_REPOSITORY_STATE_NONE)
        {
            throw QGitError(tr("Repository is not in a clean state. Please resolve or abort the active merge, rebase, or cherry-pick first."));
        }

        git_oid oid;
        int res = resolveToCommitOid(oid, repo, commitId);
        if (res)
        {
            throw QGitError("resolveToCommitOid", res);
        }

        GitCommit commit;
        res = git_commit_lookup(commit, repo, &oid);
        if (res)
        {
            throw QGitError("git_commit_lookup", res);
        }

        git_revert_options opts = GIT_REVERT_OPTIONS_INIT;
        opts.checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;

        res = git_revert(repo, commit, &opts);
        if (res)
        {
            throw QGitError("git_revert", res);
        }

        GitIndex index;
        res = git_repository_index(index, repo);
        if (res)
        {
            throw QGitError("git_repository_index", res);
        }

        if (git_index_has_conflicts(index))
        {
            throw QGitError(tr("Revert completed with conflicts. Please resolve conflicts and commit manually."));
        }

        // No conflicts, auto-commit
        git_oid tree_id;
        res = git_index_write_tree(&tree_id, index);
        if (res)
        {
            throw QGitError("git_index_write_tree", res);
        }

        GitTree tree;
        res = git_tree_lookup(tree, repo, &tree_id);
        if (res)
        {
            throw QGitError("git_tree_lookup", res);
        }

        GitSignature me;
        res = git_signature_default(me, repo);
        if (res)
        {
            throw QGitError("git_signature_default", res);
        }

        // Extract summary of the reverted commit's message
        const char *orig_message = git_commit_message(commit);
        QString summary;
        if (orig_message)
        {
            QString fullMsg = QString::fromUtf8(orig_message);
            summary = fullMsg.section('\n', 0, 0).trimmed();
        }
        else
        {
            summary = "unknown commit";
        }

        QString revertMsg = QString("Revert \"%1\"\n\nThis reverts commit %2.\n").arg(summary, commitId);

        GitReference head_ref;
        res = git_repository_head(head_ref, repo);
        if (res)
        {
            throw QGitError("git_repository_head", res);
        }

        GitCommit parent;
        res = git_commit_lookup(parent, repo, git_reference_target(head_ref));
        if (res)
        {
            throw QGitError("git_commit_lookup (HEAD)", res);
        }

        git_oid new_commit_id;
        const git_commit *parents[] = { parent.value };
        res = git_commit_create(
            &new_commit_id,
            repo,
            "HEAD",
            me,
            me,
            nullptr,
            revertMsg.toUtf8().constData(),
            tree,
            1,
            parents
        );
        if (res)
        {
            throw QGitError("git_commit_create", res);
        }

        git_repository_state_cleanup(repo);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit revertReply(error);
}

void QGit::resetInternal(const QString &commitId, git_reset_t type)
{
    GitRepository repo = openRepo(path());

    git_oid oid;
    int res = resolveToCommitOid(oid, repo, commitId);
    if (res)
    {
        throw QGitError("resolveToCommitOid", res);
    }

    GitObject obj;
    res = git_object_lookup(obj, repo, &oid, GIT_OBJECT_COMMIT);
    if (res)
    {
        throw QGitError("git_object_lookup", res);
    }

    git_checkout_options opts = makeCheckoutOptions(GIT_CHECKOUT_SAFE);

    res = git_reset(repo, obj, type, &opts);
    if (res)
    {
        throw QGitError("git_reset", res);
    }

    if (type == GIT_RESET_HARD || type == GIT_RESET_MIXED)
    {
        git_repository_state_cleanup(repo);
    }
}

void QGit::reset(const QString &commitId, git_reset_t type)
{
    QGitError error;
    try
    {
        resetInternal(commitId, type);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit resetReply(error);
}

QString QGit::configString(const QString &key, bool global) const
{
    GitConfig cfg;
    int res;
    if (global)
    {
        GitConfig cascade_cfg;
        res = git_config_open_default(cascade_cfg);
        if (res == 0)
        {
            res = git_config_open_global(cfg, cascade_cfg);
        }
    }
    else
    {
        GitRepository repo;
        res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res == 0)
        {
            GitConfig cascade_cfg;
            res = git_repository_config(cascade_cfg, repo);
            if (res == 0)
            {
                res = git_config_open_level(cfg, cascade_cfg, GIT_CONFIG_LEVEL_LOCAL);
                if (res == GIT_ENOTFOUND)
                {
                    return QString();
                }
            }
        }
        else
        {
            res = git_config_open_default(cfg);
        }
    }

    if (res)
    {
        throw QGitError("git_config_open", res);
    }

    GitBuf buf;
    res = git_config_get_string_buf(buf, cfg, key.toUtf8().constData());
    if (res == GIT_ENOTFOUND)
    {
        return QString();
    }
    if (res)
    {
        throw QGitError("git_config_get_string_buf", res);
    }

    return QString::fromUtf8(buf.value.ptr, buf.value.size);
}

void QGit::setConfigString(const QString &key, const QString &value, bool global)
{
    int res;
    GitConfig write_cfg;

    if (global)
    {
        GitConfig cascade_cfg;
        res = git_config_open_default(cascade_cfg);
        if (res) throw QGitError("git_config_open_default", res);

        res = git_config_open_global(write_cfg, cascade_cfg);
        if (res) throw QGitError("git_config_open_global", res);
    }
    else
    {
        GitRepository repo;
        res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitConfig cascade_cfg;
        res = git_repository_config(cascade_cfg, repo);
        if (res) throw QGitError("git_repository_config", res);

        res = git_config_open_level(write_cfg, cascade_cfg, GIT_CONFIG_LEVEL_LOCAL);
        if (res) throw QGitError("git_config_open_level", res);
    }

    res = git_config_set_string(write_cfg, key.toUtf8().constData(), value.toUtf8().constData());
    if (res) throw QGitError("git_config_set_string", res);
}

void QGit::deleteConfigEntry(const QString &key, bool global)
{
    int res;
    GitConfig write_cfg;

    if (global)
    {
        GitConfig cascade_cfg;
        res = git_config_open_default(cascade_cfg);
        if (res) throw QGitError("git_config_open_default", res);

        res = git_config_open_global(write_cfg, cascade_cfg);
        if (res) throw QGitError("git_config_open_global", res);
    }
    else
    {
        GitRepository repo;
        res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitConfig cascade_cfg;
        res = git_repository_config(cascade_cfg, repo);
        if (res) throw QGitError("git_repository_config", res);

        res = git_config_open_level(write_cfg, cascade_cfg, GIT_CONFIG_LEVEL_LOCAL);
        if (res) throw QGitError("git_config_open_level", res);
    }

    res = git_config_delete_entry(write_cfg, key.toUtf8().constData());
    if (res && res != GIT_ENOTFOUND)
    {
        throw QGitError("git_config_delete_entry", res);
    }
}

static int configForeachCallback(const git_config_entry *entry, void *payload)
{
    try {
        QMap<QString, QString> *map = static_cast<QMap<QString, QString>*>(payload);
        map->insert(QString::fromUtf8(entry->name), QString::fromUtf8(entry->value));
        return 0;
    } catch (...) {
        return -1;
    }
}

QMap<QString, QString> QGit::configEntries(bool global) const
{
    QMap<QString, QString> entries;
    GitConfig cfg;
    int res;
    if (global)
    {
        GitConfig cascade_cfg;
        res = git_config_open_default(cascade_cfg);
        if (res == 0)
        {
            res = git_config_open_global(cfg, cascade_cfg);
        }
    }
    else
    {
        GitRepository repo;
        res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res == 0)
        {
            GitConfig cascade_cfg;
            res = git_repository_config(cascade_cfg, repo);
            if (res == 0)
            {
                res = git_config_open_level(cfg, cascade_cfg, GIT_CONFIG_LEVEL_LOCAL);
            }
        }
        else
        {
            res = git_config_open_default(cfg);
        }
    }

    if (res == 0)
    {
        git_config_foreach(cfg, configForeachCallback, &entries);
    }
    return entries;
}

bool QGit::hasConflicts() const
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res) return false;

    GitIndex index;
    res = git_repository_index(index, repo);
    if (res) return false;

    return git_index_has_conflicts(index) != 0;
}

QStringList QGit::conflictedFiles() const
{
    QStringList files;
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res) return files;

    GitIndex index;
    res = git_repository_index(index, repo);
    if (res) return files;

    GitIndexConflictIterator iter;
    res = git_index_conflict_iterator_new(iter, index);
    if (res) return files;

    const git_index_entry *ancestor = nullptr;
    const git_index_entry *our = nullptr;
    const git_index_entry *their = nullptr;

    while (git_index_conflict_next(&ancestor, &our, &their, iter) == 0)
    {
        const git_index_entry *valid = ancestor ? ancestor : (our ? our : their);
        if (valid)
        {
            QString p = QString::fromUtf8(valid->path);
            if (!files.contains(p))
            {
                files.append(p);
            }
        }
    }

    return files;
}

bool QGit::conflictContents(const QString &path, QString &ancestor, QString &ours, QString &theirs) const
{
    ancestor.clear();
    ours.clear();
    theirs.clear();

    GitRepository repo;
    int res = git_repository_open(repo, this->path().absolutePath().toUtf8().constData());
    if (res) throw QGitError("git_repository_open", res);

    GitIndex index;
    res = git_repository_index(index, repo);
    if (res) throw QGitError("git_repository_index", res);

    const git_index_entry *ancestor_entry = nullptr;
    const git_index_entry *our_entry = nullptr;
    const git_index_entry *their_entry = nullptr;

    res = git_index_conflict_get(&ancestor_entry, &our_entry, &their_entry, index, path.toUtf8().constData());
    if (res == GIT_ENOTFOUND)
    {
        return false;
    }
    if (res)
    {
        throw QGitError("git_index_conflict_get", res);
    }

    auto readBlob = [&](const git_index_entry *entry, QString &outText) {
        if (!entry) return;
        GitBlob blob;
        int r = git_blob_lookup(blob, repo, &entry->id);
        if (r == 0)
        {
            outText = QString::fromUtf8((const char *)git_blob_rawcontent(blob), git_blob_rawsize(blob));
        }
    };

    readBlob(ancestor_entry, ancestor);
    readBlob(our_entry, ours);
    readBlob(their_entry, theirs);

    return true;
}

void QGit::resolveConflict(const QString &path, const QString &resolvedContent)
{
    // 1. Write the resolved content to working directory file
    QString fullPath = this->path().absoluteFilePath(path);
    QFile file(fullPath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
    {
        throw QGitError(tr("Could not open file to write resolved content: %1").arg(fullPath));
    }
    const QByteArray utf8Bytes = resolvedContent.toUtf8();
    if (file.write(utf8Bytes) != utf8Bytes.size() || !file.flush())
    {
        throw QGitError(tr("Failed to write resolved content to %1: %2").arg(fullPath, file.errorString()));
    }
    file.close();

    // 2. Clear conflict stages and stage resolved file in the Git index
    GitRepository repo;
    int res = git_repository_open(repo, this->path().absolutePath().toUtf8().constData());
    if (res) throw QGitError("git_repository_open", res);

    GitIndex index;
    res = git_repository_index(index, repo);
    if (res) throw QGitError("git_repository_index", res);

    res = git_index_conflict_remove(index, path.toUtf8().constData());
    if (res && res != GIT_ENOTFOUND) throw QGitError("git_index_conflict_remove", res);

    res = git_index_add_bypath(index, path.toUtf8().constData());
    if (res) throw QGitError("git_index_add_bypath", res);

    res = git_index_write(index);
    if (res) throw QGitError("git_index_write", res);
}

static int submoduleForeachCallback(git_submodule *sm, const char *name, void *payload)
{
    try {
        QList<QGitSubmodule> *list = static_cast<QList<QGitSubmodule>*>(payload);
        QGitSubmodule sub;
        sub.name = QString::fromUtf8(git_submodule_name(sm));
        sub.path = QString::fromUtf8(git_submodule_path(sm));

        const char *url = git_submodule_url(sm);
        if (url) sub.url = QString::fromUtf8(url);

        const char *branch = git_submodule_branch(sm);
        if (branch) sub.branch = QString::fromUtf8(branch);

        auto formatOid = [](const git_oid *oid) {
            if (!oid || git_oid_is_zero(oid)) return QString();
            char buf[GIT_OID_HEXSZ + 1];
            git_oid_tostr(buf, sizeof(buf), oid);
            return QString::fromLatin1(buf);
        };

        sub.headId = formatOid(git_submodule_head_id(sm));
        sub.indexId = formatOid(git_submodule_index_id(sm));
        sub.wdId = formatOid(git_submodule_wd_id(sm));

        git_repository *repo = git_submodule_owner(sm);
        unsigned int status = 0;
        if (git_submodule_status(&status, repo, name, GIT_SUBMODULE_IGNORE_NONE) == 0) {
            sub.status = status;
        }

        list->append(sub);
        return 0;
    } catch (...) {
        return -1;
    }
}

static QList<QGitSubmodule> submodulesHelper(git_repository *repo)
{
    QList<QGitSubmodule> list;
    if (repo)
    {
        git_submodule_foreach(repo, submoduleForeachCallback, &list);
    }
    return list;
}

QList<QGitSubmodule> QGit::submodules() const
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res != 0)
        return {};
    return submodulesHelper(repo);
}

void QGit::initSubmodule(const QString &name)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitSubmodule sm;
        res = git_submodule_lookup(sm, repo, name.toUtf8().constData());
        if (res) throw QGitError("git_submodule_lookup", res);

        res = git_submodule_init(sm, 0);
        if (res) throw QGitError("git_submodule_init", res);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit initSubmoduleReply(error);
}

void QGit::syncSubmodule(const QString &name)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitSubmodule sm;
        res = git_submodule_lookup(sm, repo, name.toUtf8().constData());
        if (res) throw QGitError("git_submodule_lookup", res);

        res = git_submodule_sync(sm);
        if (res) throw QGitError("git_submodule_sync", res);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit syncSubmoduleReply(error);
}

void QGit::addSubmodule(const QString &url, const QString &path, const QString &branch, bool force)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, this->path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        QString cleanPath = path.trimmed();
        while (cleanPath.startsWith('/') || cleanPath.startsWith('\\')) {
            cleanPath = cleanPath.mid(1);
        }
        cleanPath = QDir::cleanPath(cleanPath);

        GitSubmodule sm;
        res = git_submodule_add_setup(sm, repo, url.trimmed().toUtf8().constData(), cleanPath.toUtf8().constData(), force ? 1 : 0);
        if (res != 0) {
            throw QGitError("git_submodule_add_setup", res);
        }

        if (!branch.trimmed().isEmpty()) {
            git_submodule_set_branch(repo, git_submodule_name(sm), branch.trimmed().toUtf8().constData());
        }

        resetCredentialAttemptState();
        git_submodule_update_options opts = GIT_SUBMODULE_UPDATE_OPTIONS_INIT;
        opts.checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;
        opts.fetch_opts.callbacks.credentials = gitCredentialCallback;
        opts.fetch_opts.callbacks.payload = this;

        git_repository *sub_repo = nullptr;
        res = git_submodule_clone(&sub_repo, sm, &opts);
        if (sub_repo) {
            git_repository_free(sub_repo);
        }
        if (res != 0) {
            throw QGitError("git_submodule_clone", res);
        }

        res = git_submodule_add_finalize(sm);
        if (res != 0) {
            throw QGitError("git_submodule_add_finalize", res);
        }

        git_submodule_init(sm, 1);
        git_submodule_sync(sm);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit addSubmoduleReply(error);
}

void QGit::removeSubmodule(const QString &name, SubmoduleRemoveOptions options)
{
    const bool removeWorkingDirectory = options.testFlag(SubmoduleRemoveOption::RemoveWorkingDirectory);
    const bool removeGitDir = options.testFlag(SubmoduleRemoveOption::RemoveGitDir);
    const bool force = options.testFlag(SubmoduleRemoveOption::Force);

    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        QString subName = name;
        QString subPath;

        GitSubmodule sm;
        res = git_submodule_lookup(sm, repo, name.toUtf8().constData());
        if (res == 0) {
            const char *p = git_submodule_path(sm);
            if (p) subPath = QString::fromUtf8(p);
            const char *n = git_submodule_name(sm);
            if (n) subName = QString::fromUtf8(n);
        } else {
            // If not found by direct lookup, find in submodules list
            auto allSubs = submodules();
            for (const auto &s : allSubs) {
                if (s.name == name || s.path == name) {
                    subName = s.name;
                    subPath = s.path;
                    break;
                }
            }
        }

        if (subPath.isEmpty()) {
            subPath = subName;
        }

        // Check for uncommitted changes in submodule working copy if not force
        if (!force) {
            GitRepository sub_repo;
            if (sm.value && git_submodule_open(sub_repo, sm) == 0) {
                git_status_options opt = GIT_STATUS_OPTIONS_INIT;
                opt.show = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
                opt.flags = GIT_STATUS_OPT_INCLUDE_UNTRACKED | GIT_STATUS_OPT_RECURSE_UNTRACKED_DIRS;
                GitStatusList statusList;
                if (git_status_list_new(statusList, sub_repo, &opt) == 0) {
                    size_t count = git_status_list_entrycount(statusList);
                    if (count > 0) {
                        throw QGitError("removeSubmodule", -1, tr("Submodule '%1' contains uncommitted changes. Use force removal to proceed.").arg(subName));
                    }
                }
            }
        }

        // 1. De-initialize in .git/config (remove submodule.<name>.*)
        GitConfig repo_cfg;
        if (git_repository_config(repo_cfg, repo) == 0) {
            GitConfigIterator iter;
            if (git_config_iterator_new(iter, repo_cfg) == 0) {
                git_config_entry *entry = nullptr;
                QStringList keysToDelete;
                QString prefix1 = QStringLiteral("submodule.%1.").arg(subName).toLower();
                QString prefix2 = QStringLiteral("submodule.%1.").arg(subPath).toLower();
                while (git_config_next(&entry, iter) == 0) {
                    QString keyName = QString::fromUtf8(entry->name).toLower();
                    if (keyName.startsWith(prefix1) || keyName.startsWith(prefix2)) {
                        keysToDelete.append(QString::fromUtf8(entry->name));
                    }
                }
                for (const QString &k : keysToDelete) {
                    git_config_delete_entry(repo_cfg, k.toUtf8().constData());
                }
            }
        }

        // 2. Remove from .gitmodules
        QString gitmodulesPath = path().filePath(QStringLiteral(".gitmodules"));
        if (QFile::exists(gitmodulesPath)) {
            GitConfig submodules_cfg;
            if (git_config_open_ondisk(submodules_cfg, gitmodulesPath.toUtf8().constData()) == 0) {
                GitConfigIterator iter;
                if (git_config_iterator_new(iter, submodules_cfg) == 0) {
                    git_config_entry *entry = nullptr;
                    QStringList keysToDelete;
                    QString prefix1 = QStringLiteral("submodule.%1.").arg(subName).toLower();
                    QString prefix2 = QStringLiteral("submodule.%1.").arg(subPath).toLower();
                    while (git_config_next(&entry, iter) == 0) {
                        QString keyName = QString::fromUtf8(entry->name).toLower();
                        if (keyName.startsWith(prefix1) || keyName.startsWith(prefix2)) {
                            keysToDelete.append(QString::fromUtf8(entry->name));
                        }
                    }
                    for (const QString &k : keysToDelete) {
                        git_config_delete_entry(submodules_cfg, k.toUtf8().constData());
                    }
                }
            }

            // Check if .gitmodules is now empty
            bool hasRemainingEntries = false;
            GitConfig check_cfg;
            if (git_config_open_ondisk(check_cfg, gitmodulesPath.toUtf8().constData()) == 0) {
                GitConfigIterator iter;
                if (git_config_iterator_new(iter, check_cfg) == 0) {
                    git_config_entry *entry = nullptr;
                    if (git_config_next(&entry, iter) == 0) {
                        hasRemainingEntries = true;
                    }
                }
            }
            if (!hasRemainingEntries) {
                QFile::remove(gitmodulesPath);
            }
        }

        // 3. Remove submodule from superproject index (git rm)
        GitIndex index;
        res = git_repository_index(index, repo);
        if (res == 0) {
            git_index_remove_bypath(index, subPath.toUtf8().constData());
            if (QFile::exists(gitmodulesPath)) {
                git_index_add_bypath(index, ".gitmodules");
            } else {
                git_index_remove_bypath(index, ".gitmodules");
            }
            git_index_write(index);
        }

        // 4. Remove working directory files
        auto resolveContainedDir = [](const QDir &rootDir, const QString &relPath, QString &outCanonicalPath) -> bool {
            const QString cleaned = QDir::cleanPath(QDir::fromNativeSeparators(relPath));
            if (cleaned.isEmpty() || cleaned == QLatin1String(".") || cleaned == QLatin1String("..")
                || QDir::isAbsolutePath(cleaned) || cleaned.startsWith(QLatin1String("../"))
                || cleaned.startsWith(QLatin1Char('/'))) {
                return false;
            }

            const QString canonicalRoot = QFileInfo(rootDir.absolutePath()).canonicalFilePath();
            if (canonicalRoot.isEmpty()) {
                return false;
            }

            const QString candidate = rootDir.filePath(cleaned);
            const QFileInfo candidateInfo(candidate);
            if (!candidateInfo.exists()) {
                outCanonicalPath.clear();
                return true;
            }
            if (candidateInfo.isSymLink()) {
                return false;
            }

            const QString canonicalTarget = candidateInfo.canonicalFilePath();
            const QString rootPrefix = canonicalRoot.endsWith(QLatin1Char('/')) ? canonicalRoot : (canonicalRoot + QLatin1Char('/'));
            if (canonicalTarget.isEmpty() || !canonicalTarget.startsWith(rootPrefix)) {
                return false;
            }

            outCanonicalPath = canonicalTarget;
            return true;
        };

        if (removeWorkingDirectory && !subPath.isEmpty()) {
            QString workingDirPath;
            if (!resolveContainedDir(path(), subPath, workingDirPath)) {
                throw QGitError("removeSubmodule", -1, tr("Refusing to remove submodule working directory outside repository: %1").arg(subPath));
            }
            if (!workingDirPath.isEmpty()) {
                QDir(workingDirPath).removeRecursively();
            }
        }

        // 5. Remove cached git directory in .git/modules if requested
        if (removeGitDir) {
            const char *gitDirPathRaw = git_repository_path(repo);
            if (gitDirPathRaw) {
                QDir modulesDir(QDir(QString::fromUtf8(gitDirPathRaw)).filePath(QStringLiteral("modules")));
                if (modulesDir.exists()) {
                    QString modulePath;
                    if (!resolveContainedDir(modulesDir, subName, modulePath)) {
                        throw QGitError("removeSubmodule", -1, tr("Refusing to remove submodule git dir outside .git/modules: %1").arg(subName));
                    }
                    if (!modulePath.isEmpty()) {
                        QDir(modulePath).removeRecursively();
                    }
                    if (subName != subPath && !subPath.isEmpty()) {
                        QString modulePath2;
                        if (!resolveContainedDir(modulesDir, subPath, modulePath2)) {
                            throw QGitError("removeSubmodule", -1, tr("Refusing to remove submodule git dir outside .git/modules: %1").arg(subPath));
                        }
                        if (!modulePath2.isEmpty()) {
                            QDir(modulePath2).removeRecursively();
                        }
                    }
                }
            }
        }
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit removeSubmoduleReply(error);
}

void QGit::setSubmodulePointer(const QString &name, const QString &targetRefOrCommit, const QString &branch)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitSubmodule sm;
        res = git_submodule_lookup(sm, repo, name.toUtf8().constData());
        if (res) throw QGitError("git_submodule_lookup", res);

        // Update tracked branch in .gitmodules / config if requested
        if (!branch.isEmpty()) {
            const QByteArray branchUtf8 = branch.trimmed().toUtf8();
            const char *branchName = branchUtf8.isEmpty() ? nullptr : branchUtf8.constData();
            res = git_submodule_set_branch(repo, git_submodule_name(sm), branchName);
            if (res) throw QGitError("git_submodule_set_branch", res);
            git_submodule_sync(sm);
        }

        // If targetRefOrCommit is specified, checkout that ref/commit inside the submodule repository and stage in superproject index
        if (!targetRefOrCommit.trimmed().isEmpty()) {
            GitRepository sub_repo;
            res = git_submodule_open(sub_repo, sm);
            if (res) throw QGitError("git_submodule_open", res);

            // Resolve targetRefOrCommit to an object/treeish in submodule repository
            GitObject targetObj;
            res = git_revparse_single(targetObj, sub_repo, targetRefOrCommit.trimmed().toUtf8().constData());
            if (res) throw QGitError("git_revparse_single", res);

            // Checkout tree in submodule
            git_checkout_options opts = makeCheckoutOptions(GIT_CHECKOUT_SAFE);
            res = git_checkout_tree(sub_repo, targetObj, &opts);
            if (res) throw QGitError("git_checkout_tree", res);

            // Update HEAD of submodule repo (either to branch ref or detached commit)
            // Check if targetRefOrCommit corresponds to a local branch
            QString candidateRef = targetRefOrCommit.trimmed();
            if (!candidateRef.startsWith(QStringLiteral("refs/"))) {
                // Check if refs/heads/<candidateRef> exists
                GitReference directRef;
                QString localBranchRef = QStringLiteral("refs/heads/") + candidateRef;
                if (git_reference_lookup(directRef, sub_repo, localBranchRef.toUtf8().constData()) == 0) {
                    candidateRef = localBranchRef;
                }
            }

            if (candidateRef.startsWith(QStringLiteral("refs/heads/"))) {
                res = git_repository_set_head(sub_repo, candidateRef.toUtf8().constData());
            } else {
                git_oid targetOid = *git_object_id(targetObj);
                res = git_repository_set_head_detached(sub_repo, &targetOid);
            }
            if (res) throw QGitError("git_repository_set_head", res);

            // Add the new submodule gitlink commit to the superproject index
            res = git_submodule_add_to_index(sm, 1);
            if (res) throw QGitError("git_submodule_add_to_index", res);

            // Write the superproject index to disk
            GitIndex superIndex;
            res = git_repository_index(superIndex, repo);
            if (res == 0) {
                git_index_write(superIndex);
            }
        }
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit setSubmodulePointerReply(error);
}

void QGit::addRemote(const QString &name, const QString &url)
{
    if (!isValidRemoteName(name))
    {
        git_error_set_str(GIT_ERROR_INVALID, "Invalid remote name");
        throw QGitError("addRemote");
    }
    if (!isValidUrl(url))
    {
        git_error_set_str(GIT_ERROR_INVALID, "Invalid remote URL");
        throw QGitError("addRemote");
    }

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res) throw QGitError("git_repository_open", res);

    GitRemote remote;
    res = git_remote_create(remote, repo, name.toUtf8().constData(), url.toUtf8().constData());
    if (res) throw QGitError("git_remote_create", res);
}

void QGit::deleteRemote(const QString &name)
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res) throw QGitError("git_repository_open", res);

    res = git_remote_delete(repo, name.toUtf8().constData());
    if (res) throw QGitError("git_remote_delete", res);
}

void QGit::renameRemote(const QString &oldName, const QString &newName)
{
    if (!isValidRemoteName(newName))
    {
        git_error_set_str(GIT_ERROR_INVALID, "Invalid remote name");
        throw QGitError("renameRemote");
    }

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res) throw QGitError("git_repository_open", res);

    GitStrArray problems;
    res = git_remote_rename(problems, repo, oldName.toUtf8().constData(), newName.toUtf8().constData());
    if (res) throw QGitError("git_remote_rename", res);
}

void QGit::setRemoteUrl(const QString &name, const QString &url, bool isPushUrl)
{
    if (!isValidUrl(url))
    {
        git_error_set_str(GIT_ERROR_INVALID, "Invalid remote URL");
        throw QGitError("setRemoteUrl");
    }

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res) throw QGitError("git_repository_open", res);

    if (isPushUrl) {
        res = git_remote_set_pushurl(repo, name.toUtf8().constData(), url.toUtf8().constData());
        if (res) throw QGitError("git_remote_set_pushurl", res);
    } else {
        res = git_remote_set_url(repo, name.toUtf8().constData(), url.toUtf8().constData());
        if (res) throw QGitError("git_remote_set_url", res);
    }
}

static QList<QGitWorktree> worktreesHelper(git_repository *repo, const QString &defaultPath)
{
    QList<QGitWorktree> list;
    if (!repo)
        return list;

    // Always include the main worktree first
    {
        const char *workdir = git_repository_workdir(repo);
        QString mainPath = workdir ? QString::fromUtf8(workdir) : defaultPath;
        // Remove trailing slash
        while (mainPath.endsWith('/') || mainPath.endsWith('\\'))
            mainPath.chop(1);

        // Resolve the branch via HEAD
        GitReference head;
        QString branch;
        if (git_repository_head(head, repo) == 0) {
            const char *shorthand = git_reference_shorthand(head);
            if (shorthand)
                branch = QString::fromUtf8(shorthand);
        }
        list.append(QGitWorktree(QStringLiteral("(main)"), mainPath, branch, QGitWorktree::Flag::Main));
    }

    GitStrArray names;
    if (git_worktree_list(names, repo) != 0)
        return list;

    for (size_t i = 0; i < names.value.count; ++i) {
        const char *wtName = names.value.strings[i];
        GitWorktree wt;
        if (git_worktree_lookup(wt, repo, wtName) != 0)
            continue;

        const char *wtPath = git_worktree_path(wt);
        QString path = wtPath ? QString::fromUtf8(wtPath) : QString();
        while (path.endsWith('/') || path.endsWith('\\'))
            path.chop(1);

        bool locked   = (git_worktree_is_locked(nullptr, wt) > 0);
        bool prunable = false;
        {
            git_worktree_prune_options pruneOpts = GIT_WORKTREE_PRUNE_OPTIONS_INIT;
            prunable = (git_worktree_is_prunable(wt, &pruneOpts) > 0);
        }

        // Resolve branch from the worktree's HEAD
        QString branch;
        {
            bool resolved = false;
            QFile gitFile(path + QStringLiteral("/.git"));
            if (gitFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                QByteArray line = gitFile.readLine().trimmed();
                if (line.startsWith("gitdir: ")) {
                    QString gitdir = QString::fromUtf8(line.mid(8).trimmed());
                    if (QFileInfo(gitdir).isRelative()) {
                        gitdir = QDir(path).absoluteFilePath(gitdir);
                    }
                    QFile headFile(gitdir + QStringLiteral("/HEAD"));
                    if (headFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
                        QByteArray headLine = headFile.readLine().trimmed();
                        if (headLine.startsWith("ref: refs/heads/")) {
                            branch = QString::fromUtf8(headLine.mid(16).trimmed());
                            resolved = true;
                        } else if (headLine.startsWith("ref: ")) {
                            branch = QString::fromUtf8(headLine.mid(5).trimmed());
                            resolved = true;
                        } else if (headLine.size() == 40 || headLine.size() == 64) {
                            branch = QStringLiteral("HEAD");
                            resolved = true;
                        }
                    }
                }
            }
            if (!resolved) {
                GitRepository wtRepo;
                if (git_repository_open(wtRepo, path.toUtf8().constData()) == 0) {
                    GitReference head;
                    if (git_repository_head(head, wtRepo) == 0) {
                        const char *shorthand = git_reference_shorthand(head);
                        if (shorthand)
                            branch = QString::fromUtf8(shorthand);
                    }
                }
            }
        }

        QGitWorktree::Flags flags;
        if (locked) flags |= QGitWorktree::Flag::Locked;
        if (prunable) flags |= QGitWorktree::Flag::Prunable;
        list.append(QGitWorktree(QString::fromUtf8(wtName), path, branch, flags));
    }

    return list;
}

QList<QGitWorktree> QGit::worktrees() const
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res != 0)
        return {};
    return worktreesHelper(repo, path().absolutePath());
}

void QGit::addWorktree(const QString &name, const QString &path, const QString &branch, bool newBranch)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, this->path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        git_worktree_add_options opts = GIT_WORKTREE_ADD_OPTIONS_INIT;
        opts.lock = 0;

        GitReference targetBranch;
        if (newBranch) {
            GitReference headRef;
            res = git_repository_head(headRef, repo);
            if (res) throw QGitError("git_repository_head", res);

            GitCommit headCommit;
            res = git_reference_peel(reinterpret_cast<git_object**>(&headCommit.value), headRef, GIT_OBJ_COMMIT);
            if (res) throw QGitError("git_reference_peel", res);

            res = git_branch_create(targetBranch, repo, branch.toUtf8().constData(), headCommit, 0);
            if (res) throw QGitError("git_branch_create", res);
            opts.ref = targetBranch;
        } else if (!branch.isEmpty()) {
            res = git_branch_lookup(targetBranch, repo, branch.toUtf8().constData(), GIT_BRANCH_LOCAL);
            if (res) throw QGitError("git_branch_lookup", res);
            opts.ref = targetBranch;
        }

        GitWorktree wt;
        res = git_worktree_add(wt, repo, name.toUtf8().constData(), path.toUtf8().constData(), &opts);
        if (res) throw QGitError("git_worktree_add", res);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit addWorktreeReply(error);
}

void QGit::removeWorktree(const QString &name)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitWorktree wt;
        res = git_worktree_lookup(wt, repo, name.toUtf8().constData());
        if (res) throw QGitError("git_worktree_lookup", res);

        git_worktree_prune_options opts = GIT_WORKTREE_PRUNE_OPTIONS_INIT;
        opts.flags = GIT_WORKTREE_PRUNE_VALID | GIT_WORKTREE_PRUNE_LOCKED;
        res = git_worktree_prune(wt, &opts);
        if (res) throw QGitError("git_worktree_prune", res);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit removeWorktreeReply(error);
}

void QGit::lockWorktree(const QString &name, bool lock)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitWorktree wt;
        res = git_worktree_lookup(wt, repo, name.toUtf8().constData());
        if (res) throw QGitError("git_worktree_lookup", res);

        if (lock) {
            res = git_worktree_lock(wt, "Locked by user");
            if (res) throw QGitError("git_worktree_lock", res);
        } else {
            res = git_worktree_unlock(wt);
            if (res) throw QGitError("git_worktree_unlock", res);
        }
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit lockWorktreeReply(error);
}

static void fetchRepoSubmodulesRecursive(git_repository *repo, QGit::FetchOptions options, QGit *gitContext)
{
    struct SubmoduleFetchContext {
        QGit::FetchOptions options;
        QGit *context;
    } ctx = { options, gitContext };

    auto cb = [](git_submodule *sm, const char *name, void *payload) -> int {
        Q_UNUSED(name);
        SubmoduleFetchContext *c = static_cast<SubmoduleFetchContext*>(payload);
        GitRepository subRepo;
        if (git_submodule_open(subRepo, sm) == 0) {
            GitStrArray remotes;
            if (git_remote_list(remotes, subRepo) == 0) {
                git_fetch_options fetch_opts = makeFetchOptions(c->context);
                fetch_opts.prune = c->options.testFlag(QGit::FetchOption::PurgeDeletedBranches) ? GIT_FETCH_PRUNE : GIT_FETCH_NO_PRUNE;
                fetch_opts.download_tags = c->options.testFlag(QGit::FetchOption::FetchAllTags) ? GIT_REMOTE_DOWNLOAD_TAGS_ALL : GIT_REMOTE_DOWNLOAD_TAGS_AUTO;
                for (size_t i = 0; i < remotes.value.count; ++i) {
                    GitRemote remote;
                    if (git_remote_lookup(remote, subRepo, remotes.value.strings[i]) == 0) {
                        if (c->context) {
                            c->context->resetCredentialAttemptState();
                        }
                        git_remote_fetch(remote, nullptr, &fetch_opts, "fetch submodule");
                    }
                }
            }
            // Recurse into nested submodules
            fetchRepoSubmodulesRecursive(subRepo, c->options, c->context);
        }
        return 0;
    };

    git_submodule_foreach(repo, cb, &ctx);
}

enum class SubmoduleUpdateOption : uint32_t {
    None      = 0,
    Init      = 1 << 0,
    Recursive = 1 << 1
};
Q_DECLARE_FLAGS(SubmoduleUpdateOptions, SubmoduleUpdateOption)
Q_DECLARE_OPERATORS_FOR_FLAGS(SubmoduleUpdateOptions)

static void updateRepoSubmodulesRecursive(git_repository *repo, SubmoduleUpdateOptions options, QGit *gitContext)
{
    struct SubmoduleUpdateContext {
        SubmoduleUpdateOptions options;
        QGit *context;
    } ctx = { options, gitContext };

    auto cb = [](git_submodule *sm, const char *name, void *payload) -> int {
        Q_UNUSED(name);
        SubmoduleUpdateContext *c = static_cast<SubmoduleUpdateContext*>(payload);

        if (c->context) {
            c->context->resetCredentialAttemptState();
        }
        git_submodule_update_options opts = GIT_SUBMODULE_UPDATE_OPTIONS_INIT;
        opts.checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;
        opts.fetch_opts.callbacks.credentials = gitCredentialCallback;
        opts.fetch_opts.callbacks.payload = c->context;
        opts.allow_fetch = 1;

        int res = git_submodule_update(sm, c->options.testFlag(SubmoduleUpdateOption::Init) ? 1 : 0, &opts);
        if (res == 0 && c->options.testFlag(SubmoduleUpdateOption::Recursive)) {
            GitRepository subRepo;
            if (git_submodule_open(subRepo, sm) == 0) {
                updateRepoSubmodulesRecursive(subRepo, c->options, c->context);
            }
        }
        return 0;
    };

    git_submodule_foreach(repo, cb, &ctx);
}

void QGit::updateSubmodule(const QString &name, bool recursive)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitSubmodule sm;
        res = git_submodule_lookup(sm, repo, name.toUtf8().constData());
        if (res) throw QGitError("git_submodule_lookup", res);

        resetCredentialAttemptState();
        git_submodule_update_options opts = GIT_SUBMODULE_UPDATE_OPTIONS_INIT;
        opts.checkout_opts.checkout_strategy = GIT_CHECKOUT_SAFE;
        opts.fetch_opts.callbacks.credentials = gitCredentialCallback;
        opts.fetch_opts.callbacks.payload = this;
        opts.allow_fetch = 1;

        res = git_submodule_update(sm, 1, &opts);
        if (res) throw QGitError("git_submodule_update", res);

        if (recursive) {
            GitRepository subRepo;
            if (git_submodule_open(subRepo, sm) == 0) {
                updateRepoSubmodulesRecursive(subRepo, SubmoduleUpdateOption::Init | SubmoduleUpdateOption::Recursive, this);
            }
        }

    } catch (const QGitError &ex) {
        error = ex;
    }
    emit updateSubmoduleReply(error);
}

void QGit::updateAllSubmodules(bool recursive)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        SubmoduleUpdateOptions options = SubmoduleUpdateOption::Init;
        if (recursive) options |= SubmoduleUpdateOption::Recursive;
        updateRepoSubmodulesRecursive(repo, options, this);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit updateAllSubmodulesReply(error);
}

void QGit::checkoutBranchInternal(const QString &name)
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if(res) throw QGitError("git_repository_open", res);

    GitObject treeish;
    git_checkout_options opts = makeCheckoutOptions(GIT_CHECKOUT_SAFE);

    QString refName = "refs/heads/" + name;
    res = git_revparse_single(treeish, repo, refName.toUtf8().constData());
    if(res) throw QGitError("git_revparse_single", res);

    res = git_checkout_tree(repo, treeish, &opts);
    if(res) throw QGitError("git_checkout_tree", res);

    res = git_repository_set_head(repo, refName.toUtf8().constData());
    if(res) throw QGitError("git_repository_set_head", res);
}

void QGit::checkoutBranch(const QString &name)
{
    QGitError error;
    try {
        checkoutBranchInternal(name);
    } catch(const QGitError &ex) {
        error = ex;
    }
    emit checkoutBranchReply(error);
}

void QGit::renameBranch(const QString &oldName, const QString &newName)
{
    QGitError error;
    try {
        if (oldName == newName) {
            return;
        }

        if (!isValidRefName(QStringLiteral("refs/heads/"), newName))
        {
            git_error_set_str(GIT_ERROR_INVALID, "Invalid branch name");
            throw QGitError("renameBranch");
        }

        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if(res) throw QGitError("git_repository_open", res);

        // 1. Check if name is already present
        GitReference existing_branch;
        res = git_branch_lookup(existing_branch, repo, newName.toUtf8().constData(), GIT_BRANCH_LOCAL);
        if (res == 0) {
            throw QGitError(tr("Branch '%1' already exists.").arg(newName));
        }

        // 2. Lookup old branch
        GitReference branch;
        res = git_branch_lookup(branch, repo, oldName.toUtf8().constData(), GIT_BRANCH_LOCAL);
        if(res) throw QGitError("git_branch_lookup", res);

        // 3. Move/rename branch (preserves upstream tracking config and reflog)
        GitReference new_branch;
        res = git_branch_move(new_branch, branch, newName.toUtf8().constData(), 0);
        if (res) throw QGitError("git_branch_move", res);

    } catch(const QGitError &ex) {
        error = ex;
    }
    emit renameBranchReply(error);
}

void QGit::renameTag(const QString &oldName, const QString &newName)
{
    QGitError error;
    try {
        if (oldName == newName) {
            return;
        }

        if (!isValidRefName(QStringLiteral("refs/tags/"), newName))
        {
            git_error_set_str(GIT_ERROR_INVALID, "Invalid tag name");
            throw QGitError("renameTag");
        }

        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if(res) throw QGitError("git_repository_open", res);

        // 1. Check if tag name is already present
        GitReference existing_tag;
        QString newTagFullName = "refs/tags/" + newName;
        res = git_reference_lookup(existing_tag, repo, newTagFullName.toUtf8().constData());
        if (res == 0) {
            throw QGitError(tr("Tag '%1' already exists.").arg(newName));
        }

        // 2. Lookup old tag reference
        GitReference tag_ref;
        QString oldTagFullName = "refs/tags/" + oldName;
        res = git_reference_lookup(tag_ref, repo, oldTagFullName.toUtf8().constData());
        if (res) throw QGitError("git_reference_lookup", res);

        GitReference resolved_ref;
        res = git_reference_resolve(resolved_ref, tag_ref);
        git_reference *effective_ref = (res == 0) ? resolved_ref.value : tag_ref.value;

        const git_oid *tag_oid = git_reference_target(effective_ref);
        GitTag tag;
        int tag_lookup_res = tag_oid ? git_tag_lookup(tag, repo, tag_oid) : GIT_ENOTFOUND;

        if (tag_lookup_res == 0 && tag.value) {
            // Annotated tag: preserve target object, tagger signature, and message
            GitObject target;
            res = git_tag_target(target, tag);
            if (res) throw QGitError("git_tag_target", res);

            const git_signature *tagger = git_tag_tagger(tag);
            const char *message = git_tag_message(tag);
            const char *msg = message ? message : "";

            GitSignature default_sig;
            if (!tagger) {
                if (git_signature_default(default_sig, repo) == 0) {
                    tagger = default_sig;
                }
            }

            git_oid new_tag_oid;
            res = git_tag_create(&new_tag_oid, repo, newName.toUtf8().constData(), target, tagger, msg, 0);
            if (res) throw QGitError("git_tag_create", res);
        } else {
            // Lightweight tag
            GitObject target_obj;
            res = git_reference_peel(target_obj, tag_ref, GIT_OBJ_ANY);
            if (res) throw QGitError("git_reference_peel", res);

            git_oid new_tag_oid;
            res = git_tag_create_lightweight(&new_tag_oid, repo, newName.toUtf8().constData(), target_obj, 0);
            if (res) throw QGitError("git_tag_create_lightweight", res);
        }

        // 3. Delete old tag
        res = git_tag_delete(repo, oldName.toUtf8().constData());
        if (res) throw QGitError("git_tag_delete", res);

    } catch(const QGitError &ex) {
        error = ex;
    }
    emit renameTagReply(error);
}

void QGit::deleteTag(const QString &name)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if(res) throw QGitError("git_repository_open", res);

        res = git_tag_delete(repo, name.toUtf8().constData());
        if(res) throw QGitError("git_tag_delete", res);

    } catch(const QGitError &ex) {
        error = ex;
    }
    emit deleteTagReply(error);
}

void QGit::createTagInternal(const QString &name, const QString &targetObjectId, const QString &message, bool force)
{
    if (!isValidRefName(QStringLiteral("refs/tags/"), name))
    {
        git_error_set_str(GIT_ERROR_INVALID, "Invalid tag name");
        throw QGitError("createTag");
    }

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if (res) throw QGitError("git_repository_open", res);

    // Resolve the target OID from the commit hash string
    git_oid target_oid;
    res = resolveToCommitOid(target_oid, repo, targetObjectId);
    if (res) throw QGitError("resolveToCommitOid", res);

    // Look up the target git object (commit)
    GitObject target_obj;
    res = git_object_lookup(target_obj, repo, &target_oid, GIT_OBJECT_ANY);
    if (res) throw QGitError("git_object_lookup", res);

    git_oid tag_oid;
    if (message.isNull()) {
        // Create a lightweight tag
        res = git_tag_create_lightweight(&tag_oid, repo, name.toUtf8().constData(), target_obj, force ? 1 : 0);
        if (res) throw QGitError("git_tag_create_lightweight", res);
    } else {
        // Create an annotated tag (requires a tagger signature)
        GitSignature tagger;
        res = git_signature_default(tagger, repo);
        if (res) throw QGitError("git_signature_default", res);

        res = git_tag_create(&tag_oid, repo, name.toUtf8().constData(), target_obj, tagger, message.toUtf8().constData(), force ? 1 : 0);
        if (res) throw QGitError("git_tag_create", res);
    }
}

void QGit::createTag(const QString &name, const QString &targetObjectId, const QString &message, bool force)
{
    QGitError error;
    try {
        createTagInternal(name, targetObjectId, message, force);
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit createTagReply(error);
}

void QGit::clean(CleanOptions options)
{
    const bool includeIgnored = options.testFlag(CleanOption::IncludeIgnored);
    const bool removeDirectories = options.testFlag(CleanOption::RemoveDirectories);

    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        git_status_options opts = GIT_STATUS_OPTIONS_INIT;
        opts.show = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
        opts.flags = GIT_STATUS_OPT_INCLUDE_UNTRACKED | GIT_STATUS_OPT_RECURSE_UNTRACKED_DIRS;

        if (includeIgnored) {
            opts.flags |= GIT_STATUS_OPT_INCLUDE_IGNORED | GIT_STATUS_OPT_RECURSE_IGNORED_DIRS;
        }

        GitStatusList list;
        res = git_status_list_new(list, repo, &opts);
        if (res) throw QGitError("git_status_list_new", res);

        size_t count = git_status_list_entrycount(list);
        for (size_t i = 0; i < count; ++i) {
            const git_status_entry *entry = git_status_byindex(list, i);
            if (!entry) continue;

            const git_diff_delta *delta = entry->index_to_workdir;
            if (!delta) continue;

            QString relPath = QString::fromUtf8(delta->new_file.path);
            QString absPath = path().absoluteFilePath(relPath);

            git_status_t status = entry->status;
            bool isUntracked = (status & GIT_STATUS_WT_NEW);
            bool isIgnored = (status & GIT_STATUS_IGNORED);

            if (isUntracked || isIgnored) {
                QFile::remove(absPath);
            }
        }

        if (removeDirectories) {
            const QString repoRoot = QFileInfo(path().absolutePath()).canonicalFilePath();
            const QString rootPrefix = repoRoot.endsWith(QLatin1Char('/')) ? repoRoot : (repoRoot + QLatin1Char('/'));
            std::function<void(const QString&)> pruneEmptyDirs = [&](const QString &dirPath) {
                QDir dir(dirPath);
                const QFileInfoList subDirs = dir.entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::Hidden | QDir::NoSymLinks);
                for (const QFileInfo &subInfo : subDirs) {
                    if (subInfo.fileName() == QLatin1String(".git") || subInfo.isSymLink()) continue;
                    const QString subPath = subInfo.absoluteFilePath();
                    // Do not descend into nested git repositories
                    if (QFileInfo::exists(subPath + QLatin1String("/.git"))) continue;
                    if (!repoRoot.isEmpty() && !subInfo.canonicalFilePath().startsWith(rootPrefix)) continue;
                    pruneEmptyDirs(subPath);
                }
                if (dirPath != path().absolutePath()) {
                    if (dir.entryList(QDir::AllEntries | QDir::NoDotAndDotDot | QDir::Hidden).isEmpty()) {
                        dir.rmdir(dirPath);
                    }
                }
            };
            pruneEmptyDirs(path().absolutePath());
        }

    } catch (const QGitError &ex) {
        error = ex;
    }
    emit cleanReply(error);
}

static QString slugifyPatchSubject(const QString &subject)
{
    QString s = subject.section('\n', 0, 0).trimmed();
    QString slug;
    for (const QChar &ch : s) {
        if (ch.isLetterOrNumber() || ch == '_' || ch == '-') {
            slug.append(ch);
        } else if (!slug.isEmpty() && !slug.endsWith('-')) {
            slug.append('-');
        }
    }
    while (slug.endsWith('-')) {
        slug.chop(1);
    }
    if (slug.size() > 50) {
        slug = slug.left(50);
        while (slug.endsWith('-')) {
            slug.chop(1);
        }
    }
    if (slug.isEmpty()) {
        slug = "patch";
    }
    return slug;
}

void QGit::exportPatches(const QStringList &commitIds, const QString &outputDir, const QString &customFilePath, const QString &subjectPrefix, ExportPatchOptions options)
{
    const bool numbered = options.testFlag(ExportPatchOption::Numbered);
    const bool detectRenames = options.testFlag(ExportPatchOption::DetectRenames);

    QGitError error;
    QStringList createdFiles;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        QDir dir(outputDir);
        if (!customFilePath.isEmpty() && commitIds.size() == 1) {
            dir = QFileInfo(customFilePath).dir();
        }
        if (!dir.exists()) {
            if (!dir.mkpath(".")) {
                throw QGitError(tr("Failed to create destination directory: %1").arg(dir.absolutePath()));
            }
        }

        qsizetype totalCommits = commitIds.size();
        for (qsizetype i = 0; i < totalCommits; ++i) {
            const QString &commitId = commitIds.at(i);
            git_oid oid;
            res = resolveToCommitOid(oid, repo, commitId);
            if (res) throw QGitError(QString("resolveToCommitOid (%1)").arg(commitId), res);

            GitCommit commit;
            res = git_commit_lookup(commit, repo, &oid);
            if (res) throw QGitError(QString("git_commit_lookup (%1)").arg(commitId), res);

            unsigned int parentCount = git_commit_parentcount(commit);
            if (parentCount > 1) {
                throw QGitError(tr("Commit %1 is a merge commit. Git format-patch cannot generate patches for merge commits.").arg(commitId.left(7)));
            }

            git_email_create_options opts = GIT_EMAIL_CREATE_OPTIONS_INIT;
            QByteArray prefixBytes = subjectPrefix.toUtf8();
            if (!subjectPrefix.isEmpty()) {
                opts.subject_prefix = prefixBytes.constData();
            }
            opts.start_number = i + 1;
            opts.reroll_number = 0;

            if (!numbered && totalCommits == 1) {
                opts.flags |= GIT_EMAIL_CREATE_OMIT_NUMBERS;
            } else if (totalCommits == 1 && numbered) {
                opts.flags |= GIT_EMAIL_CREATE_ALWAYS_NUMBER;
            }

            if (detectRenames) {
                opts.diff_find_opts.flags = GIT_DIFF_FIND_RENAMES | GIT_DIFF_FIND_COPIES;
            } else {
                opts.flags |= GIT_EMAIL_CREATE_NO_RENAMES;
            }

            GitBuf buf;
            res = git_email_create_from_commit(buf, commit, &opts);
            if (res) throw QGitError("git_email_create_from_commit", res);

            QString filePath;
            if (!customFilePath.isEmpty() && totalCommits == 1) {
                filePath = customFilePath;
            } else {
                const char *summary = git_commit_summary(commit);
                QString summaryStr = summary ? QString::fromUtf8(summary) : QString();
                QString slug = slugifyPatchSubject(summaryStr);
                QString fileName = QString("%1-%2.patch").arg(i + 1, 4, 10, QChar('0')).arg(slug);
                filePath = dir.filePath(fileName);
            }

            QFile outFile(filePath);
            if (!outFile.open(QIODevice::WriteOnly | QIODevice::Text | QIODevice::Truncate)) {
                throw QGitError(tr("Could not open file for writing: %1").arg(filePath));
            }

            if (buf.value.ptr && buf.value.size > 0) {
                outFile.write(buf.value.ptr, buf.value.size);
            }
            outFile.close();

            createdFiles.append(filePath);
        }
    } catch (const QGitError &ex) {
        error = ex;
    }
    emit exportPatchesReply(createdFiles, error);
}

#pragma pack(push, 1)
struct ZipLocalFileHeader {
    uint32_t signature = 0x04034b50;
    uint16_t version_needed = 20;
    uint16_t flags = 0x0800; // UTF-8 filename flag
    uint16_t compression_method = 8; // Deflate
    uint16_t last_mod_time = 0;
    uint16_t last_mod_date = 0;
    uint32_t crc32 = 0;
    uint32_t compressed_size = 0;
    uint32_t uncompressed_size = 0;
    uint16_t filename_length = 0;
    uint16_t extra_field_length = 0;
};

struct ZipCentralDirHeader {
    uint32_t signature = 0x02014b50;
    uint16_t version_made_by = 0x0314; // Unix, Zip 2.0
    uint16_t version_needed = 20;
    uint16_t flags = 0x0800; // UTF-8
    uint16_t compression_method = 8; // Deflate
    uint16_t last_mod_time = 0;
    uint16_t last_mod_date = 0;
    uint32_t crc32 = 0;
    uint32_t compressed_size = 0;
    uint32_t uncompressed_size = 0;
    uint16_t filename_length = 0;
    uint16_t extra_field_length = 0;
    uint16_t file_comment_length = 0;
    uint16_t disk_number_start = 0;
    uint16_t internal_file_attributes = 0;
    uint32_t external_file_attributes = 0;
    uint32_t relative_offset_local_header = 0;
};

struct ZipEndOfCentralDir {
    uint32_t signature = 0x06054b50;
    uint16_t disk_number = 0;
    uint16_t disk_start = 0;
    uint16_t num_entries_disk = 0;
    uint16_t num_entries_total = 0;
    uint32_t size_central_dir = 0;
    uint32_t offset_central_dir = 0;
    uint16_t comment_length = 0;
};

struct UstarTarHeader {
    char name[100];
    char mode[8];
    char uid[8];
    char gid[8];
    char size[12];
    char mtime[12];
    char chksum[8];
    char typeflag;
    char linkname[100];
    char magic[6];
    char version[2];
    char uname[32];
    char gname[32];
    char devmajor[8];
    char devminor[8];
    char prefix[155];
    char pad[12];
};
#pragma pack(pop)

static void convertTimeToDos(time_t t, uint16_t &dosDate, uint16_t &dosTime)
{
    struct tm tm_val;
#if defined(_WIN32)
    gmtime_s(&tm_val, &t);
#else
    gmtime_r(&t, &tm_val);
#endif
    int year = tm_val.tm_year + 1900;
    if (year < 1980) {
        dosDate = (1 << 5) | 1;
        dosTime = 0;
        return;
    }
    dosDate = static_cast<uint16_t>(((year - 1980) << 9) | ((tm_val.tm_mon + 1) << 5) | tm_val.tm_mday);
    const int hour = tm_val.tm_hour;
    const int min = tm_val.tm_min;
    const int sec = tm_val.tm_sec;
    dosTime = static_cast<uint16_t>((hour << 11) | (min << 5) | (sec >> 1));
}

static bool deflateBufferHelper(const uint8_t *inData, size_t inSize, std::vector<uint8_t> &outData, bool rawDeflate)
{
    z_stream strm;
    memset(&strm, 0, sizeof(strm));
    int windowBits = rawDeflate ? -15 : (15 + 16);
    if (deflateInit2(&strm, Z_DEFAULT_COMPRESSION, Z_DEFLATED, windowBits, 8, Z_DEFAULT_STRATEGY) != Z_OK) {
        return false;
    }

    outData.resize(deflateBound(&strm, static_cast<uLong>(inSize)) + 64);
    strm.next_in = const_cast<uint8_t*>(inData);
    strm.avail_in = static_cast<uInt>(inSize);
    strm.next_out = outData.data();
    strm.avail_out = static_cast<uInt>(outData.size());

    int ret = deflate(&strm, Z_FINISH);
    if (ret != Z_STREAM_END) {
        deflateEnd(&strm);
        return false;
    }
    outData.resize(strm.total_out);
    deflateEnd(&strm);
    return true;
}

static void fillTarHeaderHelper(UstarTarHeader &hdr, const std::string &path, size_t size, uint32_t mode, time_t mtime, char typeflag, const std::string &linkname = std::string())
{
    if (size > 077777777777ULL) {
        throw QGitError("exportArchive", -1, QObject::tr("TAR entry size exceeds ustar 8 GB limit: %1").arg(QString::fromStdString(path)));
    }
    if (linkname.size() > sizeof(hdr.linkname)) {
        throw QGitError("exportArchive", -1, QObject::tr("TAR symlink target exceeds 100 bytes: %1").arg(QString::fromStdString(linkname)));
    }

    memset(&hdr, 0, sizeof(hdr));
    if (path.size() > sizeof(hdr.name)) {
        bool splitFound = false;
        size_t minSplit = path.size() - sizeof(hdr.name);
        size_t maxSplit = std::min(sizeof(hdr.prefix), path.size() - 1);
        for (size_t pos = maxSplit; pos >= minSplit; --pos) {
            if (path[pos] == '/') {
                std::string prefix = path.substr(0, pos);
                std::string name = path.substr(pos + 1);
                if (!prefix.empty() && !name.empty() && prefix.size() <= sizeof(hdr.prefix) && name.size() <= sizeof(hdr.name)) {
                    memcpy(hdr.prefix, prefix.c_str(), prefix.size());
                    memcpy(hdr.name, name.c_str(), name.size());
                    splitFound = true;
                    break;
                }
            }
            if (pos == 0) break;
        }
        if (!splitFound) {
            throw QGitError("exportArchive", -1, QObject::tr("TAR path exceeds ustar limits (max 155-byte prefix + 100-byte name): %1").arg(QString::fromStdString(path)));
        }
    } else {
        memcpy(hdr.name, path.c_str(), path.size());
    }

    snprintf(hdr.mode, sizeof(hdr.mode), "%07o", mode & 07777);
    snprintf(hdr.uid, sizeof(hdr.uid), "%07o", 0);
    snprintf(hdr.gid, sizeof(hdr.gid), "%07o", 0);
    snprintf(hdr.size, sizeof(hdr.size), "%011zo", size);
    snprintf(hdr.mtime, sizeof(hdr.mtime), "%011lo", (unsigned long)mtime);
    hdr.typeflag = typeflag;
    if (!linkname.empty()) {
        memcpy(hdr.linkname, linkname.c_str(), linkname.size());
    }
    memcpy(hdr.magic, "ustar ", 6);
    memcpy(hdr.version, " ", 2);

    memset(hdr.chksum, ' ', 8);
    unsigned int chksum = 0;
    const uint8_t *raw = reinterpret_cast<const uint8_t*>(&hdr);
    for (size_t i = 0; i < sizeof(UstarTarHeader); ++i) {
        chksum += raw[i];
    }
    snprintf(hdr.chksum, sizeof(hdr.chksum), "%06o", chksum);
    hdr.chksum[6] = '\0';
    hdr.chksum[7] = ' ';
}

void QGit::exportArchive(const QString &refOrCommit, const QString &outputFilePath, const QString &prefix, const QString &format)
{
    QGitError error;
    QString createdFile;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        QString refSpec = refOrCommit.trimmed().isEmpty() ? QStringLiteral("HEAD") : refOrCommit.trimmed();

        GitObject obj;
        res = git_revparse_single(obj, repo, refSpec.toUtf8().constData());
        if (res) throw QGitError(QString("git_revparse_single (%1)").arg(refSpec), res);

        GitTree tree;
        time_t commitTime = std::time(nullptr);

        git_object_t objType = git_object_type(obj);
        if (objType == GIT_OBJECT_COMMIT) {
            GitCommit commit;
            res = git_commit_lookup(commit, repo, git_object_id(obj));
            if (res) throw QGitError("git_commit_lookup", res);
            commitTime = git_commit_time(commit);
            res = git_commit_tree(tree, commit);
            if (res) throw QGitError("git_commit_tree", res);
        } else if (objType == GIT_OBJECT_TAG) {
            GitObject targetObj;
            res = git_tag_target(targetObj, reinterpret_cast<const git_tag*>(static_cast<git_object*>(obj)));
            if (res) throw QGitError("git_tag_target", res);
            if (git_object_type(targetObj) == GIT_OBJECT_COMMIT) {
                GitCommit commit;
                res = git_commit_lookup(commit, repo, git_object_id(targetObj));
                if (res) throw QGitError("git_commit_lookup", res);
                commitTime = git_commit_time(commit);
                res = git_commit_tree(tree, commit);
                if (res) throw QGitError("git_commit_tree", res);
            } else if (git_object_type(targetObj) == GIT_OBJECT_TREE) {
                res = git_tree_lookup(tree, repo, git_object_id(targetObj));
                if (res) throw QGitError("git_tree_lookup", res);
            } else {
                throw QGitError(tr("Unsupported tag target type for archive export"));
            }
        } else if (objType == GIT_OBJECT_TREE) {
            res = git_tree_lookup(tree, repo, git_object_id(obj));
            if (res) throw QGitError("git_tree_lookup", res);
        } else {
            throw QGitError(tr("Object is not a commit, tag, or tree"));
        }

        struct ArchiveEntry {
            std::string relativePath;
            std::vector<uint8_t> data;
            uint32_t filemode;
        };
        std::vector<ArchiveEntry> entries;

        struct WalkCtx {
            git_repository *repo;
            std::vector<ArchiveEntry> *entries;
        } walkCtx = { repo, &entries };

        auto walkCb = [](const char *root, const git_tree_entry *entry, void *payload) -> int {
            WalkCtx *c = static_cast<WalkCtx*>(payload);
            git_object_t otype = git_tree_entry_type(entry);
            if (otype == GIT_OBJECT_BLOB) {
                std::string fullPath = std::string(root) + git_tree_entry_name(entry);
                git_blob *blob = nullptr;
                if (git_blob_lookup(&blob, c->repo, git_tree_entry_id(entry)) == 0) {
                    const void *raw = git_blob_rawcontent(blob);
                    size_t size = git_blob_rawsize(blob);
                    ArchiveEntry ae;
                    ae.relativePath = fullPath;
                    ae.filemode = git_tree_entry_filemode(entry);
                    if (size > 0 && raw) {
                        ae.data.assign(static_cast<const uint8_t*>(raw), static_cast<const uint8_t*>(raw) + size);
                    }
                    c->entries->push_back(std::move(ae));
                    git_blob_free(blob);
                }
            }
            return 0;
        };

        res = git_tree_walk(tree, GIT_TREEWALK_PRE, walkCb, &walkCtx);
        if (res) throw QGitError("git_tree_walk", res);

        QFileInfo outFi(outputFilePath);
        QDir outDir = outFi.dir();
        if (!outDir.exists() && !outDir.mkpath(".")) {
            throw QGitError(tr("Failed to create directory: %1").arg(outDir.absolutePath()));
        }

        QString normPrefix = prefix;
        if (!normPrefix.isEmpty()) {
            normPrefix.replace('\\', '/');
            while (normPrefix.startsWith('/')) normPrefix.remove(0, 1);
            if (!normPrefix.endsWith('/')) normPrefix.append('/');
        }

        QString actualFormat = format.toLower();
        if (actualFormat.isEmpty()) {
            if (outputFilePath.endsWith(QStringLiteral(".tar.gz"), Qt::CaseInsensitive) || outputFilePath.endsWith(QStringLiteral(".tgz"), Qt::CaseInsensitive)) {
                actualFormat = QStringLiteral("tar.gz");
            } else if (outputFilePath.endsWith(QStringLiteral(".tar"), Qt::CaseInsensitive)) {
                actualFormat = QStringLiteral("tar");
            } else {
                actualFormat = QStringLiteral("zip");
            }
        }

        auto writeAllChecked = [](QFile &file, const char *data, qint64 len) {
            qint64 written = 0;
            while (written < len) {
                const qint64 n = file.write(data + written, len - written);
                if (n <= 0) {
                    throw QGitError("exportArchive", -1, QObject::tr("Failed to write archive file: %1").arg(file.errorString()));
                }
                written += n;
            }
        };

        if (actualFormat == QStringLiteral("zip")) {
            if (entries.size() > 0xFFFFu) {
                throw QGitError("exportArchive", -1, tr("Too many entries for ZIP32 archive (%1 > 65535)").arg(entries.size()));
            }

            QFile zipFile(outputFilePath);
            if (!zipFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                throw QGitError(tr("Could not open output file for writing: %1").arg(outputFilePath));
            }

            try {
                std::vector<ZipCentralDirHeader> cdHeaders;
                std::vector<std::string> cdFilenames;
                cdHeaders.reserve(entries.size());
                cdFilenames.reserve(entries.size());

                uint16_t dosDate, dosTime;
                convertTimeToDos(commitTime, dosDate, dosTime);

                constexpr qint64 kZip32Max = 0xFFFFFFFFLL;

                for (const auto &ae : entries) {
                    std::string entryPath = (normPrefix + QString::fromUtf8(ae.relativePath.c_str())).toUtf8().toStdString();
                    if (entryPath.size() > 0xFFFFu) {
                        throw QGitError("exportArchive", -1, tr("ZIP entry path exceeds 65535 bytes: %1").arg(QString::fromStdString(entryPath)));
                    }
                    if (ae.data.size() > static_cast<size_t>(kZip32Max)) {
                        throw QGitError("exportArchive", -1, tr("ZIP entry exceeds 4 GB ZIP32 limit: %1").arg(QString::fromStdString(entryPath)));
                    }

                    uint32_t crc = static_cast<uint32_t>(crc32(0L, Z_NULL, 0));
                    if (!ae.data.empty()) {
                        crc = static_cast<uint32_t>(crc32(crc, ae.data.data(), static_cast<uInt>(ae.data.size())));
                    }

                    std::vector<uint8_t> deflated;
                    bool deflatedOk = deflateBufferHelper(ae.data.data(), ae.data.size(), deflated, true);

                    uint16_t method = 8;
                    size_t rawCompSize = deflated.size();
                    const uint8_t *writePtr = deflated.data();
                    if (!deflatedOk || deflated.size() >= ae.data.size()) {
                        method = 0;
                        rawCompSize = ae.data.size();
                        writePtr = ae.data.data();
                    }
                    if (rawCompSize > static_cast<size_t>(kZip32Max)) {
                        throw QGitError("exportArchive", -1, tr("Compressed ZIP entry exceeds 4 GB ZIP32 limit: %1").arg(QString::fromStdString(entryPath)));
                    }
                    const uint32_t compSize = static_cast<uint32_t>(rawCompSize);

                    const qint64 pos = zipFile.pos();
                    if (pos < 0 || pos > kZip32Max) {
                        throw QGitError("exportArchive", -1, tr("Archive exceeds 4 GB ZIP32 limit"));
                    }
                    const uint32_t localHeaderOffset = static_cast<uint32_t>(pos);

                    ZipLocalFileHeader lfh;
                    lfh.compression_method = method;
                    lfh.last_mod_date = dosDate;
                    lfh.last_mod_time = dosTime;
                    lfh.crc32 = crc;
                    lfh.compressed_size = compSize;
                    lfh.uncompressed_size = static_cast<uint32_t>(ae.data.size());
                    lfh.filename_length = static_cast<uint16_t>(entryPath.size());
                    lfh.extra_field_length = 0;

                    writeAllChecked(zipFile, reinterpret_cast<const char*>(&lfh), sizeof(lfh));
                    writeAllChecked(zipFile, entryPath.data(), static_cast<qint64>(entryPath.size()));
                    if (compSize > 0 && writePtr) {
                        writeAllChecked(zipFile, reinterpret_cast<const char*>(writePtr), compSize);
                    }

                    ZipCentralDirHeader cdh;
                    cdh.compression_method = method;
                    cdh.last_mod_date = dosDate;
                    cdh.last_mod_time = dosTime;
                    cdh.crc32 = crc;
                    cdh.compressed_size = compSize;
                    cdh.uncompressed_size = static_cast<uint32_t>(ae.data.size());
                    cdh.filename_length = static_cast<uint16_t>(entryPath.size());
                    cdh.external_file_attributes = (static_cast<uint32_t>(ae.filemode & 0177777)) << 16;
                    cdh.relative_offset_local_header = localHeaderOffset;

                    cdHeaders.push_back(cdh);
                    cdFilenames.push_back(entryPath);
                }

                const qint64 cdOffset64 = zipFile.pos();
                if (cdOffset64 < 0 || cdOffset64 > kZip32Max) {
                    throw QGitError("exportArchive", -1, tr("Archive central directory offset exceeds 4 GB ZIP32 limit"));
                }
                const uint32_t cdOffset = static_cast<uint32_t>(cdOffset64);

                for (size_t i = 0; i < cdHeaders.size(); ++i) {
                    writeAllChecked(zipFile, reinterpret_cast<const char*>(&cdHeaders[i]), sizeof(ZipCentralDirHeader));
                    writeAllChecked(zipFile, cdFilenames[i].data(), static_cast<qint64>(cdFilenames[i].size()));
                }

                const qint64 cdEnd64 = zipFile.pos();
                if (cdEnd64 < cdOffset64 || (cdEnd64 - cdOffset64) > kZip32Max) {
                    throw QGitError("exportArchive", -1, tr("Archive central directory size exceeds 4 GB ZIP32 limit"));
                }
                const uint32_t cdSize = static_cast<uint32_t>(cdEnd64 - cdOffset64);

                ZipEndOfCentralDir eocd;
                eocd.num_entries_disk = static_cast<uint16_t>(cdHeaders.size());
                eocd.num_entries_total = static_cast<uint16_t>(cdHeaders.size());
                eocd.size_central_dir = cdSize;
                eocd.offset_central_dir = cdOffset;

                writeAllChecked(zipFile, reinterpret_cast<const char*>(&eocd), sizeof(eocd));
                if (!zipFile.flush()) {
                    throw QGitError("exportArchive", -1, tr("Failed to flush archive file: %1").arg(zipFile.errorString()));
                }
                zipFile.close();
                createdFile = outputFilePath;
            } catch (...) {
                zipFile.close();
                QFile::remove(outputFilePath);
                throw;
            }
        } else {
            // TAR based formats (.tar, .tar.gz)
            std::vector<uint8_t> uncompressedTar;
            for (const auto &ae : entries) {
                std::string entryPath = (normPrefix + QString::fromUtf8(ae.relativePath.c_str())).toUtf8().toStdString();
                UstarTarHeader hdr;
                bool isSymlink = (ae.filemode == GIT_FILEMODE_LINK);
                if (isSymlink) {
                    std::string target(reinterpret_cast<const char*>(ae.data.data()), ae.data.size());
                    fillTarHeaderHelper(hdr, entryPath, 0, ae.filemode, commitTime, '2', target);
                    const uint8_t *hPtr = reinterpret_cast<const uint8_t*>(&hdr);
                    uncompressedTar.insert(uncompressedTar.end(), hPtr, hPtr + sizeof(UstarTarHeader));
                } else {
                    fillTarHeaderHelper(hdr, entryPath, ae.data.size(), ae.filemode, commitTime, '0');
                    const uint8_t *hPtr = reinterpret_cast<const uint8_t*>(&hdr);
                    uncompressedTar.insert(uncompressedTar.end(), hPtr, hPtr + sizeof(UstarTarHeader));
                    if (!ae.data.empty()) {
                        uncompressedTar.insert(uncompressedTar.end(), ae.data.begin(), ae.data.end());
                        size_t remainder = ae.data.size() % 512;
                        if (remainder != 0) {
                            uncompressedTar.insert(uncompressedTar.end(), 512 - remainder, 0);
                        }
                    }
                }
            }
            // Add two 512-byte zero end blocks
            uncompressedTar.insert(uncompressedTar.end(), 1024, 0);

            const std::vector<uint8_t> *outBytes = &uncompressedTar;
            std::vector<uint8_t> gzData;
            if (actualFormat == QStringLiteral("tar.gz")) {
                if (!deflateBufferHelper(uncompressedTar.data(), uncompressedTar.size(), gzData, false)) {
                    throw QGitError(tr("Failed to compress tarball with gzip"));
                }
                outBytes = &gzData;
            }

            QFile tarOutFile(outputFilePath);
            if (!tarOutFile.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                throw QGitError(tr("Could not open file for writing: %1").arg(outputFilePath));
            }
            try {
                writeAllChecked(tarOutFile, reinterpret_cast<const char*>(outBytes->data()), static_cast<qint64>(outBytes->size()));
                if (!tarOutFile.flush()) {
                    throw QGitError("exportArchive", -1, tr("Failed to flush archive file: %1").arg(tarOutFile.errorString()));
                }
                tarOutFile.close();
                createdFile = outputFilePath;
            } catch (...) {
                tarOutFile.close();
                QFile::remove(outputFilePath);
                throw;
            }
        }

    } catch (const QGitError &ex) {
        error = ex;
    }
    emit exportArchiveReply(createdFile, error);
}

void QGit::applyPatches(const QStringList &patchPaths)
{
    QGitError error;
    QStringList successfullyApplied;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        for (const QString &patchPath : patchPaths)
        {
            QFile file(patchPath);
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
            {
                throw QGitError(tr("Could not open patch file: %1").arg(patchPath));
            }

            QByteArray content = file.readAll();
            file.close();

            GitDiff diff;
            res = git_diff_from_buffer(diff, content.constData(), content.size());
            if (res) {
                QFileInfo fi(patchPath);
                throw QGitError("git_diff_from_buffer", res, tr("Failed to parse patch '%1': %2").arg(fi.fileName(), git_error_last() ? QString::fromUtf8(git_error_last()->message) : tr("Invalid patch format")));
            }

            git_apply_options opts = GIT_APPLY_OPTIONS_INIT;
            res = git_apply(repo, diff, GIT_APPLY_LOCATION_WORKDIR, &opts);
            if (res) {
                QFileInfo fi(patchPath);
                throw QGitError("git_apply", res, tr("Failed to apply patch '%1': %2").arg(fi.fileName(), git_error_last() ? QString::fromUtf8(git_error_last()->message) : tr("Application error / conflict")));
            }
            successfullyApplied.append(patchPath);
        }

    } catch (const QGitError &ex) {
        error = ex;
    }
    emit applyPatchesReply(successfullyApplied, error);
    emit applyPatchReply(error);
}

void QGit::applyPatch(const QString &patchPath)
{
    applyPatches(QStringList() << patchPath);
}

void QGit::setUpstream(const QString &branchName, const QString &upstreamBranchName)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if(res) throw QGitError("git_repository_open", res);

        GitReference branch;
        res = git_branch_lookup(branch, repo, branchName.toUtf8().constData(), GIT_BRANCH_LOCAL);
        if(res) throw QGitError("git_branch_lookup", res);

        res = git_branch_set_upstream(branch, upstreamBranchName.toUtf8().constData());
        if(res) throw QGitError("git_branch_set_upstream", res);

    } catch(const QGitError &ex) {
        error = ex;
    }
    emit setUpstreamReply(error);
}

void QGit::deleteBranchesInternal(const QList<QGitBranch> &branches, bool force)
{
    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if(res)
    {
        throw QGitError("git_repository_open", res);
    }

    for(const auto &branch: branches)
    {
        if (branch.type() == GIT_BRANCH_LOCAL)
        {
            GitReference branch_ref;
            res = git_branch_lookup(branch_ref, repo, branch.name().toUtf8().constData(), GIT_BRANCH_LOCAL);
            if (res)
            {
                throw QGitError("git_branch_lookup", res);
            }

            if (!force)
            {
                bool merged = false;
                git_oid branch_oid;
                res = git_reference_name_to_id(&branch_oid, repo, git_reference_name(branch_ref));
                if (res != 0)
                {
                    const git_oid *target = git_reference_target(branch_ref);
                    if (target) branch_oid = *target;
                }

                git_oid head_oid;
                if (git_reference_name_to_id(&head_oid, repo, "HEAD") == 0)
                {
                    if (git_oid_equal(&head_oid, &branch_oid) ||
                        git_graph_descendant_of(repo, &head_oid, &branch_oid) == 1)
                    {
                        merged = true;
                    }
                }

                if (!merged)
                {
                    GitReference upstream_ref;
                    if (git_branch_upstream(upstream_ref, branch_ref) == 0 && upstream_ref.value)
                    {
                        git_oid upstream_oid;
                        if (git_reference_name_to_id(&upstream_oid, repo, git_reference_name(upstream_ref)) == 0)
                        {
                            if (git_oid_equal(&upstream_oid, &branch_oid) ||
                                git_graph_descendant_of(repo, &upstream_oid, &branch_oid) == 1)
                            {
                                merged = true;
                            }
                        }
                    }
                }

                if (!merged)
                {
                    throw QGitError(tr("The branch '%1' is not fully merged.\nIf you are sure you want to delete it, enable 'Force Delete'.").arg(branch.name()));
                }
            }

            res = git_branch_delete(branch_ref);
            if (res)
            {
                throw QGitError("git_branch_delete", res);
            }
        }
        else
        {
            QString name = branch.name();
            if (name.startsWith(QStringLiteral("refs/remotes/")))
            {
                name = name.mid(13);
            }
            else if (name.startsWith(QStringLiteral("refs/heads/")))
            {
                name = name.mid(11);
            }

            QStringList parts = name.split('/');
            if (parts.size() >= 2)
            {
                QString remoteName = parts[0];
                QString branchName = parts.mid(1).join('/');
                
                GitRemote remote;
                res = git_remote_lookup(remote, repo, remoteName.toUtf8().constData());
                if (res)
                {
                    throw QGitError("git_remote_lookup", res);
                }
                
                QByteArray refspec = ":refs/heads/" + branchName.toUtf8();
                SafeGitStrArray refspecs = SafeGitStrArray::fromSingle(refspec);
                
                git_push_options push_opts = makePushOptions(this);
                clearLastPushError();
                
                res = git_remote_push(remote, &refspecs.value, &push_opts);
                if (res)
                {
                    QString pushErr = lastPushError();
                    if (!pushErr.isEmpty()) {
                        throw QGitError("git_remote_push", res, pushErr);
                    }
                    throw QGitError("git_remote_push", res);
                }
            }
        }
    }
}

void QGit::deleteBranches(const QList<QGitBranch> &branches, bool force)
{
    QGitError error;
    try {
        deleteBranchesInternal(branches, force);
    } catch(const QGitError & ex) {
        error = ex;
    }

    emit deleteBranchesReply(error);
}

void QGit::init()
{
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_init(repo, path().absolutePath().toUtf8().constData(), 0);
        if(res)
        {
            throw QGitError("git_repository_init", res);
        }

    } catch(const QGitError & ex) {
        error = ex;
    }

    emit initReply(error);
}

void QGit::signature()
{
    QGitError error;
    QString email;
    QString name;    

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitSignature me;
        res = git_signature_default(me, repo);
        if (res)
        {
            throw QGitError("git_signature_default", res);
        }

        name = QString::fromUtf8(me.value->name);
        email = QString::fromUtf8(me.value->email);

    } catch(const QGitError & ex) {
        error = ex;
    }

    emit signatureReply(name, email, error);
}

void QGit::status()
{
    QMap<git_status_t, int> items;
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitStatusList list;
        res = git_status_list_new(list, repo, nullptr);
        if (res)
        {
            throw QGitError("git_status_list_new", res);
        }

        size_t index = 0;
        while(const git_status_entry *item = git_status_byindex(list, index))
        {
            items[item->status]++;
            index++;
        }

    } catch(const QGitError & ex) {
        error = ex;
    }

    emit statusReply(items, error);
}

void QGit::listBranchesAndTags()
{
    QList<QGitBranch> branches;
    QList<QGitTag> tags;
    QList<QGitSubmodule> submods;
    QList<QGitWorktree> worktreeList;
    QGitError error;
    bool hasRemotes = false;
    bool hasCommitsToPush = false;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitStrArray remotes_list;
        if (git_remote_list(remotes_list, repo) == 0)
        {
            hasRemotes = remotes_list.value.count > 0;
        }

        GitBranchIterator it;
        res = git_branch_iterator_new(it, repo, GIT_BRANCH_ALL);
        if (res)
        {
            throw QGitError("git_branch_iterator_new", res);
        }

        while(1)
        {
            git_branch_t type = GIT_BRANCH_ALL;

            GitReference ref;
            res = git_branch_next(ref, &type, it);
            if (res == GIT_ITEROVER || res != 0)
            {
                break;
            }

            if (git_reference_type(ref) == GIT_REFERENCE_DIRECT)
            {
                const char *ref_name = git_reference_name(ref);

                QString oidStr;
                git_time_t commit_time = 0;
                peelToCommitDetails(ref, oidStr, commit_time);

                int ahead = 0;
                int behind = 0;

                if (type == GIT_BRANCH_LOCAL)
                {
                    if (localBranchNeedsPush(repo, ref, remotes_list.value, &ahead, &behind))
                    {
                        hasCommitsToPush = true;
                    }
                }

                QGitBranch branch = QGitBranch(ref_name, oidStr, commit_time, type, ahead, behind);
                branches.append(branch);
            }
        }

        GitStrArray tag_names;
        res = git_tag_list(tag_names, repo);
        if (res)
        {
            throw QGitError("git_tag_list", res);
        }

        for(size_t c = 0; c < tag_names.value.count; c++)
        {
            const char *tag_name = tag_names.value.strings[c];
            git_time_t tag_time = 0;
            GitReference tag_ref;

            QByteArray tagFullName = QByteArray("refs/tags/") + tag_name;

            res = git_reference_lookup(tag_ref, repo, tagFullName.constData());
            if (res)
            {
                throw QGitError("git_reference_lookup", res);
            }

            QString oidStr;
            peelToCommitDetails(tag_ref, oidStr, tag_time);

            QGitTag tag(QString::fromUtf8(tag_name), oidStr, tag_time);
            tags.append(tag);
        }

        git_repository_state_t repoState = (git_repository_state_t)git_repository_state(repo);
        QString headCommitId;
        QString headCommitMessage;
        GitReference headRef;
        if (git_repository_head(headRef, repo) == 0) {
            const git_oid *oid = git_reference_target(headRef);
            if (!oid) {
                GitReference resolved;
                if (git_reference_resolve(resolved, headRef) == 0) {
                    oid = git_reference_target(resolved);
                }
            }
            if (oid) {
                char oidStr[GIT_OID_HEXSZ + 1];
                git_oid_tostr(oidStr, sizeof(oidStr), oid);
                headCommitId = QString::fromLatin1(oidStr);

                GitCommit headCommit;
                if (git_commit_lookup(headCommit, repo, oid) == 0) {
                    const char *msg = git_commit_message(headCommit);
                    if (msg) headCommitMessage = QString::fromUtf8(msg);
                }
            }
        }
        emit repositoryStateReply(static_cast<int>(repoState), headCommitId, headCommitMessage);

        try {
            submods = submodulesHelper(repo);
        } catch (const std::exception &ex) {
            qWarning("QGit::listBranchesAndTags: Failed to retrieve submodules: %s", ex.what());
        } catch (...) {
            qWarning("QGit::listBranchesAndTags: Failed to retrieve submodules (unknown error).");
        }

        try {
            worktreeList = worktreesHelper(repo, path().absolutePath());
        } catch (const std::exception &ex) {
            qWarning("QGit::listBranchesAndTags: Failed to retrieve worktrees: %s", ex.what());
        } catch (...) {
            qWarning("QGit::listBranchesAndTags: Failed to retrieve worktrees (unknown error).");
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    RepoStatusFlags statusFlags = RepoStatusFlag::None;
    if (hasRemotes) statusFlags |= RepoStatusFlag::HasRemotes;
    if (hasCommitsToPush) statusFlags |= RepoStatusFlag::HasCommitsToPush;
    emit listBranchesAndTagsReply(branches, tags, submods, worktreeList, statusFlags, error);
}

void QGit::stashSave(const QString &name, StashOptions options)
{
    const bool keepIndex = options.testFlag(StashOption::KeepIndex);
    const bool includeUntracked = options.testFlag(StashOption::IncludeUntracked);
    const bool includeIgnored = options.testFlag(StashOption::IncludeIgnored);

    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitSignature me;
        res = git_signature_default(me, repo);
        if (res)
        {
            throw QGitError("git_signature_default", res);
        }

        uint32_t flags = GIT_STASH_DEFAULT;
        if (keepIndex) flags |= GIT_STASH_KEEP_INDEX;
        if (includeUntracked) flags |= GIT_STASH_INCLUDE_UNTRACKED;
        if (includeIgnored) flags |= GIT_STASH_INCLUDE_IGNORED;

        const QByteArray messageUtf8 = name.trimmed().toUtf8();
        const char *messagePtr = messageUtf8.isEmpty() ? nullptr : messageUtf8.constData();

        git_oid stashid;
        res = git_stash_save(&stashid, repo, me, messagePtr, flags);
        if (res)
        {
            throw QGitError("git_stash_save", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit stashSaveReply(error);
}

static size_t resolveStashIndex(git_repository *repo, const QString &name)
{
    bool hasExplicitIndex = false;
    size_t targetIndex = 0;
    if (name.startsWith(QLatin1String("stash@{")) && name.endsWith(QLatin1Char('}'))) {
        const QString numStr = name.mid(7, name.size() - 8);
        bool ok = false;
        const qulonglong parsed = numStr.toULongLong(&ok);
        if (ok) {
            hasExplicitIndex = true;
            targetIndex = static_cast<size_t>(parsed);
        }
    }

    struct StashSearchContext {
        bool byIndex = false;
        size_t targetIndex = 0;
        QString targetName;
        size_t foundIndex = 0;
        bool found = false;
    } ctx;
    ctx.byIndex = hasExplicitIndex;
    ctx.targetIndex = targetIndex;
    ctx.targetName = name;

    int res = git_stash_foreach(repo, [](size_t index, const char *message, const git_oid *stash_id, void *payload) -> int {
        Q_UNUSED(stash_id)
        auto *c = static_cast<StashSearchContext *>(payload);
        const bool match = c->byIndex ? (index == c->targetIndex) : (QString::fromUtf8(message) == c->targetName);
        if (match) {
            c->foundIndex = index;
            c->found = true;
            return 1; // Stop iterating.
        }
        return 0;
    }, &ctx);

    if (res < 0) {
        throw QGitError("git_stash_foreach", res);
    }
    if (!ctx.found) {
        throw QGitError("stash", -1, QObject::tr("Stash not found"));
    }
    return ctx.foundIndex;
}

void QGit::stashRemove(const QString &name)
{
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        const size_t idx = resolveStashIndex(repo, name);
        res = git_stash_drop(repo, idx);
        if (res)
        {
            throw QGitError("git_stash_drop", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit stashRemoveReply(error);
}

void QGit::listStashes()
{
    QStringList stashes;
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        res = git_stash_foreach(repo, [](size_t index, const char* message, const git_oid *stash_id, void *payload) -> int {

                Q_UNUSED(index)
                Q_UNUSED(stash_id)

                auto list = static_cast<QStringList *>(payload);

                list->append(QString::fromUtf8(message));

                return 0;
            }, &stashes);
        if (res)
        {
            throw QGitError("git_stash_foreach", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit listStashesReply(stashes, error);
}

void QGit::stashApply(const QString &name)
{
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        const size_t idx = resolveStashIndex(repo, name);
        git_stash_apply_options opts = GIT_STASH_APPLY_OPTIONS_INIT;
        res = git_stash_apply(repo, idx, &opts);
        if (res)
        {
            throw QGitError("git_stash_apply", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit stashApplyReply(error);
}

void QGit::stashPop(const QString &name)
{
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        const size_t idx = resolveStashIndex(repo, name);
        git_stash_apply_options opts = GIT_STASH_APPLY_OPTIONS_INIT;
        res = git_stash_pop(repo, idx, &opts);
        if (res)
        {
            throw QGitError("git_stash_pop", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit stashPopReply(error);
}

void QGit::listChangedFiles(int show, int sort, bool reversed)
{
    QList<std::pair<QString, git_status_t>> items;
    QGitError error;
    int uncommittedCount = 0;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        git_status_options opts = {0, GIT_STATUS_SHOW_INDEX_AND_WORKDIR, 0, {}, nullptr, 0};
        opts.version = GIT_STATUS_OPTIONS_VERSION;
        opts.show = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
        opts.flags = GIT_STATUS_OPT_RENAMES_HEAD_TO_INDEX
                   | GIT_STATUS_OPT_RENAMES_INDEX_TO_WORKDIR
                   | GIT_STATUS_OPT_RECURSE_UNTRACKED_DIRS
                   | GIT_STATUS_OPT_INCLUDE_UNTRACKED;

        if ((show == QGIT_STATUS_NONE)||(show & QGIT_STATUS_IGNORED))
            opts.flags |= GIT_STATUS_OPT_INCLUDE_IGNORED;

        if ((show == QGIT_STATUS_NONE)||(show == QGIT_STATUS_ALL))
            opts.flags |= GIT_STATUS_OPT_INCLUDE_UNMODIFIED | GIT_STATUS_OPT_INCLUDE_UNREADABLE;

        GitStatusList list;
        res = git_status_list_new(list, repo, &opts);
        if (res)
        {
            throw QGitError("git_status_list_new", res);
        }

        size_t index = 0;
        while(const git_status_entry *item = git_status_byindex(list, index))
        {
            git_status_t status = item->status;

            if (status != GIT_STATUS_CURRENT && (status & ~GIT_STATUS_IGNORED) != 0)
            {
                ++uncommittedCount;
            }

            if ((item->index_to_workdir == nullptr)&&(item->head_to_index == nullptr))
            {
                throw QGitError("unknown scenario");
            }

            QString path1;
            if (
                    (item->index_to_workdir)
                    &&
                    (
                        ((show == QGIT_STATUS_NONE)&&(status == GIT_STATUS_CURRENT))
                        ||
                        ((show != QGIT_STATUS_NONE)&&(show & QGIT_STATUS_NEW)       &&(status != GIT_STATUS_CURRENT)&&(status & GIT_STATUS_WT_NEW))
                        ||
                        ((show != QGIT_STATUS_NONE)&&(show & QGIT_STATUS_MODIFIED)  &&(status != GIT_STATUS_CURRENT)&&(status & GIT_STATUS_WT_MODIFIED))
                        ||
                        ((show != QGIT_STATUS_NONE)&&(show & QGIT_STATUS_DELETED)   &&(status != GIT_STATUS_CURRENT)&&(status & GIT_STATUS_WT_DELETED))
                        ||
                        ((show != QGIT_STATUS_NONE)&&(show & QGIT_STATUS_RENAMED)   &&(status != GIT_STATUS_CURRENT)&&(status & GIT_STATUS_WT_RENAMED))
                        ||
                        ((show != QGIT_STATUS_NONE)&&(show & QGIT_STATUS_TYPECHANGE)&&(status != GIT_STATUS_CURRENT)&&(status & GIT_STATUS_WT_TYPECHANGE))
                        ||
                        ((show != QGIT_STATUS_NONE)&&(show & QGIT_STATUS_IGNORED)   &&(status != GIT_STATUS_CURRENT)&&(status & GIT_STATUS_IGNORED))
                        ||
                        ((show != QGIT_STATUS_NONE)&&(show & QGIT_STATUS_CONFLICTED)&&(status != GIT_STATUS_CURRENT)&&(status & GIT_STATUS_CONFLICTED))
                        ||
                        ((show == QGIT_STATUS_ALL))
                    )
                )
            {
                path1 = QString::fromUtf8(item->index_to_workdir->new_file.path);
                items.append({path1, status});
            }

            if ((item->head_to_index)&&(item->head_to_index->status != GIT_DELTA_UNMODIFIED)&&(status))
            {
                QString path2 = QString::fromUtf8(item->head_to_index->new_file.path);
                if (path1 != path2) {
                    items.append({path2, status});
                }
            }

            index++;
        }

        switch (sort)
        {
        case QGIT_SORT_FILEPATH:
            std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) {
                return a.first < b.first;
            });
            break;
        case QGIT_SORT_FILENAME:
            std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) {
                auto fileNameOf = [](const QString &path) {
                    qsizetype idx = path.lastIndexOf(u'/');
                    if (idx == -1) idx = path.lastIndexOf(u'\\');
                    return (idx >= 0) ? QStringView(path).mid(idx + 1) : QStringView(path);
                };
                return fileNameOf(a.first) < fileNameOf(b.first);
            });
            break;
        case QGIT_SORT_STATUS:
            std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) {
                return a.second < b.second;
            });
            break;
        case QGIT_SORT_CHECKED:
            std::sort(items.begin(), items.end(), [](const auto &a, const auto &b) {
                bool aStaged = a.second & (GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED | 
                                           GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED | 
                                           GIT_STATUS_INDEX_TYPECHANGE);
                bool bStaged = b.second & (GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED | 
                                           GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED | 
                                           GIT_STATUS_INDEX_TYPECHANGE);
                if (aStaged != bStaged) {
                    return aStaged > bStaged;
                }
                return a.first < b.first;
            });
            break;
        default:
            break;
        }

        if (reversed)
        {
            std::reverse(items.begin(), items.end());
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    if (!error.hasError())
    {
        emit uncommittedFilesCountReply(uncommittedCount);
    }
    emit listChangedFilesReply(items, error);
}

void QGit::commitDiff(const QString &commitId, bool ignoreWhitespace)
{
    QList<QGitCommitDiffParent> parents;
    QGitSignature commitAuthor, commitCommiter;
    QDateTime commitTime;
    QString commitMessage;
    QString commitDescription;
    QString commitNote;
    QGitCommit commitDiff;
    QGitError error;
    QString effectiveCommitId = commitId;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        if (effectiveCommitId.isEmpty())
        {
            effectiveCommitId = QStringLiteral("HEAD");
        }

        git_oid commit_oid;
        res = resolveToCommitOid(commit_oid, repo, effectiveCommitId);
        if (res)
        {
            throw QGitError("resolveToCommitOid", res);
        }

        GitCommit commit;
        res = git_commit_lookup(commit, repo, &commit_oid);
        if (res)
        {
            throw QGitError("git_commit_lookup", res);
        }

        char commit_id_buf[GIT_OID_HEXSZ + 1] = {0, };
        git_oid_tostr(commit_id_buf, sizeof(commit_id_buf), git_commit_id(commit));
        effectiveCommitId = QString::fromUtf8(commit_id_buf);

        GitTree commit_tree;
        res = git_commit_tree(commit_tree, commit);
        if (res)
        {
            throw QGitError("git_commit_tree", res);
        }

        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        const git_signature *authorSig = git_commit_author(commit);
        QString authorName = authorSig && authorSig->name ? QString::fromUtf8(authorSig->name) : QString();
        QString authorEmail = authorSig && authorSig->email ? QString::fromUtf8(authorSig->email) : QString();
        resolveMailmap(mailmap, authorName, authorEmail);
        commitAuthor = QGitSignature(authorName, authorEmail, authorSig ? QDateTime::fromMSecsSinceEpoch(authorSig->when.time * 1000) : QDateTime());

        const git_signature *committerSig = git_commit_committer(commit);
        QString committerName = committerSig && committerSig->name ? QString::fromUtf8(committerSig->name) : QString();
        QString committerEmail = committerSig && committerSig->email ? QString::fromUtf8(committerSig->email) : QString();
        resolveMailmap(mailmap, committerName, committerEmail);
        commitCommiter = QGitSignature(committerName, committerEmail, committerSig ? QDateTime::fromMSecsSinceEpoch(committerSig->when.time * 1000) : QDateTime());

        auto time = git_commit_time(commit);
        auto timeOffset = git_commit_time_offset(commit);
        commitTime = QDateTime::fromMSecsSinceEpoch(time * 1000);
        commitTime.setTimeZone(QTimeZone(timeOffset * 60));

        const char *commitMsgRaw = git_commit_message(commit);
        commitMessage = commitMsgRaw ? QString::fromUtf8(commitMsgRaw) : QString();

        {
            GitNote note;
            if (git_note_read(note, repo, nullptr, git_commit_id(commit)) == 0)
            {
                const char *noteMsg = git_note_message(note);
                if (noteMsg)
                    commitNote = QString::fromUtf8(noteMsg);
            }
        }

        // Attempt git describe (best-effort: skip if no tags exist in the repo)
        {
            bool hasTags = false;
            git_tag_foreach(repo, [](const char *, git_oid *, void *payload) -> int {
                *static_cast<bool *>(payload) = true;
                return 1;
            }, &hasTags);

            if (hasTags) {
                git_describe_options descOpts = GIT_DESCRIBE_OPTIONS_INIT;
                descOpts.max_candidates_tags = 10;
                descOpts.describe_strategy = GIT_DESCRIBE_TAGS;
                GitDescribeResult descResult;
                if (git_describe_commit(descResult, (git_object *)commit.value, &descOpts) == 0) {
                    git_describe_format_options fmtOpts = GIT_DESCRIBE_FORMAT_OPTIONS_INIT;
                    GitBuf gbuf;
                    if (git_describe_format(gbuf, descResult, &fmtOpts) == 0) {
                        commitDescription = QString::fromUtf8(gbuf.value.ptr);
                    }
                }
            }
        }

        unsigned int parentCount = git_commit_parentcount(commit);
        if (parentCount == 0)
        {
            QGitCommitDiffParent item;

            git_diff_options options;
            memset(&options, 0, sizeof(options));
            options.version = GIT_DIFF_OPTIONS_VERSION;
            options.flags = GIT_DIFF_INDENT_HEURISTIC | GIT_DIFF_PATIENCE;
            if (ignoreWhitespace) options.flags |= GIT_DIFF_IGNORE_WHITESPACE;

            GitDiff diff;
            res = git_diff_tree_to_tree(diff, repo, nullptr, commit_tree, &options);
            if (res)
            {
                throw QGitError("git_diff_tree_to_tree", res);
            }

            size_t _count = git_diff_num_deltas(diff);
            for(size_t c = 0; c < _count; c++)
            {
                const git_diff_delta *delta = nullptr;
                delta = git_diff_get_delta(diff, c);
                item.addFile(delta);
            }

            parents.append(item);
        }
        else
        {
            for(unsigned int c = 0; c < parentCount; c++)
            {
                GitCommit parent;
                res = git_commit_parent(parent, commit, c);
                if (res)
                {
                    throw QGitError("git_commit_parent", res);
                }

                char commit_id[GIT_OID_HEXSZ + 1] = {0, };
                const git_oid *oid = git_commit_id(parent);
                git_oid_tostr(commit_id, sizeof(commit_id), oid);
                QGitCommitDiffParent item(commit_id);

                GitTree parent_tree;
                res = git_commit_tree(parent_tree, parent);
                if (res)
                {
                    throw QGitError("git_commit_tree", res);
                }

                git_diff_options options;
                memset(&options, 0, sizeof(options));
                options.version = GIT_DIFF_OPTIONS_VERSION;
                if (ignoreWhitespace) options.flags |= GIT_DIFF_IGNORE_WHITESPACE;

                GitDiff diff;
                res = git_diff_tree_to_tree(diff, repo, parent_tree, commit_tree, &options);
                if (res)
                {
                    throw QGitError("git_diff_tree_to_tree", res);
                }

                size_t _count = git_diff_num_deltas(diff);
                for(size_t c2 = 0; c2 < _count; c2++)
                {
                    const git_diff_delta *delta = nullptr;
                    delta = git_diff_get_delta(diff, c2);
                    item.addFile(delta);
                }

                parents.append(item);
            }
        }
    } catch(const QGitError &ex) {
        error = ex;
    }

    commitDiff = QGitCommit(effectiveCommitId, parents, commitTime, commitAuthor, commitCommiter, commitMessage, commitDescription, commitNote);

    emit commitDiffReply(effectiveCommitId, commitDiff, error);
}

void QGit::commitDiffContent(const QString &first, const QString &second, const QStringList &files, uint32_t context_lines, bool ignoreWhitespace)
{
    QList<QGitDiffFile> items;
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        SafeGitStrArray pathspec;
        if (!files.isEmpty())
        {
            pathspec = SafeGitStrArray::fromQStringList(files);
        }

        GitDiff diff;
        if (second == "staged")
        {
            GitTree first_tree;
            GitObject first_obj;
            res = git_revparse_single(first_obj, repo, "HEAD^{tree}");
            if (res == 0)
            {
                res = git_tree_lookup(first_tree, repo, git_object_id(first_obj));
                if (res)
                {
                    throw QGitError("git_tree_lookup(staged)", res);
                }
            }

            git_diff_options options;
            memset(&options, 0, sizeof(options));
            options.version = GIT_DIFF_OPTIONS_VERSION;
            options.flags = GIT_DIFF_INCLUDE_UNTRACKED | GIT_DIFF_SHOW_UNTRACKED_CONTENT
                          | GIT_DIFF_INDENT_HEURISTIC | GIT_DIFF_PATIENCE;
            if (ignoreWhitespace) options.flags |= GIT_DIFF_IGNORE_WHITESPACE;
            options.context_lines = context_lines;
            options.pathspec = pathspec;

            res = git_diff_tree_to_index(diff, repo, first_tree, nullptr, &options);
            if (res)
            {
                throw QGitError("git_diff_tree_to_index(staged)", res);
            }
        }
        else if (second == "unstaged")
        {
            git_diff_options options;

            memset(&options, 0, sizeof(options));
            options.version = GIT_DIFF_OPTIONS_VERSION;
            options.flags = GIT_DIFF_INCLUDE_UNTRACKED | GIT_DIFF_RECURSE_UNTRACKED_DIRS
                          | GIT_DIFF_SHOW_UNTRACKED_CONTENT
                          | GIT_DIFF_INDENT_HEURISTIC | GIT_DIFF_PATIENCE;
            if (ignoreWhitespace) options.flags |= GIT_DIFF_IGNORE_WHITESPACE;
            options.context_lines = context_lines;
            options.pathspec = pathspec;

            res = git_diff_index_to_workdir(diff, repo, nullptr, &options);
            if (res)
            {
                throw QGitError("git_diff_index_to_workdir", res);
            }
        }
        else
        {
            git_diff_options options;
            memset(&options, 0, sizeof(options));
            options.version = GIT_DIFF_OPTIONS_VERSION;
            options.flags = GIT_DIFF_INDENT_HEURISTIC | GIT_DIFF_PATIENCE;
            if (ignoreWhitespace) options.flags |= GIT_DIFF_IGNORE_WHITESPACE;
            options.context_lines = context_lines;
            options.pathspec = pathspec;

            git_oid second_oid;
            res = resolveToCommitOid(second_oid, repo, second);
            if (res)
            {
                throw QGitError("resolveToCommitOid(second)", res);
            }

            GitCommit second_commit;
            res = git_commit_lookup(second_commit, repo, &second_oid);
            if (res)
            {
                throw QGitError("git_commit_lookup(second)", res);
            }

            GitTree second_tree;
            res = git_commit_tree(second_tree, second_commit);
            if (res)
            {
                throw QGitError("git_commit_tree(second)", res);
            }

            if (first.isEmpty())
            {
                res = git_diff_tree_to_tree(diff, repo, nullptr, second_tree, &options);
            }
            else
            {
                git_oid first_oid;
                res = resolveToCommitOid(first_oid, repo, first);
                if (res)
                {
                    throw QGitError("resolveToCommitOid(first)", res);
                }

                GitCommit first_commit;
                res = git_commit_lookup(first_commit, repo, &first_oid);
                if (res)
                {
                    throw QGitError("git_commit_lookup(first)", res);
                }

                GitTree first_tree;
                res = git_commit_tree(first_tree, first_commit);
                if (res)
                {
                    throw QGitError("git_commit_tree(first)", res);
                }

                res = git_diff_tree_to_tree(diff, repo, first_tree, second_tree, &options);
            }
            if (res)
            {
                throw QGitError("git_diff_tree_to_tree", res);
            }
        }

        size_t _count = git_diff_num_deltas(diff);
        for(size_t c = 0; c < _count; c++)
        {
            const git_diff_delta *delta = git_diff_get_delta(diff, c);
            QGitDiffFile item(delta);

            if (files.isEmpty() || files.contains(item.new_file().path()) || files.contains(item.old_file().path()))
            {
                GitPatch patch;
                res = git_patch_from_diff(patch, diff, c);
                if (res)
                {
                    throw QGitError("git_patch_from_diff", res);
                }

                size_t hunks = git_patch_num_hunks(patch);
                for(size_t  hunk_cnt = 0; hunk_cnt < hunks; hunk_cnt++) {
                    const git_diff_hunk *hunk = nullptr;
                    res = git_patch_get_hunk(&hunk, nullptr, patch, hunk_cnt);
                    if (res)
                    {
                        throw QGitError("git_patch_get_hunk", res);
                    }

                    QGitDiffHunk hunkObj(hunk);
                    size_t lines = git_patch_num_lines_in_hunk(patch, hunk_cnt);
                    if (lines > 0)
                    {
                        for (size_t line_cnt = 0; line_cnt < lines; line_cnt++) {
                            const git_diff_line *line = nullptr;
                            res = git_patch_get_line_in_hunk(&line, patch, hunk_cnt, line_cnt);
                            if (res)
                            {
                                throw QGitError("git_patch_get_line_in_hunk", res);
                            }

                            hunkObj.addLine(line);
                        }
                    }

                    item.addHunk(hunkObj);
                }

                items.append(item);
            }
        }
    } catch(const QGitError &ex) {
        error = ex;
    }

    emit commitDiffContentReply(first, second, items, error);
}

void QGit::diffBinaryContent(const QString &first, const QString &second, const QString &oldPath, const QString &newPath, const QByteArray &oldOid, const QByteArray &newOid, int maxBytes)
{
    QByteArray oldData;
    QByteArray newData;
    bool oldTruncated = false;
    bool newTruncated = false;
    quint64 oldTotalSize = 0;
    quint64 newTotalSize = 0;
    QGitError error;
    const QString replyPath = !newPath.isEmpty() ? newPath : oldPath;

    const auto readBlobBytes = [&](git_repository *repo, const QByteArray &oidBytes, QByteArray &outData, bool &outTruncated, quint64 &outTotalSize) -> bool {
        if (oidBytes.size() != GIT_OID_RAWSZ)
            return false;

        git_oid oid;
        memcpy(oid.id, oidBytes.constData(), GIT_OID_RAWSZ);
        if (git_oid_is_zero(&oid))
            return false;

        GitBlob blob;
        const int res = git_blob_lookup(blob, repo, &oid);
        if (res != 0)
            throw QGitError("git_blob_lookup", res);

        const git_object_size_t totalSize = git_blob_rawsize(blob);
        outTotalSize = static_cast<quint64>(totalSize);
        const quint64 limit = maxBytes > 0 ? static_cast<quint64>(maxBytes) : outTotalSize;
        const quint64 readLen = std::min(outTotalSize, limit);
        outTruncated = outTotalSize > limit;

        if (readLen > 0) {
            const char *raw = static_cast<const char *>(git_blob_rawcontent(blob));
            outData = QByteArray(raw, static_cast<int>(readLen));
        }
        return true;
    };

    try
    {
        GitRepository repo;
        const int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        readBlobBytes(repo, oldOid, oldData, oldTruncated, oldTotalSize);

        if (!readBlobBytes(repo, newOid, newData, newTruncated, newTotalSize))
        {
            // Unstaged workdir files may have a zeroed new_file OID; read directly from disk
            if (second == QLatin1String("unstaged") && !newPath.isEmpty())
            {
                const QString fullPath = path().filePath(newPath);
                QFileInfo fi(fullPath);
                if (fi.exists() && fi.isFile())
                {
                    newTotalSize = static_cast<quint64>(fi.size());
                    const quint64 limit = maxBytes > 0 ? static_cast<quint64>(maxBytes) : newTotalSize;
                    newTruncated = newTotalSize > limit;
                    QFile f(fullPath);
                    if (f.open(QIODevice::ReadOnly))
                    {
                        newData = f.read(static_cast<qint64>(limit));
                    }
                }
            }
        }
    } catch (const QGitError &ex) {
        error = ex;
    }

    emit diffBinaryContentReply(first, second, replyPath, oldData, newData, oldTruncated, newTruncated, oldTotalSize, newTotalSize, error);
}

void QGit::stageFiles(const QStringList &items)
{
    QGitError error;

    try
    {
        if (items.size() == 0)
        {
            throw QGitError(tr("No files selected to stage"));
        }

        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitIndex index;
        res = git_repository_index(index, repo);
        if (res)
        {
            throw QGitError("git_repository_index", res);
        }

        for(const auto &item: items)
        {
            res = git_index_add_bypath(index, item.toUtf8().constData());
            if (res == GIT_ENOTFOUND) {
                res = git_index_remove_bypath(index, item.toUtf8().constData());
                if (res)
                {
                    throw QGitError("git_index_remove_bypath", res);
                }
            }
            if (res)
            {
                throw QGitError("git_index_add_bypath", res);
            }
        }

        res = git_index_write(index);
        if (res)
        {
            throw QGitError("git_index_write", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit stageFilesReply(error);
}

void QGit::unstageFiles(const QStringList &items)
{
    QGitError error;

    try
    {
        if (items.size() == 0)
        {
            throw QGitError(tr("No files selected to unstage"));
        }

        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        SafeGitStrArray paths = SafeGitStrArray::fromQStringList(items);

        GitReference head;
        GitObject head_commit;
        res = git_repository_head(head, repo);
        if (res == 0)
        {
            res = git_reference_peel(head_commit, head, GIT_OBJ_COMMIT);
            if (res)
            {
                throw QGitError("git_reference_peel", res);
            }
        }

        res = git_reset_default(repo, head_commit, &paths.value);
        if (res)
        {
            throw QGitError("git_reset_default", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit unstageFilesReply(error);
}

void QGit::stageFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines)
{
    QGitError error;

    try
    {
        if (lines.size() == 0)
        {
            throw QGitError(tr("No lines selected to stage"));
        }

        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitIndex index;
        res = git_repository_index(index, repo);
        if (res)
        {
            throw QGitError("git_repository_index", res);
        }

        const git_index_entry *entry = git_index_get_bypath(index, filename.toUtf8().constData(), GIT_INDEX_STAGE_NORMAL);
        if (entry == nullptr)
        {
            throw QGitError("git_index_get_bypath");
        }

        GitBlob blob;
        res = git_blob_lookup(blob, repo, &entry->id);
        if (res)
        {
            throw QGitError("git_blob_lookup", res);
        }

        const char *blob_content = static_cast<const char *>(git_blob_rawcontent(blob));
        git_off_t blob_size = git_blob_rawsize(blob);
        if (blob_size > std::numeric_limits<int>::max())
        {
            throw QGitError(tr("File size exceeds 2GB limit for QByteArray"));
        }
        QByteArray buffer = QByteArray(blob_content, static_cast<int>(blob_size));
        auto bufferLines = buffer.split(LINE_END);
        int added = 0;

        for(const auto &line: lines)
        {
            QByteArray content;

            switch (line.origin)
            {
            case ' ':
            case '=':
            case '>':
            case '<':
                continue;
            case '-':
                {
                    int pos = line.old_lineno + added - 1;
                    if (pos >= 0 && pos < bufferLines.size())
                    {
                        bool wasLast = (pos == bufferLines.size() - 1);
                        bufferLines.removeAt(pos);
                        if (wasLast && !bufferLines.isEmpty()) {
                            bufferLines.append("");
                        }
                        added--;
                    }
                }
                break;
            case '+':
                {
                    content = line.content;
                    bool endsWithNL = content.endsWith(LINE_END);
                    if (endsWithNL) content.chop(1);

                    int pos = line.old_lineno + added - 1;
                    if (pos >= 0 && pos <= bufferLines.size())
                    {
                        bufferLines.insert(pos, content);
                        if (endsWithNL)
                        {
                            if (pos == bufferLines.size() - 1)
                            {
                                bufferLines.append("");
                            }
                        }
                        else
                        {
                            if (pos == bufferLines.size() - 2 && bufferLines.last() == "")
                            {
                                bufferLines.removeLast();
                            }
                        }
                        added++;
                    }
                }
                break;
            default:
                throw QGitError(tr("Unknown operation"));
            }
        }

        buffer = bufferLines.join(LINE_END);

        res = git_index_add_from_buffer(index, entry, buffer.constData(), buffer.size());
        if (res)
        {
            throw QGitError("git_index_add_frombuffer", res);
        }

        res = git_index_write(index);
        if (res)
        {
            throw QGitError("git_index_write", res);
        }
    } catch(const QGitError &ex) {
        error = ex;
    }

    emit stageFilesReply(error);
}

void QGit::unstageFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines)
{
    QGitError error;

    try
    {
        if (lines.size() == 0)
        {
            throw QGitError(tr("No lines selected to unstage"));
        }

        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitIndex index;
        res = git_repository_index(index, repo);
        if (res)
        {
            throw QGitError("git_repository_index", res);
        }

        const git_index_entry *entry = git_index_get_bypath(index, filename.toUtf8().constData(), GIT_INDEX_STAGE_NORMAL);
        if (entry == nullptr)
        {
            throw QGitError("git_index_get_bypath");
        }

        GitBlob blob;
        res = git_blob_lookup(blob, repo, &entry->id);
        if (res)
        {
            throw QGitError("git_blob_lookup", res);
        }

        const char *blob_content = static_cast<const char *>(git_blob_rawcontent(blob));
        git_off_t blob_size = git_blob_rawsize(blob);
        if (blob_size > std::numeric_limits<int>::max())
        {
            throw QGitError(tr("File size exceeds 2GB limit for QByteArray"));
        }
        QByteArray buffer = QByteArray(blob_content, static_cast<int>(blob_size));
        auto bufferLines = buffer.split(LINE_END);
        int added = 0;

        for(const auto &line: lines)
        {
            QByteArray content;

            switch(line.origin)
            {
            case ' ':
            case '=':
            case '>':
            case '<':
                continue;
            case '+':
                {
                    int pos = line.new_lineno + added - 1;
                    if (pos >= 0 && pos < bufferLines.size())
                    {
                        bool wasLast = (pos == bufferLines.size() - 1);
                        bufferLines.removeAt(pos);
                        if (wasLast && !bufferLines.isEmpty()) {
                            bufferLines.append("");
                        }
                        added--;
                    }
                }
                break;
            case '-':
                {
                    content = line.content;
                    bool endsWithNL = content.endsWith(LINE_END);
                    if (endsWithNL) content.chop(1);

                    int pos = line.new_lineno + added - 1;
                    if (pos >= 0 && pos <= bufferLines.size())
                    {
                        bufferLines.insert(pos, content);
                        if (endsWithNL)
                        {
                            if (pos == bufferLines.size() - 1)
                            {
                                bufferLines.append("");
                            }
                        }
                        else
                        {
                            if (pos == bufferLines.size() - 2 && bufferLines.last() == "")
                            {
                                bufferLines.removeLast();
                            }
                        }
                        added++;
                    }
                }
                break;
            default:
                throw QGitError(tr("Unknown operation"));
            }
        }
        buffer = bufferLines.join(LINE_END);

        res = git_index_add_from_buffer(index, entry, buffer.constData(), buffer.size());
        if (res)
        {
            throw QGitError("git_index_add_frombuffer", res);
        }

        res = git_index_write(index);
        if (res)
        {
            throw QGitError("git_index_write", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit unstageFilesReply(error);
}

void QGit::discardFiles(const QStringList &items)
{
    QGitError error;

    try
    {
        if (items.size() == 0)
        {
            throw QGitError(tr("No files selected to discard"));
        }

        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitIndex index;
        res = git_repository_index(index, repo);
        if (res)
        {
            throw QGitError("git_repository_index", res);
        }

        QStringList filesToCheckout;
        bool indexChanged = false;

        for (const QString &item : items)
        {
            unsigned int status_flags = 0;
            int status_res = git_status_file(&status_flags, repo, item.toUtf8().constData());

            if (status_res == 0 && ((status_flags & GIT_STATUS_WT_NEW) || (status_flags & GIT_STATUS_INDEX_NEW)))
            {
                QString absolutePath = path().absoluteFilePath(item);
                QFile::remove(absolutePath);

                if (status_flags & GIT_STATUS_INDEX_NEW)
                {
                    res = git_index_remove_bypath(index, item.toUtf8().constData());
                    if (res == 0)
                    {
                        indexChanged = true;
                    }
                }
            }
            else
            {
                filesToCheckout.append(item);
            }
        }

        if (indexChanged)
        {
            res = git_index_write(index);
            if (res)
            {
                throw QGitError("git_index_write", res);
            }
        }

        if (!filesToCheckout.isEmpty())
        {
            SafeGitStrArray paths = SafeGitStrArray::fromQStringList(filesToCheckout);

            git_checkout_options opts = makeCheckoutOptions(GIT_CHECKOUT_FORCE);
            opts.paths = paths.value;

            res = git_checkout_index(repo, nullptr, &opts);
            if (res)
            {
                throw QGitError("git_checkout_index", res);
            }
        }
    } catch(const QGitError &ex) {
        error = ex;
    }

    emit discardFilesReply(error);
}

void QGit::discardFileLines(const QString &filename, const QVector<QGitDiffWidgetLine> &lines)
{
    QGitError error;

    try
    {
        if (lines.size() == 0)
        {
            throw QGitError(tr("No lines selected to discard"));
        }

        QString filePath = path().absoluteFilePath(filename);
        QFile file(filePath);
        if (!file.open(QIODevice::ReadOnly))
        {
            throw QGitError("QFile::open(ReadOnly)");
        }

        QByteArray buffer = file.readAll();
        file.close();

        auto bufferLines = buffer.split(LINE_END);
        int added = 0;

        for (const auto &line: lines)
        {
            QByteArray content;

            switch(line.origin)
            {
            case ' ':
            case '=':
            case '>':
            case '<':
                continue;
            case '+':
                {
                    int pos = line.new_lineno + added - 1;
                    if (pos >= 0 && pos < bufferLines.size())
                    {
                        bool wasLast = (pos == bufferLines.size() - 1);
                        bufferLines.removeAt(pos);
                        if (wasLast && !bufferLines.isEmpty()) {
                            bufferLines.append("");
                        }
                        added--;
                    }
                }
                break;
            case '-':
                {
                    content = line.content;
                    bool endsWithNL = content.endsWith(LINE_END);
                    if (endsWithNL) content.chop(1);

                    int pos = line.new_lineno + added - 1;
                    if (pos >= 0 && pos <= bufferLines.size())
                    {
                        bufferLines.insert(pos, content);
                        if (endsWithNL)
                        {
                            if (pos == bufferLines.size() - 1)
                            {
                                bufferLines.append("");
                            }
                        }
                        else
                        {
                            if (pos == bufferLines.size() - 2 && bufferLines.last() == "")
                            {
                                bufferLines.removeLast();
                            }
                        }
                        added++;
                    }
                }
                break;
            default:
                throw QGitError(tr("Unknown operation"));
            }
        }

        buffer = bufferLines.join(LINE_END);

        if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        {
            throw QGitError("QFile::open(WriteOnly)");
        }

        file.write(buffer);
        file.close();

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit discardFilesReply(error);
}

QString QGit::commitInternal(const QString &message, CommitOptions options)
{
    const bool withPush = options.testFlag(CommitOption::WithPush);
    const bool amend = options.testFlag(CommitOption::Amend);

    git_oid new_commit_id = { {0} };

    GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        /// Check if something is staged
        GitTree headTree;
        GitObject git_obj;
        res = git_revparse_single(git_obj, repo, "HEAD^{tree}");
        if (res == 0)
        {
            res = git_tree_lookup(headTree, repo, git_object_id(git_obj));
            if (res)
            {
                throw QGitError("git_tree_lookup(staged)", res);
            }
        }

        GitDiff diff;
        res = git_diff_tree_to_index(diff, repo, headTree, nullptr, nullptr);
        if (res)
        {
            throw QGitError("git_diff_tree_to_index(staged)", res);
        }

        size_t _count = git_diff_num_deltas(diff);
        if (_count == 0 && !amend)
        {
            throw QGitError(tr("Nothing staged."));
        }

        GitSignature me;
        res = git_signature_default(me, repo);
        if (res)
        {
            throw QGitError("git_signature_default", res);
        }

        GitIndex index;
        res = git_repository_index(index, repo);
        if (res)
        {
            throw QGitError("git_repository_index", res);
        }

        git_oid tree_id = { {0} };
        res = git_index_write_tree(&tree_id, index);
        if (res)
        {
            throw QGitError("git_index_write_tree", res);
        }

        GitTree tree;
        res = git_tree_lookup(tree, repo, &tree_id);
        if (res)
        {
            throw QGitError("git_tree_lookup", res);
        }

        int unborn = git_repository_head_unborn(repo);
        if (unborn)
        {
            res = git_commit_create_v(
              &new_commit_id,
              repo,
              "HEAD",                        /* name of ref to update */
              me,                            /* author */
              me,                            /* committer */
              nullptr,                       /* nullptr = UTF-8 message encoding */
              message.toUtf8().constData(),  /* message */
              tree,                          /* root tree */
              0);                            /* parent count */
            if (res)
            {
                throw QGitError("git_commit_create_v", res);
            }
        }
        else
        {
            git_oid parent_id = { {0} };
            res = git_reference_name_to_id(&parent_id, repo, "HEAD");
            if (res)
            {
                throw QGitError("git_reference_name_to_id", res);
            }

            GitCommit parent;
            res = git_commit_lookup(parent, repo, &parent_id);
            if (res)
            {
                throw QGitError("git_commit_lookup", res);
            }

            if (amend)
            {
                res = git_commit_amend(
                  &new_commit_id,
                  parent,
                  "HEAD",                        /* name of ref to update */
                  nullptr,                       /* nullptr = keep original author */
                  me,                            /* committer */
                  nullptr,                       /* nullptr = UTF-8 message encoding */
                  message.toUtf8().constData(),  /* message */
                  tree);                         /* new tree */
                if (res)
                {
                    throw QGitError("git_commit_amend", res);
                }
            }
            else
            {
                GitCommit parent2;
                int parent_count = 1;
                const git_commit *commit_parents[2] = { parent.value, nullptr };

                if (git_repository_state(repo) == GIT_REPOSITORY_STATE_MERGE) {
                    git_oid merge_head_id;
                    if (git_reference_name_to_id(&merge_head_id, repo, "MERGE_HEAD") == 0) {
                        if (git_commit_lookup(parent2, repo, &merge_head_id) == 0) {
                            commit_parents[1] = parent2.value;
                            parent_count = 2;
                        }
                    }
                }

                res = git_commit_create(
                  &new_commit_id,
                  repo,
                  "HEAD",                        /* name of ref to update */
                  me,                            /* author */
                  me,                            /* committer */
                  nullptr,                       /* nullptr = UTF-8 message encoding */
                  message.toUtf8().constData(),  /* message */
                  tree,                          /* root tree */
                  parent_count,                  /* parent count */
                  commit_parents);               /* parents */
                if (res)
                {
                    throw QGitError("git_commit_create", res);
                }

                if (parent_count > 1 || 
                    git_repository_state(repo) == GIT_REPOSITORY_STATE_CHERRYPICK ||
                    git_repository_state(repo) == GIT_REPOSITORY_STATE_REVERT) {
                    git_repository_state_cleanup(repo);
                }
            }
        }

        if (withPush)
        {
            GitReference head;
            res = git_repository_head(head, repo);
            if (res)
            {
                throw QGitError("git_repository_head", res);
            }

            const char *localRefName = git_reference_name(head);
            if (!localRefName)
            {
                throw QGitError("git_reference_name", GIT_ERROR);
            }

            GitBuf remoteName;
            res = git_branch_upstream_remote(remoteName, repo, localRefName);

            GitRemote remote;
            QByteArray refspec;
            bool setUpstreamNeeded = false;
            QString targetRemoteName;
            QString branchShortName;

            if (res == 0 && remoteName.value.ptr && strcmp(remoteName.value.ptr, ".") != 0)
            {
                GitBuf upstreamRefName;
                res = git_branch_upstream_merge(upstreamRefName, repo, localRefName);
                if (res)
                {
                    throw QGitError("git_branch_upstream_merge", res);
                }

                res = git_remote_lookup(remote, repo, remoteName.value.ptr);
                if (res)
                {
                    throw QGitError("git_remote_lookup", res);
                }

                refspec = QByteArray(localRefName) + ':' + QByteArray(upstreamRefName.value.ptr);
            }
            else
            {
                GitStrArray remoteList;
                int remListRes = git_remote_list(remoteList, repo);
                if (remListRes == 0 && remoteList.value.count > 0)
                {
                    const char *selectedRemote = remoteList.value.strings[0];
                    for (size_t i = 0; i < remoteList.value.count; ++i) {
                        if (strcmp(remoteList.value.strings[i], "origin") == 0) {
                            selectedRemote = remoteList.value.strings[i];
                            break;
                        }
                    }
                    targetRemoteName = QString::fromUtf8(selectedRemote);
                    res = git_remote_lookup(remote, repo, selectedRemote);

                    if (res)
                    {
                        throw QGitError("git_remote_lookup", res);
                    }

                    refspec = QByteArray(localRefName) + ':' + QByteArray(localRefName);
                    setUpstreamNeeded = true;

                    const char *branchNamePtr = nullptr;
                    if (git_branch_name(&branchNamePtr, head) == 0 && branchNamePtr) {
                        branchShortName = QString::fromUtf8(branchNamePtr);
                    }
                }
                else
                {
                    git_error_set_str(GIT_ERROR_INVALID, "No remote repository configured to push to");
                    throw QGitError("git_remote_push", GIT_ERROR_INVALID, tr("No remote repository configured to push to"));
                }
            }

            SafeGitStrArray refspecs = SafeGitStrArray::fromSingle(refspec);

            git_push_options push_opts = makePushOptions(this);
            clearLastPushError();

            res = git_remote_push(remote, &refspecs.value, &push_opts);
            if (res)
            {
                QString pushErr = lastPushError();
                if (!pushErr.isEmpty()) {
                    throw QGitError("git_remote_push", res, pushErr);
                }
                throw QGitError("git_remote_push", res);
            }

            if (setUpstreamNeeded && !branchShortName.isEmpty() && !targetRemoteName.isEmpty())
            {
                ensureBranchUpstream(repo, head, targetRemoteName, branchShortName);
            }
        }

    return QString::fromUtf8(git_oid_tostr_s(&new_commit_id));
}

void QGit::commit(const QString &message, CommitOptions options)
{
    QString commitId;
    QGitError error;

    try
    {
        commitId = commitInternal(message, options);
    }
    catch (const QGitError &ex)
    {
        error = ex;
    }

    emit commitReply(commitId, error);
}

void QGit::clone(const QUrl &url)
{
    QGitError error;

    try
    {
        if (url.isEmpty() || !url.isValid())
        {
            throw QGitError(tr("Invalid clone URL"));
        }
        if (path().absolutePath().isEmpty())
        {
            throw QGitError(tr("Invalid clone destination path"));
        }

        git_clone_options opts;
        int res = git_clone_init_options(&opts, GIT_CLONE_OPTIONS_VERSION);
        if (res)
        {
            throw QGitError("git_clone_init_options", res);
        }

        resetCredentialAttemptState();
        opts.fetch_opts.callbacks.payload = this;
        opts.fetch_opts.callbacks.credentials = gitCredentialCallback;

        opts.fetch_opts.callbacks.transfer_progress = [](const git_transfer_progress *stats, void *payload) -> int {

            auto _this = static_cast<QGit *>(payload);

            emit _this->cloneTransferReply(stats->total_objects, stats->indexed_objects, stats->received_objects, stats->local_objects, stats->total_deltas, stats->indexed_deltas, stats->received_bytes);

            return QThread::currentThread()->isInterruptionRequested();
        };

        opts.checkout_opts.progress_payload = this;

        opts.checkout_opts.progress_cb = [](
                const char *path,
                size_t completed_steps,
                size_t total_steps,
                void *payload)
        {
            auto _this = static_cast<QGit *>(payload);

            emit _this->cloneProgressReply(QString::fromUtf8(path), completed_steps, total_steps);

            _this = nullptr;
        };

        GitRepository repo;
        res = git_clone(repo, url.toString().toUtf8().constData(), path().absolutePath().toUtf8().constData(), &opts);
        if (res)
        {
            throw QGitError("git_clone", res);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit cloneReply(error);
}

void QGit::pull(const QString &remote, const QString &branch, PullOptions options)
{
    const bool rebase = options.testFlag(PullOption::Rebase);
    const bool recurseSubmodules = options.testFlag(PullOption::RecurseSubmodules);

    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitRemote libgit2_remote;
        bool is_anonymous = false;
        if (remote.contains(QStringLiteral("://")) || remote.contains(QStringLiteral("@")))
        {
            res = git_remote_create_anonymous(libgit2_remote, repo, remote.toUtf8().constData());
            if (res)
            {
                throw QGitError("git_remote_create_anonymous", res);
            }
            is_anonymous = true;
        }
        else
        {
            res = git_remote_lookup(libgit2_remote, repo, remote.toUtf8().constData());
            if (res)
            {
                throw QGitError("git_remote_lookup", res);
            }
        }

        git_fetch_options fetch_opts = makeFetchOptions(this);

        res = git_remote_fetch(libgit2_remote, nullptr, &fetch_opts, "pull");
        if (res)
        {
            throw QGitError("git_remote_fetch", res);
        }

        QString targetRef = is_anonymous ? QStringLiteral("FETCH_HEAD") : (remote + "/" + branch);

        if (rebase) {
            rebaseInternal(targetRef);
        } else {
            mergeInternal(targetRef);
        }

        if (recurseSubmodules) {
            updateRepoSubmodulesRecursive(repo, SubmoduleUpdateOption::Init | SubmoduleUpdateOption::Recursive, this);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit pullReply(error);
}

void QGit::rebaseInternal(const QString &upstream, const QString &branch, const QString &onto)
{
    GitRebase rebase;

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitAnnotatedCommit upstream_annotated;
        res = git_annotated_commit_from_revspec(upstream_annotated, repo, upstream.toUtf8().constData());
        if (res)
        {
            throw QGitError("git_annotated_commit_from_revspec", res);
        }

        GitAnnotatedCommit branch_annotated;
        const git_annotated_commit *branch_ptr = nullptr;
        if (!branch.isEmpty())
        {
            res = git_annotated_commit_from_revspec(branch_annotated, repo, branch.toUtf8().constData());
            if (res)
            {
                throw QGitError("git_annotated_commit_from_revspec", res);
            }
            branch_ptr = branch_annotated.value;
        }

        GitAnnotatedCommit onto_annotated;
        const git_annotated_commit *onto_ptr = nullptr;
        if (!onto.isEmpty())
        {
            res = git_annotated_commit_from_revspec(onto_annotated, repo, onto.toUtf8().constData());
            if (res)
            {
                throw QGitError("git_annotated_commit_from_revspec", res);
            }
            onto_ptr = onto_annotated.value;
        }

        git_rebase_options opts = GIT_REBASE_OPTIONS_INIT;
        res = git_rebase_init(rebase, repo, branch_ptr, upstream_annotated.value, onto_ptr, &opts);
        if (res)
        {
            throw QGitError("git_rebase_init", res);
        }

        GitSignature committer;
        res = git_signature_default(committer, repo);
        if (res)
        {
            git_rebase_abort(rebase);
            throw QGitError("git_signature_default", res);
        }

        git_rebase_operation *op = nullptr;
        bool has_conflict = false;

        for (res = git_rebase_next(&op, rebase); res == 0; res = git_rebase_next(&op, rebase))
        {
            git_oid commit_id;
            res = git_rebase_commit(&commit_id, rebase, nullptr, committer, nullptr, nullptr);
            if (res == GIT_EUNMERGED)
            {
                has_conflict = true;
                break;
            }
            else if (res < 0)
            {
                git_rebase_abort(rebase);
                throw QGitError("git_rebase_commit", res);
            }
        }

        if (has_conflict)
        {
            throw QGitError(tr("Rebase conflicts detected. Please resolve conflicts or abort rebase."));
        }

        if (res != GIT_ITEROVER && res != 0)
        {
            git_rebase_abort(rebase);
            throw QGitError("git_rebase_next", res);
        }

        res = git_rebase_finish(rebase, committer);
        if (res)
        {
            throw QGitError("git_rebase_finish", res);
        }
}

void QGit::rebase(const QString &upstream, const QString &branch, const QString &onto)
{
    QGitError error;
    try
    {
        rebaseInternal(upstream, branch, onto);
    }
    catch (const QGitError &ex)
    {
        error = ex;
    }

    emit rebaseReply(error);
}

void QGit::interactiveRebase(const QString &baseCommitId, const QList<QGitRebaseTodoItem> &todoList)
{
    QGitError error;
    try
    {
        GitRepository repo = openRepo(path());

        git_repository_state_t state = (git_repository_state_t)git_repository_state(repo);
        if (state != GIT_REPOSITORY_STATE_NONE)
        {
            throw QGitError(tr("Repository is not in a clean state. Please resolve or abort the active merge, rebase, or cherry-pick first."));
        }

        // Check if there are unstaged/staged tracked modifications
        git_status_options status_opts = GIT_STATUS_OPTIONS_INIT;
        status_opts.show = GIT_STATUS_SHOW_INDEX_AND_WORKDIR;
        GitStatusList status_list;
        int status_res = git_status_list_new(status_list, repo, &status_opts);
        if (status_res == 0) {
            size_t count = git_status_list_entrycount(status_list);
            bool hasDirtyTracked = false;
            for (size_t i = 0; i < count; ++i) {
                const git_status_entry *entry = git_status_byindex(status_list, i);
                if (entry && (entry->status & (GIT_STATUS_INDEX_NEW | GIT_STATUS_INDEX_MODIFIED | GIT_STATUS_INDEX_DELETED | GIT_STATUS_INDEX_RENAMED | GIT_STATUS_INDEX_TYPECHANGE | GIT_STATUS_WT_MODIFIED | GIT_STATUS_WT_DELETED | GIT_STATUS_WT_RENAMED | GIT_STATUS_WT_TYPECHANGE))) {
                    hasDirtyTracked = true;
                    break;
                }
            }
            if (hasDirtyTracked) {
                throw QGitError(tr("Working directory has unstaged or staged changes. Please commit or stash them before rebasing."));
            }
        }

        git_oid base_oid;
        int res = resolveToCommitOid(base_oid, repo, baseCommitId);
        if (res) {
            throw QGitError("resolveToCommitOid (base)", res);
        }

        GitCommit currentHeadCommit;
        res = git_commit_lookup(currentHeadCommit, repo, &base_oid);
        if (res) {
            throw QGitError("git_commit_lookup (base)", res);
        }

        GitSignature committer;
        res = git_signature_default(committer, repo);
        if (res) {
            throw QGitError("git_signature_default", res);
        }

        GitReference head_ref;
        res = git_repository_head(head_ref, repo);
        if (res) {
            throw QGitError("git_repository_head", res);
        }

        bool hasAppliedCommit = false;

        for (const auto &item : todoList) {
            if (item.action == QGitRebaseAction::Drop) {
                continue;
            }

            git_oid orig_oid;
            res = git_oid_fromstr(&orig_oid, item.commitId.toUtf8().constData());
            if (res) {
                throw QGitError("git_oid_fromstr", res);
            }

            GitCommit origCommit;
            res = git_commit_lookup(origCommit, repo, &orig_oid);
            if (res) {
                throw QGitError("git_commit_lookup (orig)", res);
            }

            unsigned int mainline = (git_commit_parentcount(origCommit) > 1) ? 1 : 0;

            if (item.action == QGitRebaseAction::Pick || item.action == QGitRebaseAction::Reword) {
                GitIndex cherry_index;
                res = git_cherrypick_commit(cherry_index, repo, origCommit.value, currentHeadCommit, mainline, nullptr);
                if (res != 0) {
                    throw QGitError(QString("git_cherrypick_commit failed on %1: %2").arg(item.shortHash, item.summary), res);
                }

                if (git_index_has_conflicts(cherry_index)) {
                    throw QGitError(tr("Conflict detected when applying commit %1 (%2). Interactive rebase aborted to keep repository safe.").arg(item.shortHash, item.summary));
                }

                git_oid tree_oid;
                res = git_index_write_tree_to(&tree_oid, cherry_index, repo);
                if (res) {
                    throw QGitError("git_index_write_tree_to", res);
                }

                GitTree tree;
                res = git_tree_lookup(tree, repo, &tree_oid);
                if (res) {
                    throw QGitError("git_tree_lookup", res);
                }

                const git_signature *author = git_commit_author(origCommit);
                QByteArray commitMsgBytes;
                if (item.action == QGitRebaseAction::Reword && !item.message.trimmed().isEmpty()) {
                    commitMsgBytes = item.message.toUtf8();
                } else {
                    commitMsgBytes = git_commit_message(origCommit);
                }

                const git_commit *parents[] = { currentHeadCommit };
                git_oid new_commit_oid;
                res = git_commit_create(
                    &new_commit_oid,
                    repo,
                    nullptr,
                    author,
                    committer,
                    nullptr,
                    commitMsgBytes.constData(),
                    tree,
                    1,
                    parents
                );
                if (res) {
                    throw QGitError("git_commit_create", res);
                }

                res = git_commit_lookup(currentHeadCommit, repo, &new_commit_oid);
                if (res) {
                    throw QGitError("git_commit_lookup (new)", res);
                }
                hasAppliedCommit = true;
            }
            else if (item.action == QGitRebaseAction::Squash || item.action == QGitRebaseAction::Fixup) {
                if (!hasAppliedCommit) {
                    throw QGitError(tr("Cannot squash or fixup the first commit in the rebase sequence."));
                }

                GitIndex cherry_index;
                res = git_cherrypick_commit(cherry_index, repo, origCommit.value, currentHeadCommit, mainline, nullptr);
                if (res != 0) {
                    throw QGitError(QString("git_cherrypick_commit failed on %1: %2").arg(item.shortHash, item.summary), res);
                }

                if (git_index_has_conflicts(cherry_index)) {
                    throw QGitError(tr("Conflict detected when squashing commit %1 (%2). Interactive rebase aborted.").arg(item.shortHash, item.summary));
                }

                git_oid tree_oid;
                res = git_index_write_tree_to(&tree_oid, cherry_index, repo);
                if (res) {
                    throw QGitError("git_index_write_tree_to", res);
                }

                GitTree tree;
                res = git_tree_lookup(tree, repo, &tree_oid);
                if (res) {
                    throw QGitError("git_tree_lookup", res);
                }

                unsigned int pcount = git_commit_parentcount(currentHeadCommit);
                std::vector<GitCommit> parent_objs(pcount);
                std::vector<const git_commit*> parents(pcount, nullptr);
                for (unsigned int p = 0; p < pcount; ++p) {
                    git_commit_parent(parent_objs[p], currentHeadCommit, p);
                    parents[p] = parent_objs[p];
                }

                const git_signature *author = git_commit_author(currentHeadCommit);
                QByteArray squashedMsgBytes;
                if (item.action == QGitRebaseAction::Squash) {
                    if (!item.message.trimmed().isEmpty()) {
                        squashedMsgBytes = item.message.toUtf8();
                    } else {
                        QString prevMsg = QString::fromUtf8(git_commit_message(currentHeadCommit)).trimmed();
                        QString nextMsg = QString::fromUtf8(git_commit_message(origCommit)).trimmed();
                        squashedMsgBytes = (prevMsg + "\n\n" + nextMsg).toUtf8();
                    }
                } else { // Fixup
                    squashedMsgBytes = git_commit_message(currentHeadCommit);
                }

                git_oid new_commit_oid;
                res = git_commit_create(
                    &new_commit_oid,
                    repo,
                    nullptr,
                    author,
                    committer,
                    nullptr,
                    squashedMsgBytes.constData(),
                    tree,
                    pcount,
                    parents.empty() ? nullptr : parents.data()
                );

                if (res) {
                    throw QGitError("git_commit_create (squash)", res);
                }

                res = git_commit_lookup(currentHeadCommit, repo, &new_commit_oid);
                if (res) {
                    throw QGitError("git_commit_lookup (squashed)", res);
                }
            }
        }

        const git_oid *final_oid = git_commit_id(currentHeadCommit);
        if (git_reference_is_branch(head_ref)) {
            GitReference new_ref;
            res = git_reference_set_target(new_ref, head_ref, final_oid, "rebase interactive: finish");
            if (res) {
                throw QGitError("git_reference_set_target", res);
            }
        } else {
            res = git_repository_set_head_detached(repo, final_oid);
            if (res) {
                throw QGitError("git_repository_set_head_detached", res);
            }
        }

        git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;
        checkout_opts.checkout_strategy = GIT_CHECKOUT_FORCE;
        res = git_checkout_head(repo, &checkout_opts);
        if (res) {
            throw QGitError("git_checkout_head", res);
        }
    }
    catch (const QGitError &ex)
    {
        error = ex;
    }

    emit interactiveRebaseReply(error);
}

void QGit::continueOperation()
{
    QGitError error;
    try
    {
        GitRepository repo = openRepo(path());
        git_repository_state_t state = (git_repository_state_t)git_repository_state(repo);

        if (state == GIT_REPOSITORY_STATE_NONE)
        {
            throw QGitError(tr("No active operation to continue."));
        }

        if (state == GIT_REPOSITORY_STATE_REBASE ||
            state == GIT_REPOSITORY_STATE_REBASE_INTERACTIVE ||
            state == GIT_REPOSITORY_STATE_REBASE_MERGE)
        {
            GitRebase rebase;
            git_rebase_options opts = GIT_REBASE_OPTIONS_INIT;
            int res = git_rebase_open(rebase, repo, &opts);
            if (res)
            {
                throw QGitError("git_rebase_open", res);
            }

            GitSignature committer;
            res = git_signature_default(committer, repo);
            if (res)
            {
                throw QGitError("git_signature_default", res);
            }

            git_oid commit_id;
            res = git_rebase_commit(&commit_id, rebase, nullptr, committer, nullptr, nullptr);
            if (res == GIT_EUNMERGED)
            {
                throw QGitError(tr("Conflicts still exist in the index. Please resolve and stage all conflicts before continuing."));
            }
            else if (res < 0 && res != GIT_EAPPLIED)
            {
                throw QGitError("git_rebase_commit", res);
            }

            git_rebase_operation *op = nullptr;
            bool has_conflict = false;

            for (res = git_rebase_next(&op, rebase); res == 0; res = git_rebase_next(&op, rebase))
            {
                res = git_rebase_commit(&commit_id, rebase, nullptr, committer, nullptr, nullptr);
                if (res == GIT_EUNMERGED)
                {
                    has_conflict = true;
                    break;
                }
                else if (res < 0 && res != GIT_EAPPLIED)
                {
                    throw QGitError("git_rebase_commit", res);
                }
            }

            if (has_conflict)
            {
                throw QGitError(tr("Rebase paused due to conflicts on the next commit. Please resolve conflicts and continue."));
            }

            if (res != GIT_ITEROVER && res != 0)
            {
                throw QGitError("git_rebase_next", res);
            }

            res = git_rebase_finish(rebase, committer);
            if (res)
            {
                throw QGitError("git_rebase_finish", res);
            }
        }
        else if (state == GIT_REPOSITORY_STATE_MERGE)
        {
            GitIndex index;
            int res = git_repository_index(index, repo);
            if (res) throw QGitError("git_repository_index", res);
            if (git_index_has_conflicts(index))
            {
                throw QGitError(tr("Conflicts still exist in the index. Please resolve and stage all conflicts before continuing merge."));
            }

            const char *gitDirPathRaw = git_repository_path(repo);
            QDir gitDir = gitDirPathRaw ? QDir(QString::fromUtf8(gitDirPathRaw)) : QDir(path().filePath(QStringLiteral(".git")));

            QString mergeMsg;
            QFile mergeMsgFile(gitDir.filePath(QStringLiteral("MERGE_MSG")));
            if (mergeMsgFile.open(QIODevice::ReadOnly))
            {
                mergeMsg = QString::fromUtf8(mergeMsgFile.readAll()).trimmed();
                mergeMsgFile.close();
            }
            if (mergeMsg.isEmpty())
            {
                mergeMsg = tr("Merge branch");
            }

            commitInternal(mergeMsg, CommitOption::None);
            git_repository_state_cleanup(repo);
        }
        else if (state == GIT_REPOSITORY_STATE_CHERRYPICK ||
                 state == GIT_REPOSITORY_STATE_CHERRYPICK_SEQUENCE)
        {
            GitIndex index;
            int res = git_repository_index(index, repo);
            if (res) throw QGitError("git_repository_index", res);
            if (git_index_has_conflicts(index))
            {
                throw QGitError(tr("Conflicts still exist in the index. Please resolve and stage all conflicts before continuing cherry-pick."));
            }

            const char *gitDirPathRaw = git_repository_path(repo);
            QDir gitDir = gitDirPathRaw ? QDir(QString::fromUtf8(gitDirPathRaw)) : QDir(path().filePath(QStringLiteral(".git")));

            QString cherryMsg;
            QFile mergeMsgFile(gitDir.filePath(QStringLiteral("MERGE_MSG")));
            if (mergeMsgFile.open(QIODevice::ReadOnly))
            {
                cherryMsg = QString::fromUtf8(mergeMsgFile.readAll()).trimmed();
                mergeMsgFile.close();
            }

            if (cherryMsg.isEmpty())
            {
                git_oid cherry_oid;
                if (git_reference_name_to_id(&cherry_oid, repo, "CHERRY_PICK_HEAD") == 0)
                {
                    GitCommit cherry_commit;
                    if (git_commit_lookup(cherry_commit, repo, &cherry_oid) == 0)
                    {
                        const char *msg = git_commit_message(cherry_commit);
                        if (msg && *msg)
                        {
                            cherryMsg = QString::fromUtf8(msg).trimmed();
                        }
                    }
                }
            }

            if (cherryMsg.isEmpty())
            {
                cherryMsg = tr("Cherry-pick commit");
            }

            commitInternal(cherryMsg, CommitOption::None);
            git_repository_state_cleanup(repo);
        }
        else if (state == GIT_REPOSITORY_STATE_REVERT ||
                 state == GIT_REPOSITORY_STATE_REVERT_SEQUENCE)
        {
            GitIndex index;
            int res = git_repository_index(index, repo);
            if (res) throw QGitError("git_repository_index", res);
            if (git_index_has_conflicts(index))
            {
                throw QGitError(tr("Conflicts still exist in the index. Please resolve and stage all conflicts before continuing revert."));
            }

            const char *gitDirPathRaw = git_repository_path(repo);
            QDir gitDir = gitDirPathRaw ? QDir(QString::fromUtf8(gitDirPathRaw)) : QDir(path().filePath(QStringLiteral(".git")));

            QString revertMsg;
            QFile mergeMsgFile(gitDir.filePath(QStringLiteral("MERGE_MSG")));
            if (mergeMsgFile.open(QIODevice::ReadOnly))
            {
                revertMsg = QString::fromUtf8(mergeMsgFile.readAll()).trimmed();
                mergeMsgFile.close();
            }

            if (revertMsg.isEmpty())
            {
                git_oid revert_oid;
                if (git_reference_name_to_id(&revert_oid, repo, "REVERT_HEAD") == 0)
                {
                    GitCommit revert_commit;
                    if (git_commit_lookup(revert_commit, repo, &revert_oid) == 0)
                    {
                        const char *msg = git_commit_message(revert_commit);
                        const char *summary = git_commit_summary(revert_commit);
                        char oid_str[GIT_OID_HEXSZ + 1] = {0};
                        git_oid_tostr(oid_str, sizeof(oid_str), &revert_oid);
                        if (summary && *summary)
                        {
                            revertMsg = QStringLiteral("Revert \"%1\"\n\nThis reverts commit %2.").arg(QString::fromUtf8(summary), QString::fromUtf8(oid_str));
                        }
                        else if (msg && *msg)
                        {
                            revertMsg = QString::fromUtf8(msg).trimmed();
                        }
                    }
                }
            }

            if (revertMsg.isEmpty())
            {
                revertMsg = tr("Revert commit");
            }

            commitInternal(revertMsg, CommitOption::None);
            git_repository_state_cleanup(repo);
        }
        else
        {
            git_repository_state_cleanup(repo);
        }
    }
    catch (const QGitError &ex)
    {
        error = ex;
    }

    emit continueOperationReply(error);
}

void QGit::abortOperation()
{
    QGitError error;
    try
    {
        GitRepository repo = openRepo(path());
        git_repository_state_t state = (git_repository_state_t)git_repository_state(repo);

        if (state == GIT_REPOSITORY_STATE_NONE)
        {
            throw QGitError(tr("No active operation to abort."));
        }

        if (state == GIT_REPOSITORY_STATE_REBASE ||
            state == GIT_REPOSITORY_STATE_REBASE_INTERACTIVE ||
            state == GIT_REPOSITORY_STATE_REBASE_MERGE)
        {
            GitRebase rebase;
            git_rebase_options opts = GIT_REBASE_OPTIONS_INIT;
            int res = git_rebase_open(rebase, repo, &opts);
            if (res == 0)
            {
                git_rebase_abort(rebase);
            }
        }

        git_repository_state_cleanup(repo);

        git_checkout_options checkout_opts = GIT_CHECKOUT_OPTIONS_INIT;
        checkout_opts.checkout_strategy = GIT_CHECKOUT_FORCE;
        int res = git_checkout_head(repo, &checkout_opts);
        if (res)
        {
            throw QGitError("git_checkout_head", res);
        }
    }
    catch (const QGitError &ex)
    {
        error = ex;
    }

    emit abortOperationReply(error);
}

void QGit::skipRebase()
{
    QGitError error;
    try
    {
        GitRepository repo = openRepo(path());
        git_repository_state_t state = (git_repository_state_t)git_repository_state(repo);

        if (state != GIT_REPOSITORY_STATE_REBASE &&
            state != GIT_REPOSITORY_STATE_REBASE_INTERACTIVE &&
            state != GIT_REPOSITORY_STATE_REBASE_MERGE)
        {
            throw QGitError(tr("No active rebase operation to skip."));
        }

        GitRebase rebase;
        git_rebase_options opts = GIT_REBASE_OPTIONS_INIT;
        int res = git_rebase_open(rebase, repo, &opts);
        if (res)
        {
            throw QGitError("git_rebase_open", res);
        }

        GitSignature committer;
        res = git_signature_default(committer, repo);
        if (res)
        {
            throw QGitError("git_signature_default", res);
        }

        git_rebase_operation *op = nullptr;
        res = git_rebase_next(&op, rebase);
        if (res == 0)
        {
            git_oid commit_id;
            bool has_conflict = false;
            while (res == 0)
            {
                res = git_rebase_commit(&commit_id, rebase, nullptr, committer, nullptr, nullptr);
                if (res == GIT_EUNMERGED)
                {
                    has_conflict = true;
                    break;
                }
                else if (res < 0 && res != GIT_EAPPLIED)
                {
                    throw QGitError("git_rebase_commit", res);
                }
                res = git_rebase_next(&op, rebase);
            }

            if (has_conflict)
            {
                throw QGitError(tr("Rebase paused due to conflicts on the next commit. Please resolve conflicts and continue."));
            }

            if (res != GIT_ITEROVER && res != 0)
            {
                throw QGitError("git_rebase_next", res);
            }

            res = git_rebase_finish(rebase, committer);
            if (res)
            {
                throw QGitError("git_rebase_finish", res);
            }
        }
        else if (res == GIT_ITEROVER)
        {
            res = git_rebase_finish(rebase, committer);
            if (res)
            {
                throw QGitError("git_rebase_finish", res);
            }
        }
        else
        {
            throw QGitError("git_rebase_next", res);
        }
    }
    catch (const QGitError &ex)
    {
        error = ex;
    }

    emit skipRebaseReply(error);
}

void QGit::mergeInternal(const QString &branchName,
                         MergeOptions options,
                         int renameSimilarity)
{
    const bool commitImmediately = options.testFlag(MergeOption::CommitImmediately);
    const bool includeMessages = options.testFlag(MergeOption::IncludeMessages);
    const bool createCommitEvenIfFastForward = options.testFlag(MergeOption::CreateCommitEvenIfFastForward);
    const bool detectRenames = options.testFlag(MergeOption::DetectRenames);

    GitRepository repo;
    int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
    if(res) throw QGitError("git_repository_open", res);

    GitAnnotatedCommit annotated;
    res = git_annotated_commit_from_revspec(annotated, repo, branchName.toUtf8().constData());
    if(res) throw QGitError("git_annotated_commit_from_revspec", res);

    git_merge_analysis_t analysis;
    git_merge_preference_t preference;
    const git_annotated_commit *sources[] = { annotated.value };

    res = git_merge_analysis(&analysis, &preference, repo, sources, 1);
    if(res) throw QGitError("git_merge_analysis", res);

    if (analysis & GIT_MERGE_ANALYSIS_UP_TO_DATE) {
        // Already up to date
    } else if ((analysis & GIT_MERGE_ANALYSIS_FASTFORWARD) && !createCommitEvenIfFastForward) {
        // Fast-forward
        GitObject target_obj;
        res = git_object_lookup(target_obj, repo, git_annotated_commit_id(annotated), GIT_OBJECT_COMMIT);
        if(res) throw QGitError("git_object_lookup", res);

        git_checkout_options opts = GIT_CHECKOUT_OPTIONS_INIT;
        opts.checkout_strategy = GIT_CHECKOUT_SAFE;
        res = git_checkout_tree(repo, target_obj, &opts);
        if(res) throw QGitError("git_checkout_tree", res);

        GitReference head_ref;
        res = git_repository_head(head_ref, repo);
        if(res) throw QGitError("git_repository_head", res);

        GitReference new_ref;
        res = git_reference_set_target(new_ref, head_ref, git_object_id(target_obj), "Fast-forward merge");
        if(res) throw QGitError("git_reference_set_target", res);

    } else if ((analysis & GIT_MERGE_ANALYSIS_NORMAL) || ((analysis & GIT_MERGE_ANALYSIS_FASTFORWARD) && createCommitEvenIfFastForward)) {
        // Normal merge (or fast-forward with createCommitEvenIfFastForward / --no-ff)
        git_merge_options merge_opts = GIT_MERGE_OPTIONS_INIT;
        if (detectRenames) {
            merge_opts.flags |= GIT_MERGE_FIND_RENAMES;
            merge_opts.rename_threshold = static_cast<unsigned int>(renameSimilarity);
        } else {
            merge_opts.flags &= ~GIT_MERGE_FIND_RENAMES;
        }
        git_checkout_options checkout_opts = makeCheckoutOptions(GIT_CHECKOUT_SAFE);

        res = git_merge(repo, sources, 1, &merge_opts, &checkout_opts);
        if(res) throw QGitError("git_merge", res);

        // Check for conflicts
        GitIndex index;
        res = git_repository_index(index, repo);
        if(res) throw QGitError("git_repository_index", res);

        if (git_index_has_conflicts(index)) {
            throw QGitError(tr("Merge conflicts detected. Please resolve them manually."));
        }

        if (!commitImmediately) {
            return;
        }

        // Create merge commit
        git_oid tree_id;
        res = git_index_write_tree(&tree_id, index);
        if (res) throw QGitError("git_index_write_tree", res);

        GitTree tree;
        res = git_tree_lookup(tree, repo, &tree_id);
        if (res) throw QGitError("git_tree_lookup", res);

        GitSignature sig;
        res = git_signature_default(sig, repo);
        if (res) throw QGitError("git_signature_default", res);

        GitReference head_ref;
        res = git_repository_head(head_ref, repo);
        if (res) throw QGitError("git_repository_head", res);

        GitCommit parent1; // HEAD
        res = git_commit_lookup(parent1, repo, git_reference_target(head_ref));
        if (res) throw QGitError("git_commit_lookup (HEAD)", res);

        GitCommit parent2; // MERGED branch
        res = git_commit_lookup(parent2, repo, git_annotated_commit_id(annotated));
        if (res) throw QGitError("git_commit_lookup (MERGE)", res);

        QString msg = QString("Merge branch '%1'").arg(branchName);
        if (includeMessages) {
            GitRevWalk walker;
            if (git_revwalk_new(walker, repo) == 0) {
                git_revwalk_sorting(walker, GIT_SORT_TOPOLOGICAL);
                git_revwalk_push(walker, git_annotated_commit_id(annotated));
                git_revwalk_hide(walker, git_reference_target(head_ref));
                git_oid oid;
                QStringList commitSummaries;
                while (git_revwalk_next(&oid, walker) == 0) {
                    GitCommit c;
                    if (git_commit_lookup(c, repo, &oid) == 0) {
                        const char *s = git_commit_summary(c);
                        if (s) commitSummaries << QString("  * %1").arg(QString::fromUtf8(s));
                    }
                }
                if (!commitSummaries.isEmpty()) {
                    msg += "\n\n" + commitSummaries.join("\n");
                }
            }
        }

        git_oid new_commit_id;
        const git_commit *parents[] = { parent1.value, parent2.value };
        res = git_commit_create(
            &new_commit_id,
            repo,
            "HEAD",
            sig,
            sig,
            nullptr,
            msg.toUtf8().constData(),
            tree,
            2,
            parents
        );
        if (res) throw QGitError("git_commit_create", res);

        git_repository_state_cleanup(repo);
    }
}

void QGit::merge(const QString &branchName,
                 MergeOptions options,
                 int renameSimilarity)
{
    QGitError error;
    try {
        mergeInternal(branchName, options, renameSimilarity);
    } catch(const QGitError &ex) {
        error = ex;
    }
    emit mergeReply(error);
}

void QGit::fetch(FetchOptions options)
{
    const bool fetchFromAllRemotes = options.testFlag(FetchOption::FetchFromAllRemotes);
    const bool purgeDeletedBranches = options.testFlag(FetchOption::PurgeDeletedBranches);
    const bool fetchAllTags = options.testFlag(FetchOption::FetchAllTags);
    const bool recurseSubmodules = options.testFlag(FetchOption::RecurseSubmodules);

    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitStrArray remotes;
        res = git_remote_list(remotes, repo);
        if (res)
        {
            throw QGitError("git_remote_list", res);
        }

        QVector<QByteArray> remotesToFetch;

        if (fetchFromAllRemotes)
        {
            remotesToFetch.reserve(static_cast<int>(remotes.value.count));
            for(size_t idx = 0; idx < remotes.value.count; idx++)
            {
                remotesToFetch.append(QByteArray(remotes.value.strings[idx]));
            }
        }
        else
        {
            QByteArray selected;
            for(size_t idx = 0; idx < remotes.value.count; idx++)
            {
                if (QString::fromUtf8(remotes.value.strings[idx]) == QStringLiteral("origin"))
                {
                    selected = QByteArray(remotes.value.strings[idx]);
                    break;
                }
            }

            if ((selected.isEmpty())&&(remotes.value.count > 0))
            {
                selected = QByteArray(remotes.value.strings[0]);
            }

            if (!selected.isEmpty())
            {
                remotesToFetch.append(selected);
            }
        }

        if (remotesToFetch.isEmpty())
        {
            throw QGitError("git_remote_lookup", GIT_ENOTFOUND);
        }

        git_fetch_options fetch_opts = makeFetchOptions(this);

        fetch_opts.prune = purgeDeletedBranches ? GIT_FETCH_PRUNE : GIT_FETCH_NO_PRUNE;
        fetch_opts.download_tags = fetchAllTags ? GIT_REMOTE_DOWNLOAD_TAGS_ALL : GIT_REMOTE_DOWNLOAD_TAGS_AUTO;

        for(const auto &remoteName: remotesToFetch)
        {
            GitRemote remote;
            res = git_remote_lookup(remote, repo, remoteName.constData());
            if (res)
            {
                throw QGitError("git_remote_lookup", res);
            }

            resetCredentialAttemptState();
            res = git_remote_fetch(remote, nullptr, &fetch_opts, "fetch");
            if (res)
            {
                throw QGitError("git_remote_fetch", res);
            }
        }

        if (recurseSubmodules)
        {
            fetchRepoSubmodulesRecursive(repo, options, this);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit fetchReply(error);
}

void QGit::fetchRemote(const QString &remoteName, FetchOptions options)
{
    const bool purgeDeletedBranches = options.testFlag(FetchOption::PurgeDeletedBranches);
    const bool fetchAllTags = options.testFlag(FetchOption::FetchAllTags);
    const bool recurseSubmodules = options.testFlag(FetchOption::RecurseSubmodules);

    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        git_fetch_options fetch_opts = makeFetchOptions(this);
        fetch_opts.prune = purgeDeletedBranches ? GIT_FETCH_PRUNE : GIT_FETCH_NO_PRUNE;
        fetch_opts.download_tags = fetchAllTags ? GIT_REMOTE_DOWNLOAD_TAGS_ALL : GIT_REMOTE_DOWNLOAD_TAGS_AUTO;

        GitRemote remote;
        res = git_remote_lookup(remote, repo, remoteName.toUtf8().constData());
        if (res)
        {
            throw QGitError("git_remote_lookup", res);
        }

        res = git_remote_fetch(remote, nullptr, &fetch_opts, "fetch");
        if (res)
        {
            throw QGitError("git_remote_fetch", res);
        }

        if (recurseSubmodules)
        {
            fetchRepoSubmodulesRecursive(repo, options, this);
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit fetchReply(error);
}

void QGit::push(const QString &remote, const QStringList &branches, PushOptions options)
{
    const bool tags = options.testFlag(PushOption::Tags);
    const bool force = options.testFlag(PushOption::Force);
    const bool setUpstreamOpt = options.testFlag(PushOption::SetUpstream);

    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        if (branches.isEmpty() && !tags)
        {
            git_error_set_str(GIT_ERROR_INVALID, "No branches or tags selected to push");
            throw QGitError("git_remote_push", GIT_ERROR_INVALID);
        }

        const bool isAnonymousUrl = remote.contains(QStringLiteral("://")) || remote.contains(QStringLiteral("@"));
        GitRemote libgit2_remote;
        if (isAnonymousUrl)
        {
            res = git_remote_create_anonymous(libgit2_remote, repo, remote.toUtf8().constData());
            if (res)
            {
                throw QGitError("git_remote_create_anonymous", res);
            }
        }
        else
        {
            res = git_remote_lookup(libgit2_remote, repo, remote.toUtf8().constData());
            if (res)
            {
                throw QGitError("git_remote_lookup", res);
            }
        }

        QStringList refspecList;
        QList<std::pair<QString, QString>> pushedBranchTargets;
        pushedBranchTargets.reserve(branches.size());

        for (const auto &branch : branches)
        {
            GitReference ref;
            res = git_branch_lookup(ref, repo, branch.toUtf8().constData(), GIT_BRANCH_LOCAL);
            if (res)
            {
                throw QGitError("git_branch_lookup", res, tr("Local branch not found!"));
            }

            const QString localFullRef = QStringLiteral("refs/heads/") + branch;
            QString targetRemoteRef = localFullRef;
            QString targetShortBranch = branch;

            if (!isAnonymousUrl)
            {
                GitBuf upRem;
                if (git_branch_upstream_remote(upRem, repo, localFullRef.toUtf8().constData()) == 0
                    && upRem.value.ptr
                    && remote == QString::fromUtf8(upRem.value.ptr))
                {
                    GitBuf upMerge;
                    if (git_branch_upstream_merge(upMerge, repo, localFullRef.toUtf8().constData()) == 0
                        && upMerge.value.ptr)
                    {
                        const QString mergeRef = QString::fromUtf8(upMerge.value.ptr);
                        if (mergeRef.startsWith(QStringLiteral("refs/heads/")))
                        {
                            targetRemoteRef = mergeRef;
                            targetShortBranch = mergeRef.mid(11);
                        }
                    }
                }
            }

            QString refspec = localFullRef + QLatin1Char(':') + targetRemoteRef;
            if (force) refspec.prepend(QLatin1Char('+'));
            refspecList.append(refspec);
            pushedBranchTargets.append({branch, targetShortBranch});
        }
        if (tags)
        {
            GitStrArray tagNames;
            res = git_tag_list(tagNames, repo);
            if (res)
            {
                throw QGitError("git_tag_list", res);
            }

            for (size_t i = 0; i < tagNames.value.count; ++i)
            {
                const QString tagName = QString::fromUtf8(tagNames.value.strings[i]);
                QString tagRefspec = "refs/tags/" + tagName + ":refs/tags/" + tagName;
                if (force) tagRefspec.prepend("+");
                refspecList.append(tagRefspec);
            }
        }

        if (refspecList.isEmpty())
        {
            git_error_set_str(GIT_ERROR_INVALID, "No branches or tags selected to push");
            throw QGitError("git_remote_push", GIT_ERROR_INVALID);
        }
        SafeGitStrArray refspecs = SafeGitStrArray::fromQStringList(refspecList);

        git_push_options push_opts = makePushOptions(this);
        clearLastPushError();

        res = git_remote_push(libgit2_remote, &refspecs.value, &push_opts);
        if (res)
        {
            QString pushErr = lastPushError();
            if (!pushErr.isEmpty()) {
                throw QGitError("git_remote_push", res, pushErr);
            }
            throw QGitError("git_remote_push", res);
        }

        if (setUpstreamOpt && !isAnonymousUrl)
        {
            for (const auto &pushedPair : pushedBranchTargets)
            {
                GitReference localRef;
                if (git_branch_lookup(localRef, repo, pushedPair.first.toUtf8().constData(), GIT_BRANCH_LOCAL) == 0)
                {
                    ensureBranchUpstream(repo, localRef, remote, pushedPair.second);
                }
            }
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit pushReply(error);
}

void QGit::listCommits(const QString &branchRef, int offset, int length)
{
    QList<QGitCommit> commits;
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitRevWalk walker;
        res = git_revwalk_new(walker, repo);
        if (res)
        {
            throw QGitError("git_revwalk_new", res);
        }

        // Apply topological and time sorting for clean multi-branch graph visualization
        git_revwalk_sorting(walker, GIT_SORT_TIME | GIT_SORT_TOPOLOGICAL);

        if (branchRef == QStringLiteral("all"))
        {
            git_revwalk_push_glob(walker, "refs/heads/*");
            git_revwalk_push_glob(walker, "refs/remotes/*");
            git_revwalk_push_head(walker);
        }
        else if (branchRef.isEmpty())
        {
            res = git_revwalk_push_head(walker);
            if (res)
            {
                length = 0;
            }
        }
        else
        {
            git_oid oid;
            res = resolveToCommitOid(oid, repo, branchRef);
            if (res)
            {
                throw QGitError("resolveToCommitOid", res);
            }

            res = git_revwalk_push(walker, &oid);
            if (res)
            {
                throw QGitError("git_revwalk_push", res);
            }
        }

        git_oid oid;
        // Skip offset commits
        for (int i = 0; i < offset; ++i)
        {
            if (git_revwalk_next(&oid, walker) != 0)
            {
                break;
            }
        }

        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        int count = 0;
        while ((!git_revwalk_next(&oid, walker)) && (count < length)) {
            GitCommit commit;
            res = git_commit_lookup(commit, repo, &oid);
            if (res)
            {
                throw QGitError("git_commit_lookup", res);
            }

            commits.push_back(commitFromGitCommit(commit, oid, mailmap));
            count++;
        }

    } catch(const QGitError &ex) {
        error = ex;
    }

    emit listCommitsReply(commits, error);
}

void QGit::abortSearch()
{
    m_abortSearch = true;
}

void QGit::searchCommits(const QString &text, const QString &type)
{
    m_abortSearch = false;
    QGitError error;

    try
    {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res)
        {
            throw QGitError("git_repository_open", res);
        }

        GitRevWalk walker;
        res = git_revwalk_new(walker, repo);
        if (res)
        {
            throw QGitError("git_revwalk_new", res);
        }

        git_revwalk_push_glob(walker, "refs/heads/*");
        git_revwalk_push_glob(walker, "refs/remotes/*");
        git_revwalk_push_head(walker);

        git_revwalk_sorting(walker, GIT_SORT_TIME);

        GitMailmap mailmap;
        git_mailmap_from_repository(mailmap, repo);

        git_oid oid;
        while (!git_revwalk_next(&oid, walker)) {
            if (m_abortSearch)
            {
                break;
            }
            GitCommit commit;
            res = git_commit_lookup(commit, repo, &oid);
            if (res)
            {
                continue;
            }

            bool matched = false;
            if (type == "message")
            {
                QString commit_message = QString::fromUtf8(git_commit_message(commit));
                if (commit_message.contains(text, Qt::CaseInsensitive))
                {
                    matched = true;
                }
            }
            else if (type == "author")
            {
                const git_signature *author = git_commit_author(commit);
                if (author)
                {
                    QString author_name = QString::fromUtf8(author->name);
                    QString author_email = QString::fromUtf8(author->email);
                    if (author_name.contains(text, Qt::CaseInsensitive) ||
                        author_email.contains(text, Qt::CaseInsensitive))
                    {
                        matched = true;
                    }
                }
            }
            else if (type == "files")
            {
                GitTree commit_tree;
                res = git_commit_tree(commit_tree, commit);
                if (res == 0)
                {
                    unsigned int parentCount = git_commit_parentcount(commit);
                    if (parentCount == 0)
                    {
                        git_diff_options options;
                        memset(&options, 0, sizeof(options));
                        options.version = GIT_DIFF_OPTIONS_VERSION;

                        GitDiff diff;
                        res = git_diff_tree_to_tree(diff, repo, nullptr, commit_tree, &options);
                        if (res == 0)
                        {
                            size_t _count = git_diff_num_deltas(diff);
                            for (size_t c = 0; c < _count; c++)
                            {
                                const git_diff_delta *delta = git_diff_get_delta(diff, c);
                                if (delta)
                                {
                                    if ((delta->old_file.path && QString::fromUtf8(delta->old_file.path).contains(text, Qt::CaseInsensitive)) ||
                                        (delta->new_file.path && QString::fromUtf8(delta->new_file.path).contains(text, Qt::CaseInsensitive)))
                                    {
                                        matched = true;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    else
                    {
                        for (unsigned int c = 0; c < parentCount; c++)
                        {
                            GitCommit parent;
                            res = git_commit_parent(parent, commit, c);
                            if (res == 0)
                            {
                                GitTree parent_tree;
                                res = git_commit_tree(parent_tree, parent);
                                if (res == 0)
                                {
                                    git_diff_options options;
                                    memset(&options, 0, sizeof(options));
                                    options.version = GIT_DIFF_OPTIONS_VERSION;

                                    GitDiff diff;
                                    res = git_diff_tree_to_tree(diff, repo, parent_tree, commit_tree, &options);
                                    if (res == 0)
                                    {
                                        size_t _count = git_diff_num_deltas(diff);
                                        for (size_t c2 = 0; c2 < _count; c2++)
                                        {
                                            const git_diff_delta *delta = git_diff_get_delta(diff, c2);
                                            if (delta)
                                            {
                                                if ((delta->old_file.path && QString::fromUtf8(delta->old_file.path).contains(text, Qt::CaseInsensitive)) ||
                                                    (delta->new_file.path && QString::fromUtf8(delta->new_file.path).contains(text, Qt::CaseInsensitive)))
                                                {
                                                    matched = true;
                                                    break;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                            if (matched)
                            {
                                break;
                            }
                        }
                    }
                }
            }

            if (matched)
            {
                emit commitFound(commitFromGitCommit(commit, oid, mailmap));
            }
        }

    }
    catch (const QGitError &ex)
    {
        error = ex;
    }

    emit searchFinished();
}

QString QGit::note(const QString &commitHash) const
{
    QString noteText;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        git_oid oid;
        res = git_oid_fromstr(&oid, commitHash.toUtf8().constData());
        if (res) throw QGitError("git_oid_fromstr", res);

        GitNote note;
        if (git_note_read(note, repo, nullptr, &oid) == 0)
        {
            const char *msg = git_note_message(note);
            if (msg)
                noteText = QString::fromUtf8(msg);
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::note: %s", ex.what());
    } catch (...) {
        qWarning("QGit::note: Unknown exception while reading note.");
    }
    return noteText;
}

struct GitReflog {
    GitReflog() = default;
    GitReflog(const GitReflog&) = delete;
    GitReflog& operator=(const GitReflog&) = delete;
    GitReflog(GitReflog&&) = delete;
    GitReflog& operator=(GitReflog&&) = delete;
    operator git_reflog*() { return value; }
    operator git_reflog**() { if (value) { git_reflog_free(value); value = nullptr; } return &value; }
    ~GitReflog() { if (value) { git_reflog_free(value); value = nullptr; }}
    git_reflog *value = nullptr;
};

QList<QGitReflogEntry> QGit::reflog(const QString &refName) const
{
    QList<QGitReflogEntry> entries;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitReflog reflog;
        QString fullRefName = refName;
        if (refName != QStringLiteral("HEAD") && !refName.startsWith(QStringLiteral("refs/"))) {
            fullRefName = QStringLiteral("refs/heads/") + refName;
        }

        res = git_reflog_read(reflog, repo, fullRefName.toUtf8().constData());
        if (res) {
            res = git_reflog_read(reflog, repo, refName.toUtf8().constData());
        }

        if (res == 0) {
            size_t count = git_reflog_entrycount(reflog);
            for (size_t i = 0; i < count; i++) {
                const git_reflog_entry *entry = git_reflog_entry_byindex(reflog, i);
                if (entry) {
                    QGitReflogEntry qEntry;
                    
                    const git_oid *oid = git_reflog_entry_id_new(entry);
                    if (oid) {
                        char oid_str[GIT_OID_HEXSZ + 1];
                        git_oid_tostr(oid_str, sizeof(oid_str), oid);
                        qEntry.commitHash = QString::fromLatin1(oid_str);
                    }
                    
                    const git_signature *committer = git_reflog_entry_committer(entry);
                    if (committer) {
                        qEntry.committerName = QString::fromUtf8(committer->name);
                        qEntry.committerEmail = QString::fromUtf8(committer->email);
                        qEntry.time = committer->when.time;
                    }
                    
                    const char *msg = git_reflog_entry_message(entry);
                    if (msg) {
                        qEntry.message = QString::fromUtf8(msg);
                    }
                    
                    entries.append(qEntry);
                }
            }
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::getReflog: %s", ex.what());
    } catch (...) {
        qWarning("QGit::getReflog: Unknown error while retrieving reflog.");
    }
    return entries;
}

struct GitBlame {
    GitBlame() = default;
    GitBlame(const GitBlame &) = delete;
    GitBlame &operator=(const GitBlame &) = delete;
    operator git_blame *() { return value; }
    operator git_blame **() { if (value) { git_blame_free(value); value = nullptr; } return &value; }
    ~GitBlame() { if (value) { git_blame_free(value); value = nullptr; } }
    git_blame *value = nullptr;
};

QList<QGitBlameHunk> QGit::blameFile(const QString &filePath, const QString &commitId) const
{
    QList<QGitBlameHunk> hunks;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        git_blame_options opts = GIT_BLAME_OPTIONS_INIT;

        // If a commitId is given, blame as-of that commit instead of HEAD
        if (!commitId.isEmpty()) {
            res = git_oid_fromstr(&opts.newest_commit, commitId.toUtf8().constData());
            if (res) throw QGitError("git_oid_fromstr", res);
        }

        GitBlame blame;
        res = git_blame_file(blame, repo, filePath.toUtf8().constData(), &opts);
        if (res) throw QGitError("git_blame_file", res);

        uint32_t count = git_blame_get_hunk_count(blame);
        hunks.reserve(static_cast<int>(count));
        QHash<QString, QString> summaryCache;

        for (uint32_t i = 0; i < count; i++) {
            const git_blame_hunk *hunk = git_blame_get_hunk_byindex(blame, i);
            if (!hunk) continue;

            QGitBlameHunk qHunk;
            qHunk.linesInHunk          = hunk->lines_in_hunk;
            qHunk.finalStartLineNumber = hunk->final_start_line_number;
            qHunk.origStartLineNumber  = hunk->orig_start_line_number;

            // Commit hash
            char oidStr[GIT_OID_HEXSZ + 1];
            git_oid_tostr(oidStr, sizeof(oidStr), &hunk->final_commit_id);
            qHunk.commitHash = QString::fromLatin1(oidStr);

            // Author from the hunk's signature
            if (hunk->final_signature) {
                qHunk.authorName  = QString::fromUtf8(hunk->final_signature->name);
                qHunk.authorEmail = QString::fromUtf8(hunk->final_signature->email);
                qHunk.authorTime  = hunk->final_signature->when.time;
            }

            // Commit summary — look up the commit object (cached to avoid N+1 lookups)
            auto itSummary = summaryCache.constFind(qHunk.commitHash);
            if (itSummary != summaryCache.constEnd()) {
                qHunk.summary = *itSummary;
            } else {
                GitObject obj;
                if (git_object_lookup(obj, repo, &hunk->final_commit_id, GIT_OBJECT_COMMIT) == 0) {
                    const char *msg = git_commit_summary(obj.asCommit());
                    if (msg) qHunk.summary = QString::fromUtf8(msg);
                }
                summaryCache.insert(qHunk.commitHash, qHunk.summary);
            }

            // Original path
            if (hunk->orig_path) {
                qHunk.origPath = QString::fromUtf8(hunk->orig_path);
            }

            hunks.append(qHunk);
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::blameFile: %s", ex.what());
    } catch (...) {
        qWarning("QGit::blameFile: Unknown error during file blame calculation.");
    }
    return hunks;
}

QByteArray QGit::fileContent(const QString &filePath, const QString &commitId) const
{
    QByteArray result;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        GitCommit commit;
        if (!commitId.isEmpty()) {
            git_oid oid;
            res = git_oid_fromstr(&oid, commitId.toUtf8().constData());
            if (res) throw QGitError("git_oid_fromstr", res);
            res = git_commit_lookup(commit, repo, &oid);
            if (res) throw QGitError("git_commit_lookup", res);
        } else {
            git_oid headOid;
            res = git_reference_name_to_id(&headOid, repo, "HEAD");
            if (res == 0) {
                git_commit_lookup(commit, repo, &headOid);
            }
        }

        if (commit.value) {
            GitTree tree;
            res = git_commit_tree(tree, commit);
            if (res == 0) {
                git_tree_entry *entry = nullptr;
                res = git_tree_entry_bypath(&entry, tree, filePath.toUtf8().constData());
                if (res == 0 && entry) {
                    GitBlob blob;
                    res = git_blob_lookup(blob, repo, git_tree_entry_id(entry));
                    git_tree_entry_free(entry);
                    if (res == 0 && blob.value) {
                        const char *data = static_cast<const char *>(git_blob_rawcontent(blob));
                        git_object_size_t size = git_blob_rawsize(blob);
                        if (size > static_cast<git_object_size_t>(std::numeric_limits<int>::max())) {
                            throw QGitError("fileContent", -1, tr("Blob exceeds 2 GB size limit"));
                        }
                        if (data && size > 0) {
                            result = QByteArray(data, static_cast<qsizetype>(size));
                        }
                        return result;
                    }
                }
            }
        }

        QFile f(path().absoluteFilePath(filePath));
        if (f.open(QIODevice::ReadOnly)) {
            result = f.readAll();
            f.close();
        }
    } catch (const std::exception &ex) {
        qWarning("QGit::fileContent: %s", ex.what());
    } catch (...) {
        qWarning("QGit::fileContent: Unknown error");
    }
    return result;
}

void QGit::setNote(const QString &commitHash, const QString &noteText)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        git_oid oid;
        res = git_oid_fromstr(&oid, commitHash.toUtf8().constData());
        if (res) throw QGitError("git_oid_fromstr", res);

        GitSignature me;
        res = git_signature_default(me, repo);
        if (res) throw QGitError("git_signature_default", res);

        git_oid note_oid;
        res = git_note_create(&note_oid, repo, nullptr, me, me, &oid, noteText.toUtf8().constData(), 1);
        if (res) throw QGitError("git_note_create", res);

    } catch (const QGitError &ex) {
        error = ex;
    }
    emit setNoteReply(error);
}

void QGit::removeNote(const QString &commitHash)
{
    QGitError error;
    try {
        GitRepository repo;
        int res = git_repository_open(repo, path().absolutePath().toUtf8().constData());
        if (res) throw QGitError("git_repository_open", res);

        git_oid oid;
        res = git_oid_fromstr(&oid, commitHash.toUtf8().constData());
        if (res) throw QGitError("git_oid_fromstr", res);

        GitSignature me;
        res = git_signature_default(me, repo);
        if (res) throw QGitError("git_signature_default", res);

        res = git_note_remove(repo, nullptr, me, me, &oid);
        if (res) throw QGitError("git_note_remove", res);

    } catch (const QGitError &ex) {
        error = ex;
    }
    emit removeNoteReply(error);
}
