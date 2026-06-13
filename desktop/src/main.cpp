#include <QApplication>
#include "widget.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    
    // Ensure application doesn't close when the main widget is hidden/minimized to system tray
    QApplication::setQuitOnLastWindowClosed(false);
    
    Widget w;
    w.show();
    
    return app.exec();
}
