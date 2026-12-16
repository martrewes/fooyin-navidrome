#pragma once

#include <gui/fywidget.h>

class NavidromeCoverProvider;
class NavidromeScrobbler;
class QListWidget;
class QNetworkAccessManager;

namespace Fooyin
{
    class CurrentPlaylistController;
    class PlayerController;
    class PlaylistHandler;
    class SettingsManager;
}

class NavidromeWidget : public Fooyin::FyWidget
{
    Q_OBJECT

public:
    explicit NavidromeWidget(Fooyin::PlayerController *playerController,
                             Fooyin::PlaylistHandler *playlistHandler,
                             Fooyin::CurrentPlaylistController *playlistSelection,
                             NavidromeCoverProvider *coverProvider,
                             NavidromeScrobbler *scrobbler,
                             Fooyin::SettingsManager *settings,
                             QWidget *parent = nullptr);

    [[nodiscard]] QString name() const override;
    [[nodiscard]] QString layoutName() const override;

private:
    void fetchArtists();
    void fetchAlbumsForArtist(const QString &artistId);
    void loadAlbum(const QString &albumId, bool autoPlay = false);

    [[nodiscard]] QUrl buildSubsonicUrl(const QString &endpoint,
                                        const QList<QPair<QString, QString>> &params = {}) const;

    Fooyin::PlayerController *m_playerController;
    Fooyin::PlaylistHandler *m_playlistHandler;
    Fooyin::CurrentPlaylistController *m_playlistSelection;
    Fooyin::SettingsManager *m_settings;
    QNetworkAccessManager *m_network;
    QListWidget *m_artistList;
    QListWidget *m_albumList;
    NavidromeCoverProvider *m_coverProvider;
    NavidromeScrobbler *m_scrobbler;
};
