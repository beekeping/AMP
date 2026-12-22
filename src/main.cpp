#include "mainwindow.h"
#include <QApplication>
#include <QTranslator>
#include <QLibraryInfo>
#include <QLocale>
#include <QIcon>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    a.setWindowIcon(QIcon(":/Images/3.png"));
    // Устанавливаем русскую локаль по умолчанию
    QLocale::setDefault(QLocale(QLocale::Russian, QLocale::Russia));

    // Загружаем стандартные переводы Qt (qtbase_ru.qm) из директории установки Qt
    QTranslator qtTranslator;
    if (qtTranslator.load(QLocale(QLocale::Russian, QLocale::Russia),
                          "qtbase", "_",
                          QLibraryInfo::path(QLibraryInfo::TranslationsPath))) {
        a.installTranslator(&qtTranslator);
    }
    MainWindow w;
    w.show();
    return QApplication::exec();
}
