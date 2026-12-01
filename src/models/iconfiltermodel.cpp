#include "iconfiltermodel.h"

#include "iconmodel.h"
#include "services/collectionstore.h"

IconFilterModel::IconFilterModel(QObject *parent)
    : QSortFilterProxyModel(parent) {
    setDynamicSortFilter(true);
}

bool IconFilterModel::builtin() const {
    return m_builtin;
}

void IconFilterModel::setBuiltin(bool builtin) {
    if (m_builtin == builtin)
        return;

    beginFilterChange();
    m_builtin = builtin;
    endFilterChange(Direction::Rows);
    emit builtinChanged();
}

bool IconFilterModel::filterAcceptsRow(
    int sourceRow,
    const QModelIndex &sourceParent) const {
    const QModelIndex index = sourceModel()->index(sourceRow, 0, sourceParent);

    return index.data(IconModel::BuiltinRole).toBool() == m_builtin
        && (m_collection.isEmpty() || (m_store && m_store->contains(
                m_collection, index.data(IconModel::SourceRole).toString())));
}

void IconFilterModel::setCollection(const QString& collection) {
    if (m_collection == collection) return;
    beginFilterChange();
    m_collection = collection;
    endFilterChange(Direction::Rows);
    emit collectionChanged();
}

void IconFilterModel::setCollectionStore(CollectionStore* store) {
    if (m_store) disconnect(m_store, nullptr, this, nullptr);
    beginFilterChange();
    m_store = store;
    endFilterChange(Direction::Rows);
    if (m_store) connect(m_store, &CollectionStore::changed, this, [this] {
        beginFilterChange();
        endFilterChange(Direction::Rows);
    });
}

QString IconFilterModel::sourceAt(int row) const {
    return data(index(row, 0), IconModel::SourceRole).toString();
}
