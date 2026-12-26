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

#include "gui/common/episode_progress.hpp"

#include <QTest>

#include "media/anime.hpp"
#include "media/anime_list.hpp"

using namespace Qt::Literals::StringLiterals;
using anime::list::Status;

namespace {

constexpr QRect kBar{10, 20, 120, 16};

Anime makeAnime(const int episodeCount, const int lastAired) {
  return Anime{
      .id = 1,
      .episodeCount = episodeCount,
      .status = anime::Status::Airing,
      .lastAiredEpisode = lastAired,
  };
}

ListEntry makeEntry(const int watched, const Status status = Status::Watching) {
  return ListEntry{.animeId = 1, .watchedEpisodes = watched, .status = status};
}

}  // namespace

class EpisodeProgressTest : public QObject {
  Q_OBJECT

private slots:
  void segments() {
    const auto segments = gui::progressSegments(kBar, makeAnime(12, 6), makeEntry(2),
                                                {{3, u"3"_s}, {4, u"4"_s}, {6, u"6"_s}});

    // 10 pixels for each episode, at the bottom
    QCOMPARE(segments.aired, QRect(30, 33, 40, 3));
    QCOMPARE(segments.available, (QList{QRect{30, 33, 20, 3}, QRect{60, 33, 10, 3}}));
  }

  void nothingToShow() {
    const auto segments = gui::progressSegments(kBar, makeAnime(12, 2), makeEntry(2), {});
    QVERIFY(segments.aired.isNull());
    QVERIFY(segments.available.isEmpty());
  }

  void segmentsStayInBar_data() {
    QTest::addColumn<int>("episodeCount");
    QTest::addColumn<int>("lastAired");
    QTest::addColumn<int>("watched");

    QTest::newRow("unknown count") << 0 << 5 << 2;
    QTest::newRow("nothing is known") << 0 << 0 << 0;
    QTest::newRow("long") << 2000 << 1100 << 1000;
    QTest::newRow("more than count") << 3 << 3 << 5;
  }

  void segmentsStayInBar() {
    QFETCH(const int, episodeCount);
    QFETCH(const int, lastAired);
    QFETCH(const int, watched);

    const auto segments =
        gui::progressSegments(kBar, makeAnime(episodeCount, lastAired), makeEntry(watched),
                              {{0, u"0"_s}, {1, u"1"_s}, {3, u"3"_s}, {1100, u"1100"_s}});
    if (!segments.aired.isNull()) QVERIFY(kBar.contains(segments.aired));
    for (const auto& segment : segments.available) {
      QVERIFY(segment.isValid());
      QVERIFY(kBar.contains(segment));
    }
  }

  void buttons_data() {
    QTest::addColumn<int>("watched");
    QTest::addColumn<Status>("status");
    QTest::addColumn<bool>("decrement");
    QTest::addColumn<bool>("increment");

    QTest::newRow("watching") << 3 << Status::Watching << true << true;
    QTest::newRow("not started") << 0 << Status::PlanToWatch << false << true;
    QTest::newRow("last episode") << 12 << Status::Watching << true << false;
    QTest::newRow("completed") << 12 << Status::Completed << false << false;
    QTest::newRow("dropped") << 3 << Status::Dropped << false << false;
    QTest::newRow("not in list") << 0 << Status::NotInList << false << false;
  }

  void buttons() {
    QFETCH(const int, watched);
    QFETCH(const Status, status);
    QFETCH(const bool, decrement);
    QFETCH(const bool, increment);

    const auto entry = makeEntry(watched, status);
    const auto buttons = gui::progressButtons(kBar, makeAnime(12, 12), &entry);
    QCOMPARE(!buttons.decrement.isNull(), decrement);
    QCOMPARE(!buttons.increment.isNull(), increment);
    if (decrement) QCOMPARE(buttons.decrement, QRect(10, 20, 16, 16));
    if (increment) QCOMPARE(buttons.increment, QRect(114, 20, 16, 16));
  }

  void availableEpisodes() {
    const auto entry = makeEntry(2);
    const auto text = gui::availableEpisodesText(makeAnime(12, 6), &entry,
                                                 {{1, u"1"_s}, {2, u"2"_s}, {4, u"4"_s}});
    QVERIFY2(text.contains(u"3 of 6"_s), qPrintable(text));
    QVERIFY2(text.contains(u"Missing: #3, #5-6"_s), qPrintable(text));
  }
};

QTEST_GUILESS_MAIN(EpisodeProgressTest)
#include "episode_progress_test.moc"
