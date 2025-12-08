#include <juce_core/juce_core.h>

// Определяем константы времени и даты компиляции, которые требует JUCE
namespace juce
{
extern const char* const juce_compilationDate = __DATE__;
extern const char* const juce_compilationTime = __TIME__;
}

#include "mainwindow.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    QTranslator translator;
    const QStringList uiLanguages = QLocale::system().uiLanguages();
    for (const QString &locale : uiLanguages) {
        const QString baseName = "multimedia_lab5_" + QLocale(locale).name();
        if (translator.load(":/i18n/" + baseName)) {
            a.installTranslator(&translator);
            break;
        }
    }
    MainWindow w;
    w.show();
    return a.exec();
}
