// SPDX-License-Identifier: GPL-3.0-or-later
// Test-only: writes synthetic persistent collections into an EXPLICIT private
// storage directory through the public one-time import catalog, so daemon tests
// can start with several collections now that CreateCollection returns only the
// default one (ADR-0467). Never run it against a real keyring directory.
//
// stdin JSON: {"collections":[{"id","label","password","items":[{"id","label",
// "attributes":{...},"secret"}]}],"aliases":{"default":"login"}}
#include <qindaqt/services/keyring/collection_import.h>
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <map>
using namespace qindaqt::keyring;
namespace {
class FixturePasswords final : public CollectionImportPasswords {
public:
    std::map<QString, QByteArray> values;
    ImportPassword take(const QString &id, const QString &, bool) override {
        const auto found = values.find(id);
        if (found == values.end()) return {CollectionImportError::Unavailable, SecureBuffer{}};
        SecureBuffer password(static_cast<std::size_t>(found->second.size()));
        std::copy(found->second.begin(), found->second.end(), password.bytes().begin());
        return {CollectionImportError::None, std::move(password)};
    }
};
}
int main(int argc, char **argv) {
    QCoreApplication application(argc, argv);
    if (argc != 2) return 2;
    QFile input;
    if (!input.open(stdin, QIODevice::ReadOnly)) return 2;
    const auto document = QJsonDocument::fromJson(input.readAll());
    if (!document.isObject()) return 2;
    CollectionImportBatch batch;
    FixturePasswords passwords;
    for (const auto &entry : document.object().value("collections").toArray()) {
        const auto source = entry.toObject();
        CollectionImportRecord record;
        record.id = source.value("id").toString();
        record.label = source.value("label").toString();
        record.sourceKind = "secret-service";
        record.sourceId = "/fixture/" + record.id;
        record.created = record.modified = 1;
        passwords.values[record.id] = source.value("password").toString().toUtf8();
        for (const auto &itemValue : source.value("items").toArray()) {
            const auto fields = itemValue.toObject();
            Item item;
            item.id = fields.value("id").toString().toStdString();
            item.metadata = {fields.value("label").toString().toStdString(), "text/plain", "seed-fixture", 1, 1};
            const auto attributes = fields.value("attributes").toObject();
            for (auto i = attributes.begin(); i != attributes.end(); ++i)
                item.attributes.emplace(i.key().toStdString(), i.value().toString().toStdString());
            const auto secret = fields.value("secret").toString().toUtf8();
            item.secret = SecureBuffer(static_cast<std::size_t>(secret.size()));
            std::copy(secret.begin(), secret.end(), item.secret.bytes().begin());
            record.items.push_back(std::move(item));
        }
        batch.collections.push_back(std::move(record));
    }
    const auto aliases = document.object().value("aliases").toObject();
    for (auto i = aliases.begin(); i != aliases.end(); ++i) batch.aliases.insert(i.key(), i.value().toString());
    try {
        // Fast KDF keeps fixtures quick; the daemon honours the parameters stored in each file.
        const auto catalog = openCollectionImportCatalog(QString::fromLocal8Bit(argv[1]), KdfParameters{8192, 1, 1});
        const auto receipt = catalog->commit(std::move(batch), passwords, [] { return true; });
        return receipt.error == CollectionImportError::None ? 0 : 3;
    } catch (const std::exception &) {
        return 4;
    }
}
