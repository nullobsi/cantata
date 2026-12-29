// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "folderartwork.h"
#include <QFile>
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QSaveFile>

// Used only on the MPD worker thread. File names never contain server paths.
class FolderThumbnailCache {
public:
	FolderThumbnailCache(const QString& root, const QString& server, qint64 version = 0)
		: revision(QByteArray::number(version) + '\n')
	{
		if (!root.isEmpty()) {
			const auto directory = QDir(root).filePath(key(server));
			if (QDir().mkpath(directory)) {
				dir = directory;
			}
		}
	}

	bool load(const QString& path, QImage& image) const
	{
		if (dir.isEmpty()) {
			return false;
		}
		QFile file(base(path) + ".thumb");
		if (!file.open(QIODevice::ReadOnly) || file.read(revision.size()) != revision) {
			return false;
		}
		const auto kind = file.read(1);
		if (kind == "N") {
			image = {};
			return QFileInfo(file).lastModified().addSecs(86400) > QDateTime::currentDateTime();
		}
		if (kind != "J" || file.size() > 1024 * 1024) {
			return false;
		}
		image = QImage::fromData(file.readAll(), "JPEG");
		return image.size() == QSize(FolderArtwork::edge, FolderArtwork::edge);
	}

	void save(const QString& path, const QImage& image) const
	{
		if (dir.isEmpty()) {
			return;
		}
		QSaveFile file(base(path) + ".thumb");
		if (file.open(QIODevice::WriteOnly) && file.write(revision) == revision.size()
		    && file.write(image.isNull() ? "N" : "J", 1) == 1
		    && (image.isNull() || image.save(&file, "JPEG", 90))) {
			file.commit();
		}
	}

private:
	static QString key(const QString& text)
	{
		return QString::fromLatin1(QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256).toHex());
	}

	QString base(const QString& path) const { return QDir(dir).filePath(key(path)); }

	QByteArray revision;
	QString dir;
};
