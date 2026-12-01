#pragma once

#include <QObject>
#include <QMap>
#include <QStringList>

class CollectionStore final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QStringList names READ names NOTIFY changed)
    Q_PROPERTY(QString lastError READ lastError NOTIFY errorOccurred)
public:
    explicit CollectionStore(const QString& applicationDirectory, QObject* parent = nullptr);
    QStringList names() const;
    QStringList iconPaths(const QString& collection) const;
    QString lastError() const { return m_error; }
    bool contains(const QString& collection, const QString& source) const;
    Q_INVOKABLE bool create(const QString& name);
    Q_INVOKABLE bool remove(const QString& name);
    Q_INVOKABLE bool addIcons(const QStringList& sources, const QStringList& collections);
    Q_INVOKABLE bool removeIcons(const QStringList& sources, const QString& collection);

signals:
    void changed();
    void errorOccurred(const QString& message);

private:
    bool commit(const QMap<QString, QStringList>& collections);
    bool fail(const QString& message);
    QString fileName(const QString& source) const;
    QString m_directory;
    QMap<QString, QStringList> m_collections;
    QString m_error;
    bool m_readOnly = false;
};
