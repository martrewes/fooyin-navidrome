#include "navidromeplugin.h"
#include "navidromecoverprovider.h"
#include "navidromescrobbler.h"
#include "navidromesettings.h"
#include "navidromewidget.h"

#include <core/plugins/coreplugincontext.h>
#include <gui/plugins/guiplugincontext.h>
#include <gui/widgetprovider.h>
#include <utils/settings/settingsmanager.h>

void NavidromePlugin::initialise(const Fooyin::CorePluginContext& context)
{
    m_playerController = context.playerController;
    m_playlistHandler  = context.playlistHandler;
    m_settings         = context.settingsManager;

    m_settings->createSetting(NavidromeKeys::ServerUrl, QString{});
    m_settings->createSetting(NavidromeKeys::Username, QString{});
    m_settings->createSetting(NavidromeKeys::Password, QString{});
    m_settings->createSetting(NavidromeKeys::EnableNowPlaying, true);
    m_settings->createSetting(NavidromeKeys::EnableScrobbling, true);
    m_settings->createSetting(NavidromeKeys::EnableFavouriteSync, true);

    m_scrobbler = new NavidromeScrobbler(m_playerController, context.library, m_playlistHandler, m_settings, this);
}

void NavidromePlugin::initialise(const Fooyin::GuiPluginContext& context)
{
    new NavidromeSettingsPage(m_settings, this);
    m_coverProvider = new NavidromeCoverProvider(context.coverRepository, this);

    auto* playlistSelection = context.playlistSelection;

    context.widgetProvider->registerWidget(
        QStringLiteral("NavidromeBrowser"),
        [this, playlistSelection]() {
            return new NavidromeWidget(m_playerController, m_playlistHandler, playlistSelection, m_coverProvider,
                                       m_scrobbler, m_settings);
        },
        tr("Navidrome")
    );
}


