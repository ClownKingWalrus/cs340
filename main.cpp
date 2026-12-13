#include "mainwindow.h"
#include "signup.h"
#include "HelperFile.h"
#include <QApplication>

#include <QCoreApplication>

//start OutView <our ripoff clone> and manage the database connection for its lifetime
int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    if (!Utils::InitSql()) {
        std::cout << "Sql is down\n";
        // return 1;
    }

    SignUp window;

    window.show();

    //blocks here while the application is running
    int result = app.exec();


    Utils::Close();

    return result;
}
