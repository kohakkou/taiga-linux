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

#pragma once

#include <QObject>
#include <QString>
#include <memory>
#include <optional>
#include <vector>

#include "track/media_window_linux.hpp"

class QTemporaryFile;

namespace track::media::platform {

// Follows the windows of KWin (KDE Plasma), on both Wayland and X11, by loading a
// script into it that reports them to us via D-Bus.
class KWinTracker final : public QObject {
  Q_OBJECT
  Q_CLASSINFO("D-Bus Interface", "moe.taiga.WindowTracker")
  Q_DISABLE_COPY_MOVE(KWinTracker)

public:
  explicit KWinTracker(QObject* parent);
  ~KWinTracker() override;

  // Returns no value if KWin isn't running, or hasn't reported anything yet.
  const std::optional<std::vector<DesktopWindow>>& windows() const;

public slots:
  Q_SCRIPTABLE void update(const QString& json);

private:
  void loadScript();

  std::unique_ptr<QTemporaryFile> file_;
  std::optional<std::vector<DesktopWindow>> windows_;
};

}  // namespace track::media::platform
