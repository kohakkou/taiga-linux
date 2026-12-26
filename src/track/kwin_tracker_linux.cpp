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

#include "kwin_tracker_linux.hpp"

#include <QCoreApplication>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusServiceWatcher>
#include <QTemporaryFile>

#include "base/log.hpp"
#include "base/string.hpp"

namespace track::media::platform {

namespace {

const auto kKWinService = u"org.kde.KWin"_s;
const auto kKWinScriptName = u"taiga-window-tracker"_s;
const auto kTrackerPath = u"/WindowTracker"_s;

// Reports all windows whenever one of them changes. %1 is our D-Bus name.
const auto kKWinScript =
    uR"(
function report() {
  const windows = workspace.windowList().filter((w) => w.normalWindow).map((w) => ({
    pid: w.pid,
    title: String(w.caption),
    className: String(w.resourceClass),
    active: w.active,
  }));
  callDBus("%1", "/WindowTracker", "moe.taiga.WindowTracker", "update", JSON.stringify(windows));
}
function follow(w) {
  if (w.normalWindow) w.captionChanged.connect(report);
}
workspace.windowList().forEach(follow);
workspace.windowAdded.connect((w) => { follow(w); report(); });
workspace.windowRemoved.connect(report);
workspace.windowActivated.connect(report);
report();
)"_s;

QDBusMessage scriptingCall(const QString& method) {
  return QDBusMessage::createMethodCall(kKWinService, u"/Scripting"_s, u"org.kde.kwin.Scripting"_s,
                                        method);
}

void unloadScript() {
  constexpr int kTimeoutMs = 500;
  QDBusConnection::sessionBus().call(scriptingCall(u"unloadScript"_s) << kKWinScriptName,
                                     QDBus::Block, kTimeoutMs);
}

}  // namespace

KWinTracker::KWinTracker(QObject* parent) : QObject{parent} {
  auto bus = QDBusConnection::sessionBus();
  if (!bus.isConnected()) return;

  bus.registerObject(kTrackerPath, this, QDBusConnection::ExportScriptableSlots);

  // Scripts don't survive a restart of KWin
  const auto watcher = new QDBusServiceWatcher{
      kKWinService, bus,
      QDBusServiceWatcher::WatchForRegistration | QDBusServiceWatcher::WatchForUnregistration,
      this};
  connect(watcher, &QDBusServiceWatcher::serviceRegistered, this, &KWinTracker::loadScript);
  connect(watcher, &QDBusServiceWatcher::serviceUnregistered, this, [this] { windows_.reset(); });
  connect(qApp, &QCoreApplication::aboutToQuit, this, unloadScript);

  if (bus.interface()->isServiceRegistered(kKWinService)) loadScript();
}

KWinTracker::~KWinTracker() = default;

const std::optional<std::vector<DesktopWindow>>& KWinTracker::windows() const {
  return windows_;
}

void KWinTracker::update(const QString& json) {
  windows_ = parseKWinWindows(json.toUtf8());
}

void KWinTracker::loadScript() {
  const auto bus = QDBusConnection::sessionBus();

  // KWin reads the script from a file when it runs
  file_ = std::make_unique<QTemporaryFile>();
  if (!file_->open()) return;
  file_->write(kKWinScript.arg(bus.baseService()).toUtf8());
  file_->close();

  // There may be one left behind by a crash
  bus.send(scriptingCall(u"unloadScript"_s) << kKWinScriptName);

  const auto call =
      bus.asyncCall(scriptingCall(u"loadScript"_s) << file_->fileName() << kKWinScriptName);
  const auto watcher = new QDBusPendingCallWatcher{call, this};
  connect(watcher, &QDBusPendingCallWatcher::finished, this, [](QDBusPendingCallWatcher* self) {
    self->deleteLater();
    const QDBusPendingReply<int> reply = *self;
    if (reply.isError() || reply.value() < 0) {
      qWarning() << "Cannot load KWin script:" << reply.error().message();
      return;
    }
    QDBusConnection::sessionBus().send(
        QDBusMessage::createMethodCall(kKWinService, u"/Scripting/Script%1"_s.arg(reply.value()),
                                       u"org.kde.kwin.Script"_s, u"run"_s));
  });
}

}  // namespace track::media::platform
