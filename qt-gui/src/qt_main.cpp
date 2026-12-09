#include <QApplication>
#include <QDir>
#include <QFileInfo>
#include <QStringList>
#include "QtMenu.h"

static void useProjectDataDirectory() {
    QStringList paths = {QDir::currentPath(), QCoreApplication::applicationDirPath(),
                         QString::fromUtf8(GRADE_SOURCE_DIRECTORY)};
    for (const QString& path : paths) {
        if (QFileInfo(QDir(path).filePath("data/accounts.txt")).isFile()) {
            QDir::setCurrent(path);
            return;
        }
    }
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    useProjectDataDirectory();

    QtMenu window;
    window.show();
    return runGradeManager(window, true);
}
