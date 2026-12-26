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

#include "media/anime_stats.hpp"

#include <QTest>
#include <chrono>

#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "utils/data_folder.hpp"

using anime::list::Status;
using namespace std::chrono_literals;

class AnimeStatsTest : public QObject {
  Q_OBJECT

private slots:
  void initTestCase() {
    QVERIFY(dataFolder_.isValid());
    anime::db()->init();
  }

  void emptyList() {
    const auto stats = anime::calculateStats();
    QCOMPARE(stats.animeCount, 0);
    QCOMPARE(stats.meanScore, 0.0);
    QCOMPARE(stats.scoreDeviation, 0.0);
  }

  void calculate() {
    for (const int id : {1, 2, 3, 4}) {
      anime::db()->updateItem(Anime{.id = id, .episodeCount = 10, .episodeLength = 20});
    }
    anime::db()->updateEntries({
        ListEntry{.animeId = 1,
                  .watchedEpisodes = 10,
                  .score = 90,
                  .status = Status::Completed,
                  .rewatchedTimes = 1},
        ListEntry{.animeId = 2, .watchedEpisodes = 4, .score = 70, .status = Status::Watching},
        ListEntry{.animeId = 3, .watchedEpisodes = 1, .status = Status::Dropped},
        ListEntry{.animeId = 4, .status = Status::PlanToWatch},
    });

    const auto stats = anime::calculateStats();
    QCOMPARE(stats.animeCount, 4);
    QCOMPARE(stats.episodeCount, 25);
    QCOMPARE(stats.timeSpent, 500min);
    QCOMPARE(stats.timePlanned, 320min);  // 6 + 10 episodes
    QCOMPARE(stats.scoredCount, 2);
    QCOMPARE(stats.meanScore, 80.0);
    QCOMPARE(stats.scoreDeviation, 10.0);
    QCOMPARE(stats.scoreCounts[9], 1);
    QCOMPARE(stats.scoreCounts[7], 1);
    QCOMPARE(stats.scoreCounts[0], 0);
  }

private:
  test::DataFolder dataFolder_;
};

QTEST_GUILESS_MAIN(AnimeStatsTest)
#include "anime_stats_test.moc"
