#include "login.h"
#include "ui_login.h"
#include <QMessageBox>
#include "HelperFile.h"
#include "signup.h"
#include "mainwindow.h"

//set up the login form and password field
Login::Login(SignUp* signupWindow)
    : QMainWindow(signupWindow),
    ui(new Ui::Login),
    signupWindow(signupWindow)
{
    ui->setupUi(this);
    this->setWindowFlag(Qt::Window, true);

    ui->UsernameLineEdit->setPlaceholderText("Enter your email address");
    ui->PasswordLineEdit->setPlaceholderText("Enter password");

    ui->PasswordLineEdit->setEchoMode(QLineEdit::Password);
}

//release the login UI wrapper
Login::~Login()
{
    delete ui;
}


//clear the password and return to signup
void Login::on_pushButtonBack_clicked()
{
    ui->PasswordLineEdit->clear();

    signupWindow->move(this->pos());
    signupWindow->show();

    this->hide();
}


//sign in and open the user's mail window
void Login::on_pushButtonLogin_clicked()
{
    std::string Email = ui->UsernameLineEdit->text().trimmed().toStdString();
    std::string UserPassword = ui->PasswordLineEdit->text().toStdString();

    if (Utils::Login(Email, UserPassword)) {

        ui->PasswordLineEdit->clear();

        //create the main window if it does not exist
        if (mainWindow == nullptr) {
            mainWindow = new MainWindow(this);
            mainWindow->setWindowFlag(Qt::Window, true);
        }

        //load the users emails
        mainWindow->LoadEmails();

        mainWindow->move(this->pos());
        mainWindow->show();
        this->hide();

    } else {

        QMessageBox::warning(this, "Login Failed",
                             "Invalid email or password.");
    }
}

