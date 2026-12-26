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

#include <QAbstractListModel>
#include <QList>

#include "media/anime.hpp"
#include "media/anime_list.hpp"

class QMimeData;

namespace gui {

enum class AnimeListItemDataRole {
  Anime = Qt::UserRole,
  ListEntry,
  Poster,
};

class AnimeListModel final : public QAbstractListModel {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(AnimeListModel)

public:
  enum Column {
    ColumnTitle,
    ColumnProgress,
    ColumnDuration,
    ColumnRewatches,
    ColumnScore,
    ColumnAverage,
    ColumnType,
    ColumnSeason,
    ColumnStarted,
    ColumnCompleted,
    ColumnLastUpdated,
    ColumnNotes,
    NumColumns
  };

  AnimeListModel(QObject* parent);

  int rowCount(const QModelIndex& parent = {}) const override;
  int columnCount(const QModelIndex& parent = {}) const override;
  QVariant data(const QModelIndex& index, int role = Qt::DisplayRole) const override;
  bool setData(const QModelIndex& index, const QVariant& value, int role) override;
  QVariant headerData(int section, Qt::Orientation orientation, int role) const override;
  Qt::ItemFlags flags(const QModelIndex& index) const override;

  // IDs of the dragged anime, see `animeIdsFromMimeData`
  QStringList mimeTypes() const override;
  QMimeData* mimeData(const QModelIndexList& indexes) const override;

  const Anime* getAnime(const QModelIndex& index) const;
  const ListEntry* getListEntry(const QModelIndex& index) const;

  void addIds(const QList<int>& ids);

private:
  QList<int> ids_;
  int playingId_ = 0;

private slots:
  void refreshRow(int id);
  void deleteRow(int id);
  void refreshAll();
  void updateVisibleRow(int id);
};

QList<int> animeIdsFromMimeData(const QMimeData* mimeData);

}  // namespace gui
