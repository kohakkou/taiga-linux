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

// Media player detection. Players are matched against the executables listed in
// players.anisthesia. What they are playing comes from:
//
// - MPRIS, which is the only source that knows whether media is paused:
//   https://specifications.freedesktop.org/mpris-spec/latest/
// - open files and window titles, for players that don't support MPRIS (e.g. mpv
//   without a plugin), using the strategies listed in players.anisthesia.

#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QStringList>
#include <QUrl>
#include <QVariantMap>
#include <algorithm>
#include <chrono>
#include <limits>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "base/string.hpp"
#include "track/media_platform.hpp"
#include "track/media_process_linux.hpp"
#include "track/media_window_linux.hpp"

namespace track::media::platform {

namespace {

const auto kMprisPrefix = u"org.mpris.MediaPlayer2."_s;
const auto kMprisPath = u"/org/mpris/MediaPlayer2"_s;
const auto kPlayerInterface = u"org.mpris.MediaPlayer2.Player"_s;
const auto kPropertiesInterface = u"org.freedesktop.DBus.Properties"_s;

// Identifies players that were not found via MPRIS
const std::string kProcessIdPrefix = "pid:";

// Polling happens on the GUI thread, so an unresponsive player must not block
// it for the default D-Bus timeout of 25 seconds.
constexpr int kTimeoutMs = 500;

// Process that owns an MPRIS bus name. Sandboxed players (e.g. Flatpak) are
// connected via a D-Bus proxy, which is a different process.
qint64 getServiceProcessId(const QDBusConnection& bus, const QString& service) {
  const auto reply = bus.interface()->servicePid(service);
  return reply.isValid() ? reply.value() : 0;
}

// Adds the parts of the bus name that can identify a player, which works for
// sandboxed ones: the first (e.g. "org.mpris.MediaPlayer2.brave.instance1" ->
// "brave") and the last (e.g. "org.mpris.MediaPlayer2.io.github.celluloid_player.Celluloid"
// -> "Celluloid").
QStringList getPlayerNames(const QString& service, const qint64 processId) {
  QStringList names;
  if (processId > 0) names = getProcessNames(processId);

  const auto name = service.sliced(kMprisPrefix.size());
  names.append(name.section(u'.', 0, 0));
  names.append(name.section(u'.', -1));

  return names;
}

const anisthesia::Player* findPlayer(const std::vector<anisthesia::Player>& players,
                                     const QStringList& names) {
  const auto it = std::ranges::find_if(
      players, [&names](const auto& player) { return matchesPlayer(player, names); });
  return it != players.end() ? &*it : nullptr;
}

bool hasStrategy(const anisthesia::Player& player, const anisthesia::Strategy strategy) {
  return std::ranges::contains(player.strategies, strategy);
}

bool hasFile(const anisthesia::Media& media) {
  return std::ranges::contains(media.information, anisthesia::MediaInfoType::File,
                               &anisthesia::MediaInfo::type);
}

void addOpenFiles(anisthesia::Media& media, const qint64 processId) {
  for (auto& file : getOpenMediaFiles(processId)) {
    media.information.push_back({
        .type = anisthesia::MediaInfoType::File,
        .value = std::move(file),
    });
  }
}

std::optional<QVariantMap> getPlayerProperties(const QDBusConnection& bus, const QString& service) {
  auto message =
      QDBusMessage::createMethodCall(service, kMprisPath, kPropertiesInterface, u"GetAll"_s);
  message << kPlayerInterface;

  const auto reply = bus.call(message, QDBus::Block, kTimeoutMs);
  if (reply.type() != QDBusMessage::ReplyMessage || reply.arguments().isEmpty()) {
    return std::nullopt;
  }

  return qdbus_cast<QVariantMap>(reply.arguments().constFirst());
}

anisthesia::MediaState parseState(const QString& status) {
  if (status == u"Playing"_s) return anisthesia::MediaState::Playing;
  if (status == u"Paused"_s) return anisthesia::MediaState::Paused;
  if (status == u"Stopped"_s) return anisthesia::MediaState::Stopped;
  return anisthesia::MediaState::Unknown;
}

// MPRIS times are in microseconds. Players that don't know the length (e.g.
// browsers playing a live stream) may report 0 or the maximum value.
std::optional<anisthesia::media_time_t> parseTime(const QVariant& value) {
  bool ok = false;
  const auto microseconds = value.toLongLong(&ok);
  if (!ok || microseconds <= 0 || microseconds == std::numeric_limits<qlonglong>::max()) {
    return std::nullopt;
  }
  return std::chrono::duration_cast<anisthesia::media_time_t>(
      std::chrono::microseconds{microseconds});
}

anisthesia::Media parseMedia(const QVariantMap& properties) {
  anisthesia::Media media;

  // anisthesia leaves these uninitialized, and players don't always report them.
  media.duration = {};
  media.position = {};

  media.state = parseState(properties.value(u"PlaybackStatus"_s).toString());

  if (const auto position = parseTime(properties.value(u"Position"_s))) {
    media.position = *position;
  }

  const auto metadata = qdbus_cast<QVariantMap>(properties.value(u"Metadata"_s));

  if (const auto length = parseTime(metadata.value(u"mpris:length"_s))) {
    media.duration = *length;
  }

  const QUrl url{metadata.value(u"xesam:url"_s).toString()};
  if (url.isLocalFile()) {
    media.information.push_back({
        .type = anisthesia::MediaInfoType::File,
        .value = url.toLocalFile().toStdString(),
    });
  } else if (url.scheme() == u"http"_s || url.scheme() == u"https"_s) {
    media.information.push_back({
        .type = anisthesia::MediaInfoType::Url,
        .value = url.toString().toStdString(),
    });
  }

  const auto title = metadata.value(u"xesam:title"_s).toString();
  if (!title.isEmpty()) {
    media.information.push_back({
        .type = anisthesia::MediaInfoType::Title,
        .value = title.toStdString(),
    });
  }

  return media;
}

// Returns the processes of the players that were found, including stopped ones.
std::set<qint64> findMprisPlayers(const std::vector<anisthesia::Player>& players,
                                  std::vector<PlayerWindow>& windows) {
  std::set<qint64> processIds;

  const auto bus = QDBusConnection::sessionBus();
  if (!bus.isConnected()) return processIds;

  const auto services = bus.interface()->registeredServiceNames();
  if (!services.isValid()) return processIds;

  for (const auto& service : services.value()) {
    if (!service.startsWith(kMprisPrefix)) continue;

    const auto processId = getServiceProcessId(bus, service);
    const auto* player = findPlayer(players, getPlayerNames(service, processId));
    if (!player) continue;

    const auto properties = getPlayerProperties(bus, service);
    if (!properties) continue;
    processIds.insert(processId);

    auto media = parseMedia(*properties);
    if (media.state == anisthesia::MediaState::Stopped) continue;
    if (!hasFile(media) && hasStrategy(*player, anisthesia::Strategy::OpenFiles)) {
      addOpenFiles(media, processId);
    }
    if (media.information.empty()) continue;

    windows.push_back({
        .player = *player,
        .id = service.toStdString(),
        .media = std::move(media),
    });
  }

  return processIds;
}

void findOtherPlayers(const std::vector<anisthesia::Player>& players,
                      const std::set<qint64>& mprisProcessIds, std::vector<PlayerWindow>& windows) {
  const auto desktopWindows = getDesktopWindows();

  for (const auto& process : getProcesses()) {
    if (mprisProcessIds.contains(process.id)) continue;

    const auto* player = findPlayer(players, process.names);
    if (!player) continue;
    // Browsers support MPRIS whenever a page has media, so the title of any other
    // page is not what we're looking for
    if (player->type == anisthesia::PlayerType::WebBrowser) continue;

    anisthesia::Media media{.duration = {}, .position = {}, .information = {}};

    if (hasStrategy(*player, anisthesia::Strategy::OpenFiles)) {
      addOpenFiles(media, process.id);
      // There is no way to tell if it's paused. Assume that it isn't, so that it
      // doesn't lose to a browser playing something else in the background.
      if (hasFile(media)) media.state = anisthesia::MediaState::Playing;
    }

    if (desktopWindows && hasStrategy(*player, anisthesia::Strategy::WindowTitle)) {
      for (const auto& window : *desktopWindows) {
        if (window.processId != process.id) continue;
        auto title = applyWindowTitleFormat(player->window_title_format, window.title);
        if (title.empty()) continue;
        media.information.push_back({
            .type = anisthesia::MediaInfoType::Unknown,
            .value = std::move(title),
        });
      }
    }

    if (media.information.empty()) continue;

    windows.push_back({
        .player = *player,
        .id = kProcessIdPrefix + std::to_string(process.id),
        .media = std::move(media),
    });
  }
}

}  // namespace

bool isSupported() {
  return true;
}

bool getPlayerWindows(const std::vector<anisthesia::Player>& players,
                      std::vector<PlayerWindow>& windows) {
  const auto mprisProcessIds = findMprisPlayers(players, windows);
  findOtherPlayers(players, mprisProcessIds, windows);

  return !windows.empty();
}

bool isPlayerFocused(const std::string& id, const anisthesia::Player& player) {
  const auto windows = getDesktopWindows();
  if (!windows) return true;

  const auto processId =
      id.starts_with(kProcessIdPrefix)
          ? std::stoll(id.substr(kProcessIdPrefix.size()))
          : getServiceProcessId(QDBusConnection::sessionBus(), QString::fromStdString(id));

  return isPlayerActive(*windows, player, processId);
}

}  // namespace track::media::platform
