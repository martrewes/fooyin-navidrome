#include "navidromewidget.h"
#include "navidromecoverprovider.h"
#include "navidromescrobbler.h"
#include "navidromesettings.h"

#include <core/player/playercontroller.h>
#include <core/playlist/playlisthandler.h>
#include <core/track.h>
#include <gui/playlist/currentplaylistcontroller.h>
#include <utils/settings/settingsmanager.h>

#include <QCryptographicHash>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QListWidget>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QRandomGenerator>
#include <QSplitter>
#include <QUrlQuery>

NavidromeWidget::NavidromeWidget(Fooyin::PlayerController *playerController,
                                 Fooyin::PlaylistHandler *playlistHandler,
                                 Fooyin::CurrentPlaylistController *playlistSelection,
                                 NavidromeCoverProvider *coverProvider,
                                 NavidromeScrobbler *scrobbler,
                                 Fooyin::SettingsManager *settings,
                                 QWidget *parent)
    : Fooyin::FyWidget(parent), m_playerController(playerController), m_playlistHandler(playlistHandler), m_playlistSelection(playlistSelection), m_coverProvider(coverProvider), m_scrobbler(scrobbler), m_settings(settings), m_network(new QNetworkAccessManager(this)), m_artistList(new QListWidget(this)), m_albumList(new QListWidget(this))
{
    auto *layout = new QHBoxLayout(this);
    auto *splitter = new QSplitter(Qt::Horizontal, this);
    layout->setContentsMargins(0, 0, 0, 0);

    splitter->addWidget(m_artistList);
    splitter->addWidget(m_albumList);
    layout->addWidget(splitter);

    connect(m_artistList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *current)
            {
        if(current) {
            fetchAlbumsForArtist(current->data(Qt::UserRole).toString());
        } });

    connect(m_albumList, &QListWidget::currentItemChanged, this, [this](QListWidgetItem *current)
            {
        if(current) {
            loadAlbum(current->data(Qt::UserRole).toString(), false);
        } });

    connect(m_albumList, &QListWidget::itemDoubleClicked, this, [this](QListWidgetItem *item)
            {
        if(item) {
            loadAlbum(item->data(Qt::UserRole).toString(), true);
        } });

    m_settings->subscribe(NavidromeKeys::ServerUrl, this, &NavidromeWidget::fetchArtists);
    m_settings->subscribe(NavidromeKeys::Username, this, &NavidromeWidget::fetchArtists);
    m_settings->subscribe(NavidromeKeys::Password, this, &NavidromeWidget::fetchArtists);

    if (!m_settings->value(NavidromeKeys::ServerUrl).toString().isEmpty())
    {
        fetchArtists();
    }
}

QString NavidromeWidget::name() const
{
    return tr("Navidrome Browser");
}

QString NavidromeWidget::layoutName() const
{
    return QStringLiteral("NavidromeBrowser");
}

QUrl NavidromeWidget::buildSubsonicUrl(const QString &endpoint,
                                       const QList<QPair<QString, QString>> &params) const
{
    const QString serverUrl = m_settings->value(NavidromeKeys::ServerUrl).toString();
    const QString username = m_settings->value(NavidromeKeys::Username).toString();
    const QString password = m_settings->value(NavidromeKeys::Password).toString();

    const QString salt = QString::number(QRandomGenerator::global()->generate64(), 16);
    const QByteArray raw = (password + salt).toUtf8();
    const QString token = QString::fromLatin1(QCryptographicHash::hash(raw, QCryptographicHash::Md5).toHex());

    QUrl url(serverUrl + QStringLiteral("/rest/") + endpoint);
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("u"), username);
    query.addQueryItem(QStringLiteral("t"), token);
    query.addQueryItem(QStringLiteral("s"), salt);
    query.addQueryItem(QStringLiteral("v"), QStringLiteral("1.16.1"));
    query.addQueryItem(QStringLiteral("c"), QStringLiteral("fooyin-navidrome"));
    query.addQueryItem(QStringLiteral("f"), QStringLiteral("json"));

    for (const auto &[key, val] : params)
    {
        query.addQueryItem(key, val);
    }

    url.setQuery(query);
    return url;
}

void NavidromeWidget::fetchArtists()
{
    auto *reply = m_network->get(QNetworkRequest(buildSubsonicUrl(QStringLiteral("getArtists"))));
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            {
        reply->deleteLater();
        if(reply->error() != QNetworkReply::NoError) {
            return;
        }

        const auto root    = QJsonDocument::fromJson(reply->readAll()).object();
        const auto indices = root[QStringLiteral("subsonic-response")]
                                 .toObject()[QStringLiteral("artists")]
                                 .toObject()[QStringLiteral("index")]
                                 .toArray();

        m_artistList->clear();
        for(const auto& idxVal : indices) {
            for(const auto& artistVal : idxVal.toObject()[QStringLiteral("artist")].toArray()) {
                const auto obj = artistVal.toObject();
                auto* item     = new QListWidgetItem(obj[QStringLiteral("name")].toString(), m_artistList);
                item->setData(Qt::UserRole, obj[QStringLiteral("id")].toString());
            }
        } });
}

void NavidromeWidget::fetchAlbumsForArtist(const QString &artistId)
{
    const auto url = buildSubsonicUrl(QStringLiteral("getArtist"), {{QStringLiteral("id"), artistId}});
    auto *reply = m_network->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply]()
            {
        reply->deleteLater();
        if(reply->error() != QNetworkReply::NoError) {
            return;
        }

        const auto root   = QJsonDocument::fromJson(reply->readAll()).object();
        const auto albums = root[QStringLiteral("subsonic-response")]
                                .toObject()[QStringLiteral("artist")]
                                .toObject()[QStringLiteral("album")]
                                .toArray();

        m_albumList->clear();
        for(const auto& albumVal : albums) {
            const auto obj = albumVal.toObject();
            auto* item     = new QListWidgetItem(obj[QStringLiteral("name")].toString(), m_albumList);
            item->setData(Qt::UserRole, obj[QStringLiteral("id")].toString());
        } });
}

void NavidromeWidget::loadAlbum(const QString &albumId, bool autoPlay)
{
    const auto url = buildSubsonicUrl(QStringLiteral("getAlbum"), {{QStringLiteral("id"), albumId}});
    auto *reply = m_network->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply, autoPlay]()
            {
        reply->deleteLater();
        if(reply->error() != QNetworkReply::NoError || !m_playlistHandler) {
            return;
        }

        const auto root     = QJsonDocument::fromJson(reply->readAll()).object();
        const auto albumObj = root[QStringLiteral("subsonic-response")]
                                  .toObject()[QStringLiteral("album")]
                                  .toObject();
        const QString albumCoverId = albumObj[QStringLiteral("coverArt")].toString();
        const auto songs           = albumObj[QStringLiteral("song")].toArray();

        Fooyin::TrackList tracks;
        for(const auto& songVal : songs) {
            const auto obj       = songVal.toObject();
            const QString id     = obj[QStringLiteral("id")].toString();
            const QUrl streamUrl = buildSubsonicUrl(QStringLiteral("stream"), {{QStringLiteral("id"), id}});

            Fooyin::Track track(streamUrl.toString());
            track.setTitle(obj[QStringLiteral("title")].toString());
            track.setArtists({obj[QStringLiteral("artist")].toString()});
            track.setAlbum(obj[QStringLiteral("album")].toString());
            track.setAlbumArtists({obj[QStringLiteral("albumArtist")].toString()});
            if(const int trackNum = obj[QStringLiteral("track")].toInt(); trackNum > 0) {
                track.setTrackNumber(QString::number(trackNum));
            }
            if(const int discNum = obj[QStringLiteral("discNumber")].toInt(); discNum > 0) {
                track.setDiscNumber(QString::number(discNum));
            }
            track.setDate(QString::number(obj[QStringLiteral("year")].toInt()));
            track.setGenres({obj[QStringLiteral("genre")].toString()});
            track.setCodec(obj[QStringLiteral("suffix")].toString().toUpper());
            track.setBitrate(obj[QStringLiteral("bitRate")].toInt());
            track.setDuration(static_cast<uint64_t>(obj[QStringLiteral("duration")].toInt()) * 1000);

            const QString coverId = !albumCoverId.isEmpty() ? albumCoverId : obj[QStringLiteral("coverArt")].toString();
            if(!coverId.isEmpty()) {
                track.addExtraTag(QStringLiteral("NAVIDROME_COVER_ID"), coverId);
            }

            const bool isStarred = obj.contains(QStringLiteral("starred"))
                                && !obj[QStringLiteral("starred")].toString().isEmpty();
            if(m_settings->value(NavidromeKeys::EnableFavouriteSync).toBool()) {
                track.setLoved(isStarred);
            }
            if(m_scrobbler) {
                m_scrobbler->recordInitialLovedState(id, isStarred);
            }

            tracks.push_back(track);
        }

        if(!tracks.empty()) {
            const QString coverId = tracks.front().extraTag(QStringLiteral("NAVIDROME_COVER_ID")).value(0);
            if(!coverId.isEmpty() && m_coverProvider) {
                const QUrl coverUrl = buildSubsonicUrl(QStringLiteral("getCoverArt"), {{QStringLiteral("id"), coverId}});
                m_coverProvider->fetchCoverIfNeeded(coverId, coverUrl, tracks);
            }

            Fooyin::Playlist* playlist = m_playlistSelection ? m_playlistSelection->currentPlaylist() : nullptr;
        
        if(playlist) {
            m_playlistHandler->replacePlaylistTracks(playlist->id(), tracks);
        }
        
        else {
            playlist = m_playlistHandler->createTempPlaylist(QStringLiteral("Library Selection"), tracks);
            
            if(playlist && m_playlistSelection) {
                m_playlistSelection->changeCurrentPlaylist(playlist->id());
            }
        }

        if(playlist) {
            m_playlistHandler->changeActivePlaylist(playlist);
            if(autoPlay && m_playerController) {
                m_playerController->startPlayback(playlist);
            }
        }
    } 
}
);
}