#ifndef CONTINUUM_ELEMENT_SYMBOL_IMAGE_H
#define CONTINUUM_ELEMENT_SYMBOL_IMAGE_H

#include <QImage>
#include <QPainter>
#include <QString>
#include <QSvgRenderer>

namespace ContinuumElementSymbolImage
{
inline QImage load(const QString &path)
{
    // Render explicitly so rich text needs only the linked QtSvg module.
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
