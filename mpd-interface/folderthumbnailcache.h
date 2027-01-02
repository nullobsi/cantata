// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include "folderartwork.h"
#include <QCryptographicHash>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QSaveFile>
#include <QSet>
#include <QUuid>
#include <algorithm>

// Used only on the MPD worker thread. File names never contain server paths.
class FolderThumbnailCache {
public:
	FolderThumbnailCache(const QString& root, const QString& server)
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
		if (!file.open(QIODevice::ReadOnly) || file.read(32) != revision(path)) {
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
		if (image.size() != QSize(FolderArtwork::edge, FolderArtwork::edge)) {
			return false;
		}
		// Track use without rewriting the JPEG. Never extend a negative entry's TTL.
		if (QFileInfo(file).lastModified().secsTo(QDateTime::currentDateTime()) >= 3600) {
			file.close();
			if (file.open(QIODevice::ReadWrite | QIODevice::ExistingOnly)) {
				file.setFileTime(QDateTime::currentDateTime(), QFileDevice::FileModificationTime);
			}
		}
		return true;
	}

	void save(const QString& path, const QImage& image) const
	{
		if (dir.isEmpty()) {
			return;
		}
		QSaveFile file(base(path) + ".thumb");
		if (file.open(QIODevice::WriteOnly) && file.write(revision(path)) == 32
		    && file.write(image.isNull() ? "N" : "J", 1) == 1
		    && (image.isNull() || image.save(&file, "JPEG", 90))) {
			file.commit();
		}
	}

	void invalidate(QString path) const
	{
		if (dir.isEmpty() || path.isEmpty()) {
			return;
		}
		// One marker invalidates even unopened descendants without walking the library.
		QSaveFile marker(base(path) + ".rev");
		if (marker.open(QIODevice::WriteOnly) && marker.write(QUuid::createUuid().toRfc4122()) == 16) {
			marker.commit();
		}
		invalidatePreview(path);
	}

	void invalidatePreview(QString path) const
	{
		if (dir.isEmpty()) {
			return;
		}
		// Parent collages may also include the changed folder.
		while (!path.isEmpty()) {
			QFile::remove(base(path) + ".thumb");
			path = parent(path);
		}
	}

	// Only call with a complete, successful directory listing. Store fixed-size
	// digests so an index cannot introduce filesystem paths during cleanup.
	void reconcile(const QString& folder, const QStringList& children) const
	{
		if (dir.isEmpty()) {
			return;
		}
		const QString prefix = folder.isEmpty() || folder == "/" ? QString() : folder + '/';
		const auto index = base(prefix.isEmpty() ? QString() : folder) + ".children";
		QSet<QByteArray> current;
		for (const auto& child : children) {
			if (!child.startsWith(prefix) || child.size() <= prefix.size() || child.indexOf('/', prefix.size()) >= 0) {
				return;
			}
			current.insert(digest(child));
		}
		const auto previous = readChildren(index);
		if (previous == current) {
			return;
		}
		auto pending = (previous - current).values();
		QSet<QByteArray> visited = current;
		while (!pending.isEmpty()) {
			const auto id = pending.takeLast();
			if (visited.contains(id)) {
				continue;
			}
			visited.insert(id);
			const auto path = QDir(dir).filePath(QString::fromLatin1(id.toHex()));
			pending.append(readChildren(path + ".children").values());
			QFile::remove(path + ".thumb");
			QFile::remove(path + ".rev");
			QFile::remove(path + ".children");
		}
		if (current.isEmpty()) {
			QFile::remove(index);
			return;
		}
		QSaveFile out(index);
		if (out.open(QIODevice::WriteOnly)) {
			for (const auto& id : current) {
				if (out.write(id) != id.size()) {
					return;
				}
			}
			out.commit();
		}
	}

	// Global limits apply to image payloads across all connection profiles.
	static void trim(const QString& root, int days, qint64 bytes)
	{
		if (root.isEmpty() || (days <= 0 && bytes <= 0)) {
			return;
		}
		QFileInfoList files;
		qint64 total = 0;
		const auto cutoff = QDateTime::currentDateTime().addDays(-days);
		const auto servers = QDir(root).entryInfoList(QDir::Dirs | QDir::NoDotAndDotDot | QDir::NoSymLinks);
		for (const auto& server : servers) {
			const auto entries = QDir(server.filePath()).entryInfoList({"*.thumb"}, QDir::Files | QDir::NoSymLinks, QDir::Unsorted);
			for (const auto& entry : entries) {
				total += entry.size();
				files.append(entry);
			}
		}
		std::sort(files.begin(), files.end(), [](const QFileInfo& a, const QFileInfo& b) {
			return a.lastModified() < b.lastModified();
		});
		for (const auto& file : files) {
			if ((days <= 0 || file.lastModified() >= cutoff) && (bytes <= 0 || total <= bytes)) {
				break;
			}
			if (QFileInfo(file.filePath()).lastModified() == file.lastModified() && QFile::remove(file.filePath())) {
				total -= file.size();
			}
		}
	}

private:
	static QSet<QByteArray> readChildren(const QString& path)
	{
		QSet<QByteArray> result;
		QFile file(path);
		if (file.open(QIODevice::ReadOnly)) {
			while (!file.atEnd()) {
				const auto id = file.read(32);
				if (id.size() != 32) {
					return {};
				}
				result.insert(id);
			}
		}
		return result;
	}

	static QString parent(const QString& path)
	{
		const auto slash = path.lastIndexOf('/');
		return slash < 0 ? QString() : path.left(slash);
	}

	static QByteArray digest(const QString& text)
	{
		return QCryptographicHash::hash(text.toUtf8(), QCryptographicHash::Sha256);
	}

	static QString key(const QString& text)
	{
		return QString::fromLatin1(digest(text).toHex());
	}

	QString base(const QString& path) const { return QDir(dir).filePath(key(path)); }

	QByteArray revision(QString path) const
	{
		QCryptographicHash hash(QCryptographicHash::Sha256);
		while (!path.isEmpty()) {
			QFile marker(base(path) + ".rev");
			if (marker.open(QIODevice::ReadOnly)) {
				hash.addData(marker.read(16));
			}
			path = parent(path);
		}
		return hash.result();
	}

	QString dir;
};
