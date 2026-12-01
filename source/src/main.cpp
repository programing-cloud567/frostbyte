#include <QApplication>
#include <QFont>
#include <QFontDatabase>
#include <QMessageBox>
#include <QStyleFactory>

#include "elevation.h"
#include "mainwindow.h"
#include "settings.h"
#include "theme.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Frostbyte"));
    app.setApplicationDisplayName(QStringLiteral("Frostbyte"));
    app.setOrganizationName(QStringLiteral("Frostbyte"));

    const QStringList families = QFontDatabase::families();
    QFont font;
    if (families.contains(QStringLiteral("Segoe UI Variable Text")))
        font = QFont(QStringLiteral("Segoe UI Variable Text"), 10);
    else if (families.contains(QStringLiteral("Segoe UI")))
        font = QFont(QStringLiteral("Segoe UI"), 10);
    app.setFont(font);

    if (QStyleFactory::keys().contains(QStringLiteral("Fusion"), Qt::CaseInsensitive))
        app.setStyle(QStyleFactory::create(QStringLiteral("Fusion")));

    AppSettings settings;
    settings.load();
    theme::setCurrent(settings.theme);
    app.setStyleSheet(theme::styleSheet());

    // Приложение работает только с правами администратора: без них нельзя
    // гасить чужие процессы и поднимать SeDebugPrivilege.
#ifndef FROSTBYTE_DEV_BYPASS
    if (!isProcessElevated()) {
        QMessageBox box(QMessageBox::Critical,
                        QStringLiteral("Frostbyte"),
                        QStringLiteral("Нужны права администратора.\n\n"
                                       "Закройте программу и запустите её снова — "
                                       "Windows попросит подтверждение UAC "
                                       "(жёлто-синий щит на значке)."),
                        QMessageBox::Ok);
        box.setStyleSheet(theme::dialogStyleSheet());
        box.exec();
        return 1;
    }
#endif

    MainWindow window(settings);
    window.show();

    return app.exec();
}
