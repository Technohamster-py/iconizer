#include "services/collectionstore.h"
#include "models/iconfiltermodel.h"
#include "models/iconmodel.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QStandardItemModel>
#include <QTemporaryDir>
#include <QUrl>
#include <QDebug>

#define CHECK(condition) do { if (!(condition)) { qCritical() << "Failed at line" << __LINE__ << #condition; return 1; } } while (false)

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    QTemporaryDir temporary;
    CHECK(temporary.isValid());
    QDir directory(temporary.path());
    CHECK(directory.mkdir("custom-icons"));
    QStringList sources;
    for (const auto& name : {"one.svg", "two.ico"}) {
        QFile file(directory.filePath(QString("custom-icons/") + name));
        CHECK(file.open(QIODevice::WriteOnly));
        file.write("test");
        file.close();
        sources.append(QUrl::fromLocalFile(file.fileName()).toString());
    }
    CollectionStore store(temporary.path());
    CHECK(store.names() == QStringList{QStringLiteral("Избранные")});
    CHECK(!store.remove(QStringLiteral("Избранные")));
    CHECK(store.create(" Work "));
    CHECK(store.create("Other"));
    CHECK(!store.create("work"));
    CHECK(!store.create("   "));
    CHECK(store.addIcons(sources, {QStringLiteral("Избранные"), "Work"}));
    CHECK(store.addIcons(sources, {"Work"}));
    CHECK(store.contains("Work", sources[0]));
    CHECK(store.contains(QStringLiteral("Избранные"), sources[1]));
    CHECK(!store.addIcons({sources[0], "qrc:/builtin.svg"}, {"Other"}));
    CHECK(!store.contains("Other", sources[0]));
    CHECK(!store.addIcons(sources, {"Unknown"}));

    QStandardItemModel icons;
    for (const auto& source : sources) {
        auto* item = new QStandardItem;
        item->setData(source, IconModel::SourceRole);
        item->setData(false, IconModel::BuiltinRole);
        icons.appendRow(item);
    }
    IconFilterModel filtered;
    filtered.setSourceModel(&icons);
    filtered.setBuiltin(false);
    filtered.setCollectionStore(&store);
    CHECK(filtered.rowCount() == 2);
    filtered.setCollection("Other");
    CHECK(filtered.rowCount() == 0);
    CHECK(store.addIcons({sources[0]}, {"Other"}));
    CHECK(filtered.rowCount() == 1);
    CHECK(filtered.sourceAt(0) == sources[0]);
    CHECK(store.removeIcons({sources[0]}, "Other"));
    CHECK(filtered.rowCount() == 0);
    CHECK(store.remove("Other"));
    CHECK(QFile::exists(QUrl(sources[0]).toLocalFile()));
    CollectionStore restored(temporary.path());
    CHECK(restored.contains("Work", sources[0]));
    CHECK(restored.contains(QStringLiteral("Избранные"), sources[0]));
    QFile json(directory.filePath("collections.json"));
    CHECK(json.open(QIODevice::ReadOnly));
    const auto bytes = json.readAll();
    CHECK(!bytes.contains("file:"));
    CHECK(bytes.count("one.svg") == 2); // one membership per collection
    json.close();
    CHECK(json.open(QIODevice::WriteOnly | QIODevice::Truncate));
    json.write("broken json");
    json.close();
    CollectionStore damaged(temporary.path());
    CHECK(!damaged.lastError().isEmpty());
    CHECK(!damaged.create("New"));
    CHECK(json.open(QIODevice::ReadOnly));
    CHECK(json.readAll() == "broken json");
    CollectionStore unwritable(directory.filePath("nonexistent"));
    CHECK(!unwritable.create("Unsaved"));
    CHECK(!unwritable.names().contains("Unsaved"));
    qInfo() << "PASS: memberships, filtering, persistence, protected collection, validation, failed writes";
}
