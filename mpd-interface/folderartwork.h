// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QImage>
#include <QList>
#include <QPainter>

// Keep only normalized thumbnails. Different encodings of the same pixels
// should occupy a single tile, even when the source files have different sizes.
class FolderArtwork {
public:
	static constexpr int edge = 128;
	static constexpr int capacity = 4;

	bool full() const { return tiles.size() == capacity; }

	static QImage square(const QImage& source)
	{
		if (source.isNull()) {
			return {};
		}
		const int side = qMin(source.width(), source.height());
		const QRect crop((source.width() - side) / 2, (source.height() - side) / 2, side, side);
		return source.copy(crop).scaled(edge, edge, Qt::IgnoreAspectRatio, Qt::SmoothTransformation).convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}

	void add(const QImage& source)
	{
		if (full() || source.isNull()) {
			return;
		}
		const auto tile = square(source);
		if (!tiles.contains(tile)) {
			tiles.append(tile);
		}
	}

	QImage render() const
	{
		if (tiles.isEmpty()) {
			return {};
		}
		if (tiles.size() == 1) {
			return tiles.first();
		}
		QImage result(edge, edge, QImage::Format_ARGB32_Premultiplied);
		result.fill(Qt::transparent);
		QPainter painter(&result);
		painter.setRenderHint(QPainter::SmoothPixmapTransform);
		constexpr int half = edge / 2;
		for (int i = 0; i < tiles.size(); ++i) {
			QRect target(half * (i % 2), half * (i / 2), half, half);
			if (tiles.size() == 2) {
				target.setHeight(edge);
			}
			else if (tiles.size() == 3 && i == 2) {
				target.setWidth(edge);
			}
			const QSize crop = target.size().scaled(edge, edge, Qt::KeepAspectRatio);
			const QRect source((edge - crop.width()) / 2, (edge - crop.height()) / 2, crop.width(), crop.height());
			painter.drawImage(target, tiles.at(i), source);
		}
		return result;
	}

private:
	QList<QImage> tiles;
};
