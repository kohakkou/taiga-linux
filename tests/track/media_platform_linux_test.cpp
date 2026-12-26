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

#include <QCoreApplication>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryDir>
#include <QTest>
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "track/media_platform.hpp"
#include "track/media_process_linux.hpp"
#include "track/media_window_linux.hpp"

using namespace Qt::Literals::StringLiterals;
using namespace track::media::platform;
using anisthesia::MediaInfoType;
using track::media::PlayerWindow;

namespace {

anisthesia::Player makePlayer(std::vector<std::string> executables) {
  anisthesia::Player player;
  player.name = "Player";
  player.executables = std::move(executables);
  return player;
}

// This process stands in for a player
anisthesia::Player makePlayer() {
  const QFileInfo info{QCoreApplication::applicationFilePath()};
  auto player = makePlayer({info.fileName().toStdString()});
  player.strategies = {anisthesia::Strategy::OpenFiles};
  return player;
}

DesktopWindow makeWindow(const QString& className) {
  DesktopWindow window;
  window.className = className;
  return window;
}

}  // namespace

class MediaPlatformLinuxTest : public QObject {
  Q_OBJECT

private slots:
  void init() {
    dir_ = std::make_unique<QTemporaryDir>();
    QVERIFY(dir_->isValid());
  }

  void openMediaFiles() {
    const auto video = open(u"Title - 01.mkv"_s, QIODevice::ReadOnly);
    const auto audio = open(u"Song.mp3"_s, QIODevice::ReadOnly);
    const auto subtitle = open(u"Title - 01.ass"_s, QIODevice::ReadOnly);
    const auto download = open(u"Title - 02.mkv"_s, QIODevice::ReadWrite);
    const auto deleted = open(u"Title - 03.mkv"_s, QIODevice::ReadOnly);
    QVERIFY(QFile::remove(deleted->fileName()));

    auto files = getOpenMediaFiles(QCoreApplication::applicationPid());
    std::ranges::sort(files);
    QCOMPARE(files,
             (std::vector{audio->fileName().toStdString(), video->fileName().toStdString()}));
  }

  void playerWithOpenFile() {
    const auto video = open(u"Title - 01.mkv"_s, QIODevice::ReadOnly);

    std::vector<PlayerWindow> windows;
    QVERIFY(getPlayerWindows({makePlayer()}, windows));
    QCOMPARE(windows.size(), 1);
    QCOMPARE(windows[0].player.name, "Player");
    QCOMPARE(windows[0].id, "pid:" + std::to_string(QCoreApplication::applicationPid()));
    QCOMPARE(windows[0].media.information.size(), 1);
    QCOMPARE(windows[0].media.information[0].type, MediaInfoType::File);
    QCOMPARE(windows[0].media.information[0].value, video->fileName().toStdString());
  }

  void playerWithoutMedia() {
    std::vector<PlayerWindow> windows;
    QVERIFY(!getPlayerWindows({makePlayer()}, windows));
  }

  void matchesPlayerNames() {
    const auto player = makePlayer({"mpv", "^mpc-hc.+"});
    QVERIFY(matchesPlayer(player, {u"MPV"_s}));
    QVERIFY(matchesPlayer(player, {u"other"_s, u"mpc-hc64"_s}));
    QVERIFY(!matchesPlayer(player, {u"mpvpaper"_s, u"mpc-hc"_s, {}}));
    QVERIFY(!matchesPlayer(player, {}));
  }

  void kwinWindows() {
    const auto windows = parseKWinWindows(
        R"([{"pid":42,"title":"Title - 01.mkv - mpv","className":"mpv","active":true}])");
    if (!windows) QFAIL("Not parsed");
    QCOMPARE(windows->size(), 1);
    QCOMPARE(windows->front().processId, 42);
    QCOMPARE(windows->front().title, u"Title - 01.mkv - mpv"_s);
    QCOMPARE(windows->front().className, u"mpv"_s);
    QVERIFY(windows->front().active);

    QVERIFY(!parseKWinWindows("invalid"));
  }

  void activePlayer() {
    const auto player = makePlayer({"haruna"});
    const auto window = makeWindow(u"org.kde.haruna"_s);
    const auto other = makeWindow(u"org.kde.dolphin"_s);
    const auto active = [](DesktopWindow window) {
      window.active = true;
      return window;
    };
    const auto withId = [](DesktopWindow window, const qint64 id) {
      window.processId = id;
      return window;
    };
    constexpr qint64 kId = 1'000'000'000'000;  // higher than any real process ID

    QVERIFY(isPlayerActive({active(window), other}, player, 0));
    QVERIFY(!isPlayerActive({window, active(other)}, player, 0));

    // The process tells apart instances of the same player
    QVERIFY(
        isPlayerActive({withId(window, kId), active(withId(window, kId + 1))}, player, kId + 1));
    QVERIFY(!isPlayerActive({withId(window, kId), active(withId(window, kId + 1))}, player, kId));

    // The process is a D-Bus proxy of a sandboxed player
    QVERIFY(isPlayerActive({active(withId(window, kId))}, player, kId + 1));

    // There is no way to tell, and pausing would last forever
    QVERIFY(isPlayerActive({active(other)}, player, kId));
    QVERIFY(isPlayerActive({}, player, kId));
  }

  void windowTitleFormat() {
    const std::string format = "^No file - mpv|(.+) - mpv|mpv - (.+)";
    QCOMPARE(applyWindowTitleFormat(format, u"Title - 01.mkv - mpv"_s), "Title - 01.mkv");
    QCOMPARE(applyWindowTitleFormat(format, u"mpv - Title - 01.mkv"_s), "Title - 01.mkv");
    QCOMPARE(applyWindowTitleFormat(format, u"No file - mpv"_s), "");
    QCOMPARE(applyWindowTitleFormat(format, u"Title - 01"_s), "Title - 01");
    QCOMPARE(applyWindowTitleFormat({}, u"Title - 01"_s), "Title - 01");
  }

private:
  std::unique_ptr<QFile> open(const QString& name, const QIODevice::OpenMode mode) const {
    const auto path = dir_->filePath(name);
    if (QFile file{path}; !file.open(QIODevice::WriteOnly)) return {};
    auto file = std::make_unique<QFile>(path);
    if (!file->open(mode)) return {};
    return file;
  }

  std::unique_ptr<QTemporaryDir> dir_;
};

QTEST_GUILESS_MAIN(MediaPlatformLinuxTest)
#include "media_platform_linux_test.moc"
