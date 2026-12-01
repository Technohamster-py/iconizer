#include "iconmodel.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>

IconModel::IconModel(QObject *parent)
    : QAbstractListModel(parent) {
    const QDir assets(QStringLiteral(":/qt/qml/Iconizer/assets"));
    const QHash<QString, QString> names = {
        {"folder", QStringLiteral("Папка")},
        {"documents", QStringLiteral("Документы")},
        {"games", QStringLiteral("Игры")},
        {"music", QStringLiteral("Музыка")},
        {"pictures", QStringLiteral("Изображения")}
    };
    for (const auto &file : assets.entryInfoList(QDir::Files, QDir::Name)) {
        m_icons.append({names.value(file.completeBaseName(), file.completeBaseName()),
                        "qrc" + file.filePath(), true});
    }

    const QDir custom(customIconsPath());
    for (const auto &file : custom.entryInfoList(QDir::Files, QDir::Name)) {
        QImageReader reader(file.absoluteFilePath());
        const auto format = reader.format().toLower();
        if ((file.suffix().compare("svg", Qt::CaseInsensitive) == 0
             || file.suffix().compare("ico", Qt::CaseInsensitive) == 0)
            && (format == "svg" || format == "ico") && reader.canRead())
            m_icons.append({file.completeBaseName(),
                            QUrl::fromLocalFile(file.absoluteFilePath()).toString(), false});
    }
}

int IconModel::rowCount(const QModelIndex &parent) const {
    // У списка нет дочерних элементов.
    if (parent.isValid())
        return 0;

    return m_icons.size();
}

QVariant IconModel::data(const QModelIndex &index, int role) const {
    if (!index.isValid() || index.row() < 0 || index.row() >= m_icons.size())
        return {};

    const Icon &icon = m_icons.at(index.row());

    switch (role) {
        case NameRole:
            return icon.name;

        case SourceRole:
            return icon.source;

        case BuiltinRole:
            return icon.builtin;

        default:
            return {};
    }
}

QHash<int, QByteArray> IconModel::roleNames() const {
    return {
        {NameRole, "name"},
        {SourceRole, "source"},
        {BuiltinRole, "builtin"}
    };
}

void IconModel::addIcon(const Icon &icon) {
    const int row = m_icons.size();

    beginInsertRows(QModelIndex(), row, row);
    m_icons.append(icon);
    endInsertRows();
}

QString IconModel::customIconsPath() const {
    return QDir(QCoreApplication::applicationDirPath()).filePath("custom-icons");
}

bool IconModel::importIcon(const QUrl &source) {
    const auto fail = [this](const QString &message) {
        emit importError(message);
        return false;
    };
    if (!source.isLocalFile())
        return fail(QStringLiteral("Выберите локальный файл иконки."));
    const QFileInfo file(source.toLocalFile());
    const auto extension = file.suffix().toLower();
    if (extension != "svg" && extension != "ico")
        return fail(QStringLiteral("Поддерживаются только иконки SVG и ICO."));
    QImageReader reader(file.absoluteFilePath());
    const auto format = reader.format().toLower();
    if (format != "svg" && format != "ico")
        return fail(QStringLiteral("Содержимое файла должно быть в формате SVG или ICO."));
    if (!file.isFile() || !reader.canRead() || reader.read().isNull())
        return fail(QStringLiteral("Не удалось прочитать иконку: %1").arg(file.fileName()));

    QDir custom(customIconsPath());
    if (!custom.mkpath("."))
        return fail(QStringLiteral("Не удалось создать папку: %1").arg(custom.path()));
    QString destination = custom.filePath(file.fileName());
    if (QFileInfo(destination).canonicalFilePath() == file.canonicalFilePath())
        return true;
    int suffix = 2;
    while (QFile::exists(destination)) {
        destination = custom.filePath(file.completeBaseName() + "-" + QString::number(suffix++)
                                     + (file.suffix().isEmpty() ? QString() : "." + file.suffix()));
    }
    if (!QFile::copy(file.absoluteFilePath(), destination))
        return fail(QStringLiteral("Не удалось сохранить иконку в %1").arg(custom.path()));
    addIcon({QFileInfo(destination).completeBaseName(),
             QUrl::fromLocalFile(destination).toString(), false});
    return true;
}
