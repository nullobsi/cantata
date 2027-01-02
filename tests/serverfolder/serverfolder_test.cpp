// SPDX-License-Identifier: GPL-2.0-or-later
#include "../../mpd-interface/serverfolder.h"
#include <QtTest>

class ServerFolderTest : public QObject {
	Q_OBJECT

private Q_SLOTS:
	void mountBoundaries()
	{
		const QByteArray listing("mount: \nstorage: /music\nmount: Jazz/Live\nstorage: /concerts\nmount: Jazz\nstorage: /jazz\nOK\n");
		const auto nested = ServerFolder::findMount(listing, "Jazz/Live/2025");
		QCOMPARE(nested.root, QString("/concerts"));
		QCOMPARE(nested.suffix, QString("2025"));
		QCOMPARE(ServerFolder::findMount(listing, "Jazz2").root, QString("/music"));
		QCOMPARE(ServerFolder::findMount(listing, "Jazz").suffix, QString());
		const auto missing = ServerFolder::findMount("mount: \nOK\n", "Album");
		QVERIFY(missing.root.isEmpty());
		QCOMPARE(missing.suffix, QString("Album"));
	}

	void paths()
	{
		QTemporaryDir tmp;
		QVERIFY(tmp.isValid());
		const QString path = QString::fromUtf8("Artist/Альбом [FLAC] '2026");
		QVERIFY(QDir(tmp.path()).mkpath(path));
		const auto url = QUrl::fromLocalFile(tmp.path()).toString();
		QCOMPARE(ServerFolder::resolve(ServerFolder::localRoot(url), path), QDir(tmp.path()).filePath(path));
		QVERIFY(ServerFolder::resolve(tmp.path(), "missing").isEmpty());
		QVERIFY(ServerFolder::resolve(tmp.path(), "../").isEmpty());
		QVERIFY(!ServerFolder::validPath("/absolute"));
		QVERIFY(!ServerFolder::validPath("artist/../album"));
		QVERIFY(!ServerFolder::validPath("artist//album"));
		QVERIFY(!ServerFolder::validPath(""));
		QVERIFY(ServerFolder::localRoot("https://example.org/music").isEmpty());
#ifdef Q_OS_WIN
		QVERIFY(!ServerFolder::validPath("..\\outside"));
		QVERIFY(ServerFolder::localRoot("/mnt/music").isEmpty());
		QCOMPARE(ServerFolder::localRoot("smb://server/Music%20Library"), QString("//server/Music Library"));
		QVERIFY(ServerFolder::localRoot("smb://user@server/share").isEmpty());
		QVERIFY(ServerFolder::localRoot("smb://server/share/../other").isEmpty());
#endif
	}
};

QTEST_GUILESS_MAIN(ServerFolderTest)
#include "serverfolder_test.moc"
