#pragma once

#include <QObject>
#include <QSettings>
#include <QVariantList>

class CollectionStore;

class WindowsContextMenu final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool supported READ supported CONSTANT)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY changed)
    Q_PROPERTY(QStringList selectedCollections READ selectedCollections WRITE setSelectedCollections NOTIFY changed)
    Q_PROPERTY(QString lastError READ lastError NOTIFY changed)
public:
    explicit WindowsContextMenu(CollectionStore* collections, QObject* parent = nullptr);
    bool supported() const;
    bool enabled() const { return m_enabled; }
    QStringList selectedCollections() const { return m_selected; }
    QString lastError() const { return m_error; }
    void setEnabled(bool enabled);
    void setSelectedCollections(const QStringList& names);
    Q_INVOKABLE bool refresh();
    // Ordered, bounded menu data shared by registration and tests.
    QVariantList menuCollections() const;
    static QString command(const QString& executable, const QString& icon);

signals:
    void changed();
    void errorOccurred(const QString& message);

private:
    bool fail(const QString& message);
    CollectionStore* m_collections;
    QSettings m_settings;
    bool m_enabled = false;
    QStringList m_selected;
    QString m_error;
};
