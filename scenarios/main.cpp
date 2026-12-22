#include <QApplication>
#include "gamewindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Rift Fighters");
    GameWindow window;
    window.resize(960, 540);
    window.show();
    return app.exec();
}
