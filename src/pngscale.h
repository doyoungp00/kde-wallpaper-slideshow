#pragma once

#include <QImage>
#include <atomic>

// False means use Qt. A handled decode error returns true with a null image.
bool downscalePng(const QByteArray &data, QSize target, const std::atomic_bool &canceled, QImage &image);
