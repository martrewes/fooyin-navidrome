#pragma once

#include <core/library/pendingtrackcoverprovider.h>

#include <QHash>
#include <QObject>
#include <QSet>
#include <QUrl>

class QNetworkAccessManager;

namespace Fooyin {
    class CoverRepository;
}

class NavidromeCoverProvider : public QObject,
                               public Fooyin::PendingTrackCoverProvider
{
    Q_OBJECT

public:
    explicit NavidromeCoverProvider(Fooyin::CoverRepository* coverRepository, QObject* parent = nullptr);
    ~NavidromeCoverProvider() override;

    void fetchCoverIfNeeded(const QString& coverId, const QUrl& coverUrl, const Fooyin::TrackList& tracks);
    void clear();

    [[nodiscard]] std::optional<Fooyin::PendingTrackCover> pendingTrackCover(const Fooyin::Track& track,
                                                                             Fooyin::Track::Cover type) const override;

private:
    static QString albumKey(const Fooyin::Track& track);

    Fooyin::CoverRepository* m_coverRepository;
    QNetworkAccessManager* m_network;
    QHash<QString, Fooyin::CoverImage> m_cache;
    QHash<QString, QString> m_trackToCoverId;
    QSet<QString> m_inFlight;
    uint64_t m_revision{1};
};
