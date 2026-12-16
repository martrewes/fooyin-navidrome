#include "navidromesettings.h"

#include <utils/settings/settingsdialogcontroller.h>
#include <utils/settings/settingsmanager.h>

#include <QAction>
#include <QCheckBox>
#include <QCryptographicHash>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QPushButton>
#include <QRandomGenerator>
#include <QStyle>
#include <QUrlQuery>
#include <QVBoxLayout>

NavidromeSettingsPage::NavidromeSettingsPage(Fooyin::SettingsManager* settings, QObject* parent)
    : Fooyin::SettingsPage(settings->settingsDialog(), parent)
{
    setId(Fooyin::Id{"Navidrome.Settings"});
    setName(tr("Navidrome"));
    setCategory({tr("Plugins"), tr("Navidrome")});
    setWidgetCreator([settings]() { return new NavidromeSettingsWidget(settings); });
}

NavidromeSettingsWidget::NavidromeSettingsWidget(Fooyin::SettingsManager* settings, QWidget* parent)
    : m_settings(settings)
    , m_network(new QNetworkAccessManager(this))
    , m_urlEdit(new QLineEdit(this))
    , m_userEdit(new QLineEdit(this))
    , m_passEdit(new QLineEdit(this))
    , m_nowPlayingCheck(new QCheckBox(tr("Report Now Playing status to Navidrome"), this))
    , m_scrobbleCheck(new QCheckBox(tr("Scrobble played tracks to Navidrome"), this))
    , m_favouriteSyncCheck(new QCheckBox(tr("Sync favourites (Loved ↔ Navidrome starred)"), this))
    , m_testBtn(new QPushButton(tr("Test Connection"), this))
    , m_statusLabel(new QLabel(this))
{
    auto* mainLayout = new QVBoxLayout(this);

    auto* connGroup  = new QGroupBox(tr("Server Connection"), this);
    auto* formLayout = new QFormLayout(connGroup);

    m_urlEdit->setPlaceholderText(QStringLiteral("https://example.com"));
    m_userEdit->setPlaceholderText(tr("Username"));
    m_passEdit->setEchoMode(QLineEdit::Password);
    m_passEdit->setPlaceholderText(tr("Password"));

    auto* togglePassAction = m_passEdit->addAction(style()->standardIcon(QStyle::SP_DesktopIcon), QLineEdit::TrailingPosition);
    togglePassAction->setToolTip(tr("Show / Hide Password"));
    connect(togglePassAction, &QAction::triggered, this, [this]() {
        m_passEdit->setEchoMode(m_passEdit->echoMode() == QLineEdit::Password ? QLineEdit::Normal : QLineEdit::Password);
    });

    formLayout->addRow(tr("Server URL:"), m_urlEdit);
    formLayout->addRow(tr("Username:"), m_userEdit);
    formLayout->addRow(tr("Password:"), m_passEdit);

    auto* testRow = new QHBoxLayout();
    m_statusLabel->setWordWrap(true);
    testRow->addWidget(m_testBtn);
    testRow->addWidget(m_statusLabel, 1);
    formLayout->addRow(QString(), testRow);

    auto* playbackGroup  = new QGroupBox(tr("Playback Reporting"), this);
    auto* playbackLayout = new QVBoxLayout(playbackGroup);
    playbackLayout->addWidget(m_nowPlayingCheck);
    playbackLayout->addWidget(m_scrobbleCheck);
    playbackLayout->addWidget(m_favouriteSyncCheck);

    mainLayout->addWidget(connGroup);
    mainLayout->addWidget(playbackGroup);
    mainLayout->addStretch();

    connect(m_testBtn, &QPushButton::clicked, this, &NavidromeSettingsWidget::testConnection);
}

void NavidromeSettingsWidget::load()
{
    m_urlEdit->setText(m_settings->value(NavidromeKeys::ServerUrl).toString());
    m_userEdit->setText(m_settings->value(NavidromeKeys::Username).toString());
    m_passEdit->setText(m_settings->value(NavidromeKeys::Password).toString());
    m_nowPlayingCheck->setChecked(m_settings->value(NavidromeKeys::EnableNowPlaying).toBool());
    m_scrobbleCheck->setChecked(m_settings->value(NavidromeKeys::EnableScrobbling).toBool());
    m_favouriteSyncCheck->setChecked(m_settings->value(NavidromeKeys::EnableFavouriteSync).toBool());
    m_statusLabel->clear();
}

void NavidromeSettingsWidget::apply()
{
    QString url = m_urlEdit->text().trimmed();
    while(url.endsWith(QLatin1Char('/'))) {
        url.chop(1);
    }
    m_urlEdit->setText(url);

    m_settings->set(NavidromeKeys::ServerUrl, url);
    m_settings->set(NavidromeKeys::Username, m_userEdit->text().trimmed());
    m_settings->set(NavidromeKeys::Password, m_passEdit->text());
    m_settings->set(NavidromeKeys::EnableNowPlaying, m_nowPlayingCheck->isChecked());
    m_settings->set(NavidromeKeys::EnableScrobbling, m_scrobbleCheck->isChecked());
    m_settings->set(NavidromeKeys::EnableFavouriteSync, m_favouriteSyncCheck->isChecked());
}

void NavidromeSettingsWidget::reset()
{
    m_settings->reset(NavidromeKeys::ServerUrl);
    m_settings->reset(NavidromeKeys::Username);
    m_settings->reset(NavidromeKeys::Password);
    m_settings->reset(NavidromeKeys::EnableNowPlaying);
    m_settings->reset(NavidromeKeys::EnableScrobbling);
    m_settings->reset(NavidromeKeys::EnableFavouriteSync);
    load();
}

void NavidromeSettingsWidget::testConnection()
{
    QString baseUrl = m_urlEdit->text().trimmed();
    while(baseUrl.endsWith(QLatin1Char('/'))) {
        baseUrl.chop(1);
    }

    if(baseUrl.isEmpty()) {
        m_statusLabel->setText(tr("Enter a server URL first."));
        return;
    }

    const QString salt  = QString::number(QRandomGenerator::global()->generate64(), 16);
    const QByteArray raw  = (m_passEdit->text() + salt).toUtf8();
    const QString token = QString::fromLatin1(QCryptographicHash::hash(raw, QCryptographicHash::Md5).toHex());

    QUrl url(baseUrl + QStringLiteral("/rest/ping"));
    QUrlQuery query;
    query.addQueryItem(QStringLiteral("u"), m_userEdit->text().trimmed());
    query.addQueryItem(QStringLiteral("t"), token);
    query.addQueryItem(QStringLiteral("s"), salt);
    query.addQueryItem(QStringLiteral("v"), QStringLiteral("1.16.1"));
    query.addQueryItem(QStringLiteral("c"), QStringLiteral("fooyin-navidrome"));
    query.addQueryItem(QStringLiteral("f"), QStringLiteral("json"));
    url.setQuery(query);

    m_testBtn->setEnabled(false);
    m_statusLabel->setText(tr("Connecting..."));

    auto* reply = m_network->get(QNetworkRequest(url));
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        reply->deleteLater();
        m_testBtn->setEnabled(true);

        if(reply->error() != QNetworkReply::NoError) {
            m_statusLabel->setText(tr("Failed: %1").arg(reply->errorString()));
            return;
        }

        const auto root = QJsonDocument::fromJson(reply->readAll()).object();
        const auto resp = root[QStringLiteral("subsonic-response")].toObject();
        if(resp[QStringLiteral("status")].toString() == QLatin1String("ok")) {
            const QString serverVer = resp[QStringLiteral("serverVersion")].toString();
            m_statusLabel->setText(tr("Connected! (Server %1)").arg(serverVer.isEmpty() ? QStringLiteral("OK") : serverVer));
        }
        else {
            const auto errObj = resp[QStringLiteral("error")].toObject();
            m_statusLabel->setText(tr("Auth error: %1").arg(errObj[QStringLiteral("message")].toString()));
        }
    });
}
