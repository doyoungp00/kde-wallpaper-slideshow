#include "pngscale.h"

#include <QBuffer>
#include <QTest>

class PngScaleTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void rgb()
    {
        QImage source(3, 3, QImage::Format_RGB888);
        for (int y = 0; y < 3; ++y) {
            for (int x = 0; x < 3; ++x) {
                source.setPixel(x, y, qRgb(90 * x, 90 * y, 255));
            }
        }
        QByteArray bytes;
        QBuffer buffer(&bytes);
        QVERIFY(buffer.open(QIODevice::WriteOnly));
        QVERIFY(source.save(&buffer, "PNG"));
        QCOMPARE(int(bytes.at(25)), 2); // RGB without alpha
        QImage result;
        QVERIFY(downscalePng(bytes, {2, 2}, false, result));
        QCOMPARE(result.pixel(0, 0), qRgb(30, 30, 255));
        QCOMPARE(result.pixel(1, 0), qRgb(150, 30, 255));
        QCOMPARE(result.pixel(0, 1), qRgb(30, 150, 255));
        QCOMPARE(result.pixel(1, 1), qRgb(150, 150, 255));
        QVERIFY(!downscalePng(bytes, source.size(), false, result));
        QVERIFY(downscalePng(bytes, {2, 2}, true, result));
        QVERIFY(result.isNull());
    }

    void scale()
    {
        QImage source(3, 3, QImage::Format_RGBA8888);
        source.fill(qRgba(255, 0, 0, 0));
        source.setPixel(1, 1, qRgba(0, 255, 0, 255));
        QByteArray bytes;
        QBuffer buffer(&bytes);
        QVERIFY(buffer.open(QIODevice::WriteOnly));
        QVERIFY(source.save(&buffer, "PNG"));
        QImage result;
        QVERIFY(downscalePng(bytes, {2, 2}, false, result));
        QCOMPARE(result.size(), QSize(2, 2));
        // The center pixel contributes 1/9 to each output pixel.
        for (int i = 0; i < 4; ++i) {
            QCOMPARE(result.pixel(i % 2, i / 2), qRgba(0, 28, 0, 28));
        }
        QVERIFY(!downscalePng(bytes, {4, 4}, false, result));
        QVERIFY(downscalePng(bytes, {2, 2}, true, result));
        QVERIFY(result.isNull());
        QVERIFY(downscalePng(bytes.chopped(15), {2, 2}, false, result));
        QVERIFY(result.isNull());
    }
};

QTEST_GUILESS_MAIN(PngScaleTest)
#include "tst_pngscale.moc"
