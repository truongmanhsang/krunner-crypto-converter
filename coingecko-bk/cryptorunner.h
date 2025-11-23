#ifndef CRYPTORUNNER_H
#define CRYPTORUNNER_H

#include <KRunner/AbstractRunner>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QMap>
#include <QDateTime>

struct PriceCache {
    double price;
    QDateTime timestamp;
    bool isValid() const {
        return timestamp.isValid() && 
               timestamp.secsTo(QDateTime::currentDateTime()) < 60; // 60 second cache
    }
};

class CryptoRunner : public KRunner::AbstractRunner
{
    Q_OBJECT

public:
    CryptoRunner(QObject *parent, const KPluginMetaData &metaData);
    ~CryptoRunner() override;

    void match(KRunner::RunnerContext &context) override;
    void run(const KRunner::RunnerContext &context, const KRunner::QueryMatch &match) override;

private:
    QNetworkAccessManager *m_networkManager;
    QMap<QString, QString> m_coinCache;
    QSet<QString> m_fiatCurrencies;
    bool m_coinListLoaded;
    
    // Price caching
    QMap<QString, PriceCache> m_priceCache;
    
    void loadCoinList();
    QString findCoinId(const QString &symbol);
    bool isFiatCurrency(const QString &currency);
    QString getCacheKey(const QString &from, const QString &to);
    PriceCache getCachedPrice(const QString &key);
    void setCachedPrice(const QString &key, double price);
};

#endif
