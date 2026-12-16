#pragma once

#include <core/plugins/coreplugin.h>
#include <core/plugins/plugin.h>
#include <gui/plugins/guiplugin.h>

namespace Fooyin {
class PlayerController;
class PlaylistHandler;
class SettingsManager;
}

class NavidromePlugin : public QObject,
                        public Fooyin::Plugin,
                        public Fooyin::CorePlugin,
                        public Fooyin::GuiPlugin
{
    Q_OBJECT
    Q_PLUGIN_METADATA(IID FOOYIN_PLUGIN_IID FILE "navidrome.json")
    Q_INTERFACES(Fooyin::Plugin Fooyin::CorePlugin Fooyin::GuiPlugin)

public:
    void initialise(const Fooyin::CorePluginContext& context) override;
    void initialise(const Fooyin::GuiPluginContext& context) override;

private:
    Fooyin::PlayerController* m_playerController{nullptr};
    Fooyin::PlaylistHandler* m_playlistHandler{nullptr};
    Fooyin::SettingsManager* m_settings{nullptr};
};
