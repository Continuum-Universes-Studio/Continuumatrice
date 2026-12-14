#ifndef CONTINUUM_ELEMENT_SYMBOL_IMAGE_H
#define CONTINUUM_ELEMENT_SYMBOL_IMAGE_H

#include <QImage>
#include <QImageReader>
#include <QPainter>
#include <QString>
#include <QSvgRenderer>

namespace ContinuumElementSymbolImage
{
inline QImage load(const QString &path)
{
    if (!path.endsWith(QStringLiteral(".svg"), Qt::CaseInsensitive)) {
        return QImageReader(path).read();
    }

    // Render explicitly: rich-text image loading and QPixmap(file) depend on
    // the SVG image-format plugin being installed, while QtSvg is linked here.
    QSvgRenderer renderer(path);
    if (!renderer.isValid()) {
        return {};
    }
    QImage image(64, 64, QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    QPainter painter(&image);
    renderer.render(&painter);
    return image;
}
} // namespace ContinuumElementSymbolImage

#endif // CONTINUUM_ELEMENT_SYMBOL_IMAGE_H
