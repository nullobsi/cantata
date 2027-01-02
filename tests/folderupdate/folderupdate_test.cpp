// SPDX-License-Identifier: GPL-2.0-or-later
#include "gui/mpdbrowsepage.h"
#include "mpd-interface/mpdconnection.h"
#include "mpd-interface/mpdstats.h"
#include "widgets/icons.h"
#include "widgets/itemview.h"
#include <QApplication>
#include <QContextMenuEvent>
#include <QMenu>
#include <QScrollBar>
#include <QSettings>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeView>
#include <QtTest>

class FolderUpdateTest : public QObject {
	Q_OBJECT

private Q_SLOTS:
	void updateLoadedBranch()
	{
		MpdBrowsePage page(nullptr);
		auto* model = page.findChild<BrowseModel*>();
		auto* tree = page.findChild<QTreeView*>();
		auto* mpd = MPDConnection::self();
		QVERIFY(model && tree);
		model->setEnabled(true);
		QVERIFY(disconnect(model, SIGNAL(listFolder(QString)), mpd, SLOT(listFolder(QString))));
		QSignalSpy listings(model, &BrowseModel::listFolder);
		QSignalSpy resets(model, &QAbstractItemModel::modelReset);

		emit mpd->folderContents("", {"Artist", "Artist2"}, {});
		emit mpd->folderContents("Artist", {"Artist/Album", "Artist/Closed"}, {});
		emit mpd->folderContents("Artist/Album", {"Artist/Album/Disc 1", "Artist/Album/Disc 2"}, {});
		emit mpd->folderContents("Artist2", {"Artist2/Other"}, {});
		const auto artist = model->index(0, 0, {});
		QPersistentModelIndex album(model->index(0, 0, artist));
		QPersistentModelIndex other(model->index(1, 0, {}));
		tree->resize(300, 64);
		tree->expand(artist);
		tree->expand(album);
		tree->setCurrentIndex(album);
		tree->doItemsLayout();
		tree->verticalScrollBar()->setValue(1);
		const int scroll = tree->verticalScrollBar()->value();
		QVERIFY(scroll > 0);

		MPDStatsValues stats;
		stats.dbUpdate = 100;
		emit mpd->statsUpdated(stats);
		stats.folderScan = true;
		stats.dbUpdate = 101;
		emit mpd->statsUpdated(stats);
		stats.folderScan = false;
		emit mpd->statsUpdated(stats);
		listings.clear();
		emit mpd->folderScanFinished("Artist", false);
		QCOMPARE(listings.count(), 2);
		QCOMPARE(listings.at(0).first().toString(), QString("Artist"));
		QCOMPARE(listings.at(1).first().toString(), QString("Artist/Album"));
		emit mpd->folderContents("Artist", {"Artist/AAA", "Artist/Album", "Artist/Closed"}, {});
		emit mpd->folderContents("Artist/Album", {"Artist/Album/Disc 2"}, {});
		QCOMPARE(album.row(), 1);
		QCOMPARE(model->rowCount(album), 1);
		QCOMPARE(model->index(0, 0, album).data().toString(), QString("Disc 2"));
		QVERIFY(tree->isExpanded(album) && tree->isExpanded(artist));
		QVERIFY(tree->selectionModel()->isSelected(album));
		QCOMPARE(tree->verticalScrollBar()->value(), scroll);

		emit mpd->folderScanFinished("Artist", false);
		emit mpd->folderContents("Artist", {"Artist/Album", "Artist/AAA"}, {});
		emit mpd->folderListingFailed("Artist/Album");
		QCOMPARE(album.row(), 0);
		QCOMPARE(model->rowCount(album), 1);
		QVERIFY(tree->isExpanded(album) && tree->selectionModel()->isSelected(album));
		QVERIFY(other.isValid());
		QCOMPARE(model->rowCount(other), 1);
		// A selected folder may never have been expanded.
		listings.clear();
		emit mpd->folderScanFinished("Artist/AAA", true);
		QCOMPARE(listings.count(), 1);
		QCOMPARE(listings.first().first().toString(), QString("Artist/AAA"));
		emit mpd->folderListingFailed("Artist/AAA");
		QVERIFY(model->canFetchMore(model->index(1, 0, artist)));
		QCOMPARE(resets.count(), 0);
	}

	void shiftMenu()
	{
		MpdBrowsePage page(nullptr);
		auto* model = page.findChild<BrowseModel*>();
		auto* tree = page.findChild<QTreeView*>();
		auto* mpd = MPDConnection::self();
		QVERIFY(model && tree);
		model->setEnabled(true);
		disconnect(model, SIGNAL(listFolder(QString)), mpd, SLOT(listFolder(QString)));
		QVERIFY(disconnect(&page, &MpdBrowsePage::scanFolder, mpd, &MPDConnection::scanFolder));
		QSignalSpy scans(&page, &MpdBrowsePage::scanFolder);
		emit mpd->folderContents("", {"Album"}, {});
		tree->setCurrentIndex(model->index(0, 0, {}));
		for (bool force : {false, true}) {
			QTimer::singleShot(0, &page, [force]() {
				auto* menu = qobject_cast<QMenu*>(QApplication::activePopupWidget());
				QVERIFY(menu);
				for (auto* action : menu->actions()) {
					if (action->text().startsWith("Update This Folder")) {
						menu->setActiveAction(action);
						if (force) {
							QTest::keyPress(menu, Qt::Key_Shift);
						}
						QTest::keyClick(menu, Qt::Key_Return, force ? Qt::ShiftModifier : Qt::NoModifier);
						return;
					}
				}
				menu->close();
				QFAIL("Missing update action");
			});
			QContextMenuEvent event(QContextMenuEvent::Mouse, QPoint(10, 10), QPoint(40, 40));
			QApplication::sendEvent(tree->viewport(), &event);
			QCOMPARE(scans.count(), 1);
			const auto arguments = scans.takeFirst();
			QCOMPARE(arguments.first().toString(), QString("Album"));
			QCOMPARE(arguments.last().toBool(), force);
		}
	}
};

int main(int argc, char** argv)
{
	QApplication app(argc, argv);
	QTemporaryDir dir;
	if (!dir.isValid()) {
		return 1;
	}
	app.setOrganizationName("CantataTest");
	app.setApplicationName("FolderUpdateTest");
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
	Icons::self()->initIcons();
	ItemView::setup();
	FolderUpdateTest test;
	return QTest::qExec(&test, argc, argv);
}

#include "folderupdate_test.moc"
