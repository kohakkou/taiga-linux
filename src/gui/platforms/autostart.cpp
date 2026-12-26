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

#include "autostart.hpp"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QStandardPaths>

#include "base/log.hpp"
#include "base/string.hpp"

namespace gui {

namespace {

QString entryPath() {
  const auto directory = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation);
  return u"%1/autostart/moe.taiga.Taiga.desktop"_s.arg(directory);
}

QString currentExecutable() {
  // The executable in an AppImage is in a temporary mount point.
  const auto appImage = qEnvironmentVariable("APPIMAGE");
  return !appImage.isEmpty() ? appImage : QCoreApplication::applicationFilePath();
}

}  // namespace

bool isAutostartSupported() {
#ifdef Q_OS_LINUX
  return true;
#else
  return false;
#endif
}

bool isAutostartEnabled() {
  return isAutostartSupported() && QFile::exists(entryPath());
}

bool setAutostartEnabled(const bool enabled) {
  if (!isAutostartSupported()) return false;

  const auto path = entryPath();
  if (!enabled) return !QFile::exists(path) || QFile::remove(path);

  if (!QDir{}.mkpath(QFileInfo{path}.path())) return false;
  QSaveFile file{path};
  if (!file.open(QIODevice::WriteOnly)) return false;
  file.write(autostartEntry(currentExecutable()).toUtf8());
  if (file.commit()) return true;

  qWarning() << "Cannot write" << path << file.errorString();
  return false;
}

void updateAutostart() {
  if (isAutostartEnabled()) setAutostartEnabled(true);
}

QString autostartEntry(const QString& executable) {
  // In a quoted argument these characters are escaped with a backslash, which is then escaped
  // itself as part of a string value. Field codes start with a percent sign.
  QString path;
  for (const auto c : executable) {
    if (c == u'\\') {
      path += u"\\\\\\\\"_s;
    } else if (c == u'"' || c == u'`' || c == u'$') {
      path += u"\\\\"_s + c;
    } else if (c == u'%') {
      path += u"%%"_s;
    } else {
      path += c;
    }
  }

  return uR"([Desktop Entry]
Type=Application
Name=Taiga
Exec="%1"
Icon=moe.taiga.Taiga
Terminal=false
X-GNOME-Autostart-enabled=true
)"_s.arg(path);
}

}  // namespace gui
