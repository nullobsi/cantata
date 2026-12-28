// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../mpd-interface/folderartwork.h"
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

QTEST_APPLESS_MAIN(FolderArtworkTest)
#include "folderartwork_test.moc"
