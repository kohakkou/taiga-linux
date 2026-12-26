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

#include "media_window_linux.hpp"

#include <xcb/xcb.h>

#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <memory>

#include "base/string.hpp"
#include "track/kwin_tracker_linux.hpp"
#include "track/media_process_linux.hpp"

namespace track::media::platform {

namespace {

class X11Connection final {
public:
  explicit X11Connection(xcb_connection_t* connection)
      : connection_{connection},
        root_{xcb_setup_roots_iterator(xcb_get_setup(connection)).data->root} {}

  // Returns no value if the window manager doesn't support EWMH.
  std::optional<std::vector<DesktopWindow>> windows() const {
    const auto clients = property(root_, "_NET_CLIENT_LIST");
    const auto active = property(root_, "_NET_ACTIVE_WINDOW");
    if (!clients || !active) return std::nullopt;

    std::vector<DesktopWindow> windows;
    for (qsizetype i = 0; i + 4 <= clients->size(); i += 4) {
      const auto window = toInt(clients->sliced(i));

      auto title = property(window, "_NET_WM_NAME").value_or(QByteArray{});
      if (title.isEmpty()) title = property(window, "WM_NAME").value_or(QByteArray{});
      // Instance and class names, each of which ends with a null character
      const auto className = property(window, "WM_CLASS").value_or(QByteArray{}).split('\0');

      windows.push_back({
          .processId = toInt(property(window, "_NET_WM_PID").value_or(QByteArray{})),
          .title = QString::fromUtf8(title),
          .className = className.size() > 1 ? QString::fromUtf8(className[1]) : QString{},
          .active = window == toInt(*active),
      });
    }
    return windows;
  }

private:
  template <typename T>
  using Reply = std::unique_ptr<T, decltype([](T* reply) { std::free(reply); })>;

  static uint32_t toInt(const QByteArray& data) {
    uint32_t value = 0;
    if (data.size() >= 4) std::memcpy(&value, data.constData(), sizeof(value));
    return value;
  }

  // Returns no value if the window doesn't have the property.
  std::optional<QByteArray> property(const xcb_window_t window, const QByteArray& name) const {
    const Reply<xcb_intern_atom_reply_t> atom{xcb_intern_atom_reply(
        connection_,
        xcb_intern_atom(connection_, true, static_cast<uint16_t>(name.size()), name.constData()),
        nullptr)};
    if (!atom || atom->atom == XCB_ATOM_NONE) return std::nullopt;

    constexpr uint32_t kMaxLength = 4096;  // in 32-bit units
    const Reply<xcb_get_property_reply_t> reply{xcb_get_property_reply(
        connection_,
        xcb_get_property(connection_, false, window, atom->atom, XCB_ATOM_ANY, 0, kMaxLength),
        nullptr)};
    if (!reply || reply->type == XCB_ATOM_NONE) return std::nullopt;

    return QByteArray{static_cast<const char*>(xcb_get_property_value(reply.get())),
                      xcb_get_property_value_length(reply.get())};
  }

  xcb_connection_t* connection_;
  xcb_window_t root_;
};

}  // namespace

std::optional<std::vector<DesktopWindow>> getDesktopWindows() {
  const auto platform = QGuiApplication::platformName();
  const bool isX11 = platform == u"xcb"_s;
  // Not on a desktop (e.g. in tests)
  if (!isX11 && !platform.startsWith(u"wayland"_s)) return std::nullopt;

  static const auto* kwin = new KWinTracker{qApp};
  if (kwin->windows()) return kwin->windows();

  if (isX11) {
    if (const auto* x11 = qGuiApp->nativeInterface<QNativeInterface::QX11Application>()) {
      return X11Connection{x11->connection()}.windows();
    }
  }

  return std::nullopt;
}

std::optional<std::vector<DesktopWindow>> parseKWinWindows(const QByteArray& json) {
  const auto document = QJsonDocument::fromJson(json);
  if (!document.isArray()) return std::nullopt;

  std::vector<DesktopWindow> windows;
  for (const auto& value : document.array()) {
    const auto object = value.toObject();
    windows.push_back({
        .processId = object[u"pid"].toInteger(),
        .title = object[u"title"].toString(),
        .className = object[u"className"].toString(),
        .active = object[u"active"].toBool(),
    });
  }
  return windows;
}

bool isPlayerActive(const std::vector<DesktopWindow>& windows, const anisthesia::Player& player,
                    const qint64 processId) {
  const auto isActive = [&windows](const auto& belongsToPlayer) -> std::optional<bool> {
    if (std::ranges::none_of(windows, belongsToPlayer)) return std::nullopt;
    return std::ranges::any_of(windows, [&belongsToPlayer](const DesktopWindow& window) {
      return window.active && belongsToPlayer(window);
    });
  };

  const auto hasSameProcess = [processId](const DesktopWindow& window) {
    return processId > 0 && window.processId == processId;
  };
  if (const auto active = isActive(hasSameProcess)) return *active;

  const auto hasSameName = [&player](const DesktopWindow& window) {
    // Class names may be application IDs (e.g. "org.kde.haruna")
    QStringList names{window.className, window.className.section(u'.', -1)};
    if (window.processId > 0) names += getProcessNames(window.processId);
    return matchesPlayer(player, names);
  };
  // If there is no way to tell, assume that it's active: otherwise the list update
  // would stay paused for as long as the player is open
  return isActive(hasSameName).value_or(true);
}

std::string applyWindowTitleFormat(const std::string& format, const QString& title) {
  if (format.empty()) return title.toStdString();

  const QRegularExpression regex{
      QRegularExpression::anchoredPattern(QString::fromStdString(format))};
  const auto match = regex.match(title);
  if (!match.hasMatch()) return title.toStdString();

  // The format has a group for each kind of title that the player may have
  for (const auto& text : match.capturedTexts().sliced(1)) {
    if (!text.isEmpty()) return text.toStdString();
  }

  return {};
}

}  // namespace track::media::platform
