// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QDir>
#include <QUrl>

namespace ServerFolder {
inline bool validPath(const QString& path)
{
	if (path.isEmpty() || QDir::isAbsolutePath(path) || path.contains(QChar::Null) || path.contains('\n') || path.contains('\r')) {
		return false;
	}
	const auto parts = QDir::fromNativeSeparators(path).split('/');
	return !parts.contains("..") && !parts.contains(".") && !parts.contains(QString());
}

struct Mount {
	QString root;
	QString suffix;
};

inline Mount findMount(const QByteArray& listing, const QString& path)
{
	Mount result{{}, path};
	QString mount;
	int longest = -1;
	for (const auto& line : listing.split('\n')) {
		if (line.startsWith("mount: ")) {
			mount = QString::fromUtf8(line.mid(7));
		}
		else if (line.startsWith("storage: ") && mount.size() > longest
		         && (mount.isEmpty() || path == mount || path.startsWith(mount + '/'))) {
			longest = mount.size();
			result.root = QString::fromUtf8(line.mid(9));
			result.suffix = mount.isEmpty() ? path : path.mid(longest + 1);
		}
	}
	return result;
}

inline QString localRoot(const QString& storage)
{
	const QUrl url(storage);
	if (url.isLocalFile() && url.host().isEmpty()) {
		return url.toLocalFile();
	}
#ifdef Q_OS_WIN
	if (url.scheme() == "smb" && !url.host().isEmpty() && url.port() == -1 && url.userInfo().isEmpty()
	    && !url.hasQuery() && !url.hasFragment() && validPath(url.path().mid(1))) {
		return "//" + url.host() + url.path();
	}
	if (storage.size() < 3 || storage.at(1) != ':' || QDir::fromNativeSeparators(storage).at(2) != '/') {
		return {};
	}
#endif
	return QDir::isAbsolutePath(storage) ? QDir::fromNativeSeparators(storage) : QString();
}

inline QString resolve(const QString& root, const QString& relative)
{
	if (root.isEmpty() || !QDir::isAbsolutePath(root) || (!relative.isEmpty() && !validPath(relative))) {
		return {};
	}
	const auto candidate = QDir(root).filePath(relative);
	return QDir(candidate).exists() ? candidate : QString();
}
}// namespace ServerFolder
