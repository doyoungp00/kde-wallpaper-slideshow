#include "mpvvideo.h"
#include "profilesettings.h"

#include <MpvController>

MpvVideo::MpvVideo(QQuickItem *parent)
    : MpvAbstractItem(parent)
{
    connect(this, &MpvAbstractItem::ready, this, [this] {
        Q_EMIT observeProperty(QStringLiteral("duration"), MPV_FORMAT_DOUBLE);
        setPropertyAsync(QStringLiteral("hwdec"), QStringLiteral("auto-safe"));
        setPropertyAsync(QStringLiteral("loop-file"), QStringLiteral("inf"));
        setPropertyAsync(QStringLiteral("input-default-bindings"), false);
        setPropertyAsync(QStringLiteral("pause"), m_paused);
        setPropertyAsync(QStringLiteral("mute"), m_muted);
        setPropertyAsync(QStringLiteral("volume"), m_volume);
        applyDisplayProperties();
        m_ready = true;
        load();
    });
    // mpv can acknowledge a seek before a decoded frame is available.
    m_seekCheck.setInterval(40);
    connect(&m_seekCheck, &QTimer::timeout, this, [this] {
        if (!getProperty(QStringLiteral("seeking")).toBool()) {
            bool ok = false;
            const double pos = getProperty(QStringLiteral("time-pos")).toDouble(&ok);
            if (ok && qAbs(pos * 1000 - qMax(qint64(0), m_section)) < 500) {
                m_seekCheck.stop();
                setLoaded(true);
                return;
            }
        }
        if (--m_checksLeft == 0) {
            m_seekCheck.stop();
            load(); // Retry from the beginning, keeping m_section to avoid a seek loop.
        }
    });
    // Events until the last loadfile's start-file belong to a file it replaced.
    connect(mpvController(), &MpvController::fileStarted, this, [this] {
        if (m_pendingStarts > 0) {
            --m_pendingStarts;
        }
    });
    connect(mpvController(), &MpvController::fileLoaded, this, [this] {
        if (m_pendingStarts == 0) {
            const double seconds = getProperty(QStringLiteral("duration")).toDouble();
            if (seconds > 0) {
                Q_EMIT durationReported(qint64(seconds * 1000));
            }
            setLoaded(true);
        }
    });
    connect(mpvController(), &MpvController::endFile, this, [this](const QString &reason) {
        if (m_pendingStarts == 0 && reason == QLatin1String("error")) {
            if (m_seekCheck.isActive()) {
                load();
            } else {
                setFailed(true);
            }
        }
    });
    connect(mpvController(), &MpvController::propertyChanged, this, [this](const QString &property, const QVariant &value) {
        if (m_pendingStarts == 0 && property == QLatin1String("duration") && value.toDouble() > 0) {
            Q_EMIT durationReported(qint64(value.toDouble() * 1000));
        }
    });
}

void MpvVideo::setSource(const QUrl &source)
{
    if (m_source != source) {
        m_section = -1;
        m_source = source;
        Q_EMIT sourceChanged();
        load();
    }
}

void MpvVideo::load()
{
    m_seekCheck.stop();
    m_played = false;
    setLoaded(false);
    setFailed(false);
    if (!m_ready) {
        return;
    }
    if (m_source.isLocalFile()) {
        ++m_pendingStarts;
        commandAsync({QStringLiteral("loadfile"), m_source.toLocalFile()});
    } else {
        // An idle player gives back its decoder surfaces.
        commandAsync({QStringLiteral("stop")});
    }
}

void MpvVideo::prepareSection(qint64 startMs, bool front)
{
    if (!m_loaded || (startMs == m_section && (front || startMs < 0 || !m_played))) {
        return;
    }
    m_section = startMs;
    m_played = false;
    setLoaded(false);
    const auto seconds = QString::number(qMax(qint64(0), startMs) / 1000.0, 'f', 3);
    commandAsync({QStringLiteral("seek"), seconds, QStringLiteral("absolute+exact")});
    m_checksLeft = 125;
    m_seekCheck.start();
}

void MpvVideo::setPaused(bool paused)
{
    if (m_paused != paused) {
        m_paused = paused;
        m_played |= !paused;
        if (m_ready) {
            setPropertyAsync(QStringLiteral("pause"), paused);
        }
        Q_EMIT pausedChanged();
    }
}

void MpvVideo::setMuted(bool muted)
{
    if (m_muted != muted) {
        m_muted = muted;
        if (m_ready) {
            setPropertyAsync(QStringLiteral("mute"), muted);
        }
        Q_EMIT mutedChanged();
    }
}

void MpvVideo::setVolume(int volume)
{
    if (m_volume != volume) {
        m_volume = volume;
        if (m_ready) {
            setPropertyAsync(QStringLiteral("volume"), volume);
        }
        Q_EMIT volumeChanged();
    }
}

void MpvVideo::setScaleMode(int mode)
{
    if (m_scaleMode != mode) {
        m_scaleMode = mode;
        if (m_ready) {
            applyDisplayProperties();
        }
        Q_EMIT scaleModeChanged();
    }
}

void MpvVideo::setBackground(const QColor &color)
{
    if (m_background != color) {
        m_background = color;
        if (m_ready) {
            applyDisplayProperties();
        }
        Q_EMIT backgroundChanged();
    }
}

void MpvVideo::applyDisplayProperties()
{
    using Mode = ProfileSettings::EnumScaleMode;
    setPropertyAsync(QStringLiteral("keepaspect"), m_scaleMode != Mode::Stretch);
    setPropertyAsync(QStringLiteral("panscan"), m_scaleMode == Mode::Cover ? 1.0 : 0.0);
    setPropertyAsync(QStringLiteral("background-color"), m_background.name());
}

void MpvVideo::setLoaded(bool loaded)
{
    if (m_loaded != loaded) {
        m_loaded = loaded;
        Q_EMIT loadedChanged();
    }
}

void MpvVideo::setFailed(bool failed)
{
    if (m_failed != failed) {
        m_failed = failed;
        Q_EMIT failedChanged();
    }
}
