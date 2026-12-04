#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "databasehandler.h"
#include <iostream>
#include <QMessageBox>
#include <QPixmap>
#include <QDialog>
#include <QLineEdit>
#include <QTextEdit>
#include <QFormLayout>
#include <QVBoxLayout>
#include <QDialogButtonBox>
#include <QMessageBox>
#include "HelperFile.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    ResetEmailContent();
    /////////////////////////////////////////

    //for when inital login happens
    ui->EmailContent->setHtml(
        "<div align='center' style='color: #64748B;'>"
        "<br><br><br><br>"
        "<h2>No email selected</h2>"
        "<p>Select an email to read its contents.</p>"
        "</div>"
        );
}

MainWindow::~MainWindow()
{
    delete ui;
}

void MainWindow::on_Quit_Button_clicked()
{
    QApplication::quit();
}


void MainWindow::on_File_Button_pressed()
{
    // this will create a new menu container
    QMenu myMenu(this);

    // this adds my choices to the menu
    QAction *newEmailAct = myMenu.addAction("New Email");
    QAction *saveDraftAct = myMenu.addAction("Save Draft");


    QMenu *settingsMenu = myMenu.addMenu("Settings");

    QAction *lightModeAct = settingsMenu -> addAction("Light Mode");
    QAction *darkModeAct = settingsMenu  -> addAction("Dark Mode");


    // this connects choices to actions using a lambda function

    connect(newEmailAct, &QAction::triggered, this, [=]() {
        // put the new email code here
        CreateEmail();
    });

    connect(saveDraftAct, &QAction::triggered, this, [=]() {
        // put the save sraft code here
    });

    // this adds my choices to the menu

    connect(lightModeAct, &QAction::triggered, this, [=]() {
        // put the dark mode  code here

    });

    connect(darkModeAct, &QAction::triggered, this, [=]() {
        // put the light mode code here
    });

    // this will hopefully put the menu at the bottom left of the button
    myMenu.exec(ui->File_Button->mapToGlobal(QPoint(0, ui->File_Button->height())));
}

/******************************************************************************************************
 * @brief loads the users emails
 * @details retrieves emails from the database and populates the email list
 * @return void
 ******************************************************************************************************/
void MainWindow::LoadEmails()
{
    //clear the previous emails
    ui->EmailList->clear();
    emails.clear();

    ResetEmailContent();

    //load the emails from the database
    DatabaseHandler dbHandler;
    emails = dbHandler.loadEmails(10);

    //populate the email list
    for (int i = 0; i < emails.size(); ++i) {

        const Email &email = emails[i];

        QString subject = email.subject;

        if (subject.isEmpty()) {
            subject = "(No Subject)";
        }

        QString displayText = email.senderUsername + "\n" + subject;

        ui->EmailList->addItem(displayText);
    }

    std::cout << "Loaded Emails: " << emails.size() << "\n";
}

/******************************************************************************************************
 * @brief displays the selected email
 * @details formats the email information and displays it in the email content browser
 * @return void
 ******************************************************************************************************/
void MainWindow::DisplayEmail(const Email &email)
{
    QString content;

    //display the subject
    content += "<h1>" + email.subject.toHtmlEscaped() + "</h1>";

    //display the sender
    content += "<p><b>From:</b> ";
    content += email.senderUsername.toHtmlEscaped();
    content += "</p>";

    //display the recipients
    content += "<p><b>To:</b> ";

    for (int i = 0; i < email.recipients.size(); ++i) {

        content += email.recipients[i].username.toHtmlEscaped();

        if (i < email.recipients.size() - 1) {
            content += ", ";
        }
    }

    content += "</p>";
    content += "<hr>";

    //display the email body
    content += "<p style='white-space: pre-wrap;'>";
    content += email.body.toHtmlEscaped();
    content += "</p>";

    ui->EmailContent->setHtml(content);
}

void MainWindow::on_EmailList_currentRowChanged(int row)
{
    //make sure the selected email exists
    if (row < 0 || row >= emails.size()) {
        ResetEmailContent();
        return;
    }

    DisplayEmail(emails[row]);
}

void MainWindow::ResetEmailContent()
{
    ui->EmailContent->setHtml(
        "<div align='center' style='color: #64748B;'>"
        "<br><br><br><br>"
        "<h2>No email selected</h2>"
        "<p>Select an email to read its contents.</p>"
        "</div>"
        );
}

/******************************************************************************************************
 * @brief creates a new email window
 * @details allows the user to create and send an email to another user
 * @return void
 ******************************************************************************************************/
void MainWindow::CreateEmail()
{
    QDialog dialog(this);
    dialog.setWindowTitle("New Email");
    dialog.resize(600, 400);

    //create the email fields
    QLineEdit* recipient = new QLineEdit(&dialog);
    QLineEdit* subject = new QLineEdit(&dialog);
    QTextEdit* body = new QTextEdit(&dialog);

    recipient->setPlaceholderText("Recipient email address");
    subject->setPlaceholderText("Email subject");
    body->setPlaceholderText("Write your message here...");

    //create the form layout
    QFormLayout* form = new QFormLayout();
    form->addRow("To:", recipient);
    form->addRow("Subject:", subject);

    //create the buttons
    QDialogButtonBox* buttons = new QDialogButtonBox(
        QDialogButtonBox::Ok | QDialogButtonBox::Cancel,
        &dialog
        );

    buttons->button(QDialogButtonBox::Ok)->setText("Send");

    //create the main layout
    QVBoxLayout* layout = new QVBoxLayout(&dialog);
    layout->addLayout(form);
    layout->addWidget(body);
    layout->addWidget(buttons);

    //cancel the email
    connect(buttons, &QDialogButtonBox::rejected,
            &dialog, &QDialog::reject);

    //send the email
    connect(buttons, &QDialogButtonBox::accepted, &dialog, [&]() {

        std::string Email = recipient->text().trimmed().toStdString();
        std::string Subject = subject->text().toStdString();
        std::string Body = body->toPlainText().toStdString();

        if (Email.empty() || Body.empty()) {
            QMessageBox::warning(&dialog, "OutView",
                                 "Recipient and message are required.");
            return;
        }

        if (Utils::SendEmail(Email, Subject, Body)) {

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