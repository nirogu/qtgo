#pragma once
#include "helpers.hpp"
#include <QFile>
#include <QTemporaryDir>

class FakeGnuGo {
  QTemporaryDir directory;
  ScopedPath path;

  void writeFile(const QString &name, const QByteArray &data,
                 QFile::Permissions permissions) {
    QFile file(directory.filePath(name));
    if (!file.open(QIODevice::WriteOnly) || file.write(data) != data.size() ||
        !file.flush() || !file.setPermissions(permissions))
      qFatal("Cannot create %s: %s", qPrintable(file.fileName()),
             qPrintable(file.errorString()));
  }

  QByteArray prepare(const QByteArray &command, const QByteArray &response) {
    if (!directory.isValid())
      qFatal("Cannot create fake engine directory: %s",
             qPrintable(directory.errorString()));

    // An empty reply exits normally. "crash" terminates only the fake engine
    // by signal so QProcess reports a crash instead of a normal exit.
    writeFile("override", command + '\n' + response + '\n', QFile::ReadOwner);
    static const QByteArray script = R"(#!/bin/sh
if [ "$1" = --version ]; then echo "GNU Go 3.8"; exit 0; fi
printf '%s\n' "$@" > "${0%/*}/args" || exit 1
{
  IFS= read -r target && IFS= read -r reply
} < "${0%/*}/override" || exit 1
black='='
while IFS= read -r command; do
  case "$command" in
    "$target")
      [ -n "$reply" ] || exit 0
      [ "$reply" != crash ] || kill -TERM "$$"
      if [ "$reply" = '= pass' ]; then
        printf '= pa'; sleep 0.05; printf 'ss\n\n'
      else
        printf '%s\n\n' "$reply"
      fi ;;
    clear_board|'play black PASS'|'play white PASS') printf '=\n\n' ;;
    'play black D4') black='= D4'; printf '=\n\n' ;;
    'gg-undo 1'|'gg-undo 2') printf '=\n\n' ;;
    'fixed_handicap 2') black='= G7 C3'; printf '%s\n\n' "$black" ;;
    estimate_score) printf '= W+4.2 (upper bound: 5.0, lower: 3.4)\n\n' ;;
    final_score) printf '= B+12.5\n\n' ;;
    'final_status_list black_territory') printf '= A1\n\n' ;;
    'final_status_list white_territory') printf '= J9\n\n' ;;
    'final_status_list dead') printf '=\n\n' ;;
    'genmove black') black='= D4'; printf '%s\n\n' "$black" ;;
    'list_stones black') printf '%s\n\n' "$black" ;;
    'list_stones white') printf '=\n\n' ;;
    *) exit 1 ;;
  esac
done
)";
    writeFile("gnugo", script, QFile::ReadOwner | QFile::ExeOwner);
    return QFile::encodeName(directory.path()) + ':' + qgetenv("PATH");
  }

public:
  FakeGnuGo(const QByteArray &command, const QByteArray &response)
      : path(prepare(command, response)) {}

  QList<QByteArray> arguments() const {
    QFile file(directory.filePath("args"));
    if (!file.open(QIODevice::ReadOnly))
      qFatal("Cannot read engine arguments");
    return file.readAll().trimmed().split('\n');
  }
};
