#include "gui/Forms.h"

#include "gui/ComboSearch.h"

#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

namespace attendance::gui {

bool runForm(QWidget* parent, const QString& title, QVector<FormField>& fields) {
    QDialog dialog(parent);
    dialog.setWindowTitle(title);
    dialog.setMinimumWidth(400);
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    QFormLayout* form = new QFormLayout();
    QVector<QWidget*> inputs;

    for (const FormField& field : fields) {
        if (!field.options.isEmpty()) {
            QComboBox* combo = new QComboBox(&dialog);
            for (int i = 0; i < field.options.size(); ++i) {
                combo->addItem(field.options[i],
                               i < field.values.size() ? field.values[i] : field.options[i]);
            }
            const int current = combo->findData(field.value);
            combo->setCurrentIndex(current >= 0 ? current : 0);
            makeComboSearchable(combo);
            inputs.append(combo);
            form->addRow(field.label, combo);
        } else {
            QLineEdit* edit = new QLineEdit(field.value, &dialog);
            inputs.append(edit);
            form->addRow(field.label, edit);
        }
    }
    layout->addLayout(form);

    QDialogButtonBox* buttons =
        new QDialogButtonBox(QDialogButtonBox::Save | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Save)->setText(QStringLiteral("Сохранить"));
    buttons->button(QDialogButtonBox::Cancel)->setText(QStringLiteral("Отмена"));
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);

    if (dialog.exec() != QDialog::Accepted) return false;
    for (int i = 0; i < fields.size(); ++i) {
        QComboBox* combo = qobject_cast<QComboBox*>(inputs[i]);
        if (combo != nullptr)
            fields[i].value = comboValue(combo);
        else
            fields[i].value = static_cast<QLineEdit*>(inputs[i])->text().trimmed();
    }
    return true;
}

} // namespace attendance::gui
