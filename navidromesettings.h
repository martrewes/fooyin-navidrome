#pragma once

#include <utils/settings/settingspage.h>

class QLabel;
class QLineEdit;
class QNetworkAccessManager;
class QPushButton;
class QCheckBox;

namespace Fooyin {
class SettingsManager;
}

namespace NavidromeKeys {
inline constexpr auto ServerUrl = "Navidrome/ServerUrl";
inline constexpr auto Username  = "Navidrome/Username";
inline constexpr auto Password  = "Navidrome/Password";
inline constexpr auto EnableNowPlaying = "Navidrome/EnableNowPlaying";
inline constexpr auto EnableScrobbling = "Navidrome/EnableScrobbling";
inline constexpr auto EnableFavouriteSync = "Navidrome/EnableFavouriteSync";
} // namespace NavidromeKeys

class NavidromeSettingsPage : public Fooyin::SettingsPage
{
    Q_OBJECT

public:
    explicit NavidromeSettingsPage(Fooyin::SettingsManager* settings, QObject* parent = nullptr);
};

class NavidromeSettingsWidget : public Fooyin::SettingsPageWidget
{
    Q_OBJECT

public:
    explicit NavidromeSettingsWidget(Fooyin::SettingsManager* settings, QWidget* parent = nullptr);

    void load() override;
    void apply() override;
    void reset() override;

private:
    void testConnection();

    Fooyin::SettingsManager* m_settings;
    QNetworkAccessManager* m_network;
    QLineEdit* m_urlEdit;
    QLineEdit* m_userEdit;
    QLineEdit* m_passEdit;
    QCheckBox* m_nowPlayingCheck;
    QCheckBox* m_scrobbleCheck;
    QCheckBox* m_favouriteSyncCheck;
    QPushButton* m_testBtn;
    QLabel* m_statusLabel;
};
