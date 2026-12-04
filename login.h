#ifndef LOGIN_H
#define LOGIN_H

#include <QMainWindow>
namespace Ui {
class Login;
}
class SignUp;
class MainWindow;

class Login : public QMainWindow
{
    Q_OBJECT
public:

    explicit Login(SignUp* signupWindow);
    // explicit Login(QWidget *parent = nullptr);
    ~Login();

private slots:

    void on_pushButtonBack_clicked();

    void on_pushButtonLogin_clicked();

private:
    Ui::Login *ui;
    SignUp* signupWindow;
    MainWindow* mainWindow = nullptr;
};

#endif // LOGIN_H
