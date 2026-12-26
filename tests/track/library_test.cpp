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

#include "track/library.hpp"

#include <QDir>
#include <QFile>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_history.hpp"
#include "media/anime_list.hpp"
#include "track/play.hpp"
#include "track/settings.hpp"
#include "utils/data_folder.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::list::Status;

class LibraryTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    QVERIFY(folder_.isValid());

    anime::db()->init();
    anime::history()->init();
    anime::db()->updateItem(Anime{.id = 1, .episodeCount = 12, .titles = {.romaji = "Title"}});
    anime::db()->updateItem(Anime{.id = 2, .episodeCount = 1, .titles = {.romaji = "Movie"}});
    anime::db()->updateEntry(
        ListEntry{.animeId = 1, .watchedEpisodes = 2, .status = Status::Watching});

    QVERIFY(createFile(u"Title/[Group] Title - 01-02 [1080p].mkv"_s));
    QVERIFY(createFile(u"Title/[Group] Title - 05 [1080p].mkv"_s));
    QVERIFY(createFile(u"Title/[Group] Title - 06 [1080p].ass"_s));
    QVERIFY(createFile(u"[Group] Movie [1080p].mkv"_s));
    QVERIFY(createFile(u"Unknown Show - 01.mkv"_s));

    track::settings::setLibraryMinFileSize(4);
    track::settings::setLibraryFolders({folder_.path().toStdString()});
  }

  void scanAtStartup() {
    const QSignalSpy spy{track::library(), &track::Library::scanFinished};
    track::library()->init();
    QVERIFY(track::library()->isScanning());
    QTRY_COMPARE(spy.count(), 1);

    QVERIFY(!track::library()->isScanning());
    QCOMPARE(spy.first().first().toInt(), 4);
    QCOMPARE(track::library()->episodes(1).keys(), (QList{1, 2, 5}));
    QCOMPARE(track::library()->episodes(2).keys(), QList{1});
    QVERIFY(!track::library()->isNextEpisodeAvailable(1));
    QVERIFY(!track::library()->isNextEpisodeAvailable(2));  // not in list
  }

  void newFileIsDetected() {
    const QSignalSpy spy{track::library(), &track::Library::animeChanged};
    QVERIFY(createFile(u"Title/[Group] Title - 03 [1080p].mkv"_s));
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 1, 10000);

    QCOMPARE(spy.first().first().toInt(), 1);
    QVERIFY(track::library()->isNextEpisodeAvailable(1));
    const auto path = track::library()->episodePath(1, 3);
    QVERIFY(path && path->endsWith(u"Title - 03 [1080p].mkv"_s));
  }

  void playsWithSelectedPlayer() {
    // The "player" leaves a mark instead of playing the file
    const auto script = folder_.filePath(u"player.sh"_s);
    QFile file{script};
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("#!/bin/sh\nprintf '%s' \"$1\" > \"$0.out\"\n");
    file.close();
    QVERIFY(file.setPermissions(QFile::ReadOwner | QFile::WriteOwner | QFile::ExeOwner));
    track::settings::setMediaPlayer(script.toStdString());

    const auto played = [&script] {
      QFile output{script + u".out"_s};
      return output.open(QIODevice::ReadOnly) ? QString::fromUtf8(output.readAll()) : QString{};
    };

    QCOMPARE(track::playNextEpisodeOfLastWatched(), std::nullopt);  // nothing in history
    anime::history()->add(1, 2, 1700000000);
    QCOMPARE(track::playNextEpisodeOfLastWatched(), 1);
    QTRY_VERIFY(played().endsWith(u"Title - 03 [1080p].mkv"_s));

    QCOMPARE(track::playRandomAnime(), 1);
  }

  void smallAndRemovedFiles() {
    const QSignalSpy spy{track::library(), &track::Library::animeChanged};
    track::settings::setLibraryMinFileSize(1024);
    QTRY_COMPARE_WITH_TIMEOUT(spy.count(), 2, 10000);

    QVERIFY(track::library()->episodes(1).isEmpty());
    QCOMPARE(track::library()->episodePath(1, 3), std::nullopt);
    QCOMPARE(track::playRandomAnime(), std::nullopt);
  }

private:
  bool createFile(const QString& path) const {
    const auto filePath = folder_.filePath(path);
    if (!QDir{}.mkpath(QFileInfo{filePath}.path())) return false;
    QFile file{filePath};
    return file.open(QIODevice::WriteOnly) && file.write("video") == 5;
  }

  test::DataFolder dataFolder_;
  QTemporaryDir folder_;
};

QTEST_GUILESS_MAIN(LibraryTest)
#include "library_test.moc"
