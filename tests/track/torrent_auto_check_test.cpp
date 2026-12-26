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

#include "track/torrent_auto_check.hpp"

#include <QFile>
#include <QSignalSpy>
#include <QStandardPaths>
#include <QTest>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "taiga/network.hpp"
#include "track/settings.hpp"
#include "track/torrent_feed.hpp"
#include "utils/data_folder.hpp"
#include "utils/fake_network.hpp"

using namespace Qt::Literals::StringLiterals;
using track::torrents::AutoCheck;
using track::torrents::Feed;

class TorrentAutoCheckTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    taiga::setNetwork(&network_);

    anime::db()->init();
    anime::db()->updateItem(Anime{.id = 10, .episodeCount = 12, .titles = {.romaji = "Series"}});
    anime::db()->updateEntry(
        ListEntry{.animeId = 10, .watchedEpisodes = 3, .status = anime::list::Status::Watching});

    // Never opens a real application
    const auto program = QStandardPaths::findExecutable(u"true"_s);
    if (program.isEmpty()) QSKIP("No harmless program to stand in for a BitTorrent client");
    track::settings::setTorrentApplication(program.toStdString());
    track::settings::setTorrentSource("https://nyaa.si/?page=rss");

    QFile file{TAIGA_TEST_DATA_DIR "/rss/nyaa.xml"};
    QVERIFY(file.open(QIODevice::ReadOnly));
    rss_ = file.readAll();
  }

  void notifiesOnce() {
    AutoCheck autoCheck{nullptr};
    QSignalSpy found{&autoCheck, &AutoCheck::newEpisodesFound};

    network_.respond(200, rss_);
    autoCheck.check();
    QVERIFY(found.wait());
    QCOMPARE(found.front(), (QVariantList{1, false}));

    network_.respond(200, rss_);
    autoCheck.check();
    QTRY_VERIFY(!network_.hasPendingReplies());
    QCOMPARE(found.size(), 1);

    // Doesn't replace the torrents that the user is looking at
    QVERIFY(track::torrents::feed()->torrents().empty());

    // The user may enable downloads after being notified
    track::settings::setTorrentAutoDownload(true);
    const QSignalSpy downloaded{track::torrents::feed(), &Feed::downloadFinished};
    network_.respond(200, rss_);
    network_.respond(200, "d8:announce3:url4:infod4:name1:aee");
    autoCheck.check();
    QTRY_COMPARE(downloaded.size(), 1);
    QCOMPARE(found.size(), 2);
    QCOMPARE(found.back(), (QVariantList{1, true}));

    // Downloaded only once
    network_.respond(200, rss_);
    autoCheck.check();
    QTRY_VERIFY(!network_.hasPendingReplies());
    QCOMPARE(found.size(), 2);
    QCOMPARE(downloaded.size(), 1);
  }

private:
  test::DataFolder dataFolder_;
  test::FakeNetwork network_;
  QByteArray rss_;
};

QTEST_GUILESS_MAIN(TorrentAutoCheckTest)
#include "torrent_auto_check_test.moc"
