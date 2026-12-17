// SPDX-License-Identifier: GPL-2.0-or-later
// Copyright (c) 2006-2026 Christophe Clienti

#include "ImageView.h"
#include "ViewerWindow.h"
#include "nxv_version.h"

#include <QApplication>
#include <QFile>
#include <QFileInfo>
#include <QTextStream>

#include <optional>
#include <variant>

using namespace Qt::StringLiterals;

namespace {

struct Options {
    double zoom = 1.0;
    std::optional<int> width;  // initial window width, in image pixels
    std::optional<int> height; // initial window height, in image pixels
    bool deleteFilesOnExit = false;
    QStringList files;
};

const char Usage[] = R"(Usage: nxv [options] [files...]

Options:
  -z<f>, --zoom=<f>       set the zoom factor to f
  -w<n>, --width=<n>      set the window width to n image pixels
  -h<n>, --height=<n>     set the window height to n image pixels
  -RM, --delete-on-exit   DELETE the files given on the command line on exit
  -v, --version           print the version and exit
  --help                  print this help and exit

Example: nxv -z1.5 -w512 -h512 /data/results/*.png
Press F1 in NxV for the keyboard and mouse commands.
)";

// The value of "-x<value>" or "--long=<value>" options, if `arg` is one.
std::optional<QString> optionValue(const QString &arg, QLatin1StringView shortName,
                                   QLatin1StringView longName)
{
    if (arg.startsWith(longName + u'='))
        return arg.mid(longName.size() + 1);
    if (arg.startsWith(shortName) && arg.size() > shortName.size())
        return arg.mid(shortName.size());
    return std::nullopt;
}

// Parses the arguments, or returns the exit code when NxV must not start.
std::variant<Options, int> parseCommandLine(const QStringList &arguments)
{
    QTextStream out(stdout);
    QTextStream err(stderr);
    Options options;
    bool ok = true;

    for (const QString &arg : arguments) {
        if (arg == u"--help") {
            out << Usage;
            return 0;
        }
        if (arg == u"-v" || arg == u"--version") {
            out << "NxV version " << NXV_VERSION << Qt::endl;
            return 0;
        }
        if (arg == u"-RM" || arg == u"--delete-on-exit") {
            options.deleteFilesOnExit = true;
        } else if (const auto zoom = optionValue(arg, "-z"_L1, "--zoom"_L1)) {
            options.zoom = zoom->toDouble(&ok);
        } else if (const auto width = optionValue(arg, "-w"_L1, "--width"_L1)) {
            options.width = width->toInt(&ok);
        } else if (const auto height = optionValue(arg, "-h"_L1, "--height"_L1)) {
            options.height = height->toInt(&ok);
        } else if (arg.startsWith(u'-')) {
            ok = false;
        } else if (QFileInfo::exists(arg)) {
            options.files << arg;
        } else {
            err << "nxv: " << arg << ": no such file" << Qt::endl;
        }

        if (!ok) {
            err << "nxv: invalid option " << arg << "\n\n" << Usage;
            return 1;
        }
    }
    return options;
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName(QStringLiteral("nxv"));
    QApplication::setApplicationDisplayName(QStringLiteral("NxV"));
    QApplication::setApplicationVersion(QStringLiteral(NXV_VERSION));

    const auto parsed = parseCommandLine(QApplication::arguments().mid(1));
    if (const int *exitCode = std::get_if<int>(&parsed))
        return *exitCode;
    const Options &options = std::get<Options>(parsed);

    ViewerWindow viewer(options.files);
    viewer.view()->setZoom(options.zoom);
    QSize shown = viewer.image().size();
    shown.setWidth(options.width.value_or(shown.width()));
    shown.setHeight(options.height.value_or(shown.height()));
    viewer.resizeToCanvas((QSizeF(shown) * viewer.view()->zoom()).toSize());
    viewer.show();

    const int status = QApplication::exec();

    if (options.deleteFilesOnExit) {
        for (const QString &file : options.files)
            QFile::remove(file);
    }
    return status;
}
