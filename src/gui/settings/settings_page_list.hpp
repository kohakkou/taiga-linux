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

#include "gui/settings/settings_page.hpp"

class QCheckBox;
class QComboBox;
class QWidget;

namespace gui {

// Built in code, like the other pages of this fork (see SettingsPageTorrents)
class SettingsPageList final : public SettingsPage {
  Q_OBJECT
  Q_DISABLE_COPY_MOVE(SettingsPageList)

public:
  SettingsPageList(Ui::SettingsDialog* ui, QDialog* dialog);
  ~SettingsPageList() override = default;

  QWidget* page() const;

  void load() override;
  void apply() const override;

private:
  QCheckBox* highlightCheckBox_ = nullptr;
  QCheckBox* highlightedOnTopCheckBox_ = nullptr;
  QCheckBox* showAiredCheckBox_ = nullptr;
  QCheckBox* showAvailableCheckBox_ = nullptr;
  QComboBox* doubleClickComboBox_ = nullptr;
  QComboBox* middleClickComboBox_ = nullptr;
  QWidget* page_ = nullptr;
};

}  // namespace gui
