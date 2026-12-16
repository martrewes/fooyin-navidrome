#pragma once

#include <core/track.h>

#include <QHash>
#include <QObject>
#include <QString>
#include <QUrl>

class QNetworkAccessManager;

namespace Fooyin {
class MusicLibrary;
class PlayerController;
class Playlist;
class PlaylistHandler;
class SettingsManager;
}

class NavidromeScrobbler : public QObject
{
    Q_OBJECT

public:
    explicit NavidromeScrobbler(Fooyin::PlayerController* playerController,
                                Fooyin::MusicLibrary* library,
                                Fooyin::PlaylistHandler* playlistHandler,
                                Fooyin::SettingsManager* settings,
                                QObject* parent = nullptr);

    void recordInitialLovedState(const QString& songId, bool loved);

private:
    void onTrackChanged(const Fooyin::Track& track);
    void onTrackPlayed(const Fooyin::Track& track);
    void onTracksStatsChanged(const Fooyin::TrackList& tracks, Fooyin::Track::Stats stats);
    void onPlaylistTracksUpdated(Fooyin::Playlist* playlist, const std::vector<int>& indexes);
    void syncLovedIfChanged(const Fooyin::Track& track);

    void sendScrobble(const QString& songId, bool submission);
    void sendStar(const QString& songId, bool star);

    [[nodiscard]] QUrl buildSubsonicUrl(const QString& endpoint,
                                        const QList<QPair<QString, QString>>& params = {}) const;
    [[nodiscard]] static QString extractSongId(const Fooyin::Track& track);

    Fooyin::PlayerController* m_playerController;
    Fooyin::MusicLibrary* m_library;
    Fooyin::PlaylistHandler* m_playlistHandler;
    Fooyin::SettingsManager* m_settings;
    QNetworkAccessManager* m_network;
    QString m_lastScrobbledId;
    QHash<QString, bool> m_knownLovedState;
};
