#pragma once

#include <QObject>
#include <QPointer>

class QFileDialog;
class IconModel;

class IconFilePicker final : public QObject
{
    Q_OBJECT

public:
    explicit IconFilePicker(IconModel* model, QObject* parent = nullptr);
    Q_INVOKABLE void open();

private:
    IconModel* m_model;
    QPointer<QFileDialog> m_dialog;
};
