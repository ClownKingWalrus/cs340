#include "mainwindow.h"
#include "./ui_mainwindow.h"
#include "databasehandler.h"
#include <iostream>
#include <QMessageBox>
#include <QPixmap>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);
    /////////////////////////////////////////

    ui->EmailContent->setHtml(
        "<div align='center' style='color: #64748B;'>"
        "<br><br><br><br>"
        "<h2>No email selected</h2>"
        "<p>Select an email to read its contents.</p>"
        "</div>"
        );


    /////////////////////////////////////////


    //Loads the DatabaseHandler and loads emails. The limit is 5. Once the database is fully completed, we can expand the limit.
    DatabaseHandler dbHandler;
    QList<Email> emails = dbHandler.loadEmails(5);

    std::cout << "Loaded Emails:\n";
    //For every email, print the ID, From, Subject, Body, and To values.
    for (int i = 0; i < emails.size(); ++i) {
        const Email &email = emails[i];
        std::cout << "ID: " << email.messageId << "\n";
        std::cout << "From: " << email.senderUsername.toStdString() << " (ID: " << email.senderId << ")\n";
        //If the subject is NOT empty, print the value. Else, print Null.
        if (email.subject.size() != 0) {
            std::cout << "Subject: " << email.subject.toStdString() << "\n";
        }
        else {
            std::cout << "Subject: Null\n";
        }
        std::cout << "Body: " << email.body.toStdString() << "\n";
        std::cout << "To: ";
        if (email.recipients.size() != 0) {
            //For all the recipients of an email, print them and their ID.
            for (int j = 0; j < email.recipients.size(); ++j) {
                std::cout << email.recipients[j].username.toStdString() << " (ID: " << email.recipients[i].id << ")";
                if (j < email.recipients.size() - 1) {
                    std::cout << ", ";
                }
            }
        }
        else {
            std::cout << "Null";
        }
        std::cout << "\n";
        std::cout << std::endl;
    }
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
        QMessageBox::information(this, "Outview", "Creating a new email template...");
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


\


    // this will hopefully put the menu at the bottom left of the button
    myMenu.exec(ui->File_Button->mapToGlobal(QPoint(0, ui->File_Button->height())));
}