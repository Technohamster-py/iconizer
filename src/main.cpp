#include <QApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>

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

    AppSettings appSettings;
    CollectionStore collections(QCoreApplication::applicationDirPath());

    QQmlApplicationEngine engine;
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