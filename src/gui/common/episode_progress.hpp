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

#include <QList>
#include <QMap>
#include <QRect>
#include <QString>

namespace anime {
struct Details;
}

namespace anime::list {
struct Entry;
}

namespace gui {

// Parts of a progress bar that show which episodes have aired and which are in library folders
struct ProgressSegments {
  QRect aired;             // after the ones that are watched
  QList<QRect> available;  // adjacent episodes are joined
};

ProgressSegments progressSegments(const QRect& bar, const anime::Details& item,
                                  const anime::list::Entry& entry,
                                  const QMap<int, QString>& availableEpisodes);

// Buttons over a progress bar that change the number of episodes watched. Null if not applicable.
struct ProgressButtons {
  QRect decrement;
  QRect increment;
};

ProgressButtons progressButtons(const QRect& bar, const anime::Details& item,
                                const anime::list::Entry* entry);

// e.g. "Missing: #1, #3-5"
QString availableEpisodesText(const anime::Details& item, const anime::list::Entry* entry,
                              const QMap<int, QString>& availableEpisodes);

}  // namespace gui
