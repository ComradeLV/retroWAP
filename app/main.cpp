#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[]) {
  QApplication app(argc, argv);
  retroWap::MainWindow window;
  window.show();
  return app.exec();
}
