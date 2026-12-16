#include "pngscale.h"

#include <QBuffer>
#include <QElapsedTimer>
#include <QFile>
#include <QImageReader>
#include <cstdio>
#include <sys/resource.h>

// Run each mode in a fresh process so peak RSS includes only that decoder.
int main(int argc, char **argv)
{
    if (argc != 3 && argc != 5) {
        fprintf(stderr, "Usage: bench_png qt|stream|compare file.png [width height]\n");
        return 1;
    }
    QFile file(QString::fromLocal8Bit(argv[2]));
    if (!file.open(QIODevice::ReadOnly)) {
        return 1;
    }
    auto data = file.readAll();
    QImageReader::setAllocationLimit(1024);
    QElapsedTimer timer;
    timer.start();
    QBuffer buffer(&data);
    QImageReader reader(&buffer);
    reader.setAutoTransform(true);
    const QSize target = argc == 5 ? QSize(QByteArray(argv[3]).toInt(), QByteArray(argv[4]).toInt()) : QSize(2560, 1097);
    if (target.isEmpty()) {
        return 1;
    }
    reader.setScaledSize(target);
    const QByteArray mode(argv[1]);
    QImage image;
    if (mode == "qt") {
        image = reader.read();
    } else if (mode == "stream" || mode == "compare") {
        if (!downscalePng(data, target, false, image)) {
            fprintf(stderr, "Image is ineligible for streaming\n");
            return 1;
        }
    }
    if (image.size() != target) {
        return 1;
    }
    const auto ms = timer.nsecsElapsed() / 1e6;
    rusage usage{};
    getrusage(RUSAGE_SELF, &usage);
    printf("%s %.3f ms %ld KiB peak RSS\n", argv[1], ms, usage.ru_maxrss);
    if (mode == "compare") {
        const auto reference = reader.read().convertToFormat(image.format());
        if (reference.size() != target) {
            return 1;
        }
        qint64 sum = 0;
        int peak = 0;
        for (qsizetype i = 0; i < image.sizeInBytes(); ++i) {
            const int delta = std::abs(image.constBits()[i] - reference.constBits()[i]);
            sum += delta;
            peak = std::max(peak, delta);
        }
        printf("Premultiplied RGBA mean absolute difference %.4f, maximum %d\n", double(sum) / image.sizeInBytes(), peak);
    }
}
