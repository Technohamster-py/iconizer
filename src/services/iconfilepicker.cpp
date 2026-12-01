#include "iconfilepicker.h"

#include "models/iconmodel.h"
#include <QFileDialog>

IconFilePicker::IconFilePicker(IconModel* model, QObject* parent)
    : QObject(parent), m_model(model)
{
}

void IconFilePicker::open()
{
    if (m_dialog) {
        m_dialog->raise();
        m_dialog->activateWindow();
        return;
    }

    auto* dialog = new QFileDialog(nullptr, tr("Добавить иконки"));
    m_dialog = dialog;
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowModality(Qt::ApplicationModal);
    dialog->setFileMode(QFileDialog::ExistingFiles);
    dialog->setNameFilter(tr("Иконки (*.svg *.ico *.SVG *.ICO)"));
    // QFileDialog uses the platform's native dialog when available.
    dialog->setOption(QFileDialog::DontUseNativeDialog, false);
    connect(dialog, &QFileDialog::accepted, this, [this, dialog] {
        for (const auto& url : dialog->selectedUrls())
            m_model->importIcon(url);
    });
    dialog->open();
}
