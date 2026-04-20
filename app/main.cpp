#include "mainwindow.h"

#include <QApplication>
#include <QIcon>

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);
  app.setWindowIcon(QIcon(QStringLiteral(":/icons/retroWAP.ico")));
  retroWap::MainWindow window;
  window.show();
  return app.exec();
}
