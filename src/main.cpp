#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QMessageBox>
#include <QDir>
#include "services/windowscontextmenu.h"

#include "services/appsettings.h"
#include "services/collectionstore.h"
#include "services/iconfilepicker.h"

#include "models/iconmodel.h"
#include "models/iconfiltermodel.h"
#include "services/foldericoninstaller.h"

int main(int argc, char* argv[])
{
    QQuickStyle::setStyle(QStringLiteral("FluentWinUI3"));
    QApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Technohamster"));
    QCoreApplication::setApplicationName(QStringLiteral("Iconizer"));

    // Explorer commands run once and exit without creating the library window.
    const auto arguments = app.arguments();
    if (arguments.size() > 1 && arguments.at(1) == "--apply-folder-icon") {
        if (arguments.size() != 4) return 2;
        FolderIconInstaller installer;
        QObject::connect(&installer, &FolderIconInstaller::installationError,
                         [](const QString& error) { QMessageBox::critical(nullptr, "Iconizer", error); });
        return installer.installIcon(QDir::cleanPath(arguments.at(3)), arguments.at(2)) ? 0 : 1;
    }

    AppSettings appSettings;
    CollectionStore collections(QCoreApplication::applicationDirPath());

    WindowsContextMenu contextMenu(&collections);
    if (contextMenu.supported() && contextMenu.enabled()) contextMenu.refresh();

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("windowsContextMenu"), &contextMenu);
    engine.rootContext()->setContextProperty(QStringLiteral("appSettings"), &appSettings);

    engine.rootContext()->setContextProperty(QStringLiteral("collections"), &collections);

    IconModel iconModel;
    IconFilePicker iconFilePicker(&iconModel);
    engine.rootContext()->setContextProperty(QStringLiteral("iconFilePicker"), &iconFilePicker);
    engine.rootContext()->setContextProperty(QStringLiteral("iconLibrary"), &iconModel);

    IconFilterModel builtinIcons;
    builtinIcons.setSourceModel(&iconModel);
    builtinIcons.setBuiltin(true);

    IconFilterModel userIcons;
    userIcons.setSourceModel(&iconModel);
    userIcons.setBuiltin(false);
    userIcons.setCollectionStore(&collections);

    FolderIconInstaller folderIconInstaller;
    engine.rootContext()->setContextProperty(QStringLiteral("folderIconInstaller"), &folderIconInstaller);

    engine.rootContext()->setContextProperty(QStringLiteral("builtinIcons"), &builtinIcons);
    engine.rootContext()->setContextProperty(QStringLiteral("userIcons"), &userIcons);

    engine.loadFromModule("Iconizer", "Main");

    if (engine.rootObjects().isEmpty())
        return -1;

    return app.exec();
}