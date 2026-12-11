#include "windowscontextmenu.h"
#include "collectionstore.h"
#include "foldericoninstaller.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QStandardPaths>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#endif

namespace {
const QString favorites = QStringLiteral("Избранные");
}

WindowsContextMenu::WindowsContextMenu(CollectionStore* collections, QObject* parent)
    : QObject(parent), m_collections(collections)
{
    m_enabled = m_settings.value("explorer/enabled", false).toBool();
    m_selected = m_settings.value("explorer/collections").toStringList();
    m_selected.removeAll(favorites);
    m_selected.removeDuplicates();
    m_selected = m_selected.mid(0, 4);
    for (const auto& name : QStringList(m_selected))
        if (!collections->names().contains(name)) m_selected.removeAll(name);
    connect(collections, &CollectionStore::changed, this, [this] {
        auto selected = m_selected;
        for (const auto& name : m_selected)
            if (!m_collections->names().contains(name)) selected.removeAll(name);
        if (selected != m_selected) setSelectedCollections(selected);
        else if (m_enabled) refresh();
    });
}

bool WindowsContextMenu::supported() const {
#ifdef Q_OS_WIN
    return true;
#else
    return false;
#endif
}

bool WindowsContextMenu::fail(const QString& message) {
    m_error = message;
    emit changed();
    emit errorOccurred(message);
    return false;
}

void WindowsContextMenu::setEnabled(bool enabled) {
    if (enabled == m_enabled) return;
    if (!supported()) { fail(QStringLiteral("Интеграция доступна только в Windows.")); return; }
    m_enabled = enabled;
    if (!refresh()) { m_enabled = !enabled; emit changed(); return; }
    m_settings.setValue("explorer/enabled", enabled);
    m_settings.sync();
    emit changed();
}

void WindowsContextMenu::setSelectedCollections(const QStringList& names) {
    QStringList selected;
    for (const auto& name : names) {
        if (name != favorites && m_collections->names().contains(name) && !selected.contains(name))
            selected.append(name);
    }
    if (selected.size() > 4) {
        fail(QStringLiteral("Можно выбрать не больше четырёх коллекций помимо избранного."));
        return;
    }
    if (selected == m_selected) return;
    const auto previous = m_selected;
    m_selected = selected;
    if (m_enabled && !refresh()) { m_selected = previous; emit changed(); return; }
    m_settings.setValue("explorer/collections", selected);
    m_settings.sync();
    emit changed();
}

QVariantList WindowsContextMenu::menuCollections() const {
    QStringList names{favorites};
    for (const auto& name : m_selected)
        if (names.size() < 5 && name != favorites && m_collections->names().contains(name)
            && !names.contains(name)) names.append(name);
    QVariantList result;
    for (const auto& name : names) {
        QVariantList icons;
        for (const auto& path : m_collections->iconPaths(name)) {
            if (icons.size() == 15) break;
            icons.append(QVariantMap{{"name", QFileInfo(path).completeBaseName()}, {"source", path}});
        }
        result.append(QVariantMap{{"name", name}, {"icons", icons}});
    }
    return result;
}

QString WindowsContextMenu::command(const QString& executable, const QString& icon) {
    // Append a dot component so a trailing directory backslash cannot escape
    // the closing quote in the Windows command line. No command shell is used.
    return QStringLiteral("\"%1\" --apply-folder-icon \"%2\" \"%3\"")
        .arg(QDir::toNativeSeparators(executable), QDir::toNativeSeparators(icon), QStringLiteral("%1\\."));
}

bool WindowsContextMenu::refresh() {
    if (!supported()) return fail(QStringLiteral("Интеграция доступна только в Windows."));
    QSettings registry(QStringLiteral("HKEY_CURRENT_USER\\Software\\Classes\\Directory\\shell"),
                       QSettings::NativeFormat);
    if (!m_enabled) {
        registry.remove("Iconizer");
        registry.sync();
        if (registry.status() != QSettings::NoError)
            return fail(QStringLiteral("Не удалось удалить меню Iconizer из реестра."));
    } else {
        // Convert before publishing commands, so Explorer never references a raw SVG.
        const QString cache = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation)
                              + "/explorer-icons";
        if (!QDir().mkpath(cache)) return fail(QStringLiteral("Не удалось создать кэш ICO."));
        auto menu = menuCollections();
        FolderIconInstaller converter;
        QString conversionError;
        connect(&converter, &FolderIconInstaller::installationError, this,
                [&conversionError](const QString& error) { conversionError = error; });
        for (auto& collectionValue : menu) {
            auto collection = collectionValue.toMap();
            auto icons = collection.value("icons").toList();
            for (auto& iconValue : icons) {
                auto icon = iconValue.toMap();
                QFile source(icon.value("source").toString());
                if (!source.open(QIODevice::ReadOnly))
                    return fail(QStringLiteral("Не удалось прочитать %1").arg(source.fileName()));
                const auto hash = QCryptographicHash::hash(source.readAll(), QCryptographicHash::Sha256).toHex();
                const QString ico = cache + '/' + QString::fromLatin1(hash) + ".ico";
                if (!QFile::exists(ico) && !converter.createIco(source.fileName(), ico))
                    return fail(conversionError);
                icon.insert("ico", ico);
                iconValue = icon;
            }
            collection.insert("icons", icons);
            collectionValue = collection;
        }
        const QString executable = QCoreApplication::applicationFilePath();
        registry.remove("Iconizer");
        registry.setValue("Iconizer/MUIVerb", QStringLiteral("Изменить иконку папки"));
        registry.setValue("Iconizer/Icon", QStringLiteral("\"%1\",0").arg(QDir::toNativeSeparators(executable)));
        registry.setValue("Iconizer/SubCommands", QStringLiteral(""));
        registry.setValue("Iconizer/MultiSelectModel", "Single");
        int collectionIndex = 0;
        for (const auto& collectionValue : menu) {
            const auto collection = collectionValue.toMap();
            const QString base = QStringLiteral("Iconizer/shell/c%1/").arg(collectionIndex++);
            registry.setValue(base + "MUIVerb", collection.value("name").toString().replace('&', "&&"));
            registry.setValue(base + "SubCommands", QStringLiteral(""));
            int iconIndex = 0;
            for (const auto& iconValue : collection.value("icons").toList()) {
                const auto icon = iconValue.toMap();
                const QString key = base + QStringLiteral("shell/i%1/").arg(iconIndex++, 2, 10, QChar('0'));
                const auto path = icon.value("ico").toString();
                registry.setValue(key + "MUIVerb", icon.value("name").toString().replace('&', "&&"));
                registry.setValue(key + "Icon", '"' + QDir::toNativeSeparators(path) + "\",0");
                registry.setValue(key + "MultiSelectModel", "Single");
                registry.setValue(key + "command/.", command(executable, path));
            }
        }
        registry.sync();
        if (registry.status() != QSettings::NoError)
            return fail(QStringLiteral("Не удалось зарегистрировать меню Iconizer."));
    }
#ifdef Q_OS_WIN
    SHChangeNotify(SHCNE_ASSOCCHANGED, SHCNF_IDLIST, nullptr, nullptr);
#endif
    m_error.clear();
    emit changed();
    return true;
}
