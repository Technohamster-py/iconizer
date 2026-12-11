#include "foldericoninstaller.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QImageWriter>
#include <QLockFile>
#include <QPainter>
#include <QRegularExpression>
#include <QSvgRenderer>
#include <QSaveFile>
#include <QUuid>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <shlobj.h>
#endif

namespace {

constexpr auto DesktopIniName = "desktop.ini";
constexpr auto BackupFileName = "desktop.ini.iconizer-backup";

#ifdef Q_OS_WIN
QString installedIconFileName(const QString& desktopIniPath)
{
    const QString nativePath = QDir::toNativeSeparators(desktopIniPath);
    const auto path = reinterpret_cast<LPCWSTR>(nativePath.utf16());
    wchar_t value[MAX_PATH];
    GetPrivateProfileStringW(L".ShellClassInfo", L"IconResource", L"", value, MAX_PATH, path);
    QString resource = QString::fromWCharArray(value);

    // В прежних версиях имя сохранялось в IconFile, отдельно от индекса.
    if (resource.isEmpty()) {
        GetPrivateProfileStringW(L".ShellClassInfo", L"IconFile", L"", value, MAX_PATH, path);
        resource = QString::fromWCharArray(value) + QStringLiteral(",0");
    }
    static const QRegularExpression iconResource(
        QStringLiteral("\\A(Iconizer(?:-[0-9a-f]{32})?\\.ico),0\\z"),
        QRegularExpression::CaseInsensitiveOption);
    return iconResource.match(resource).captured(1);
}

void removeIconFile(const QString& path)
{
    SetFileAttributesW(reinterpret_cast<LPCWSTR>(path.utf16()), FILE_ATTRIBUTE_NORMAL);
    QFile::remove(path);
}
#endif

struct IcoEntry
{
    quint8 width;
    quint8 height;
    quint8 colorCount;
    quint8 reserved;
    quint16 planes;
    quint16 bitCount;
    quint32 size;
    quint32 offset;
};

} // namespace

FolderIconInstaller::FolderIconInstaller(QObject* parent)
    : QObject(parent)
{
}

bool FolderIconInstaller::installIcon(const QString& folderPath,
                                      const QString& iconPath)
{
#ifndef Q_OS_WIN
    Q_UNUSED(folderPath)
    Q_UNUSED(iconPath)

    return fail(QStringLiteral("Установка иконок поддерживается только в Windows."));
#else
    const QDir folder(QDir(folderPath).absolutePath());

    if (!folder.exists())
        return fail(QStringLiteral("Целевая папка не существует: %1").arg(folderPath));

    if (iconPath.isEmpty())
        return fail(QStringLiteral("Не указан файл иконки."));

    const QFileInfo sourceInfo(iconPath);

    if (!sourceInfo.exists() || !sourceInfo.isFile())
        return fail(QStringLiteral("Файл иконки не существует: %1").arg(iconPath));

    const QString desktopIniPath = folder.filePath(DesktopIniName);
    const QString backupPath = folder.filePath(BackupFileName);
    QLockFile lock(folder.filePath(QStringLiteral(".iconizer.lock")));
    if (!lock.tryLock(5000))
        return fail(QStringLiteral("Не удалось получить доступ к настройкам иконки папки."));

    const QString previousIcon = installedIconFileName(desktopIniPath);
    // Проводник кэширует иконки по пути к ресурсу.
    const QString iconFileName = QStringLiteral("Iconizer-%1.ico").arg(QUuid::createUuid().toString(QUuid::Id128));
    const QString iconFilePath = folder.filePath(iconFileName);

    // Если desktop.ini ещё не принадлежит Iconizer, сохраняем его перед заменой.
    if (QFile::exists(desktopIniPath) && previousIcon.isEmpty()) {
        QFile::remove(backupPath);

        if (!QFile::copy(desktopIniPath, backupPath))
            return fail(QStringLiteral("Не удалось создать резервную копию desktop.ini."));
    }

    if (!createIco(iconPath, iconFilePath))
        return false;

    if (!SetFileAttributesW(reinterpret_cast<LPCWSTR>(iconFilePath.utf16()),
                            FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) {
        removeIconFile(iconFilePath);
        return fail(QStringLiteral("Не удалось установить атрибуты файла иконки."));
    }

    const QString nativeFolderPath = QDir::toNativeSeparators(folder.path());
    const QString nativeIniPath = QDir::toNativeSeparators(desktopIniPath);
    const auto windowsIniPath = reinterpret_cast<LPCWSTR>(nativeIniPath.utf16());
    const DWORD iniAttributes = GetFileAttributesW(windowsIniPath);
    const bool readOnlyIni = iniAttributes != INVALID_FILE_ATTRIBUTES && (iniAttributes & FILE_ATTRIBUTE_READONLY);
    if (readOnlyIni && !SetFileAttributesW(windowsIniPath, iniAttributes & ~FILE_ATTRIBUTE_READONLY)) {
        removeIconFile(iconFilePath);
        return fail(QStringLiteral("Не удалось снять атрибут «только чтение» с desktop.ini."));
    }

    std::wstring iconResource = iconFileName.toStdWString();
    SHFOLDERCUSTOMSETTINGS settings{};
    settings.dwSize = sizeof(settings);
    settings.dwMask = FCSM_ICONFILE;
    settings.pszIconFile = iconResource.data();
    const HRESULT result = SHGetSetFolderCustomSettings(&settings,
        reinterpret_cast<LPCWSTR>(nativeFolderPath.utf16()), FCS_FORCEWRITE);
    if (installedIconFileName(desktopIniPath) != iconFileName) {
        if (readOnlyIni)
            SetFileAttributesW(windowsIniPath, iniAttributes);
        removeIconFile(iconFilePath);
        return fail(QStringLiteral("Не удалось записать desktop.ini."));
    }

    if (!previousIcon.isEmpty())
        removeIconFile(folder.filePath(previousIcon));

    if (FAILED(result))
        return fail(QStringLiteral("Не удалось применить настройки иконки папки."));

    lock.unlock();
    notifyShell(folder.path());

    return true;
#endif
}

bool FolderIconInstaller::removeIcon(const QString& folderPath)
{
#ifndef Q_OS_WIN
    Q_UNUSED(folderPath)

    return fail(QStringLiteral("Удаление иконок поддерживается только в Windows."));
#else
    const QDir folder(QDir(folderPath).absolutePath());

    if (!folder.exists())
        return fail(QStringLiteral("Целевая папка не существует: %1").arg(folderPath));

    const QString desktopIniPath = folder.filePath(DesktopIniName);
    const QString backupPath = folder.filePath(BackupFileName);
    QLockFile lock(folder.filePath(QStringLiteral(".iconizer.lock")));
    if (!lock.tryLock(5000))
        return fail(QStringLiteral("Не удалось получить доступ к настройкам иконки папки."));

    const QString iconFileName = installedIconFileName(desktopIniPath);
    if (iconFileName.isEmpty())
        return true;

    SetFileAttributesW(reinterpret_cast<LPCWSTR>(desktopIniPath.utf16()), FILE_ATTRIBUTE_NORMAL);

    // Восстанавливаем desktop.ini, который существовал до Iconizer.
    if (QFile::exists(backupPath)) {
        if (!MoveFileExW(reinterpret_cast<LPCWSTR>(backupPath.utf16()),
                         reinterpret_cast<LPCWSTR>(desktopIniPath.utf16()),
                         MOVEFILE_REPLACE_EXISTING)) {
            setWindowsAttributes(folder.path());
            return fail(QStringLiteral("Не удалось восстановить исходный desktop.ini."));
        }

        setWindowsAttributes(folder.path());
    } else {
        if (!QFile::remove(desktopIniPath)) {
            setWindowsAttributes(folder.path());
            return fail(QStringLiteral("Не удалось удалить desktop.ini."));
        }

        const QString path = folder.path();
        const DWORD attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(path.utf16()));
        const DWORD customizationAttribute = iconFileName.compare(QStringLiteral("Iconizer.ico"), Qt::CaseInsensitive) == 0
            ? FILE_ATTRIBUTE_SYSTEM : FILE_ATTRIBUTE_READONLY;
        if (attributes != INVALID_FILE_ATTRIBUTES)
            SetFileAttributesW(reinterpret_cast<LPCWSTR>(path.utf16()),
                               attributes & ~customizationAttribute);
    }

    removeIconFile(folder.filePath(iconFileName));
    lock.unlock();
    notifyShell(folder.path());

    return true;
#endif
}

bool FolderIconInstaller::hasCustomIcon(const QString& folderPath) const
{
#ifndef Q_OS_WIN
    Q_UNUSED(folderPath)

    return false;
#else
    return !installedIconFileName(QDir(folderPath).filePath(DesktopIniName)).isEmpty();
#endif
}

bool FolderIconInstaller::createIco(const QString& sourcePath,
                                     const QString& destinationPath)
{
    const QImage image = loadImage(sourcePath);

    if (image.isNull())
        return fail(QStringLiteral("Не удалось загрузить изображение: %1").arg(sourcePath));

    if (!writeIco(image, destinationPath))
        return fail(QStringLiteral("Не удалось создать ICO-файл: %1").arg(destinationPath));

    return true;
}

QImage FolderIconInstaller::loadImage(const QString& sourcePath) const
{
    const QFileInfo info(sourcePath);

    if (info.suffix().compare(QStringLiteral("svg"), Qt::CaseInsensitive) == 0) {
        QSvgRenderer renderer(sourcePath);

        if (!renderer.isValid())
            return {};

        renderer.setAspectRatioMode(Qt::KeepAspectRatio);
        const QSize defaultSize(256, 256);

        QImage image(defaultSize, QImage::Format_ARGB32);
        image.fill(Qt::transparent);

        QPainter painter(&image);
        renderer.render(&painter);

        return image;
    }

    return QImage(sourcePath);
}

bool FolderIconInstaller::writeIco(const QImage& sourceImage,
                                    const QString& destinationPath) const
{
    const QList<int> sizes = {256, 128, 64, 48, 32, 24, 16};

    struct IcoImage
    {
        QByteArray data;
        int size;
    };

    QVector<IcoImage> images;
    images.reserve(sizes.size());

    for (const int size : sizes) {
        QImage image(size, size, QImage::Format_ARGB32);
        image.fill(Qt::transparent);
        const QImage scaled = sourceImage.scaled(size, size, Qt::KeepAspectRatio,
                                                 Qt::SmoothTransformation);
        QPainter painter(&image);
        painter.drawImage((size - scaled.width()) / 2, (size - scaled.height()) / 2, scaled);
        painter.end();

        QByteArray pngData;
        QBuffer buffer(&pngData);
        buffer.open(QIODevice::WriteOnly);

        QImageWriter writer(&buffer, "png");

        if (!writer.write(image))
            return false;

        images.append({pngData, size});
    }

#ifdef Q_OS_WIN
    const auto attributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(destinationPath.utf16()));
    if (attributes != INVALID_FILE_ATTRIBUTES)
        SetFileAttributesW(reinterpret_cast<LPCWSTR>(destinationPath.utf16()),
                           attributes & ~(FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_READONLY));
#endif
    QSaveFile file(destinationPath);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
        return false;

    auto write16 = [&file](quint16 value) {
        const char bytes[] = {
            static_cast<char>(value & 0xff),
            static_cast<char>((value >> 8) & 0xff)
        };

        return file.write(bytes, sizeof(bytes)) == sizeof(bytes);
    };

    auto write32 = [&file](quint32 value) {
        const char bytes[] = {
            static_cast<char>(value & 0xff),
            static_cast<char>((value >> 8) & 0xff),
            static_cast<char>((value >> 16) & 0xff),
            static_cast<char>((value >> 24) & 0xff)
        };

        return file.write(bytes, sizeof(bytes)) == sizeof(bytes);
    };

    // ICONDIR.
    if (!write16(0) || !write16(1) || !write16(images.size()))
        return false;

    const quint32 directorySize = 6 + images.size() * 16;
    quint32 offset = directorySize;

    QVector<IcoEntry> entries;
    entries.reserve(images.size());

    for (const IcoImage& image : images) {
        const quint8 dimension = image.size >= 256
                                     ? 0
                                     : static_cast<quint8>(image.size);

        entries.append({
            dimension,
            dimension,
            0,
            0,
            1,
            32,
            static_cast<quint32>(image.data.size()),
            offset
        });

        offset += image.data.size();
    }

    for (const IcoEntry& entry : entries) {
        if (file.write(reinterpret_cast<const char*>(&entry.width), 1) != 1 ||
            file.write(reinterpret_cast<const char*>(&entry.height), 1) != 1 ||
            file.write(reinterpret_cast<const char*>(&entry.colorCount), 1) != 1 ||
            file.write(reinterpret_cast<const char*>(&entry.reserved), 1) != 1 ||
            !write16(entry.planes) ||
            !write16(entry.bitCount) ||
            !write32(entry.size) ||
            !write32(entry.offset)) {
            return false;
        }
    }

    for (const IcoImage& image : images) {
        if (file.write(image.data) != image.data.size())
            return false;
    }

    return file.commit();
}

bool FolderIconInstaller::setWindowsAttributes(const QString& folderPath) const
{
#ifdef Q_OS_WIN
    const QString desktopIniPath = QDir(folderPath).filePath(DesktopIniName);

    const DWORD originalAttributes = GetFileAttributesW(reinterpret_cast<LPCWSTR>(folderPath.utf16()));
    if (originalAttributes == INVALID_FILE_ATTRIBUTES) return false;
    const DWORD folderAttributes = originalAttributes | FILE_ATTRIBUTE_SYSTEM;

    const DWORD fileAttributes =
        FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM;

    if (!SetFileAttributesW(reinterpret_cast<LPCWSTR>(folderPath.utf16()),
                            folderAttributes)) {
        return false;
    }

    return SetFileAttributesW(reinterpret_cast<LPCWSTR>(desktopIniPath.utf16()), fileAttributes);
#else
    Q_UNUSED(folderPath)
    return false;
#endif
}

void FolderIconInstaller::notifyShell(const QString& folderPath) const
{
#ifdef Q_OS_WIN
    const QString nativePath = QDir::toNativeSeparators(folderPath);
    SHChangeNotify(SHCNE_UPDATEDIR,
                   SHCNF_PATHW,
                   reinterpret_cast<LPCWSTR>(nativePath.utf16()),
                   nullptr);

    SHChangeNotify(SHCNE_UPDATEITEM,
                   SHCNF_PATHW | SHCNF_FLUSH,
                   reinterpret_cast<LPCWSTR>(nativePath.utf16()),
                   nullptr);
#else
    Q_UNUSED(folderPath)
#endif
}

bool FolderIconInstaller::fail(const QString& error)
{
    emit installationError(error);
    return false;
}
