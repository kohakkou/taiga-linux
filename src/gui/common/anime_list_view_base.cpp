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

#include "anime_list_view_base.hpp"

#include <QDesktopServices>
#include <QLineEdit>
#include <QListView>
#include <QToolTip>
#include <QTreeView>
#include <QUrl>

#include "gui/common/anime_list_item_delegate.hpp"
#include "gui/common/anime_list_item_delegate_cards.hpp"
#include "gui/common/episode_progress.hpp"
#include "gui/library/library_actions.hpp"
#include "gui/main/main_window.hpp"
#include "gui/main/navigation_item_delegate.hpp"
#include "gui/main/navigation_widget.hpp"
#include "gui/main/now_playing_widget.hpp"
#include "gui/main/status_bar_controller.hpp"
#include "gui/media/media_dialog.hpp"
#include "gui/media/media_menu.hpp"
#include "gui/models/anime_list_model.hpp"
#include "gui/models/anime_list_proxy_model.hpp"
#include "gui/utils/format.hpp"
#include "media/anime.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "media/anime_list_utils.hpp"
#include "media/anime_utils.hpp"
#include "sync/list_updates.hpp"
#include "sync/service.hpp"
#include "track/library.hpp"

namespace gui {

ListViewBase::ListViewBase(QWidget* parent, QAbstractItemView* view, AnimeListModel* model,
                           AnimeListProxyModel* proxyModel, AnimeListContext context)
    : QObject(parent), model_(model), proxyModel_(proxyModel), view_(view), context_(context) {
  view_->setContextMenuPolicy(Qt::CustomContextMenu);
  view_->setSelectionMode(QAbstractItemView::SelectionMode::ExtendedSelection);

  proxyModel_->setSourceModel(model_);
  view_->setModel(proxyModel_);

  connect(mainWindow()->searchBox(), &QLineEdit::textChanged, this, &ListViewBase::filterByText);

  view_->setDragEnabled(true);
  view_->setDragDropMode(QAbstractItemView::DragOnly);
  view_->viewport()->setAttribute(Qt::WA_Hover);
  view_->viewport()->setMouseTracking(true);
  view_->installEventFilter(this);
  view_->viewport()->installEventFilter(this);

  connect(view_, &QAbstractItemView::doubleClicked, this, &ListViewBase::onDoubleClicked);

  connect(view_, &QWidget::customContextMenuRequested, this, &ListViewBase::showMediaMenu);

  connect(view_->selectionModel(), &QItemSelectionModel::selectionChanged, this,
          &ListViewBase::updateSelectionStatus);
}

void ListViewBase::filterByText(const QString& text) {
  proxyModel_->setTextFilter(text);
}

void ListViewBase::openAnimePage(const QModelIndex& index) {
  const auto mappedIndex = proxyModel_->mapToSource(index);
  const auto anime = model_->getAnime(mappedIndex);
  if (!anime) return;
  QDesktopServices::openUrl(QUrl{sync::animePageUrl(anime->id)});
}

void ListViewBase::onDoubleClicked(const QModelIndex& index) {
  const bool isList = context_ == AnimeListContext::List;
  runAction(isList ? settings::listDoubleClickAction() : settings::ListAction::Details, index);
}

void ListViewBase::onMiddleClicked(const QModelIndex& index) {
  const bool isList = context_ == AnimeListContext::List;
  runAction(isList ? settings::listMiddleClickAction() : settings::ListAction::AnimePage, index);
}

void ListViewBase::runAction(const settings::ListAction action, const QModelIndex& index) {
  const auto* item = model_->getAnime(proxyModel_->mapToSource(index));
  if (!item) return;

  switch (action) {
    case settings::ListAction::Nothing:
      break;
    case settings::ListAction::Edit:
      MediaDialog::show(mainWindow(), MediaDialogPage::List, *item);
      break;
    case settings::ListAction::OpenFolder:
      openAnimeFolder(item->id);
      break;
    case settings::ListAction::PlayNextEpisode:
      playNextEpisode(item->id);
      break;
    case settings::ListAction::Details:
      MediaDialog::show(mainWindow(), MediaDialogPage::Details, *item);
      break;
    case settings::ListAction::AnimePage:
      openAnimePage(index);
      break;
  }
}

void ListViewBase::showMediaDialog(const QModelIndex& index) {
  const auto mappedIndex = proxyModel_->mapToSource(index);
  const auto anime = model_->getAnime(mappedIndex);
  if (!anime) return;
  MediaDialog::show(mainWindow(), MediaDialogPage::Details, *anime);
}

std::unique_ptr<MediaMenu> ListViewBase::selectionMenu() {
  QList<Anime> items;
  QMap<int, ListEntry> entries;

  for (const auto& selectedIndex : selectedIndexes()) {
    const auto index = proxyModel_->mapToSource(selectedIndex);
    if (const auto item = model_->getAnime(index)) {
      items.push_back(*item);
      if (const auto entry = model_->getListEntry(index)) {
        entries[item->id] = *entry;
      }
    }
  }

  if (items.isEmpty()) return nullptr;
  return std::make_unique<MediaMenu>(view_, items, entries, view_->selectionModel(), context_);
}

void ListViewBase::showMediaMenu() {
  // Deletes itself when closed
  if (auto menu = selectionMenu()) menu.release()->popup();
}

bool ListViewBase::showsProgressButtons(const QStyleOptionViewItem& option) {
  if (!(option.state & QStyle::State_MouseOver)) return false;
  const auto* view = qobject_cast<const QAbstractItemView*>(option.widget);
  if (!view || !view->selectionModel()) return false;
  const auto& selection = view->selectionModel()->selection();
  return selection.isEmpty() || (selection.size() == 1 && selection.front().height() == 1);
}

bool ListViewBase::eventFilter(QObject* watched, QEvent* event) {
  if (watched == view_) {
    switch (event->type()) {
      case QEvent::KeyPress:
        if (handleKey(static_cast<QKeyEvent*>(event))) return true;
        break;
      case QEvent::ShortcutOverride: {
        // Shortcuts of the list come before those of the window (e.g. Ctrl+N).
        const auto* keyEvent = static_cast<QKeyEvent*>(event);
        if (keyEvent->modifiers() == Qt::ControlModifier && keyEvent->key() == Qt::Key_N &&
            !selectedIndexes().isEmpty()) {
          event->accept();
          return true;
        }
        break;
      }
      default:
        break;
    }
  } else if (watched == view_->viewport()) {
    switch (event->type()) {
      case QEvent::MouseButtonPress:
      case QEvent::MouseButtonDblClick:
      case QEvent::MouseMove:
        if (handleMouse(static_cast<QMouseEvent*>(event))) return true;
        break;
      case QEvent::ToolTip:
        if (handleToolTip(static_cast<QHelpEvent*>(event))) return true;
        break;
      default:
        break;
    }
  }

  return QObject::eventFilter(watched, event);
}

ListViewBase::ProgressPart ListViewBase::progressPartAt(const QPoint& pos) const {
  const auto index = view_->indexAt(pos);
  if (!index.isValid()) return ProgressPart::None;

  const auto sourceIndex = proxyModel_->mapToSource(index);
  const auto* item = model_->getAnime(sourceIndex);
  const auto* entry = model_->getListEntry(sourceIndex);
  if (!item || !anime::list::isInList(entry)) return ProgressPart::None;

  QRect rect;
  if (qobject_cast<const QTreeView*>(view_)) {
    if (index.column() != AnimeListModel::ColumnProgress) return ProgressPart::None;
    rect = ListItemDelegate::progressRect(view_->visualRect(index));
  } else {
    rect = ListItemDelegateCards::progressRect(view_->visualRect(index));
  }
  if (!rect.contains(pos)) return ProgressPart::None;

  QStyleOptionViewItem option;
  option.widget = view_;
  option.state = QStyle::State_MouseOver;
  if (showsProgressButtons(option)) {
    const auto buttons = progressButtons(rect, *item, entry);
    if (buttons.decrement.contains(pos)) return ProgressPart::Decrement;
    if (buttons.increment.contains(pos)) return ProgressPart::Increment;
  }

  return ProgressPart::Bar;
}

bool ListViewBase::handleMouse(const QMouseEvent* event) {
  const auto pos = event->position().toPoint();
  const auto part = progressPartAt(pos);
  const bool isButton = part == ProgressPart::Decrement || part == ProgressPart::Increment;

  if (event->type() == QEvent::MouseMove) {
    if (isButton) {
      view_->viewport()->setCursor(Qt::PointingHandCursor);
    } else {
      view_->viewport()->unsetCursor();
    }
    return false;
  }

  if (!isButton || event->button() != Qt::LeftButton) return false;

  // Consecutive clicks arrive as double clicks, which count too.
  const auto* entry = model_->getListEntry(proxyModel_->mapToSource(view_->indexAt(pos)));
  const int change = part == ProgressPart::Increment ? 1 : -1;
  sync::changeWatchedEpisodes(entry->animeId, entry->watchedEpisodes + change);
  return true;
}

bool ListViewBase::handleToolTip(const QHelpEvent* event) {
  const auto text = [&] -> QString {
    switch (progressPartAt(event->pos())) {
      case ProgressPart::Decrement:
        return tr("-1 episode");
      case ProgressPart::Increment:
        return tr("+1 episode");
      case ProgressPart::Bar: {
        const auto index = proxyModel_->mapToSource(view_->indexAt(event->pos()));
        const auto* item = model_->getAnime(index);
        return availableEpisodesText(*item, model_->getListEntry(index),
                                     track::library()->episodes(item->id));
      }
      case ProgressPart::None:
        break;
    }
    return {};
  }();

  if (text.isEmpty()) return false;
  QToolTip::showText(event->globalPos(), text, view_->viewport());
  return true;
}

void ListViewBase::changeSelectedEpisodes(const int change) {
  QList<int> ids;
  for (const auto& index : selectedIndexes()) {
    if (const auto* entry = model_->getListEntry(proxyModel_->mapToSource(index))) {
      ids.append(entry->animeId);
    }
  }
  for (const int id : ids) {
    const auto* entry = anime::db()->entry(id);
    if (!anime::list::isInList(entry)) continue;
    sync::changeWatchedEpisodes(id, entry->watchedEpisodes + change);
  }
}

bool ListViewBase::handleKey(const QKeyEvent* event) {
  const auto menu = selectionMenu();
  if (!menu) return false;

  if (event->key() == Qt::Key_Delete && event->modifiers() == Qt::NoModifier) {
    if (menu->isInList()) menu->removeFromList();
    return true;
  }

  // The plus key is often shared with another one, and may need Shift.
  const auto modifiers = event->modifiers() & ~(Qt::KeypadModifier | Qt::ShiftModifier);
  if (modifiers != Qt::ControlModifier) return false;

  switch (event->key()) {
    case Qt::Key_Plus:
    case Qt::Key_Equal:
      changeSelectedEpisodes(1);
      return true;
    case Qt::Key_Minus:
      changeSelectedEpisodes(-1);
      return true;
    case Qt::Key_C:
      menu->copyTitles();
      return true;
    case Qt::Key_N:
      playNextEpisode(model_->getAnime(proxyModel_->mapToSource(selectedIndexes().front()))->id);
      return true;
    case Qt::Key_O:
      menu->openFolder();
      return true;
    default:
      break;
  }

  if (event->key() >= Qt::Key_0 && event->key() <= Qt::Key_9) {
    if (menu->isInList()) menu->editScore((event->key() - Qt::Key_0) * 10);
    return true;
  }

  return false;
}

void ListViewBase::updateSelectionStatus(const QItemSelection&, const QItemSelection&) {
  const auto nSelected = selectedIndexes().size();

  if (!nSelected) {
    mainWindow()->statusBarController()->clearMessage(StatusBarController::Source::Selection);
    return;
  }

  int nEpisodes = 0;
  int nScore = 0;
  double totalScore = 0.0;
  double averageScore = 0.0;

  for (const auto index : selectedIndexes()) {
    const auto anime = model_->getAnime(proxyModel_->mapToSource(index));
    if (!anime) continue;
    if (anime->episodeCount > 0) nEpisodes += anime->episodeCount;
    if (anime->score) {
      ++nScore;
      totalScore += anime->score;
    }
  }

  if (nScore) averageScore = totalScore / nScore;

  const QStringList parts{
      tr("%n item(s) selected", nullptr, nSelected),
      tr("%n episode(s)", nullptr, nEpisodes),
      tr("%1 average").arg(formatScore(averageScore)),
  };

  mainWindow()->statusBarController()->showMessage({
      .source = StatusBarController::Source::Selection,
      .text = parts.join(" · "),
      .spin = false,
  });
}

QModelIndexList ListViewBase::selectedIndexes() {
  const auto model = view_->selectionModel();
  return !model->selectedRows().empty() ? model->selectedRows() : model->selectedIndexes();
}

}  // namespace gui
