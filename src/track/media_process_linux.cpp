/**
 * Taiga
 * Copyright (C) 2010-2026, Eren Okka
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#include "media_process_linux.hpp"

#include <fcntl.h>
#include <unistd.h>

#include <QFile>
#include <QFileInfo>
#include <QMimeDatabase>
#include <QRegularExpression>
#include <algorithm>
#include <filesystem>
#include <system_error>

#include "base/string.hpp"
#include "track/episode.hpp"
#include "track/recognition.hpp"

namespace track::media::platform {

namespace {

namespace fs = std::filesystem;

// Same semantics as anisthesia: patterns that start with "^" are regular
// expressions that must match the whole string, others are compared without
// regard to case.
bool matchesPattern(const std::string& pattern, const QString& str) {
  if (pattern.empty() || str.isEmpty()) return false;

  const auto qpattern = QString::fromStdString(pattern);

  if (pattern.front() == '^') {
    const QRegularExpression regex{QRegularExpression::anchoredPattern(qpattern)};
    return regex.match(str).hasMatch();
  }

  return qpattern.compare(str, Qt::CaseInsensitive) == 0;
}

// Media players don't have write access to the files they play, unlike to the
// ones they download or record.
bool isReadOnly(const qint64 processId, const QString& descriptor) {
  QFile file{u"/proc/%1/fdinfo/%2"_s.arg(QString::number(processId), descriptor)};
  if (!file.open(QIODevice::ReadOnly)) return false;

  for (const auto& line : file.readAll().split('\n')) {
    if (!line.startsWith("flags:")) continue;
    const auto flags = line.sliced(6).trimmed().toUInt(nullptr, 8);
    return (flags & unsigned{O_ACCMODE}) == unsigned{O_RDONLY};
  }

  return false;
}

bool isMediaFile(const QString& path) {
  const QFileInfo info{path};
  if (!info.isFile()) return false;  // e.g. a socket, or a file that has been deleted

  if (track::recognition::isVideoFile(track::recognition::parseFileInfo(info))) return true;

  const auto type = QMimeDatabase{}.mimeTypeForFile(info, QMimeDatabase::MatchExtension);
  return type.name().startsWith(u"audio/"_s);
}

}  // namespace

std::vector<Process> getProcesses() {
  std::vector<Process> processes;

  std::error_code error;
  for (fs::directory_iterator it{"/proc", error}, end; !error && it != end; it.increment(error)) {
    bool ok = false;
    const auto id = QString::fromStdString(it->path().filename().string()).toLongLong(&ok);
    if (!ok) continue;
    if (QFileInfo{it->path()}.ownerId() != getuid()) continue;

    if (auto names = getProcessNames(id); !names.isEmpty()) {
      processes.push_back({.id = id, .names = std::move(names)});
    }
  }

  std::ranges::sort(processes, {}, &Process::id);

  return processes;
}

QStringList getProcessNames(const qint64 processId) {
  QStringList names;

  const auto exe = QFileInfo{u"/proc/%1/exe"_s.arg(processId)}.symLinkTarget();
  if (!exe.isEmpty()) names.append(QFileInfo{exe}.fileName());

  QFile comm{u"/proc/%1/comm"_s.arg(processId)};
  if (comm.open(QIODevice::ReadOnly)) {
    names.append(QString::fromUtf8(comm.readAll()).trimmed());
  }

  for (qsizetype i = 0, count = names.size(); i < count; ++i) {
    names.append(QFileInfo{names[i]}.completeBaseName());
  }

  names.removeAll(QString{});
  names.removeDuplicates();

  return names;
}

std::vector<std::string> getOpenMediaFiles(const qint64 processId) {
  std::vector<std::string> files;

  std::error_code error;
  const fs::path directory{u"/proc/%1/fd"_s.arg(processId).toStdString()};
  for (fs::directory_iterator it{directory, error}, end; !error && it != end; it.increment(error)) {
    std::error_code linkError;  // the file may have been closed in the meantime
    auto path = fs::read_symlink(it->path(), linkError).string();
    if (linkError || !path.starts_with('/') || std::ranges::contains(files, path)) continue;

    if (!isReadOnly(processId, QString::fromStdString(it->path().filename().string()))) continue;
    if (!isMediaFile(QString::fromStdString(path))) continue;

    files.push_back(std::move(path));
  }

  return files;
}

bool matchesPlayer(const anisthesia::Player& player, const QStringList& names) {
  return std::ranges::any_of(player.executables, [&names](const std::string& pattern) {
    return std::ranges::any_of(
        names, [&pattern](const QString& name) { return matchesPattern(pattern, name); });
  });
}

}  // namespace track::media::platform
