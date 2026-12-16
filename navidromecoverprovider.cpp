#include "navidromecoverprovider.h"

#include <gui/coverrepository.h>

#include <QNetworkAccessManager>
#include <QNetworkReply>

NavidromeCoverProvider::NavidromeCoverProvider(Fooyin::CoverRepository* coverRepository, QObject* parent)
    : QObject(parent)
    , m_coverRepository(coverRepository)
    , m_network(new QNetworkAccessManager(this))
{
    if(m_coverRepository) {
        m_coverRepository->setPendingTrackCoverProvider(this);
    }
}

NavidromeCoverProvider::~NavidromeCoverProvider()
{
    if(m_coverRepository) {
        m_coverRepository->setPendingTrackCoverProvider(nullptr);
    }
}

QString NavidromeCoverProvider::albumKey(const Fooyin::Track& track)
{
    return track.albumArtist() + QLatin1Char('|') + track.album();
}

void NavidromeCoverProvider::clear()
{
    m_cache.clear();
    m_trackToCoverId.clear();
    m_inFlight.clear();
    ++m_revision;
}

void NavidromeCoverProvider::fetchCoverIfNeeded(const QString& coverId,
                                                const QUrl& coverUrl,
                                                const Fooyin::TrackList& tracks)
{
    if(coverId.isEmpty()) {
        return;
    }

    for(const auto& track : tracks) {
        m_trackToCoverId.insert(track.filepath(), coverId);
        if(!track.album().isEmpty()) {
            m_trackToCoverId.insert(albumKey(track), coverId);
        }
    }

    if(m_cache.contains(coverId)) {
        if(m_coverRepository) {
            for(const auto& track : tracks) {
                m_coverRepository->removeFromCache(track);
            }
        }
        return;
    }

    if(m_inFlight.contains(coverId)) {
        return;
    }

    m_inFlight.insert(coverId);

    auto* reply = m_network->get(QNetworkRequest(coverUrl));
    connect(reply, &QNetworkReply::finished, this, [this, reply, coverId, tracks]() {
        reply->deleteLater();
        m_inFlight.remove(coverId);

        if(reply->error() != QNetworkReply::NoError) {
            return;
        }

        const QByteArray bytes = reply->readAll();
        if(bytes.isEmpty()) {
            return;
        }

        const QString mimeType = reply->header(QNetworkRequest::ContentTypeHeader).toString();
        m_cache.insert(coverId, Fooyin::CoverImage{mimeType.isEmpty() ? QStringLiteral("image/jpeg") : mimeType, bytes});
        ++m_revision;

        if(m_coverRepository) {
            for(const auto& track : tracks) {
                m_coverRepository->removeFromCache(track);
            }
        }
    });
}

std::optional<Fooyin::PendingTrackCover> NavidromeCoverProvider::pendingTrackCover(const Fooyin::Track& track,
                                                                                   Fooyin::Track::Cover type) const
{
    if(type != Fooyin::Track::Cover::Front) {
        return std::nullopt;
    }

    QString coverId = m_trackToCoverId.value(track.filepath());
    if(coverId.isEmpty() && !track.album().isEmpty()) {
        coverId = m_trackToCoverId.value(albumKey(track));
    }
    if(coverId.isEmpty()) {
        const QStringList ids = track.extraTag(QStringLiteral("NAVIDROME_COVER_ID"));
        if(!ids.isEmpty()) {
            coverId = ids.constFirst();
        }
    }

    if(coverId.isEmpty()) {
        return std::nullopt;
    }

    const auto it = m_cache.constFind(coverId);
    if(it == m_cache.constEnd()) {
        return std::nullopt;
    }

    return Fooyin::PendingTrackCover{it.value(), m_revision};
}
