// SPDX-License-Identifier: LGPL-3.0-or-later
#include "qgitmastermainwindow.h"

#include <QApplication>
#include <QLocale>
#include <QTranslator>

#include <git2.h>


int main(int argc, char *argv[])
{
    int ret = EXIT_SUCCESS;

#ifdef QT_DEBUG
    qputenv("QT_ASSUME_STDERR_HAS_CONSOLE", "1");
#endif

    git_libgit2_init();

    QApplication a(argc, argv);

    QTranslator translator;
    if (translator.load(QLocale(), QStringLiteral("gitmaster"), QStringLiteral("_"), QStringLiteral(":/i18n"))) {
        QApplication::installTranslator(&translator);
    }

    QGitMasterMainWindow w;
    w.show();

    ret = QApplication::exec();

    git_libgit2_shutdown();

    return ret;
}
