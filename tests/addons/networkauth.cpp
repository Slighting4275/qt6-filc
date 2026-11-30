#include <QCoreApplication>
#include <QOAuth2AuthorizationCodeFlow>
#include <QUrl>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    QOAuth2AuthorizationCodeFlow oauth;
    const QUrl authorization(QStringLiteral("https://example.test/oauth/authorize"));
    const QUrl token(QStringLiteral("https://example.test/oauth/token"));
    oauth.setAuthorizationUrl(authorization);
    oauth.setTokenUrl(token);
    return oauth.authorizationUrl() == authorization && oauth.tokenUrl() == token ? 0 : 1;
}
