#include "mainwindow.h"
#include "databasehandler.h"
#include "emailcalendar.h"
#include "HelperFile.h"
#include <QCheckBox>
#include <QDateEdit>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSettings>
#include <QStatusBar>
#include <QTextEdit>
#include <QVBoxLayout>

//opens the composer window to send a email or draft one
void MainWindow::CreateEmail(bool draftOnly, const Draft &draft, bool localDraft)
{
    QDialog dialog(this);
    dialog.setWindowTitle(draftOnly ? "Save Draft" :
                          (draft.id != 0 || localDraft ? "Edit Draft" : "New Email"));
    dialog.resize(600, 400);

    //create the email fields
    QLineEdit* recipient = new QLineEdit(&dialog);
    QLineEdit* subject = new QLineEdit(&dialog);
    QTextEdit* body = new QTextEdit(&dialog);
    QCheckBox *addDate = new QCheckBox("Add to calendar", &dialog);
    QDateEdit *date = new QDateEdit(QDate::currentDate(), &dialog);
    date->setCalendarPopup(true);
    date->setDisplayFormat("yyyy-MM-dd");
    connect(date, &QDateEdit::dateChanged, addDate, [addDate]() {
        addDate->setChecked(true);
    });

    //place holder text
    recipient->setPlaceholderText("Recipient email address");
    subject->setPlaceholderText("Email subject");
    body->setPlaceholderText("Write your message here...");

    recipient->setText(draft.recipient);
    subject->setText(draft.subject);
    body->setPlainText(draft.body);
    if (draft.date.isValid()) {
        date->setDate(draft.date);
        addDate->setChecked(true);
    }
    QSettings settings("OutView", "OutView");
    settings.beginGroup(QString("drafts/%1").arg(Utils::currentUserID));

    //create the form layout
    QFormLayout* form = new QFormLayout();
    form->addRow("To:", recipient);
    form->addRow("Subject:", subject);
    form->addRow(addDate, date);

    //create the buttons
    QDialogButtonBox* buttons = new QDialogButtonBox(
        QDialogButtonBox::Cancel,
        &dialog
        );

    QPushButton *saveDraft = buttons->addButton("Save Draft", QDialogButtonBox::ActionRole);
    connect(saveDraft, &QPushButton::clicked, &dialog, [&]() {
        DatabaseHandler dbHandler;
        const Draft edited{draft.id, recipient->text(), subject->text(), body->toPlainText(),
                           addDate->isChecked() ? date->date() : QDate()};
        if (!dbHandler.saveDraft(edited)) {
            QMessageBox::warning(&dialog, "OutView", "Failed to save draft.");
            return;
        }
        if (localDraft) {
            settings.remove("");
        }
        dialog.accept();
    });

    if (!draftOnly) {
        buttons->addButton("Send", QDialogButtonBox::AcceptRole)->setDefault(true);
    } else {
        saveDraft->setDefault(true);
    }

    //create the main layout
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addLayout(form);
    layout->addWidget(body);
    layout->addWidget(buttons);

    //closes the composer window when clicked <it emits a rejected>
    connect(buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    //sends the email <[&]> allows the lambda to access local vars as delcared below by ref
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {

        std::string Email = recipient->text().trimmed().toStdString();
        std::string Subject = subject->text().toStdString();
        std::string Body = body->toPlainText().toStdString();

        if (Email.empty() || Body.empty()) {
            QMessageBox::warning(&dialog, "OutView",
                                 "Recipient and message are required.");
            return;
        }

        //ternary of doom and dispair, if clicked  and addDate is checked itll create that attribute or it will just give a invalid date
        QDate calendarDate = addDate->isChecked() ? date->date() : QDate();
        if (Utils::SendEmail(Email, Subject, Body, calendarDate, draft.id)) {

            if (localDraft) {
                settings.remove("");
            }
            if (calendar->isVisible() && !calendar->LoadDates()) {
                statusBar()->showMessage("Could not refresh calendar dates.", 5000);
            }

            QMessageBox::information(&dialog, "OutView",
                                     "Email sent successfully.");

            dialog.accept();

        } else {

            QMessageBox::warning(&dialog, "OutView",
                                 "Failed to send email.");
        }
    });

    dialog.exec();
}
