#include "core/library.h"
#include "freshconfig.h"
#include "playbackcontroller.h"
#include "profilesettings.h"

#include <QFile>
#include <QRegularExpression>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

// Navigation through a library of a00.jpg, b01.jpg, a02.jpg, ... in shuffled order.
class TestPlayback : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void initTestCase()
    {
        QStringList paths;
        for (int i = 0; i < 20; ++i) {
            paths.append(QStringLiteral("/r/%1%2.jpg").arg(i % 2 ? 'b' : 'a').arg(i, 2, 10, QLatin1Char('0')));
        }
        paths.sort();
        m_library.reset({QStringLiteral("/r")}, paths, 5);
    }

    void randomVideoSections()
    {
        Library library;
        library.reset({QStringLiteral("/v")}, {QStringLiteral("/v/a.mp4"), QStringLiteral("/v/b.webm")}, 1);
        ProfileSettings settings{QStringLiteral("sections")};
        PlaybackController c(&library, &settings);
        c.jumpTo(0);
        const QString first = c.currentPath();
        const QString second = c.nextPath();
        c.reportLoopLength(first, 300000);
        QCOMPARE(c.sectionStart(first), -1);
        settings.setRandomVideoSections(true);
        QCOMPARE(c.sectionStart(first), -1); // no jump on a live settings change
        QCOMPARE(c.sectionStart(second), -1); // unknown duration
        c.reportLoopLength(second, 120000);
        QCOMPARE(c.sectionStart(second), -1); // fits exactly
        c.reportLoopLength(second, 150000);
        const auto start = c.sectionStart(second);
        QVERIFY(start >= 0 && start <= 30000);
        c.next();
        QCOMPARE(c.sectionStart(second), start); // preloaded and mirrored
        c.setPaused(true);
        c.setPaused(false);
        QCOMPARE(c.sectionStart(second), start);
        c.next();
        c.previous();
        QCOMPARE(c.sectionStart(second), start);
        settings.setSmartDuration(false);
        c.reportLoopLength(first, 31000);
        const auto shortStart = c.sectionStart(first);
        QVERIFY(shortStart >= 0 && shortStart <= 1000);
        settings.setRandomVideoSections(false);
        c.next();
        QCOMPARE(c.sectionStart(first), -1);
    }

    void videoPlayingWhilePaused()
    {
        Library library;
        library.reset({QStringLiteral("/v")}, {QStringLiteral("/v/a.jpg"), QStringLiteral("/v/b.mp4")}, 1);
        ProfileSettings settings{QStringLiteral("video")};
        PlaybackController c(&library, &settings);
        const int videoRow = library.at(0).path.endsWith(QLatin1String(".mp4")) ? 0 : 1;
        c.setSuspended(false);
        c.jumpTo(videoRow);
        c.setPaused(true);
        QVERIFY(c.videoPlaying());
        settings.setFreezeAnimationsOnPause(true);
        QVERIFY(!c.videoPlaying());
        settings.setFreezeAnimationsOnPause(false);
        c.setSuspended(true);
        QVERIFY(!c.videoPlaying());
        c.setSuspended(false);
        QVERIFY(!c.showingImage());
        c.jumpTo(1 - videoRow);
        QVERIFY(!c.videoPlaying());
        QVERIFY(c.showingImage());
    }

    void unfilteredSteps()
    {
        PlaybackController c(&m_library, &m_settings);
        c.jumpTo(3);
        c.next();
        QCOMPARE(c.currentRow(), 4);
        c.previous();
        c.previous();
        QCOMPARE(c.currentRow(), 2);
    }

    void filteredSteps()
    {
        PlaybackController c(&m_library, &m_settings);
        c.setFilter(QStringLiteral("B"));
        c.first();
        for (int i = 0; i < 25; ++i) {
            QVERIFY2(name(c.currentPath()).startsWith(QLatin1Char('b')), qPrintable(c.currentPath()));
            QVERIFY(name(c.nextPath()).startsWith(QLatin1Char('b')));
            const int before = c.currentRow();
            i % 3 ? c.next() : c.previous();
            QVERIFY(c.currentRow() != before); // every press moves
        }
        c.last();
        QVERIFY(name(c.currentPath()).startsWith(QLatin1Char('b')));
    }

    void jumpOutsideFilterThenNext()
    {
        PlaybackController c(&m_library, &m_settings);
        int aRow = 0;
        while (!name(m_library.at(aRow).path).startsWith(QLatin1Char('a'))) {
            ++aRow;
        }
        c.jumpTo(aRow);
        c.setFilter(QStringLiteral("b"));
        // The current item stays; the next one comes from the matches.
        QCOMPARE(c.currentRow(), aRow);
        QVERIFY(name(c.nextPath()).startsWith(QLatin1Char('b')));
        c.next();
        QVERIFY(name(c.currentPath()).startsWith(QLatin1Char('b')));
    }

    void filterWithoutMatchesIsIgnored()
    {
        PlaybackController c(&m_library, &m_settings);
        c.jumpTo(0);
        c.setFilter(QStringLiteral("zzz"));
        c.next();
        QCOMPARE(c.currentRow(), 1);
    }

    void regexFilter()
    {
        PlaybackController c(&m_library, &m_settings);
        c.setFilterRegex(true);
        c.setFilter(QStringLiteral("^B0[0-4]"));
        QVERIFY(c.filterValid());
        c.first();
        for (int i = 0; i < 10; ++i) {
            QVERIFY2(QRegularExpression(QStringLiteral("^b0[1-3]\\.")).match(name(c.currentPath())).hasMatch(), qPrintable(c.currentPath()));
            c.next();
        }
        // Plain text treats the same pattern literally, so nothing matches.
        c.setFilterRegex(false);
        QVERIFY(c.filterValid());
        QCOMPARE(c.playlist()->filtered()->rowCount(), 0);
    }

    void invalidRegexIsIgnored()
    {
        PlaybackController c(&m_library, &m_settings);
        c.setFilterRegex(true);
        c.setFilter(QStringLiteral("a("));
        QVERIFY(!c.filterValid());
        c.jumpTo(0);
        c.next();
        QCOMPARE(c.currentRow(), 1);
    }

    void filterScopes()
    {
        Library library;
        library.reset({QStringLiteral("/root/"), QStringLiteral("/other")},
                      {QStringLiteral("/other/c.jpg"), QStringLiteral("/root/cats/a.jpg"), QStringLiteral("/root/cats/kittens/b.jpg"), QStringLiteral("/root/d.jpg")},
                      1);
        PlaybackController c(&library, &m_settings);
        const auto count = [&c] {
            return c.playlist()->filtered()->rowCount();
        };
        // Full path, the default: the subfolders and the file name together.
        QCOMPARE(m_settings.playlistSearchScope(), int(ProfileSettings::EnumPlaylistSearchScope::FullPath));
        c.setFilter(QStringLiteral("cats"));
        QCOMPARE(count(), 2);
        c.setFilter(QStringLiteral("kittens/b"));
        QCOMPARE(count(), 1);
        // The library folders themselves aren't part of what is searched.
        c.setFilter(QStringLiteral("o"));
        QCOMPARE(count(), 0);

        m_settings.setPlaylistSearchScope(ProfileSettings::EnumPlaylistSearchScope::Subfolders);
        c.setFilter(QStringLiteral("cats/kit"));
        QCOMPARE(count(), 1);
        c.setFilter(QStringLiteral("jpg"));
        QCOMPARE(count(), 0);

        m_settings.setPlaylistSearchScope(ProfileSettings::EnumPlaylistSearchScope::FileNames);
        QCOMPARE(count(), 4);
        c.setFilter(QStringLiteral("cats"));
        QCOMPARE(count(), 0);
        c.setFilter(QStringLiteral("b."));
        QCOMPARE(count(), 1);
        m_settings.setPlaylistSearchScope(ProfileSettings::EnumPlaylistSearchScope::FullPath);
    }

    void filterWordsMatchInAnyOrder()
    {
        Library library;
        library.reset({QStringLiteral("/root")},
                      {QStringLiteral("/root/cats/kittens/sunset-04.jpg"), QStringLiteral("/root/cats/sunrise.jpg"), QStringLiteral("/root/dogs/sunset+1.jpg")},
                      1);
        PlaybackController c(&library, &m_settings);
        const auto count = [&c] {
            return c.playlist()->filtered()->rowCount();
        };
        c.setFilter(QStringLiteral("kit sun"));
        QCOMPARE(count(), 1);
        c.setFilter(QStringLiteral("  SUN   kit "));
        QCOMPARE(count(), 1);
        c.setFilter(QStringLiteral("cats sun"));
        QCOMPARE(count(), 2);
        // Words are plain text, not expressions.
        c.setFilter(QStringLiteral("t+1"));
        QCOMPARE(count(), 1);
        c.setFilter(QStringLiteral("   "));
        QCOMPARE(count(), 3);
        // Each word matches within the scope alone.
        m_settings.setPlaylistSearchScope(ProfileSettings::EnumPlaylistSearchScope::FileNames);
        c.setFilter(QStringLiteral("kit sun"));
        QCOMPARE(count(), 0);
        m_settings.setPlaylistSearchScope(ProfileSettings::EnumPlaylistSearchScope::FullPath);
    }

    void relativePathStartsAtFolderName()
    {
        PlaybackController c(&m_library, &m_settings);
        const QModelIndex index = c.playlist()->index(0);
        QCOMPARE(index.data(Playlist::RelativePathRole).toString(), QStringLiteral("r/") + name(m_library.at(0).path));
        QCOMPARE(index.data(Playlist::PathRole).toString(), m_library.at(0).path);
    }

    void reshuffleSavesTheNewRow()
    {
        Library library;
        library.reset({QStringLiteral("/s")}, {QStringLiteral("/s/a.jpg"), QStringLiteral("/s/b.jpg"), QStringLiteral("/s/c.jpg"), QStringLiteral("/s/d.jpg")}, 1);
        PlaybackController c(&library, &m_settings);
        c.jumpTo(0);
        const QString path = c.currentPath();
        QSignalSpy saved(&c, &PlaybackController::stateChanged);
        int seed = 2;
        while (library.indexOf(path) == 0) {
            library.reshuffle(seed++); // until the current item moves
        }
        QCOMPARE(c.currentPath(), path);
        QCOMPARE(c.currentRow(), library.indexOf(path));
        QVERIFY(saved.count() > 0);
    }

    void restoreFallbackSkipsBadAndUnmatched()
    {
        // The saved file is gone; the next files are marked bad or outside the
        // search, so the first good match after them takes its place.
        QTemporaryDir dir;
        QStringList paths;
        for (const char *name : {"a1.jpg", "a2.jpg", "a3.jpg", "b4.jpg", "a5.jpg"}) {
            paths.append(dir.filePath(QLatin1String(name)));
            QFile file(paths.last());
            QVERIFY(file.open(QIODevice::WriteOnly));
        }
        Library library;
        library.reset({dir.path()}, paths, 1);
        const QString unmatched = dir.filePath(QStringLiteral("b4.jpg"));
        const int saved = (library.indexOf(unmatched) + 3) % 5; // two rows before it
        const QString savedPath = library.at(saved).path;
        const QString bad = library.at((saved + 1) % 5).path;
        const QString expected = library.at((saved + 3) % 5).path;
        library.setBad((saved + 1) % 5, true);
        QVERIFY(QFile::remove(savedPath));

        PlaybackController c(&library, &m_settings);
        c.setFilter(QStringLiteral("a"));
        c.restore(savedPath, 1000, saved);
        QCOMPARE(c.currentPath(), expected);
        QVERIFY(c.currentPath() != bad);
        QCOMPARE(c.elapsedMs(), qint64(0));
    }

    void restoreKeepsPlaceWhileFolderIsMissing()
    {
        // /r doesn't exist, like a network share that isn't mounted yet at login.
        PlaybackController c(&m_library, &m_settings);
        const QString saved = m_library.at(7).path;
        c.restore(saved, 4321, 7);
        QCOMPARE(c.currentPath(), saved);
        QCOMPARE(c.elapsedMs(), qint64(4321));
    }

private:
    static QString name(const QString &path)
    {
        return path.section(QLatin1Char('/'), -1);
    }

    const bool m_freshConfig = useFreshTestConfig(); // before m_settings reads it
    Library m_library;
    ProfileSettings m_settings{QStringLiteral("test")};
};

QTEST_GUILESS_MAIN(TestPlayback)
#include "tst_playback.moc"
