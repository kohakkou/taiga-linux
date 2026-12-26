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

#include <QAbstractItemView>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QObject>
#include <QStyleOptionViewItem>
#include <QTreeWidget>
#include <memory>

#include "gui/common/anime_list_context.hpp"
#include "gui/settings/settings.hpp"

namespace gui {

class AnimeListModel;
class AnimeListProxyModel;
class MediaMenu;

enum class ListViewMode {
  List,
  Cards,
};

class ListViewBase final : public QObject {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(ListViewBase)

public:
  ListViewBase(QWidget* parent, QAbstractItemView* view, AnimeListModel* model,
               AnimeListProxyModel* proxyModel, AnimeListContext context);

  // Whether the item is under the cursor, and isn't one of many that are selected
  static bool showsProgressButtons(const QStyleOptionViewItem& option);

  AnimeListContext context() const {
    return context_;
  }

public slots:
  void filterByText(const QString& text);
  void openAnimePage(const QModelIndex& index);
  void onDoubleClicked(const QModelIndex& index);
  void onMiddleClicked(const QModelIndex& index);
  void showMediaDialog(const QModelIndex& index);
  void showMediaMenu();
  void updateSelectionStatus(const QItemSelection& selected, const QItemSelection& deselected);

protected:
  bool eventFilter(QObject* watched, QEvent* event) override;

private:
  enum class ProgressPart { None, Bar, Decrement, Increment };

  void changeSelectedEpisodes(int change);
  bool handleKey(const QKeyEvent* event);
  bool handleMouse(const QMouseEvent* event);
  bool handleToolTip(const QHelpEvent* event);
  ProgressPart progressPartAt(const QPoint& pos) const;
  void runAction(settings::ListAction action, const QModelIndex& index);
  std::unique_ptr<MediaMenu> selectionMenu();
  QModelIndexList selectedIndexes();

  AnimeListModel* model_ = nullptr;
  AnimeListProxyModel* proxyModel_ = nullptr;
  QAbstractItemView* view_ = nullptr;
  const AnimeListContext context_;
};

}  // namespace gui
