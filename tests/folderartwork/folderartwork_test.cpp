// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../mpd-interface/folderartwork.h"
#include "../../mpd-interface/folderthumbnailcache.h"
#include <QtTest>

class FolderArtworkTest : public QObject {
	Q_OBJECT

	static QImage solid(Qt::GlobalColor color, int width = 128)
	{
		QImage image(width, 128, QImage::Format_RGB32);
		image.fill(color);
		return image;
	}

private Q_SLOTS:
	void persistentCache()
	{
		QTemporaryDir tmp;
		QVERIFY(tmp.isValid());
		const auto root = tmp.path();
		QImage image;
		{
			FolderThumbnailCache cache(root, "server");
			cache.save("A", solid(Qt::red));
			cache.save("A/Album", solid(Qt::green));
			cache.save("A/Album/Disc", solid(Qt::blue));
			cache.save("A/Album2", solid(Qt::yellow));
		}
		FolderThumbnailCache cache(root, "server");
		QVERIFY(cache.load("A/Album", image));
		QCOMPARE(image.size(), QSize(128, 128));
		QVERIFY(image.pixelColor(0, 0).green() > 245);
		QVERIFY(!FolderThumbnailCache(root, "other").load("A/Album", image));
		cache.invalidatePreview("A/Album");
		QVERIFY(!cache.load("A", image));
		QVERIFY(!cache.load("A/Album", image));
		QVERIFY(cache.load("A/Album/Disc", image));
		QVERIFY(cache.load("A/Album2", image));
		cache.invalidate("A/Album");
		QVERIFY(!cache.load("A", image));
		QVERIFY(!cache.load("A/Album", image));
		QVERIFY(!cache.load("A/Album/Disc", image));
		QVERIFY(cache.load("A/Album2", image));
		cache.save("A/Album/Disc", solid(Qt::blue));
		QVERIFY(cache.load("A/Album/Disc", image));
	}

	void removedFolders()
	{
		QTemporaryDir tmp;
		QVERIFY(tmp.isValid());
		FolderThumbnailCache cache(tmp.path(), "server");
		cache.reconcile("A", {"A/B", "A/BB"});
		cache.reconcile("A/B", {"A/B/Disc"});
		cache.save("A/B", solid(Qt::red));
		cache.save("A/B/Disc", solid(Qt::blue));
		cache.save("A/BB", solid(Qt::green));
		FolderThumbnailCache other(tmp.path(), "other");
		other.save("A/B", solid(Qt::yellow));
		FolderThumbnailCache reopened(tmp.path(), "server");
		QImage image;
		reopened.reconcile("A", {"wrong/path"});
		QVERIFY(cache.load("A/B", image));
		reopened.reconcile("A", {"A/New", "A/BB"});
		QVERIFY(!cache.load("A/B", image));
		QVERIFY(!cache.load("A/B/Disc", image));
		QVERIFY(cache.load("A/BB", image));
		QVERIFY(other.load("A/B", image));
		reopened.reconcile("A", {});
		QVERIFY(!cache.load("A/BB", image));
	}

	void limits()
	{
		QTemporaryDir tmp;
		QVERIFY(tmp.isValid());
		FolderThumbnailCache old(tmp.path(), "server");
		FolderThumbnailCache recent(tmp.path(), "other");
		old.save("Old", solid(Qt::red));
		QDirIterator it(tmp.path(), {"*.thumb"}, QDir::Files, QDirIterator::Subdirectories);
		QVERIFY(it.hasNext());
		QFile file(it.next());
		auto age = [&]() {
			QVERIFY(file.open(QIODevice::ReadWrite));
			QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-10), QFileDevice::FileModificationTime));
			file.close();
		};
		age();
		recent.save("New", solid(Qt::red));
		FolderThumbnailCache::trim(tmp.path(), 0, 0);
		QVERIFY(file.exists());
		QImage image;
		QVERIFY(old.load("Old", image));
		FolderThumbnailCache::trim(tmp.path(), 5, 0);
		QVERIFY(file.exists());
		age();
		FolderThumbnailCache::trim(tmp.path(), 0, file.size());
		QVERIFY(!file.exists());
		QVERIFY(recent.load("New", image));
		old.save("Old", solid(Qt::red));
		age();
		FolderThumbnailCache::trim(tmp.path(), 5, 0);
		QVERIFY(!file.exists());
		QVERIFY(recent.load("New", image));
	}

	void negativeCacheAndCorruption()
	{
		QTemporaryDir tmp;
		QVERIFY(tmp.isValid());
		FolderThumbnailCache cache(tmp.path(), "server");
		QImage image;
		cache.save("Album", {});
		QVERIFY(cache.load("Album", image));
		QVERIFY(image.isNull());
		QDirIterator it(tmp.path(), {"*.thumb"}, QDir::Files, QDirIterator::Subdirectories);
		QVERIFY(it.hasNext());
		QFile file(it.next());
		QVERIFY(file.open(QIODevice::ReadWrite));
		QVERIFY(file.setFileTime(QDateTime::currentDateTime().addDays(-2), QFileDevice::FileModificationTime));
		file.close();
		QVERIFY(!cache.load("Album", image));
		cache.save("Album", solid(Qt::blue));
		QVERIFY(file.resize(48));
		QVERIFY(!cache.load("Album", image));
		cache.save("Album", solid(Qt::red));
		QVERIFY(cache.load("Album", image));
	}

	void emptyAndDuplicateImages()
	{
		FolderArtwork art;
		art.add({});
		QVERIFY(art.render().isNull());
		art.add(solid(Qt::red));
		art.add(solid(Qt::red, 256));
		art.add(solid(Qt::green));
		QCOMPARE(art.render().pixelColor(96, 32), QColor(Qt::green));
	}

	void centerCrop()
	{
		auto wide = solid(Qt::red, 256);
		QPainter painter(&wide);
		painter.fillRect(64, 0, 128, 128, Qt::blue);
		painter.end();
		QCOMPARE(FolderArtwork::square(wide), FolderArtwork::square(solid(Qt::blue)));
	}

	void layouts()
	{
		FolderArtwork art;
		art.add(solid(Qt::red));
		QCOMPARE(art.render().size(), QSize(128, 128));
		QCOMPARE(art.render().pixelColor(96, 96), QColor(Qt::red));
		art.add(solid(Qt::green));
		QCOMPARE(art.render().pixelColor(32, 96), QColor(Qt::red));
		QCOMPARE(art.render().pixelColor(96, 96), QColor(Qt::green));
		art.add(solid(Qt::blue));
		QCOMPARE(art.render().pixelColor(32, 96), QColor(Qt::blue));
		QCOMPARE(art.render().pixelColor(96, 96), QColor(Qt::blue));
		QVERIFY(!art.full());
		art.add(solid(Qt::yellow));
		QVERIFY(art.full());
		art.add(solid(Qt::black));
		const auto result = art.render();
		QCOMPARE(result.pixelColor(32, 32), QColor(Qt::red));
		QCOMPARE(result.pixelColor(96, 32), QColor(Qt::green));
		QCOMPARE(result.pixelColor(32, 96), QColor(Qt::blue));
		QCOMPARE(result.pixelColor(96, 96), QColor(Qt::yellow));
	}
};

QTEST_GUILESS_MAIN(FolderArtworkTest)
#include "folderartwork_test.moc"
