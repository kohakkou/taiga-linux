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

#include "main_window.hpp"

#include <QAction>
#include <QApplication>
#include <QCloseEvent>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
#include <memory>
#include <optional>
#include <utility>

#include "app/application.hpp"
#include "base/string.hpp"
#include "gui/common/spinner_widget.hpp"
#include "gui/history/history_widget.hpp"
#include "gui/library/library_widget.hpp"
#include "gui/list/list_widget.hpp"
#include "gui/main/about_dialog.hpp"
#include "gui/main/navigation_controller.hpp"
#include "gui/main/navigation_widget.hpp"
#include "gui/main/now_playing_widget.hpp"
#include "gui/main/status_bar.hpp"
#include "gui/main/status_bar_controller.hpp"
#include "gui/profile/profile_widget.hpp"
#include "gui/search/search_widget.hpp"
#include "gui/settings/settings.hpp"
#include "gui/settings/settings_dialog.hpp"
#include "gui/torrents/torrents_widget.hpp"
#include "gui/utils/format.hpp"
#include "gui/utils/session.hpp"
#include "gui/utils/theme.hpp"
#include "gui/utils/tray_icon.hpp"
#include "gui/utils/widgets.hpp"
#include "media/anime_db.hpp"
#include "media/anime_list.hpp"
#include "media/anime_utils.hpp"
#include "share/settings.hpp"
#include "sync/anilist/anilist.hpp"
#include "sync/kitsu/kitsu.hpp"
#include "sync/myanimelist/myanimelist.hpp"
#include "sync/queue.hpp"
#include "sync/service.hpp"
#include "sync/settings.hpp"
#include "taiga/accounts.hpp"
#include "taiga/settings_store.hpp"
#include "track/library.hpp"
#include "track/media.hpp"
#include "track/play.hpp"
#include "track/settings.hpp"
#include "track/torrent_auto_check.hpp"
#include "track/update_decision.hpp"
#include "track/update_session.hpp"
#include "ui_main_window.h"

#ifdef Q_OS_WINDOWS
#include "gui/platforms/windows.hpp"
#endif

namespace gui {

MainWindow::MainWindow() : ui_(new Ui::MainWindow) {
  ui_->setupUi(this);

  ui_->menubar->hide();

#ifdef Q_OS_WINDOWS
  enableMicaBackground(this);
#endif

  if (const auto geometry = session.mainWindowGeometry(); !geometry.isEmpty()) {
    restoreGeometry(geometry);
    centerWidgetToScreen(this);
  }

  // Do not call `init()` here, as it relies on the main window pointer being
  // available through the application instance.
}

MainWindow* mainWindow() {
  return app::get()->mainWindow();
}

NavigationWidget* MainWindow::navigation() const {
  return navigationWidget_;
}

NowPlayingWidget* MainWindow::nowPlaying() const {
  return nowPlayingWidget_;
}

QLineEdit* MainWindow::searchBox() const {
  return searchBox_;
}

StatusBarController* MainWindow::statusBarController() const {
  return statusBarController_;
}

Ui::MainWindow* MainWindow::ui() const {
  return ui_;
}

void MainWindow::init() {
  initActions();
  initLibraryActions();
  initIcons();
  initTrayIcon();
  initToolbar();
  initStatusbar();
  initNavigation();
  initNowPlaying();
  initNotifications();
  updateTitle();

  if (sync::settings::onStartup()) {
    QMetaObject::invokeMethod(this, &MainWindow::synchronize, Qt::QueuedConnection);
  }
}

void MainWindow::initLibraryActions() {
  connect(ui_->actionScanAvailableEpisodes, &QAction::triggered, track::library(),
          &track::Library::scan);
  connect(ui_->actionPlayNextEpisode, &QAction::triggered, this, &MainWindow::playNextEpisode);
  connect(ui_->actionPlayRandomAnime, &QAction::triggered, this, &MainWindow::playRandomAnime);

  // Shortcuts don't work for actions that are only in the hidden menu bar.
  addActions({ui_->actionPlayNextEpisode, ui_->actionPlayRandomAnime});

  const auto refreshFolders = [this, actions = std::make_shared<QList<QAction*>>()] {
    qDeleteAll(*actions);
    actions->clear();

    int number = 0;
    for (const auto& folder : track::settings::libraryFolders()) {
      const auto path = QString::fromStdString(folder);
      auto* action = new QAction(path, ui_->menuLibraryFolders);
      if (++number <= 9) action->setShortcut(QKeySequence{u"Alt+%1"_s.arg(number)});
      connect(action, &QAction::triggered, this,
              [path] { QDesktopServices::openUrl(QUrl::fromLocalFile(path)); });
      ui_->menuLibraryFolders->insertAction(ui_->actionAddNewFolder, action);
      addAction(action);
      actions->append(action);
    }
    if (number) {
      actions->append(ui_->menuLibraryFolders->insertSeparator(ui_->actionAddNewFolder));
    }
  };
  refreshFolders();
  taiga::settingsStore()->observe(this, {track::settings::kLibraryFolders}, refreshFolders);

  connect(track::library(), &track::Library::scanStarted, this, [this] {
    statusBarController_->showMessage({
        .source = StatusBarController::Source::Library,
        .text = tr("Scanning available episodes..."),
    });
  });
  connect(track::library(), &track::Library::scanFinished, this,
          [this] { statusBarController_->clearMessage(StatusBarController::Source::Library); });
}

void MainWindow::initNotifications() {
  connect(
      track::media::detection(), &track::media::Detection::currentEpisodeChanged, this,
      [this, previous = QString{}](const std::optional<track::Episode>& episode) mutable {
        if (!episode) {
          previous.clear();
          return;
        }

        const auto* item = anime::db()->item(episode->animeId());
        const auto title = QString::fromStdString(
            item ? anime::preferredTitle(*item) : episode->element(anitomy::ElementKind::Title));
        if (title.isEmpty()) return;

        auto text = title;
        if (episode->contains(anitomy::ElementKind::Episode)) {
          text += u" #"_s + formatEpisodeNumbers(episode->elements(anitomy::ElementKind::Episode));
        }

        // The same episode is reported again when its details change.
        const auto id = u"%1/%2"_s.arg(episode->animeId()).arg(text);
        if (std::exchange(previous, id) == id) return;
        if (isActiveWindow()) return;

        if (item && gui::settings::notifyRecognized()) {
          trayIcon_->showMessage(tr("Now playing"), text);
        } else if (!item && gui::settings::notifyNotRecognized()) {
          trayIcon_->showMessage(tr("Media is not recognized"), text);
        }
      });

  connect(track::torrents::autoCheck(), &track::torrents::AutoCheck::newEpisodesFound, this,
          [this](const int count, const bool isDownloading) {
            const auto text = isDownloading ? tr("Downloading %1 new episode(s).").arg(count)
                                            : tr("%1 new episode(s) can be downloaded.").arg(count);
            trayIcon_->showMessage(tr("New torrents"), text);
          });
}

void MainWindow::initActions() {
  ui_->actionProfile->setText(tr("Statistics"));
  ui_->actionProfile->setToolTip(tr("Statistics"));
  ui_->actionSynchronize->setToolTip(
      tr("Synchronize with %1").arg(sync::serviceName(sync::currentServiceId())));

  connect(ui_->actionAddNewFolder, &QAction::triggered, this, &MainWindow::addNewFolder);
  connect(ui_->actionExit, &QAction::triggered, this, &QApplication::quit, Qt::QueuedConnection);
  connect(ui_->actionSettings, &QAction::triggered, this, [this]() { SettingsDialog::show(this); });
  connect(ui_->actionAbout, &QAction::triggered, this, &MainWindow::about);
  connect(ui_->actionDonate, &QAction::triggered, this, &MainWindow::donate);
  connect(ui_->actionCheckForUpdates, &QAction::triggered, this, &MainWindow::checkForUpdates);
  connect(ui_->actionSupport, &QAction::triggered, this, &MainWindow::support);
  connect(ui_->actionProfile, &QAction::triggered, this, &MainWindow::profile);
  connect(ui_->actionDisplayWindow, &QAction::triggered, this, &MainWindow::displayWindow);
  connect(ui_->actionSynchronize, &QAction::triggered, this, &MainWindow::synchronize);

  ui_->actionToggleDetection->setChecked(track::media::detection()->isEnabled());
  connect(ui_->actionToggleDetection, &QAction::toggled, this,
          [](const bool checked) { track::settings::setDetectionEnabled(checked); });

  ui_->actionToggleSharing->setChecked(share::settings::enabled());
  connect(ui_->actionToggleSharing, &QAction::toggled, this,
          [](const bool checked) { share::settings::setEnabled(checked); });

  ui_->actionToggleSynchronization->setChecked(sync::settings::enabled());
  connect(ui_->actionToggleSynchronization, &QAction::toggled, this,
          [](const bool checked) { sync::settings::setEnabled(checked); });

  // Settings can also be changed from the settings dialog.
  const auto* store = taiga::settingsStore();
  store->observe(this, {track::settings::kDetectionEnabled}, [this] {
    ui_->actionToggleDetection->setChecked(track::settings::detectionEnabled());
  });
  store->observe(this, {share::settings::kEnabled},
                 [this] { ui_->actionToggleSharing->setChecked(share::settings::enabled()); });
  store->observe(this, {sync::settings::kEnabled}, [this] {
    ui_->actionToggleSynchronization->setChecked(sync::settings::enabled());
  });
}

void MainWindow::initIcons() {
  ui_->menuLibraryFolders->setIcon(theme()->getIcon("folder"));
  ui_->menuExport->setIcon(theme()->getIcon("export_notes"));

  ui_->actionAddNewFolder->setIcon(theme()->getIcon("create_new_folder"));
  ui_->actionAbout->setIcon(theme()->getIcon("info"));
  ui_->actionBack->setIcon(theme()->getIcon("arrow_back"));
  ui_->actionCheckForUpdates->setIcon(theme()->getIcon("cloud_download"));
  ui_->actionDonate->setIcon(theme()->getIcon("favorite"));
  ui_->actionExit->setIcon(theme()->getIcon("logout"));
  ui_->actionForward->setIcon(theme()->getIcon("arrow_forward"));
  ui_->actionMenu->setIcon(theme()->getIcon("menu"));
  ui_->actionPlayNextEpisode->setIcon(theme()->getIcon("skip_next"));
  ui_->actionPlayRandomAnime->setIcon(theme()->getIcon("shuffle"));
  ui_->actionProfile->setIcon(theme()->getIcon("bar_chart"));
  ui_->actionScanAvailableEpisodes->setIcon(theme()->getIcon("pageview"));
  ui_->actionSettings->setIcon(theme()->getIcon("settings"));
  ui_->actionSupport->setIcon(theme()->getIcon("help"));
  ui_->actionSynchronize->setIcon(theme()->getIcon("sync"));
}

void MainWindow::initNavigation() {
  navigationWidget_ = new NavigationWidget(this);
  // Connects to navigationWidget_'s signals on construction, so it must come after.
  navigationController_ = new NavigationController(this);

  const bool hasWatching = std::ranges::any_of(anime::db()->entries(), [](const auto& entry) {
    return entry.status == anime::list::Status::Watching;
  });
  if (hasWatching) {
    navigateToListStatus(anime::list::Status::Watching);
  } else {
    navigateTo(MainWindowPage::List);
  }

  ui_->splitter->insertWidget(0, navigationWidget_);
  navigationWidget_->setVisible(!session.mainWindowSidebarHidden());
}

void MainWindow::initNowPlaying() {
  nowPlayingWidget_ = new NowPlayingWidget(ui_->centralWidget);

  ui_->centralWidget->layout()->addWidget(nowPlayingWidget_);
  nowPlayingWidget_->hide();
}

void MainWindow::initPage(MainWindowPage page) {
  static QSet<MainWindowPage> initializedPages;

  if (initializedPages.contains(page)) return;

  static const auto initPage = [](QWidget* page, QWidget* widget) {
    const auto layout = new QHBoxLayout(page);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->addWidget(widget);
  };

  switch (page) {
    case MainWindowPage::Home:
      break;

    case MainWindowPage::Search:
      searchWidget_ = new SearchWidget(ui_->searchPage);
      initPage(ui_->searchPage, searchWidget_);
      break;

    case MainWindowPage::List:
      listWidget_ = new ListWidget(ui_->listPage);
      initPage(ui_->listPage, listWidget_);
      break;

    case MainWindowPage::History:
      historyWidget_ = new HistoryWidget(ui_->historyPage);
      initPage(ui_->historyPage, historyWidget_);
      break;

    case MainWindowPage::Library:
      libraryWidget_ = new LibraryWidget(ui_->libraryPage);
      initPage(ui_->libraryPage, libraryWidget_);
      break;

    case MainWindowPage::Torrents:
      torrentsWidget_ = new TorrentsWidget(ui_->torrentsPage);
      initPage(ui_->torrentsPage, torrentsWidget_);
      break;

    case MainWindowPage::Profile:
      qDeleteAll(ui_->profilePage->findChildren<QLabel*>());  // placeholder
      delete ui_->profilePage->layout();
      initPage(ui_->profilePage, new ProfileWidget(ui_->profilePage));
      break;
  }

  initializedPages.insert(page);
}

void MainWindow::initStatusbar() {
  const auto statusbar = new StatusBar(this);
  statusbar->setObjectName(ui_->statusbar->objectName());
  setStatusBar(statusbar);
  ui_->statusbar = statusbar;

  const auto spinner = new SpinnerWidget(this);
  const auto spinnerContainer = new QWidget(this);
  const auto spinnerLayout = new QVBoxLayout(spinnerContainer);
  spinnerLayout->setContentsMargins(0, 2, 0, 0);
  spinnerLayout->addWidget(spinner);
  ui_->statusbar->addPermanentWidget(spinnerContainer);

  statusBarController_ = new StatusBarController(this, statusbar, spinner);

  const QList<sync::Service*> services{
      sync::anilist::Service::instance(),
      sync::kitsu::Service::instance(),
      sync::myanimelist::Service::instance(),
  };
  for (auto* service : services) {
    connect(service, &sync::Service::authenticationCompleted, this,
            [this](const bool authenticated) {
              if (!authenticated) return;

              const auto senderService = qobject_cast<sync::Service*>(sender());
              const auto slug = sync::serviceSlug(senderService->id()).toStdString();
              const auto username = taiga::accounts()->serviceUsername(slug);

              statusBarController_->showMessage({
                  .source = StatusBarController::Source::Sync,
                  .text = tr("Logged in as %1.").arg(username),
                  .spin = false,
              });
            });
    connect(service, &sync::Service::listEntriesFetched, this, [this]() {
      statusBarController_->clearMessage(StatusBarController::Source::Sync);
      setEnabled(true);
    });
    connect(service, &sync::Service::errorOccurred, this, [this](const QString& message) {
      const auto senderService = qobject_cast<sync::Service*>(sender());
      statusBarController_->showMessage({
          .source = StatusBarController::Source::Sync,
          .text = sync::tagMessage(senderService->id(), message),
          .spin = false,
      });
      setEnabled(true);
    });
    connect(service, &sync::Service::transferProgress, this,
            [this](const qint64 current, const qint64 total) {
              statusBarController_->showMessage({
                  .source = StatusBarController::Source::Sync,
                  .text = tr("Synchronizing with %1... (%2)")
                              .arg(sync::serviceName(sync::currentServiceId()),
                                   gui::formatTransferProgress(current, total)),
              });
            });
  }

  connect(sync::queue(), &sync::Queue::changed, this, [this]() {
    if (sync::queue()->count() == 0) {
      statusBarController_->clearMessage(StatusBarController::Source::Sync);
      setEnabled(true);
    }
  });

  connect(sync::queue(), &sync::Queue::processing, this, [this](const int animeId) {
    const auto item = anime::db()->item(animeId);
    const auto entry = anime::db()->entry(animeId);
    if (!item || !entry) return;

    const auto title = anime::preferredTitle(*item);

    QString text;
    if (entry->pendingDelete) {
      text = tr("Deleting list entry... (%1)").arg(title);
    } else if (entry->id == anime::list::kUnknownId) {
      text = tr("Adding to list... (%1)").arg(title);
    } else {
      text = tr("Updating list entry... (%1)").arg(title);
    }

    statusBarController_->showMessage({
        .source = StatusBarController::Source::Sync,
        .text = text,
    });
  });

  connect(sync::queue(), &sync::Queue::queuedWhileUnauthenticated, this, [this](const int animeId) {
    const auto item = anime::db()->item(animeId);
    if (!item) return;

    statusBarController_->showMessage({
        .source = StatusBarController::Source::Sync,
        .text = tr("%1 is queued for update.").arg(anime::preferredTitle(*item)),
        .spin = false,
    });
  });

  connect(anime::db(), &anime::Database::itemDeleted, this, [this](const int, const Anime& item) {
    const auto title = anime::preferredTitle(item);
    if (title.empty()) return;

    statusBarController_->showMessage({
        .source = StatusBarController::Source::Sync,
        .text = tr("Anime removed from database: %1").arg(title),
        .spin = false,
    });
  });
}

void MainWindow::initToolbar() {
  ui_->toolbar->setIconSize(QSize{24, 24});

  // Menu
  {
    const auto button = static_cast<QToolButton*>(ui_->toolbar->widgetForAction(ui_->actionMenu));
    button->setPopupMode(QToolButton::InstantPopup);

    externalLinksMenu_ = new QMenu(tr("External links"), this);
    externalLinksMenu_->setIcon(theme()->getIcon("open_in_new"));
    connect(externalLinksMenu_, &QMenu::aboutToShow, this, [this] {
      externalLinksMenu_->clear();
      for (const auto& link : gui::settings::externalLinks()) {
        const auto line = QString::fromStdString(link);
        const auto separator = line.indexOf(u'|');
        if (line == u"-") {
          externalLinksMenu_->addSeparator();
        } else if (separator > 0) {
          const QUrl url{line.sliced(separator + 1).trimmed()};
          externalLinksMenu_->addAction(line.first(separator).trimmed(), this,
                                        [url] { QDesktopServices::openUrl(url); });
        }
      }
    });

    auto* actionToggleSidebar = new QAction(tr("Show sidebar"), this);
    actionToggleSidebar->setCheckable(true);
    actionToggleSidebar->setChecked(!session.mainWindowSidebarHidden());
    connect(actionToggleSidebar, &QAction::toggled, this, [this](const bool checked) {
      navigationWidget_->setVisible(checked);
      session.setMainWindowSidebarHidden(!checked);
    });

    button->setMenu([this, actionToggleSidebar] {
      auto menu = new QMenu(this);
      menu->addMenu(ui_->menuLibrary);
      menu->addMenu(externalLinksMenu_);
      menu->addAction(actionToggleSidebar);
      menu->addSeparator();
      menu->addAction(ui_->actionToggleDetection);
      menu->addAction(ui_->actionToggleSharing);
      menu->addAction(ui_->actionToggleSynchronization);
      menu->addSeparator();
      menu->addMenu(ui_->menuHelp);
      menu->addSeparator();
      menu->addAction(ui_->actionExit);
      return menu;
    }());
  }

  // Search box
  {
    searchBox_ = new QLineEdit();
    searchBox_->setClearButtonEnabled(true);
    searchBox_->setFixedWidth(320);
    searchBox_->setPlaceholderText(tr("Search"));

    const auto before = ui_->actionSettings;
    const auto insertSpacer = [this](QAction* before) {
      ui_->toolbar->insertWidget(before, [this]() {
        auto spacer = new QWidget(this);
        spacer->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
        return spacer;
      }());
    };

    insertSpacer(before);
    ui_->toolbar->insertWidget(before, searchBox_);
    insertSpacer(before);
  }
}

void MainWindow::initTrayIcon() {
  auto menu = new QMenu(this);
  menu->addAction(ui_->actionDisplayWindow);
  menu->setDefaultAction(ui_->actionDisplayWindow);
  menu->addSeparator();
  menu->addAction(ui_->actionPlayNextEpisode);
  menu->addAction(ui_->actionPlayRandomAnime);
  menu->addSeparator();
  menu->addAction(ui_->actionToggleDetection);
  menu->addAction(ui_->actionToggleSharing);
  menu->addAction(ui_->actionToggleSynchronization);
  menu->addSeparator();
  menu->addAction(ui_->actionSettings);
  menu->addSeparator();
  menu->addAction(ui_->actionExit);

#ifdef Q_OS_WINDOWS
  const QIcon trayIcon = windowIcon();
#else
  // Monochrome, like the other icons in Linux system trays
  const QIcon& trayIcon = theme()->getIcon("tray");
#endif
  trayIcon_ = new TrayIcon(this, trayIcon, menu);

  connect(trayIcon_, &TrayIcon::activated, this, &MainWindow::displayWindow);
  connect(trayIcon_, &TrayIcon::messageClicked, this, &MainWindow::displayWindow);

  connect(track::updateSession(), &track::UpdateSession::confirmationRequested, this,
          [this](const track::UpdateState& state) {
            if (isActiveWindow()) return;

            const auto episode = track::media::detection()->getCurrentEpisode();
            const auto item = episode ? anime::db()->item(episode->animeId()) : nullptr;
            if (!item) return;

            if (state.reason != track::UpdateDecision::Reason::SkipsAhead) {
              trayIcon_->showMessage(tr("Confirm list update"),
                                     tr("%1: do you want to update your list to episode %2?")
                                         .arg(QString::fromStdString(anime::preferredTitle(*item)))
                                         .arg(state.episode));
              return;
            }
            trayIcon_->showMessage(tr("Confirm list update"),
                                   tr("%1: episode %2 is ahead of your progress (%3).")
                                       .arg(QString::fromStdString(anime::preferredTitle(*item)))
                                       .arg(state.episode)
                                       .arg(state.previousEpisode));
          });

  connect(track::media::detection(), &track::media::Detection::currentEpisodeChanged, this,
          [this](std::optional<track::Episode> episode) {
            if (!episode) {
              trayIcon_->setBadge(TrayIcon::Badge::None);
            } else {
              const bool recognized = anime::db()->item(episode->animeId()) != nullptr;
              trayIcon_->setBadge(recognized ? TrayIcon::Badge::Success : TrayIcon::Badge::Error);
            }
          });
}

void MainWindow::closeEvent(QCloseEvent* event) {
  session.setMainWindowGeometry(saveGeometry());
  if (listWidget_) listWidget_->saveState();
  if (searchWidget_) searchWidget_->saveState();

  // Closed by the user, rather than by quitting the application.
  if (event->spontaneous()) {
    if (gui::settings::closeToTray() && canHideToTray()) {
      hide();
      event->ignore();
      if (!session.mainWindowTrayNoticeShown()) {
        session.setMainWindowTrayNoticeShown(true);
        trayIcon_->showMessage(tr("Taiga is still running"),
                               tr("Taiga keeps detecting what you watch in the background. "
                                  "To quit, use Exit from the tray menu."));
      }
      return;
    }
    QMetaObject::invokeMethod(qApp, &QApplication::quit, Qt::QueuedConnection);
  }

  event->accept();
}

void MainWindow::addNewFolder() {
  constexpr auto options =
      QFileDialog::ShowDirsOnly | QFileDialog::DontResolveSymlinks | QFileDialog::ReadOnly;

  const auto directory = QFileDialog::getExistingDirectory(this, tr("Add New Folder"), "", options);
  if (directory.isEmpty()) return;

  auto folders = track::settings::libraryFolders();
  const auto folder = QDir::toNativeSeparators(QDir::cleanPath(directory)).toStdString();
  if (std::ranges::contains(folders, folder)) return;

  folders.push_back(folder);
  track::settings::setLibraryFolders(folders);
}

void MainWindow::navigateTo(MainWindowPage page) {
  navigationController_->navigateTo(page);
}

void MainWindow::navigateToListStatus(anime::list::Status status) {
  navigationController_->navigateToListStatus(status);
}

void MainWindow::updateTitle() {
  auto title = u"Taiga"_s;

  if (app::get()->isDebug()) {
    title += u" [debug]"_s;
  }

  setWindowTitle(title);
}

void MainWindow::displayWindow() {
  show();
  setWindowState((windowState() & ~Qt::WindowMinimized) | Qt::WindowActive);
  raise();
  activateWindow();
}

bool MainWindow::canHideToTray() const {
  return trayIcon_ && trayIcon_->isAvailable();
}

void MainWindow::about() {
  displayAboutDialog(this);
}

void MainWindow::checkForUpdates() const {
  // Releases of this fork. The ones of the original project don't run on Linux.
  QDesktopServices::openUrl(QUrl("https://github.com/kohakkou/taiga-linux/releases"));
}

void MainWindow::playNextEpisode() {
  if (track::playNextEpisodeOfLastWatched()) {
    statusBarController_->clearMessage(StatusBarController::Source::Playback);
    return;
  }
  statusBarController_->showMessage({
      .source = StatusBarController::Source::Playback,
      .text = tr("Could not find the next episode of the last watched anime."),
      .spin = false,
  });
}

void MainWindow::playRandomAnime() {
  if (track::playRandomAnime()) {
    statusBarController_->clearMessage(StatusBarController::Source::Playback);
    return;
  }
  statusBarController_->showMessage({
      .source = StatusBarController::Source::Playback,
      .text = tr("Could not find any new episode to play."),
      .spin = false,
  });
}

void MainWindow::donate() const {
  QDesktopServices::openUrl(QUrl("https://taiga.moe/#donate"));
}

void MainWindow::support() const {
  QDesktopServices::openUrl(QUrl("https://taiga.moe/#support"));
}

void MainWindow::synchronize() {
  setEnabled(false);

  const auto serviceName = sync::serviceName(sync::currentServiceId());
  const auto text = sync::willAuthenticate() ? tr("Authenticating with %1...").arg(serviceName)
                                             : tr("Synchronizing with %1...").arg(serviceName);

  statusBarController_->showMessage({
      .source = StatusBarController::Source::Sync,
      .text = text,
  });

  if (!sync::synchronize()) {
    statusBarController_->clearMessage(StatusBarController::Source::Sync);
    setEnabled(true);
  }
}

void MainWindow::profile() {
  navigateTo(MainWindowPage::Profile);
}

}  // namespace gui
