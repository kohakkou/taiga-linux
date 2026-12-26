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

#include "settings_page_list.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QFormLayout>
#include <QGroupBox>
#include <QStackedWidget>
#include <QVBoxLayout>
#include <algorithm>

#include "gui/settings/settings.hpp"
#include "ui_settings_dialog.h"

namespace gui {

SettingsPageList::SettingsPageList(Ui::SettingsDialog* ui, QDialog* dialog)
    : SettingsPage(ui, dialog), page_(new QWidget(ui->stackedWidget)) {
  auto* layout = new QVBoxLayout(page_);
  layout->setContentsMargins(0, 0, 0, 0);
  layout->setSpacing(12);
  ui->stackedWidget->addWidget(page_);

  {
    auto* groupBox = new QGroupBox(tr("Actions"), page_);
    auto* form = new QFormLayout(groupBox);

    const auto addActions = [groupBox, form](const QString& label) {
      using settings::ListAction;
      auto* comboBox = new QComboBox(groupBox);
      comboBox->addItem(tr("Do nothing"), static_cast<int>(ListAction::Nothing));
      comboBox->addItem(tr("Edit details"), static_cast<int>(ListAction::Edit));
      comboBox->addItem(tr("Open folder"), static_cast<int>(ListAction::OpenFolder));
      comboBox->addItem(tr("Play next episode"), static_cast<int>(ListAction::PlayNextEpisode));
      comboBox->addItem(tr("View details"), static_cast<int>(ListAction::Details));
      comboBox->addItem(tr("View anime page"), static_cast<int>(ListAction::AnimePage));
      form->addRow(label, comboBox);
      return comboBox;
    };
    doubleClickComboBox_ = addActions(tr("Double click:"));
    middleClickComboBox_ = addActions(tr("Middle click:"));

    layout->addWidget(groupBox);
  }

  {
    auto* groupBox = new QGroupBox(tr("Episodes"), page_);
    auto* groupLayout = new QVBoxLayout(groupBox);

    const auto addCheckBox = [groupBox, groupLayout](const QString& text) {
      auto* checkBox = new QCheckBox(text, groupBox);
      groupLayout->addWidget(checkBox);
      return checkBox;
    };
    highlightCheckBox_ = addCheckBox(tr("Highlight anime if the next episode is available"));
    highlightedOnTopCheckBox_ = addCheckBox(tr("Display highlighted anime at the top"));
    showAiredCheckBox_ = addCheckBox(tr("Show aired episodes in progress bars"));
    showAvailableCheckBox_ = addCheckBox(tr("Show episodes in library folders in progress bars"));
    connect(highlightCheckBox_, &QCheckBox::toggled, highlightedOnTopCheckBox_,
            &QWidget::setEnabled);

    layout->addWidget(groupBox);
  }

  layout->addStretch();
}

QWidget* SettingsPageList::page() const {
  return page_;
}

void SettingsPageList::load() {
  const auto select = [](QComboBox* comboBox, const settings::ListAction action) {
    comboBox->setCurrentIndex(std::max(0, comboBox->findData(static_cast<int>(action))));
  };
  select(doubleClickComboBox_, settings::listDoubleClickAction());
  select(middleClickComboBox_, settings::listMiddleClickAction());

  highlightCheckBox_->setChecked(settings::listHighlightNewEpisodes());
  highlightedOnTopCheckBox_->setEnabled(highlightCheckBox_->isChecked());
  highlightedOnTopCheckBox_->setChecked(settings::listHighlightedOnTop());
  showAiredCheckBox_->setChecked(settings::listShowAiredEpisodes());
  showAvailableCheckBox_->setChecked(settings::listShowAvailableEpisodes());
}

void SettingsPageList::apply() const {
  const auto selected = [](const QComboBox* comboBox) {
    return static_cast<settings::ListAction>(comboBox->currentData().toInt());
  };
  settings::setListDoubleClickAction(selected(doubleClickComboBox_));
  settings::setListMiddleClickAction(selected(middleClickComboBox_));

  settings::setListHighlightNewEpisodes(highlightCheckBox_->isChecked());
  settings::setListHighlightedOnTop(highlightedOnTopCheckBox_->isChecked());
  settings::setListShowAiredEpisodes(showAiredCheckBox_->isChecked());
  settings::setListShowAvailableEpisodes(showAvailableCheckBox_->isChecked());
}

}  // namespace gui
