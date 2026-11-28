#include "login.h"
#include "ui_login.h"
#include <QMessageBox>
#include "HelperFile.h"

Login::Login(SignUp* signupWindow)
    : QMainWindow(signupWindow),
    ui(new Ui::Login),
    signupWindow(signupWindow)
{
    ui->setupUi(this);

    this->setWindowFlag(Qt::Window, true);

    ui->UsernameLineEdit->setPlaceholderText("Enter username");
    ui->PasswordLineEdit->setPlaceholderText("Enter password");

    ui->PasswordLineEdit->setEchoMode(QLineEdit::Password);
}

Login::~Login()
{
    delete ui;
}


void Login::on_pushButtonBack_clicked()
{
    ui->PasswordLineEdit->clear();

    signupWindow->move(this->pos());
    signupWindow->show();

    this->hide();
}


void Login::on_pushButtonLogin_clicked()
{
    std::string Email = ui->UsernameLineEdit->text().trimmed().toStdString();
    std::string UserPassword = ui->PasswordLineEdit->text().toStdString();

    if (Utils::Login(Email, UserPassword)) {

        ui->PasswordLineEdit->clear();

        //TODO: open the main application window

    } else {

        QMessageBox::warning(this, "Login Failed",
                             "Invalid email or password.");
    }
}

