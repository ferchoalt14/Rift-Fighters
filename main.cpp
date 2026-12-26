#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QMessageBox>
#include <QResource>
#include "gamewindow.h"

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName("Rift Fighters");
    const QString resourcePath = QDir(QCoreApplication::applicationDirPath())
        .filePath(QStringLiteral("rift_assets.rcc"));
    if (!QResource::registerResource(resourcePath)) {
        QMessageBox::critical(nullptr, QStringLiteral("Rift Fighters"),
            QStringLiteral("No se pudieron cargar los recursos del juego.\n"
                           "Vuelve a compilar el proyecto y conserva rift_assets.rcc "
                           "junto al ejecutable.\n\nArchivo: %1").arg(resourcePath));
        return 1;
    }
    GameWindow window;
    window.resize(960, 540);
    window.show();
    return app.exec();
}
