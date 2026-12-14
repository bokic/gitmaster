// SPDX-License-Identifier: LGPL-3.0-or-later
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>

#include <git2.h>
#include <cstring>
#include <exception>
#include <iostream>

#include "qgit.h"
#include "qgitdifflinealign.h"
#include "qgiterror.h"

namespace {

int g_failures = 0;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (!(cond)) {                                                                             \
            std::cerr << "FAIL [" << __FILE__ << ":" << __LINE__ << "]: " #cond << std::endl;      \
            ++g_failures;                                                                          \
        }                                                                                          \
    } while (false)

void writeFile(const QString &filePath, const QByteArray &content)
{
    QFileInfo fi(filePath);
    QDir().mkpath(fi.absolutePath());
    QFile f(filePath);
    CHECK(f.open(QIODevice::WriteOnly | QIODevice::Truncate));
    CHECK(f.write(content) == content.size());
    f.close();
}

void initRepoWithCommit(const QString &repoPath)
{
    git_repository *repo = nullptr;
    CHECK(git_repository_init(&repo, repoPath.toUtf8().constData(), 0) == 0);

    git_config *cfg = nullptr;
    CHECK(git_repository_config(&cfg, repo) == 0);
    CHECK(git_config_set_string(cfg, "user.name", "Test User") == 0);
    CHECK(git_config_set_string(cfg, "user.email", "test@example.com") == 0);
    CHECK(git_config_set_bool(cfg, "core.autocrlf", 0) == 0);
    git_config_free(cfg);

    writeFile(repoPath + "/README.md", "hello\n");

    git_index *idx = nullptr;
    CHECK(git_repository_index(&idx, repo) == 0);
    CHECK(git_index_add_bypath(idx, "README.md") == 0);
    CHECK(git_index_write(idx) == 0);

    git_oid treeId;
    CHECK(git_index_write_tree(&treeId, idx) == 0);
    git_index_free(idx);

    git_tree *tree = nullptr;
    CHECK(git_tree_lookup(&tree, repo, &treeId) == 0);

    git_signature *sig = nullptr;
    CHECK(git_signature_now(&sig, "Test User", "test@example.com") == 0);

    git_oid commitId;
    CHECK(git_commit_create_v(&commitId, repo, "HEAD", sig, sig, nullptr, "Initial commit", tree, 0) == 0);

    git_signature_free(sig);
    git_tree_free(tree);
    git_repository_free(repo);
}

void testQGitErrorStdException()
{
    bool caughtAsStdException = false;
    try {
        throw QGitError("testFunc", -1, "boom");
    } catch (const std::exception &ex) {
        caughtAsStdException = true;
        CHECK(std::string(ex.what()) == "boom");
    }
    CHECK(caughtAsStdException);
}

void testRemoveSubmodulePathTraversal()
{
    QTemporaryDir tmpRoot;
    CHECK(tmpRoot.isValid());

    const QString repoPath = tmpRoot.filePath("repo");
    const QString victimPath = tmpRoot.filePath("victim-dir");
    const QString victimFile = victimPath + "/secret.txt";
    initRepoWithCommit(repoPath);
    writeFile(victimFile, "do not delete");

    // Register submodule "evil" in repo, then rewrite .gitmodules with a path traversal
    git_repository *repo = nullptr;
    CHECK(git_repository_open(&repo, repoPath.toUtf8().constData()) == 0);
    git_submodule *sm = nullptr;
    CHECK(git_submodule_add_setup(&sm, repo, "https://example.com/evil.git", "evil", 1) == 0);
    if (sm) git_submodule_free(sm);
    git_repository_free(repo);

    writeFile(repoPath + "/.gitmodules",
              "[submodule \"evil\"]\n\tpath = ../victim-dir\n\turl = https://example.com/evil.git\n");

    QGit git;
    git.setPath(QDir(repoPath));

    QGitError lastErr;
    QObject::connect(&git, &QGit::removeSubmoduleReply, [&](const QGitError &err) { lastErr = err; });
    git.removeSubmodule("../victim-dir", QGit::SubmoduleRemoveOption::RemoveWorkingDirectory);

    CHECK(lastErr.hasError());
    CHECK(QDir(victimPath).exists());
    CHECK(QFile::exists(victimFile));

    // Also test absolute path rejection
    lastErr = QGitError();
    git.removeSubmodule(victimPath, QGit::SubmoduleRemoveOption::RemoveWorkingDirectory);
    CHECK(lastErr.hasError());
    CHECK(QDir(victimPath).exists());
    CHECK(QFile::exists(victimFile));
}

void testStashAddressingByIndex()
{
    QTemporaryDir tmpRoot;
    CHECK(tmpRoot.isValid());
    const QString repoPath = tmpRoot.filePath("repo");
    initRepoWithCommit(repoPath);

    git_repository *repo = nullptr;
    CHECK(git_repository_open(&repo, repoPath.toUtf8().constData()) == 0);
    git_signature *sig = nullptr;
    CHECK(git_signature_now(&sig, "Test User", "test@example.com") == 0);

    // Stash 1 (will become stash@{1})
    writeFile(repoPath + "/README.md", "stash-older\n");
    git_oid oid1;
    CHECK(git_stash_save(&oid1, repo, sig, "dup-msg", GIT_STASH_DEFAULT) == 0);

    // Stash 2 (will become stash@{0})
    writeFile(repoPath + "/README.md", "stash-newer\n");
    git_oid oid2;
    CHECK(git_stash_save(&oid2, repo, sig, "dup-msg", GIT_STASH_DEFAULT) == 0);

    git_signature_free(sig);
    git_repository_free(repo);

    QGit git;
    git.setPath(QDir(repoPath));

    QGitError removeErr;
    QObject::connect(&git, &QGit::stashRemoveReply, [&](const QGitError &err) { removeErr = err; });
    // Remove stash@{1} (the older one) specifically
    git.stashRemove("stash@{1}");
    CHECK(!removeErr.hasError());

    // Remaining stash@{0} should be the newer one ("stash-newer")
    QGitError applyErr;
    QObject::connect(&git, &QGit::stashApplyReply, [&](const QGitError &err) { applyErr = err; });
    git.stashApply("stash@{0}");
    CHECK(!applyErr.hasError());

    QFile f(repoPath + "/README.md");
    CHECK(f.open(QIODevice::ReadOnly));
    CHECK(f.readAll() == "stash-newer\n");
}

void testArchiveExportZipAndTar()
{
    QTemporaryDir tmpRoot;
    CHECK(tmpRoot.isValid());
    const QString repoPath = tmpRoot.filePath("repo");
    initRepoWithCommit(repoPath);

    QGit git;
    git.setPath(QDir(repoPath));

    // 1. Valid ZIP export
    const QString zipOut = tmpRoot.filePath("out.zip");
    QString created;
    QGitError err;
    QObject::connect(&git, &QGit::exportArchiveReply, [&](const QString &path, const QGitError &e) {
        created = path;
        err = e;
    });
    git.exportArchive("HEAD", zipOut, "proj", "zip");
    CHECK(!err.hasError());
    CHECK(created == zipOut);
    CHECK(QFileInfo(zipOut).size() > 0);

    // 2. Valid TAR export
    const QString tarOut = tmpRoot.filePath("out.tar");
    git.exportArchive("HEAD", tarOut, "proj", "tar");
    CHECK(!err.hasError());
    CHECK(created == tarOut);
    CHECK(QFileInfo(tarOut).size() >= 1024);

    // 3. Unsplittable >100-byte filename in TAR should error, not silently truncate
    const QString longName = QString(120, QLatin1Char('a')) + ".txt";
    writeFile(repoPath + "/" + longName, "long");
    git_repository *repo = nullptr;
    CHECK(git_repository_open(&repo, repoPath.toUtf8().constData()) == 0);
    git_index *idx = nullptr;
    CHECK(git_repository_index(&idx, repo) == 0);
    CHECK(git_index_add_bypath(idx, longName.toUtf8().constData()) == 0);
    CHECK(git_index_write(idx) == 0);
    git_oid treeId;
    CHECK(git_index_write_tree(&treeId, idx) == 0);
    git_index_free(idx);
    git_tree *tree = nullptr;
    CHECK(git_tree_lookup(&tree, repo, &treeId) == 0);
    git_signature *sig = nullptr;
    CHECK(git_signature_now(&sig, "Test User", "test@example.com") == 0);
    git_oid headOid;
    CHECK(git_reference_name_to_id(&headOid, repo, "HEAD") == 0);
    git_commit *parent = nullptr;
    CHECK(git_commit_lookup(&parent, repo, &headOid) == 0);
    git_oid c2;
    CHECK(git_commit_create_v(&c2, repo, "HEAD", sig, sig, nullptr, "Long filename", tree, 1, parent) == 0);
    git_commit_free(parent);
    git_signature_free(sig);
    git_tree_free(tree);
    git_repository_free(repo);

    const QString badTarOut = tmpRoot.filePath("bad.tar");
    git.exportArchive("HEAD", badTarOut, "proj", "tar");
    CHECK(err.hasError());
    CHECK(!QFile::exists(badTarOut));
}

void testCleanSkipsSymlinksAndNestedRepos()
{
    QTemporaryDir tmpRoot;
    CHECK(tmpRoot.isValid());
    const QString repoPath = tmpRoot.filePath("repo");
    const QString outsideDir = tmpRoot.filePath("outside-empty");
    const QString nestedRepo = repoPath + "/nested-repo";
    initRepoWithCommit(repoPath);
    initRepoWithCommit(nestedRepo);
    CHECK(QDir().mkpath(outsideDir));

#ifndef Q_OS_WIN
    CHECK(QFile::link(outsideDir, repoPath + "/link-to-outside"));
#endif

    QGit git;
    git.setPath(QDir(repoPath));
    QGitError cleanErr;
    QObject::connect(&git, &QGit::cleanReply, [&](const QGitError &e) { cleanErr = e; });
    git.clean(QGit::CleanOption::IncludeIgnored | QGit::CleanOption::RemoveDirectories);

    CHECK(!cleanErr.hasError());
    CHECK(QDir(outsideDir).exists());
    CHECK(QDir(nestedRepo + "/.git").exists());
}

void testDiffLineAlignmentAndInlineRanges()
{
    // 1. Inserted line before modified line
    {
        const QVector<QByteArray> del = {"    foo(a);\n"};
        const QVector<QByteArray> add = {"    bar();\n", "    foo(a, b);\n"};
        const auto pairs = QGitDiffLineAlign::alignChangeBlock(del, add);
        CHECK(pairs.size() == 1);
        CHECK((pairs[0] == std::pair<int, int>{0, 1}));

        const QByteArray delStripped = QGitDiffLineAlign::stripLineEnding(del[0]);
        const QByteArray addStripped = QGitDiffLineAlign::stripLineEnding(add[1]);
        const auto ranges = QGitDiffLineAlign::computeChangedRanges(delStripped, addStripped, false);
        CHECK(ranges.size() == 1);
        CHECK(addStripped.mid(ranges[0].start, ranges[0].length) == ", b");
    }

    // 2. Deleted line between two modified lines
    {
        const QVector<QByteArray> del = {"    foo(a);\n", "    removed();\n", "    baz(x);\n"};
        const QVector<QByteArray> add = {"    foo(a, b);\n", "    baz(x, y);\n"};
        const auto pairs = QGitDiffLineAlign::alignChangeBlock(del, add);
        CHECK(pairs.size() == 2);
        CHECK((pairs[0] == std::pair<int, int>{0, 0}));
        CHECK((pairs[1] == std::pair<int, int>{2, 1}));
    }

    // 3. Indentation change does not mis-pair
    {
        const QVector<QByteArray> del = {"            foo();\n"};
        const QVector<QByteArray> add = {"            bar();\n", "    foo(1);\n"};
        const auto pairs = QGitDiffLineAlign::alignChangeBlock(del, add);
        CHECK(pairs.size() == 1);
        CHECK((pairs[0] == std::pair<int, int>{0, 1}));
    }

    // 4. LHS subject identifier tie-breaking
    {
        const QVector<QByteArray> del = {"    m_a = true;\n"};
        const QVector<QByteArray> add = {"    m_b = true;\n", "    m_a = false;\n"};
        const auto pairs = QGitDiffLineAlign::alignChangeBlock(del, add);
        CHECK(pairs.size() == 1);
        CHECK((pairs[0] == std::pair<int, int>{0, 1}));
    }
    {
        const QVector<QByteArray> del = {"    return x;\n"};
        const QVector<QByteArray> add = {"    return h;\n", "    return x * 2;\n"};
        const auto pairs = QGitDiffLineAlign::alignChangeBlock(del, add);
        CHECK(pairs.size() == 1);
        CHECK((pairs[0] == std::pair<int, int>{0, 1}));
    }

    // 5. Unrelated replacement stays unpaired
    {
        const QVector<QByteArray> del = {"return 0;\n"};
        const QVector<QByteArray> add = {"std::cout << \"hello world\" << std::endl;\n"};
        const auto pairs = QGitDiffLineAlign::alignChangeBlock(del, add);
        CHECK(pairs.isEmpty());
    }

    // 6. Long >250-char line with 4-byte UTF-8 emoji and small middle edit
    {
        const QByteArray prefix = QByteArray(140, 'a') + "\xF0\x9F\x9A\x80";
        const QByteArray suffix = QByteArray(140, 'z');
        const QByteArray oldLine = prefix + "old" + suffix;
        const QByteArray newLine = prefix + "new" + suffix;

        const auto ranges = QGitDiffLineAlign::computeChangedRanges(oldLine, newLine, false);
        CHECK(ranges.size() == 1);
        CHECK(ranges[0].start == static_cast<int>(prefix.size()));
        CHECK(ranges[0].length == 3);
        CHECK(newLine.mid(ranges[0].start, ranges[0].length) == "new");
    }
}

void testCommitDiffContentHunkAlignment()
{
    QTemporaryDir tmpRoot;
    CHECK(tmpRoot.isValid());
    const QString repoPath = tmpRoot.filePath("repo");
    initRepoWithCommit(repoPath);

    writeFile(repoPath + "/code.cpp",
              "void foo() {\n"
              "    if (a) {\n"
              "        doA();\n"
              "    }\n"
              "}\n"
              "\n"
              "void bar() {\n"
              "    if (b) {\n"
              "        doB();\n"
              "    }\n"
              "}\n");

    git_repository *repo = nullptr;
    CHECK(git_repository_open(&repo, repoPath.toUtf8().constData()) == 0);
    git_index *idx = nullptr;
    CHECK(git_repository_index(&idx, repo) == 0);
    CHECK(git_index_add_bypath(idx, "code.cpp") == 0);
    CHECK(git_index_write(idx) == 0);
    git_oid treeId;
    CHECK(git_index_write_tree(&treeId, idx) == 0);
    git_index_free(idx);
    git_tree *tree = nullptr;
    CHECK(git_tree_lookup(&tree, repo, &treeId) == 0);
    git_signature *sig = nullptr;
    CHECK(git_signature_now(&sig, "Test User", "test@example.com") == 0);
    git_oid headOid;
    CHECK(git_reference_name_to_id(&headOid, repo, "HEAD") == 0);
    git_commit *parent = nullptr;
    CHECK(git_commit_lookup(&parent, repo, &headOid) == 0);
    git_oid c1;
    CHECK(git_commit_create_v(&c1, repo, "HEAD", sig, sig, nullptr, "Add code.cpp", tree, 1, parent) == 0);
    git_commit_free(parent);
    git_tree_free(tree);

    writeFile(repoPath + "/code.cpp",
              "void foo() {\n"
              "    if (a) {\n"
              "        doA();\n"
              "    }\n"
              "    if (extra) {\n"
              "        doExtra();\n"
              "    }\n"
              "}\n"
              "\n"
              "void bar() {\n"
              "    if (b) {\n"
              "        doB();\n"
              "    }\n"
              "}\n");

    CHECK(git_repository_index(&idx, repo) == 0);
    CHECK(git_index_add_bypath(idx, "code.cpp") == 0);
    CHECK(git_index_write(idx) == 0);
    CHECK(git_index_write_tree(&treeId, idx) == 0);
    git_index_free(idx);
    CHECK(git_tree_lookup(&tree, repo, &treeId) == 0);
    CHECK(git_commit_lookup(&parent, repo, &c1) == 0);
    git_oid c2;
    CHECK(git_commit_create_v(&c2, repo, "HEAD", sig, sig, nullptr, "Add extra block", tree, 1, parent) == 0);
    git_commit_free(parent);
    git_signature_free(sig);
    git_tree_free(tree);
    git_repository_free(repo);

    char c1Str[GIT_OID_HEXSZ + 1] = {0};
    char c2Str[GIT_OID_HEXSZ + 1] = {0};
    git_oid_tostr(c1Str, sizeof(c1Str), &c1);
    git_oid_tostr(c2Str, sizeof(c2Str), &c2);

    QGit git;
    git.setPath(QDir(repoPath));
    QList<QGitDiffFile> diffFiles;
    QGitError diffErr;
    QObject::connect(&git, &QGit::commitDiffContentReply,
                     [&](const QString &, const QString &, const QList<QGitDiffFile> &files, const QGitError &e) {
                         diffFiles = files;
                         diffErr = e;
                     });
    git.commitDiffContent(QString::fromLatin1(c1Str), QString::fromLatin1(c2Str), {"code.cpp"}, 3, false);

    CHECK(!diffErr.hasError());
    CHECK(diffFiles.size() == 1);
    CHECK(!diffFiles[0].hunks().isEmpty());
    const auto &lines = diffFiles[0].hunks()[0].lines();
    bool sawAddedExtra = false;
    for (const auto &l : lines) {
        if (l.origin() == '+' && l.content().contains("if (extra)"))
            sawAddedExtra = true;
    }
    CHECK(sawAddedExtra);
}

void testPushLocalOnlyBranchAndSetUpstream()
{
    QTemporaryDir tmpRoot;
    CHECK(tmpRoot.isValid());
    const QString bareRemotePath = tmpRoot.filePath("remote.git");
    const QString repoPath = tmpRoot.filePath("local");

    git_repository *bareRepo = nullptr;
    CHECK(git_repository_init(&bareRepo, bareRemotePath.toUtf8().constData(), 1) == 0);
    git_repository_free(bareRepo);

    initRepoWithCommit(repoPath);

    QGit git;
    git.setPath(QDir(repoPath));
    git.addRemote("origin", bareRemotePath);

    const QString initialBranch = git.currentBranch();
    CHECK(!initialBranch.isEmpty());
    CHECK(git.hasCommitsToPush());

    // 1. Push initial branch with SetUpstream
    QGitError pushErr;
    QObject::connect(&git, &QGit::pushReply, [&](const QGitError &e) { pushErr = e; });
    git.push("origin", {initialBranch}, QGit::PushOption::SetUpstream);
    CHECK(!pushErr.hasError());
    CHECK(git.branchUpstream(initialBranch) == QStringLiteral("origin/") + initialBranch);
    CHECK(!git.hasCommitsToPush());

    // 2. Create a local-only branch from initialBranch (must not set bogus "." upstream)
    QGitError branchErr;
    QObject::connect(&git, &QGit::createLocalBranchReply, [&](const QGitError &e) { branchErr = e; });
    git.createLocalBranch("feature/local-only", initialBranch, QGit::BranchCreateOption::Checkout);
    CHECK(!branchErr.hasError());
    CHECK(git.branchUpstream("feature/local-only").isEmpty());
    CHECK(git.hasCommitsToPush());

    QGit::RepoStatusFlags statusFlags = QGit::RepoStatusFlag::None;
    QObject::connect(&git, &QGit::listBranchesAndTagsReply,
                     [&](const QList<QGitBranch> &, const QList<QGitTag> &,
                         const QList<QGitSubmodule> &, const QList<QGitWorktree> &,
                         QGit::RepoStatusFlags flags, const QGitError &) {
                         statusFlags = flags;
                     });
    git.listBranchesAndTags();
    CHECK(statusFlags.testFlag(QGit::RepoStatusFlag::HasRemotes));
    CHECK(statusFlags.testFlag(QGit::RepoStatusFlag::HasCommitsToPush));

    // 3. Push local-only branch with SetUpstream
    pushErr = QGitError();
    git.push("origin", {"feature/local-only"}, QGit::PushOption::SetUpstream);
    CHECK(!pushErr.hasError());
    CHECK(git.branchUpstream("feature/local-only") == QStringLiteral("origin/feature/local-only"));
    CHECK(!git.hasCommitsToPush());

    // Verify ref exists in bare remote
    bareRepo = nullptr;
    CHECK(git_repository_open(&bareRepo, bareRemotePath.toUtf8().constData()) == 0);
    git_reference *remoteRef = nullptr;
    CHECK(git_reference_lookup(&remoteRef, bareRepo, "refs/heads/feature/local-only") == 0);
    git_reference_free(remoteRef);
    git_repository_free(bareRepo);

    // 4. Create another local branch and push WITHOUT SetUpstream
    git.createLocalBranch("feature/no-upstream", initialBranch, QGit::BranchCreateOption::Checkout);
    CHECK(!branchErr.hasError());
    CHECK(git.hasCommitsToPush());

    pushErr = QGitError();
    git.push("origin", {"feature/no-upstream"}, QGit::PushOption::None);
    CHECK(!pushErr.hasError());
    CHECK(git.branchUpstream("feature/no-upstream").isEmpty());
    CHECK(!git.hasCommitsToPush());

    bareRepo = nullptr;
    CHECK(git_repository_open(&bareRepo, bareRemotePath.toUtf8().constData()) == 0);
    remoteRef = nullptr;
    CHECK(git_reference_lookup(&remoteRef, bareRepo, "refs/heads/feature/no-upstream") == 0);
    git_reference_free(remoteRef);
    git_repository_free(bareRepo);
}

} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    git_libgit2_init();

    auto runTest = [](const char *name, void (*fn)()) {
        std::cout << "[RUN ] " << name << std::endl;
        fn();
        std::cout << "[DONE] " << name << std::endl;
    };

    runTest("testQGitErrorStdException", testQGitErrorStdException);
    runTest("testRemoveSubmodulePathTraversal", testRemoveSubmodulePathTraversal);
    runTest("testStashAddressingByIndex", testStashAddressingByIndex);
    runTest("testArchiveExportZipAndTar", testArchiveExportZipAndTar);
    runTest("testCleanSkipsSymlinksAndNestedRepos", testCleanSkipsSymlinksAndNestedRepos);
    runTest("testDiffLineAlignmentAndInlineRanges", testDiffLineAlignmentAndInlineRanges);
    runTest("testCommitDiffContentHunkAlignment", testCommitDiffContentHunkAlignment);
    runTest("testPushLocalOnlyBranchAndSetUpstream", testPushLocalOnlyBranchAndSetUpstream);

    git_libgit2_shutdown();
    return g_failures == 0 ? 0 : 1;
}
