/*
 * Cantata
 *
 * Copyright (c) 2011-2022 Craig Drummond <craig.p.drummond@gmail.com>
 *
 */
/* This file is part of Clementine.
   Copyright 2010, David Sansome <me@davidsansome.com>

   Clementine is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   Clementine is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with Clementine.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "lyricsettings.h"
#include "config.h"
#include "gui/settings.h"
#include "ultimatelyrics.h"
#include "ultimatelyricsprovider.h"
#include <QCheckBox>
#include <QGridLayout>
#include <QVBoxLayout>

LyricSettings::LyricSettings(QWidget* p)
	: ToggleList(p), loadedXml(false), useProviders(nullptr), useLrclib(nullptr)
{
	label->setText(tr("Choose the websites you want to use when searching for lyrics."));

	QWidget* opts = new QWidget(this);
	QVBoxLayout* optsLayout = new QVBoxLayout(opts);
	optsLayout->setContentsMargins(0, 0, 0, 0);

	// LRCLIB — первой строкой
	useLrclib = new QCheckBox(tr("Get song lyrics from the LRCLIB API (lrclib.net)"), opts);
	useProviders = new QCheckBox(tr("Get song lyrics from websites"), opts);

	optsLayout->addWidget(useLrclib);
	optsLayout->addWidget(useProviders);

	// Вставляем блок чекбоксов в самое начало layout'а ToggleList.
	QLayout* lyt = layout();
	if (QVBoxLayout* box = qobject_cast<QVBoxLayout*>(lyt)) {
		box->insertWidget(0, opts);
	}
	else if (QGridLayout* grid = qobject_cast<QGridLayout*>(lyt)) {
		struct Pos {
			QLayoutItem* item;
			int r;
			int c;
			int rs;
			int cs;
			Qt::Alignment align;
		};
		const int cols = qMax(1, grid->columnCount());
		QList<Pos> saved;
		while (grid->count() > 0) {
			int r = 0, c = 0, rs = 1, cs = 1;
			grid->getItemPosition(0, &r, &c, &rs, &cs);
			QLayoutItem* item = grid->takeAt(0);
			saved.append(Pos{ item, r, c, rs, cs, item ? item->alignment() : Qt::Alignment() });
		}
		for (const Pos& pos : saved) {
			grid->addItem(pos.item, pos.r + 1, pos.c, pos.rs, pos.cs, pos.align);
		}
		grid->addWidget(opts, 0, 0, 1, cols);
	}
	else {
		lyt->addWidget(opts);
	}

	connect(useProviders, SIGNAL(toggled(bool)), SLOT(toggleProviders(bool)));
}

void LyricSettings::load()
{
	useProviders->setChecked(Settings::self()->lyricsProvidersEnabled());
	useLrclib->setChecked(Settings::self()->lrclibLyricsEnabled());
	toggleProviders(useProviders->isChecked());
}

void LyricSettings::save()
{
	Settings::self()->saveLyricsProvidersEnabled(useProviders->isChecked());
	Settings::self()->saveLrclibLyricsEnabled(useLrclib->isChecked());

	if (!loadedXml) {
		return;
	}

	QStringList enabled;
	for (int i = 0; i < selected->count(); ++i) {
		enabled.append(selected->item(i)->data(Qt::UserRole).toString());
	}

	UltimateLyrics::self()->setEnabled(enabled);
}

void LyricSettings::showEvent(QShowEvent* e)
{
	if (!loadedXml) {
		const QList<UltimateLyricsProvider*>& lprov = UltimateLyrics::self()->getProviders();

		available->clear();
		selected->clear();
		for (const UltimateLyricsProvider* provider : lprov) {
			QListWidgetItem* item = new QListWidgetItem(provider->isEnabled() ? selected : available);
			item->setText(provider->displayName());
			item->setData(Qt::UserRole, provider->getName());
		}
		loadedXml = true;
	}

	toggleProviders(useProviders->isChecked());
	QWidget::showEvent(e);
}

void LyricSettings::toggleProviders(bool enabled)
{
	available->setEnabled(enabled);
	selected->setEnabled(enabled);

	if (!enabled) {
		addButton->setEnabled(false);
		removeButton->setEnabled(false);
		upButton->setEnabled(false);
		downButton->setEnabled(false);
	}
	else {
		availableChanged(available->currentItem());
		selectedChanged(selected->currentItem());
	}
}

#include "moc_lyricsettings.cpp"
