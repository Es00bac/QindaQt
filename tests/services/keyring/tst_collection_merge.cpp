// SPDX-License-Identifier: GPL-3.0-or-later
// ADR-0467 automatic merge on private temporary directories only. Every
// password, label and secret here is a synthetic constant.
#include "collection_repository.h"
#include <QDir>
#include <QFile>
#include <QRegularExpression>
#include <QTemporaryDir>
#include <QtTest>
#include <sys/stat.h>
#include <cstring>
using namespace qindaqt::keyring;
using namespace qindaqt::keyring::service;
namespace {
std::span<const unsigned char> pw(const char *text) {
    return {reinterpret_cast<const unsigned char *>(text), std::strlen(text)};
}
constexpr auto DefaultPassword = "synthetic-default-password";
constexpr auto OtherPassword = "synthetic-other-password";
Item makeItem(const std::string &id, const std::string &label, const std::string &secret,
              Attributes attributes = {{"service", "fixture"}}) {
    Item item;
    item.id = id;
    item.metadata = {label, "text/plain", "merge-test", 5, 6};
    item.attributes = std::move(attributes);
    item.secret = SecureBuffer(secret.size());
    std::memcpy(item.secret.bytes().data(), secret.data(), secret.size());
    return item;
}
// KDF admission keeps a 500 ms gap between create/unlock/rekey calls.
void kdfGap() { QTest::qWait(560); }
QByteArray slurp(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
unsigned permissions(const QString &path) {
    struct stat info{};
    return ::stat(path.toLocal8Bit().constData(), &info) == 0 ? (info.st_mode & 07777) : 0;
}
std::string secretOf(CollectionRepository &repo, const QString &collection, const std::string &label) {
    for (const auto &id : repo.search(collection, {}).ids) {
        const auto *item = repo.item(collection, QString::fromStdString(id));
        if (item && item->metadata.label == label)
            return std::string(reinterpret_cast<const char *>(item->secret.bytes().data()), item->secret.size());
    }
    return "<missing>";
}
}
class CollectionMergeTest final : public QObject {
    Q_OBJECT
    std::unique_ptr<QTemporaryDir> temp;
    std::unique_ptr<CollectionRepository> repo;
    QString storage() const { return temp->filePath("data/qindaqt/keyring"); }
    QString backups() const { return temp->filePath("data/qindaqt/keyring-backups"); }
    void open(const QString &backupRoot) { repo = std::make_unique<CollectionRepository>(storage(), backupRoot); }
    QStringList snapshots() const { return QDir(backups()).entryList(QDir::Dirs | QDir::NoDotAndDotDot); }
private Q_SLOTS:
    void init() { temp = std::make_unique<QTemporaryDir>(); QVERIFY(temp->isValid()); open(backups()); }
    void cleanup() { repo.reset(); QFile::setPermissions(temp->filePath("ro"), QFileDevice::ReadOwner | QFileDevice::WriteOwner | QFileDevice::ExeOwner); temp.reset(); }

    void mergeWritesPrivateBackupThenRetiresSource() {
        QCOMPARE(repo->create("Login", "default", pw(DefaultPassword)), QString("login"));
        QVERIFY(repo->put("login", makeItem("keep", "kept", "kept-secret")));
        kdfGap();
        const auto other = repo->create("Other", "", pw(OtherPassword));
        QVERIFY(repo->put(other, makeItem("moved", "moved", "moved-secret", {{"service", "other"}})));
        const auto sourceFile = slurp(storage() + "/" + other + ".qkr");
        const auto catalogBefore = slurp(storage() + "/catalog.json");
        QVERIFY(!sourceFile.isEmpty());

        QCOMPARE(repo->mergeUnlocked(), QStringList{other});

        QCOMPARE(snapshots().size(), 1);
        QVERIFY2(QRegularExpression("^\\d{8}T\\d{6}Z(-\\d+)?$").match(snapshots().first()).hasMatch(), qPrintable(snapshots().first()));
        const auto snapshot = backups() + "/" + snapshots().first();
        QStringList expectedFiles{"catalog.json", other + ".qkr"};
        expectedFiles.sort();
        QCOMPARE(QDir(snapshot).entryList(QDir::Files | QDir::Hidden | QDir::NoDotAndDotDot, QDir::Name), expectedFiles);
        QCOMPARE(slurp(snapshot + "/" + other + ".qkr"), sourceFile);
        QCOMPARE(slurp(snapshot + "/catalog.json"), catalogBefore);
        QCOMPARE(permissions(backups()), 0700u);
        QCOMPARE(permissions(snapshot), 0700u);
        QCOMPARE(permissions(snapshot + "/catalog.json"), 0600u);
        QCOMPARE(permissions(snapshot + "/" + other + ".qkr"), 0600u);

        QVERIFY(!repo->find(other));
        QVERIFY(!QFile::exists(storage() + "/" + other + ".qkr"));
        QCOMPARE(repo->search("login", {}).ids.size(), size_t(2));
        QCOMPARE(secretOf(*repo, "login", "kept"), std::string("kept-secret"));
        QCOMPARE(secretOf(*repo, "login", "moved"), std::string("moved-secret"));
        // The plaintext never reaches the backup tree.
        QVERIFY(!slurp(snapshot + "/" + other + ".qkr").contains("moved-secret"));
    }
    void clashingItemIdsReceiveFreshIdsInsteadOfRefusing() {
        repo->create("Login", "default", pw(DefaultPassword));
        QVERIFY(repo->put("login", makeItem("same", "label-default", "secret-default")));
        kdfGap();
        const auto other = repo->create("Other", "", pw(OtherPassword));
        QVERIFY(repo->put(other, makeItem("same", "label-other", "secret-other")));
        QCOMPARE(repo->mergeUnlocked(), QStringList{other});
        QCOMPARE(repo->search("login", {}).ids.size(), size_t(2));
        QCOMPARE(secretOf(*repo, "login", "label-default"), std::string("secret-default"));
        QCOMPARE(secretOf(*repo, "login", "label-other"), std::string("secret-other"));
        QCOMPARE(repo->item("login", "same")->metadata.label, std::string("label-default"));
    }
    void aliasesPointingAtTheSourceMoveToTheDefault() {
        repo->create("Login", "default", pw(DefaultPassword));
        kdfGap();
        const auto other = repo->create("Other", "legacy-alias", pw(OtherPassword));
        repo->setAlias("second-alias", other);
        QVERIFY(repo->put(other, makeItem("moved", "moved", "moved-secret")));
        QCOMPARE(repo->mergeUnlocked(), QStringList{other});
        QCOMPARE(repo->alias("legacy-alias"), QString("login"));
        QCOMPARE(repo->alias("second-alias"), QString("login"));
        QCOMPARE(repo->alias("default"), QString("login"));
        repo.reset();
        open(backups());
        QCOMPARE(repo->alias("legacy-alias"), QString("login"));
        QVERIFY(!repo->find(other));
        QCOMPARE(repo->names(), (QStringList{"login", "session"}));
    }
    void retryRecognisesIdenticalItemsByContentNotId() {
        repo->create("Login", "default", pw(DefaultPassword));
        // An interrupted earlier merge already copied the first item under a fresh
        // ID and the second under its own ID before the source was retired.
        QVERIFY(repo->put("login", makeItem("fresh-id-from-earlier-run", "first", "first-secret")));
        QVERIFY(repo->put("login", makeItem("second", "second", "second-secret")));
        kdfGap();
        const auto other = repo->create("Other", "", pw(OtherPassword));
        QVERIFY(repo->put(other, makeItem("first", "first", "first-secret")));
        QVERIFY(repo->put(other, makeItem("second", "second", "second-secret")));
        QVERIFY(repo->put(other, makeItem("third", "third", "third-secret", {{"service", "third"}})));
        QCOMPARE(repo->mergeUnlocked(), QStringList{other});
        QCOMPARE(repo->search("login", {}).ids.size(), size_t(3));
        // Merging identical content again adds nothing.
        kdfGap();
        const auto again = repo->create("Again", "", pw(OtherPassword));
        QVERIFY(repo->put(again, makeItem("zzz", "third", "third-secret", {{"service", "third"}})));
        QCOMPARE(repo->mergeUnlocked(), QStringList{again});
        QCOMPARE(repo->search("login", {}).ids.size(), size_t(3));
    }
    void backupFailurePreventsTheMerge() {
        // The backup root's parent is not writable, so its tree cannot be created.
        QVERIFY(QDir().mkpath(temp->filePath("ro")));
        QVERIFY(QFile::setPermissions(temp->filePath("ro"), QFileDevice::ReadOwner | QFileDevice::ExeOwner));
        repo.reset();
        open(temp->filePath("ro/keyring-backups"));
        repo->create("Login", "default", pw(DefaultPassword));
        QVERIFY(repo->put("login", makeItem("keep", "kept", "kept-secret")));
        kdfGap();
        const auto other = repo->create("Other", "", pw(OtherPassword));
        QVERIFY(repo->put(other, makeItem("moved", "moved", "moved-secret")));
        const auto sourceFile = slurp(storage() + "/" + other + ".qkr");
        const auto catalog = slurp(storage() + "/catalog.json");
        const auto targetFile = slurp(storage() + "/login.qkr");
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, repo->mergeUnlocked());
        QVERIFY(repo->find(other));
        QCOMPARE(repo->search(other, {}).ids.size(), size_t(1));
        QCOMPARE(repo->search("login", {}).ids.size(), size_t(1));
        QCOMPARE(slurp(storage() + "/" + other + ".qkr"), sourceFile);
        QCOMPARE(slurp(storage() + "/catalog.json"), catalog);
        QCOMPARE(slurp(storage() + "/login.qkr"), targetFile);
        QVERIFY(!QDir(temp->filePath("ro/keyring-backups")).exists());
    }
    void noBackupRootMeansNoAutomaticMerge() {
        repo.reset();
        open({});
        repo->create("Login", "default", pw(DefaultPassword));
        kdfGap();
        const auto other = repo->create("Other", "", pw(OtherPassword));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, repo->mergeUnlocked());
        QVERIFY(repo->find(other));
    }
    void lockedCollectionsAreNeverMergedAndNoBackupIsWritten() {
        repo->create("Login", "default", pw(DefaultPassword));
        kdfGap();
        const auto other = repo->create("Other", "", pw(OtherPassword));
        QVERIFY(repo->put(other, makeItem("moved", "moved", "moved-secret")));
        repo->lock(other);
        QVERIFY(repo->mergeUnlocked().isEmpty());
        QVERIFY(snapshots().isEmpty());
        repo->lock("login");
        kdfGap();
        QVERIFY(repo->unlock(other, pw(OtherPassword)));
        QVERIFY(repo->mergeUnlocked().isEmpty()); // The default is still locked.
        kdfGap();
        QVERIFY(repo->unlock("login", pw(DefaultPassword)));
        QCOMPARE(repo->mergeUnlocked(), QStringList{other});
        QCOMPARE(secretOf(*repo, "login", "moved"), std::string("moved-secret"));
    }
    void explicitConsolidationKeepsItsStrictAdr0346Rules() {
        repo->create("Login", "default", pw(DefaultPassword));
        QVERIFY(repo->put("login", makeItem("same", "a", "secret-a")));
        kdfGap();
        const auto other = repo->create("Other", "", pw(OtherPassword));
        QVERIFY(repo->put(other, makeItem("same", "b", "secret-b")));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, repo->consolidate("login", {other}));
        repo->setAlias("pinned", other);
        QVERIFY(repo->put(other, makeItem("same", "a", "secret-a")));
        QVERIFY_THROWS_EXCEPTION(std::runtime_error, repo->consolidate("login", {other}));
        QVERIFY(repo->find(other));
        QVERIFY(snapshots().isEmpty());
    }
    void explicitConsolidationStillCopiesThenRetiresUnaliasedSources() {
        repo->create("Login", "default", pw(DefaultPassword));
        QVERIFY(repo->put("login", makeItem("existing", "existing", "original")));
        kdfGap();
        const auto imported = repo->create("Imported", "", pw(OtherPassword));
        QVERIFY(repo->put(imported, makeItem("first", "first", "first-secret", {{"source", "one"}})));
        QVERIFY(repo->put(imported, makeItem("second", "second", "second-secret", {{"source", "two"}})));
        kdfGap();
        const auto empty = repo->create("Empty", "", pw(OtherPassword));
        QCOMPARE(repo->consolidate("login", {imported, empty}), 2u);
        QCOMPARE(repo->names(), (QStringList{"login", "session"}));
        QCOMPARE(repo->search("login", {}).ids.size(), size_t(3));
        QVERIFY(snapshots().isEmpty()); // The explicit operation writes no automatic backup.
    }
    void unlockOutcomesDistinguishRejectionFromUnavailability() {
        repo->create("Login", "default", pw(DefaultPassword));
        repo->lock("login");
        kdfGap();
        QVERIFY(repo->kdfReady());
        QCOMPARE(repo->tryUnlock("login", pw("wrong")), UnlockResult::Rejected);
        QVERIFY(repo->locked("login"));
        kdfGap();
        // Only an authentication failure is a rejection; none of these reach the store.
        QCOMPARE(repo->tryUnlock("login", {}), UnlockResult::Unavailable);
        QCOMPARE(repo->tryUnlock("missing", pw("x")), UnlockResult::Unavailable);
        QCOMPARE(repo->tryUnlock("login", pw(DefaultPassword)), UnlockResult::Unlocked);
    }
};
QTEST_GUILESS_MAIN(CollectionMergeTest)
#include "tst_collection_merge.moc"
