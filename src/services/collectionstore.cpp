#include "collectionstore.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSaveFile>
#include <QUrl>

namespace {
const QString favorites = QStringLiteral("Избранные");
bool validFileName(const QString& name) {
    return !name.isEmpty() && name != "." && name != ".."
        && !name.contains('/') && !name.contains('\\');
}
}

CollectionStore::CollectionStore(const QString& applicationDirectory, QObject* parent)
    : QObject(parent), m_directory(applicationDirectory)
{
    m_collections.insert(favorites, {});
    QFile file(QDir(m_directory).filePath("collections.json"));
    if (!file.exists()) {
        commit(m_collections);
        return;
    }
    auto invalid = [this] {
        m_readOnly = true;
        fail(QStringLiteral("Не удалось прочитать collections.json. Файл сохранён без изменений."));
    };
    if (!file.open(QIODevice::ReadOnly))
    {
        invalid();
        return;
    }
    QJsonParseError error;
    const auto document = QJsonDocument::fromJson(file.readAll(), &error);
    const auto object = document.object();
    if (error.error != QJsonParseError::NoError || object.value("version").toInt() != 1
        || !object.value("collections").isArray()) { invalid(); return; }
    QMap<QString, QStringList> loaded;
    for (const auto& entry : object.value("collections").toArray()) {
        const auto item = entry.toObject();
        const auto name = item.value("name").toString().trimmed();
        if (name.isEmpty() || loaded.contains(name) || !item.value("icons").isArray()) {
            invalid(); return;
        }
        QStringList icons;
        for (const auto& icon : item.value("icons").toArray()) {
            if (!icon.isString() || !validFileName(icon.toString())) { invalid(); return; }
            if (!icons.contains(icon.toString())) icons.append(icon.toString());
        }
        loaded.insert(name, icons);
    }
    if (!loaded.contains(favorites)) loaded.insert(favorites, {});
    m_collections = loaded;
}

QStringList CollectionStore::names() const {
    auto result = m_collections.keys();
    result.removeAll(favorites);
    result.prepend(favorites);
    return result;
}

QString CollectionStore::fileName(const QString& source) const {
    const QUrl url(source);
    if (!url.isLocalFile()) return {};
    const QFileInfo file(url.toLocalFile());
    const QDir custom(QDir(m_directory).filePath("custom-icons"));
    if (!file.isFile() || file.canonicalPath() != custom.canonicalPath()) return {};
    const auto extension = file.suffix().toLower();
    if (extension != "svg" && extension != "ico") return {};
    return file.fileName();
}

bool CollectionStore::contains(const QString& collection, const QString& source) const {
    const auto name = fileName(source);
    return !name.isEmpty() && m_collections.value(collection).contains(name);
}

bool CollectionStore::fail(const QString& message) {
    m_error = message;
    emit errorOccurred(message);
    return false;
}

bool CollectionStore::commit(const QMap<QString, QStringList>& collections) {
    if (m_readOnly) return fail(QStringLiteral("Исправьте collections.json и перезапустите приложение."));
    QJsonArray entries;
    for (auto it = collections.cbegin(); it != collections.cend(); ++it)
        entries.append(QJsonObject{{"name", it.key()}, {"icons", QJsonArray::fromStringList(it.value())}});
    QSaveFile file(QDir(m_directory).filePath("collections.json"));
    const auto bytes = QJsonDocument(QJsonObject{{"version", 1}, {"collections", entries}}).toJson();
    if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size() || !file.commit())
        return fail(QStringLiteral("Не удалось сохранить collections.json: %1").arg(file.errorString()));
    m_collections = collections;
    emit changed();
    return true;
}

bool CollectionStore::create(const QString& value) {
    const auto name = value.trimmed();
    if (name.isEmpty() || name.size() > 80)
        return fail(QStringLiteral("Введите название коллекции от 1 до 80 символов."));
    for (const auto& existing : names())
        if (existing.compare(name, Qt::CaseInsensitive) == 0)
            return fail(QStringLiteral("Коллекция с таким названием уже существует."));
    auto next = m_collections;
    next.insert(name, {});
    return commit(next);
}

bool CollectionStore::remove(const QString& name) {
    if (name == favorites) return fail(QStringLiteral("Коллекцию «Избранные» нельзя удалить."));
    if (!m_collections.contains(name)) return fail(QStringLiteral("Коллекция не найдена."));
    auto next = m_collections;
    next.remove(name);
    return commit(next);
}

bool CollectionStore::addIcons(const QStringList& sources, const QStringList& collections) {
    auto next = m_collections;
    for (const auto& collection : collections) {
        if (!next.contains(collection)) return fail(QStringLiteral("Коллекция не найдена."));
        for (const auto& source : sources) {
            const auto name = fileName(source);
            if (name.isEmpty()) return fail(QStringLiteral("Выберите существующие пользовательские иконки."));
            if (!next[collection].contains(name)) next[collection].append(name);
        }
    }
    return commit(next);
}

bool CollectionStore::removeIcons(const QStringList& sources, const QString& collection) {
    if (!m_collections.contains(collection)) return fail(QStringLiteral("Коллекция не найдена."));
    auto next = m_collections;
    for (const auto& source : sources) next[collection].removeAll(fileName(source));
    return commit(next);
}

QStringList CollectionStore::iconPaths(const QString& collection) const {
    QStringList result;
    const QDir custom(QDir(m_directory).filePath("custom-icons"));
    for (const auto& name : m_collections.value(collection)) {
        const auto path = custom.absoluteFilePath(name);
        if (!fileName(QUrl::fromLocalFile(path).toString()).isEmpty()) result.append(path);
    }
    return result;
}
