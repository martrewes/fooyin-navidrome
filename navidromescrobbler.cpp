#include "navidromescrobbler.h"
#include "navidromesettings.h"

#include <core/library/musiclibrary.h>
#include <core/player/playercontroller.h>
#include <core/playlist/playlist.h>
#include <core/playlist/playlisthandler.h>
#include <utils/settings/settingsmanager.h>

#include <QCryptographicHash>
#include <QDateTime>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QUrlQuery>

NavidromeScrobbler::NavidromeScrobbler(Fooyin::PlayerController* playerController,
                                       Fooyin::MusicLibrary* library,
                                       Fooyin::PlaylistHandler* playlistHandler,
                                       Fooyin::SettingsManager* settings,
                                       QObject* parent)
    : QObject(parent)
    , m_playerController(playerController)
    , m_library(library)
    , m_playlistHandler(playlistHandler)
    , m_settings(settings)
    , m_network(new QNetworkAccessManager(this))
{
    if(m_playerController) {
        connect(m_playerController, &Fooyin::PlayerController::currentTrackChanged,
                this, &NavidromeScrobbler::onTrackChanged);
        connect(m_playerController, &Fooyin::PlayerController::trackPlayed,
                this, &NavidromeScrobbler::onTrackPlayed);
        connect(m_playerController, &Fooyin::PlayerController::currentTrackUpdated,
                this, &NavidromeScrobbler::syncLovedIfChanged);
    }

    if(m_library) {
        connect(m_library, &Fooyin::MusicLibrary::tracksStatsChanged,
                this, &NavidromeScrobbler::onTracksStatsChanged);
    }

    if(m_playlistHandler) {
        connect(m_playlistHandler, &Fooyin::PlaylistHandler::tracksUpdated,
                this, &NavidromeScrobbler::onPlaylistTracksUpdated);
    }
}

void NavidromeScrobbler::recordInitialLovedState(const QString& songId, bool loved)
{
    if(!songId.isEmpty()) {
        m_knownLovedState.insert(songId, loved);
    }
}

QString NavidromeScrobbler::extractSongId(const Fooyin::Track& track)
{
    const QString path = track.filepath();
    if(!path.contains(QLatin1String("/rest/stream"))) {
        return {};
    }

    const QUrl url(path);
    const QUrlQuery query(url);
    return query.queryItemValue(QStringLiteral("id"));
}

QUrl NavidromeScrobbler::buildSubsonicUrl(const QString& endpoint,
                                          const QList<QPair<QString, QString>>& params) const
{
    const QString serverUrl = m_settings->value(NavidromeKeys::ServerUrl).toString();
    const QString username  = m_settings->value(NavidromeKeys::Username).toString();
    const QString password  = m_settings->value(NavidromeKeys::Password).toString();

    const QString salt  = QString::number(QRandomGenerator::global()->generate64(), 16);
    const QByteArray raw  = (password + salt).toUtf8();
    const QString token = QString::fromLatin1(QCryptographicHash::hash(raw, QCryptographicHash::Md5).toHex());

    QUrl url(serverUrl + QStringLiteral("/rest/") + endpoint);
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("u"), username);
    query.addQueryItem(QStringLiteral("t"), token);
    query.addQueryItem(QStringLiteral("s"), salt);
    query.addQueryItem(QStringLiteral("v"), QStringLiteral("1.16.1"));
    query.addQueryItem(QStringLiteral("c"), QStringLiteral("fooyin-navidrome"));
    query.addQueryItem(QStringLiteral("f"), QStringLiteral("json"));

    for(const auto& [key, val] : params) {
        query.addQueryItem(key, val);
    }

    url.setQuery(query);
    return url;
}

void NavidromeScrobbler::onTrackChanged(const Fooyin::Track& track)
{
    m_lastScrobbledId.clear();

    const QString songId = extractSongId(track);
    if(songId.isEmpty()) {
        return;
    }

    if(!m_knownLovedState.contains(songId)) {
        m_knownLovedState.insert(songId, track.isLoved());
    }

    if(m_settings && m_settings->value(NavidromeKeys::EnableNowPlaying).toBool()) {
        sendScrobble(songId, false);
    }
}

void NavidromeScrobbler::onTrackPlayed(const Fooyin::Track& track)
{
    if(!m_settings || !m_settings->value(NavidromeKeys::EnableScrobbling).toBool()) {
        return;
    }

    const QString songId = extractSongId(track);
    if(songId.isEmpty() || songId == m_lastScrobbledId) {
        return;
    }

    m_lastScrobbledId = songId;
    sendScrobble(songId, true);
}

void NavidromeScrobbler::onTracksStatsChanged(const Fooyin::TrackList& tracks, Fooyin::Track::Stats stats)
{
    if(!stats.testFlag(Fooyin::Track::Stat::Loved)) {
        return;
    }

    for(const auto& track : tracks) {
        syncLovedIfChanged(track);
    }
}

void NavidromeScrobbler::onPlaylistTracksUpdated(Fooyin::Playlist* playlist, const std::vector<int>& indexes)
{
    if(!playlist) {
        return;
    }

    const auto tracks = playlist->tracks();
    for(const int idx : indexes) {
        if(idx >= 0 && std::cmp_less(idx, tracks.size())) {
            syncLovedIfChanged(tracks[idx]);
        }
    }
}

void NavidromeScrobbler::syncLovedIfChanged(const Fooyin::Track& track)
{
    if(!m_settings || !m_settings->value(NavidromeKeys::EnableFavouriteSync).toBool()) {
        return;
    }

    const QString songId = extractSongId(track);
    if(songId.isEmpty()) {
        return;
    }

    const bool nowLoved = track.isLoved();
    const auto it       = m_knownLovedState.constFind(songId);
    if(it != m_knownLovedState.constEnd() && it.value() == nowLoved) {
        return;
    }

    m_knownLovedState.insert(songId, nowLoved);
    sendStar(songId, nowLoved);
}

void NavidromeScrobbler::sendScrobble(const QString& songId, bool submission)
{
    if(m_settings->value(NavidromeKeys::ServerUrl).toString().isEmpty()
       || m_settings->value(NavidromeKeys::Username).toString().isEmpty()) {
        return;
    }

    QList<QPair<QString, QString>> params = {
        {QStringLiteral("id"), songId},
        {QStringLiteral("submission"), submission ? QStringLiteral("true") : QStringLiteral("false")},
    };
    if(submission) {
        params.append({QStringLiteral("time"), QString::number(QDateTime::currentMSecsSinceEpoch())});
    }

    auto* reply = m_network->get(QNetworkRequest(buildSubsonicUrl(QStringLiteral("scrobble"), params)));
    connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
}

void NavidromeScrobbler::sendStar(const QString& songId, bool star)
{
    if(m_settings->value(NavidromeKeys::ServerUrl).toString().isEmpty()
       || m_settings->value(NavidromeKeys::Username).toString().isEmpty()) {
        return;
    }

    const QString endpoint = star ? QStringLiteral("star") : QStringLiteral("unstar");
    const auto url         = buildSubsonicUrl(endpoint, {{QStringLiteral("id"), songId}});

    auto* reply = m_network->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, reply, &QNetworkReply::deleteLater);
}
