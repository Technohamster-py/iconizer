#pragma once

#include <QSortFilterProxyModel>

/**
 * @brief Прокси-модель для фильтрации иконок по типу.
 *
 * Позволяет получить из IconModel только встроенные
 * или только пользовательские иконки.
 */
class CollectionStore;

class IconFilterModel final : public QSortFilterProxyModel
{
    Q_OBJECT

    Q_PROPERTY(QString collection READ collection WRITE setCollection NOTIFY collectionChanged)
    Q_PROPERTY(bool builtin READ builtin WRITE setBuiltin NOTIFY builtinChanged)

public:
    QString collection() const { return m_collection; }
    void setCollection(const QString& collection);
    void setCollectionStore(CollectionStore* store);
    Q_INVOKABLE QString sourceAt(int row) const;

    explicit IconFilterModel(QObject* parent = nullptr);

    /**
     * @brief Возвращает тип иконок, которые должна содержать модель.
     *
     * @return true для встроенных иконок, false для пользовательских.
     */
    [[nodiscard]] bool builtin() const;

    /**
     * @brief Устанавливает тип иконок для фильтрации.
     *
     * @param builtin true для встроенных иконок, false для пользовательских.
     */
    void setBuiltin(bool builtin);

    signals:
        /**
         * @brief Сигнал изменения типа фильтра.
         */
        void builtinChanged();
        void collectionChanged();

protected:
    /**
     * @brief Проверяет, должна ли строка исходной модели попасть в прокси-модель.
     */
    bool filterAcceptsRow(int sourceRow, const QModelIndex& sourceParent) const override;

private:
    CollectionStore* m_store = nullptr;
    QString m_collection;
    bool m_builtin = true;
};