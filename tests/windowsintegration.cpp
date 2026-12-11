#include "services/collectionstore.h"
#include "services/foldericoninstaller.h"
#include "services/windowscontextmenu.h"

#include <QGuiApplication>
#include <QTemporaryDir>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QSettings>
#include <QUrl>
#include <QtEndian>
#include <QDebug>
#ifdef Q_OS_WIN
#include <windows.h>
#include <shellapi.h>
#endif

#define CHECK(condition) do { if (!(condition)) { qCritical() << "Failed at line" << __LINE__ << #condition; return 1; } } while (false)

int main(int argc, char** argv) {
    QGuiApplication app(argc, argv);
    QTemporaryDir temporary;
    CHECK(temporary.isValid());
    QCoreApplication::setOrganizationName("IconizerTest");
    QCoreApplication::setApplicationName("Integration");
    QSettings::setDefaultFormat(QSettings::IniFormat);
    QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, temporary.path());
    QDir directory(temporary.path());
    CHECK(directory.mkdir("custom-icons"));
    QStringList sources;
    for (int i = 0; i < 20; ++i) {
        QFile file(directory.filePath(QString("custom-icons/icon%1.svg").arg(i)));
        CHECK(file.open(QIODevice::WriteOnly));
        file.write("<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"100\" height=\"50\" viewBox=\"0 0 100 50\"><rect width=\"100\" height=\"50\" fill=\"red\"/></svg>");
        file.close();
        sources.append(QUrl::fromLocalFile(file.fileName()).toString());
    }
    CollectionStore store(temporary.path());
    CHECK(store.addIcons(sources, {QStringLiteral("Избранные")}));
    QStringList names;
    for (int i = 0; i < 6; ++i) {
        names.append(QString("Collection %1").arg(i));
        CHECK(store.create(names.last()));
        CHECK(store.addIcons(sources, {names.last()}));
    }
    WindowsContextMenu menu(&store);
    CHECK(menu.menuCollections().size() == 1);
    menu.setSelectedCollections(names.mid(0, 4));
    CHECK(menu.selectedCollections().size() == 4);
    CHECK(menu.menuCollections().size() == 5);
    for (const auto& value : menu.menuCollections())
        CHECK(value.toMap().value("icons").toList().size() == 15);
    menu.setSelectedCollections(names);
    CHECK(menu.selectedCollections().size() == 4);
    CHECK(!menu.lastError().isEmpty());
    menu.setSelectedCollections({names[0], names[0], QStringLiteral("Избранные"), "unknown"});
    CHECK(menu.selectedCollections() == QStringList{names[0]});
    WindowsContextMenu restored(&store);
    CHECK(restored.selectedCollections() == menu.selectedCollections());
    CHECK(store.remove(names[0]));
    CHECK(menu.menuCollections().size() == 1);

    const auto command = WindowsContextMenu::command("C:/Program Files/Iconizer.exe", "C:/Icons/test.ico");
    CHECK(command.contains("--apply-folder-icon"));
    CHECK(command.endsWith(QStringLiteral("\"%1\\.\"")));

    FolderIconInstaller installer;
    const auto icoPath = directory.filePath("converted.ico");
    CHECK(installer.createIco(QUrl(sources[0]).toLocalFile(), icoPath));
    QFile ico(icoPath);
    CHECK(ico.open(QIODevice::ReadOnly));
    const auto bytes = ico.readAll();
    ico.close();
    const auto* data = reinterpret_cast<const uchar*>(bytes.constData());
    CHECK(qFromLittleEndian<quint16>(data) == 0);
    CHECK(qFromLittleEndian<quint16>(data + 2) == 1);
    CHECK(qFromLittleEndian<quint16>(data + 4) == 7);
    for (int i = 0; i < 7; ++i) {
        const auto* entry = data + 6 + 16 * i;
        const int dimension = entry[0] ? entry[0] : 256;
        CHECK(entry[0] == entry[1]);
        const auto size = qFromLittleEndian<quint32>(entry + 8);
        const auto offset = qFromLittleEndian<quint32>(entry + 12);
        CHECK(offset + size <= bytes.size());
        const auto frame = QImage::fromData(bytes.mid(offset, size), "PNG");
        CHECK(frame.size() == QSize(dimension, dimension));
        CHECK(frame.pixelColor(0, 0).alpha() == 0); // padded, not distorted
        CHECK(frame.pixelColor(dimension / 2, dimension / 2).red() == 255);
    }
    CHECK(!installer.createIco(directory.filePath("missing.svg"), icoPath));
    CHECK(ico.open(QIODevice::ReadOnly));
    CHECK(ico.readAll() == bytes); // failed conversion preserves the previous ICO
    ico.close();
    CHECK(installer.createIco(icoPath, directory.filePath("from-ico.ico")));
#ifdef Q_OS_WIN
    CHECK(SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)));
    CHECK(directory.mkdir(QStringLiteral("Папка с пробелами")));
    const auto folder = directory.filePath(QStringLiteral("Папка с пробелами"));
    const auto windowsFolder = QDir::toNativeSeparators(folder).toStdWString();
    const auto shellIconPath = [&] {
        SHFILEINFOW info{};
        if (!SHGetFileInfoW(windowsFolder.c_str(), 0, &info, sizeof(info), SHGFI_ICONLOCATION))
            return QString();
        return QDir::fromNativeSeparators(QString::fromWCharArray(info.szDisplayName));
    };
    QFile ini(QDir(folder).filePath("desktop.ini"));
    CHECK(ini.open(QIODevice::WriteOnly));
    ini.write("[.ShellClassInfo]\r\nInfoTip=Original\r\n");
    ini.close();
    CHECK(SetFileAttributesW(reinterpret_cast<LPCWSTR>(ini.fileName().utf16()), FILE_ATTRIBUTE_READONLY));
    CHECK(installer.installIcon(folder, QUrl(sources[0]).toLocalFile()));
    CHECK(installer.hasCustomIcon(folder));
    const QDir iconFolder(folder);
    const auto installedIcons = [&] {
        return iconFolder.entryList({"Iconizer-*.ico"}, QDir::Files | QDir::Hidden | QDir::System);
    };
    const auto firstIcons = installedIcons();
    CHECK(firstIcons.size() == 1);
    CHECK(shellIconPath().compare(iconFolder.filePath(firstIcons.first()), Qt::CaseInsensitive) == 0);
    CHECK(installer.installIcon(folder, icoPath)); // hidden/system files can be replaced
    const auto secondIcons = installedIcons();
    CHECK(secondIcons.size() == 1);
    CHECK(secondIcons.first() != firstIcons.first());
    CHECK(shellIconPath().compare(iconFolder.filePath(secondIcons.first()), Qt::CaseInsensitive) == 0);
    CHECK(installer.removeIcon(folder));
    CHECK(installedIcons().isEmpty());
    CHECK(ini.open(QIODevice::ReadOnly));
    CHECK(ini.readAll().contains("InfoTip=Original"));
    ini.close();
    SetFileAttributesW(reinterpret_cast<LPCWSTR>(ini.fileName().utf16()), FILE_ATTRIBUTE_NORMAL);
    SetFileAttributesW(reinterpret_cast<LPCWSTR>(folder.utf16()), FILE_ATTRIBUTE_NORMAL);

    CHECK(directory.mkdir("legacy"));
    const QDir legacyFolder(directory.filePath("legacy"));
    const auto legacyIcon = legacyFolder.filePath("Iconizer.ico");
    CHECK(QFile::copy(icoPath, legacyIcon));
    QFile legacyIni(legacyFolder.filePath("desktop.ini"));
    CHECK(legacyIni.open(QIODevice::WriteOnly));
    const QString legacyContents = QStringLiteral("\ufeff[.ShellClassInfo]\r\nIconFile=Iconizer.ico\r\nIconIndex=0\r\n");
    CHECK(legacyIni.write(reinterpret_cast<const char*>(legacyContents.utf16()),
                          legacyContents.size() * sizeof(char16_t)) > 0);
    legacyIni.close();
    CHECK(installer.hasCustomIcon(legacyFolder.path()));
    CHECK(installer.installIcon(legacyFolder.path(), icoPath));
    CHECK(!QFile::exists(legacyIcon));
    CHECK(!QFile::exists(legacyFolder.filePath("desktop.ini.iconizer-backup")));
    CHECK(installer.removeIcon(legacyFolder.path()));
    CHECK(!QFile::exists(legacyIni.fileName()));
    CoUninitialize();
#endif
    qInfo() << "PASS: menu limits, settings, ICO frames, SVG conversion, aspect ratio, failed conversion";
}
