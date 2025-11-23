#include "cryptorunner.h"
#include <KRunner/QueryMatch>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QRegularExpression>
#include <QUrl>
#include <KLocalizedString>
#include <QDebug>

CryptoRunner::CryptoRunner(QObject *parent, const KPluginMetaData &metaData)
    : AbstractRunner(parent, metaData), m_coinListLoaded(false)
{
    qCritical() << "========================================";
    qCritical() << "CRYPTO RUNNER CONSTRUCTOR CALLED!!!";
    qCritical() << "Plugin Name:" << metaData.name();
    qCritical() << "========================================";
    
    m_networkManager = new QNetworkAccessManager(this);
    
    setMinLetterCount(3);
    
    // Initialize supported fiat currencies
    m_fiatCurrencies = {
        QStringLiteral("usd"), QStringLiteral("eur"), QStringLiteral("gbp"), 
        QStringLiteral("jpy"), QStringLiteral("cny"), QStringLiteral("krw"),
        QStringLiteral("vnd"), QStringLiteral("aud"), QStringLiteral("cad"),
        QStringLiteral("chf"), QStringLiteral("hkd"), QStringLiteral("sgd"),
        QStringLiteral("inr"), QStringLiteral("rub"), QStringLiteral("brl"),
        QStringLiteral("mxn"), QStringLiteral("idr"), QStringLiteral("thb"),
        QStringLiteral("php"), QStringLiteral("myr"), QStringLiteral("try"),
        QStringLiteral("zar"), QStringLiteral("nok"), QStringLiteral("sek"),
        QStringLiteral("dkk"), QStringLiteral("pln"), QStringLiteral("ars")
    };
    
    QList<KRunner::RunnerSyntax> syntaxes;
    syntaxes << KRunner::RunnerSyntax(QStringLiteral("1 btc to vnd"), 
                                       i18n("Convert crypto to fiat"));
    syntaxes << KRunner::RunnerSyntax(QStringLiteral("100000 vnd to btc"), 
                                       i18n("Convert fiat to crypto"));
    syntaxes << KRunner::RunnerSyntax(QStringLiteral("1 btc to eth"), 
                                       i18n("Convert crypto to crypto"));
    setSyntaxes(syntaxes);
    
    loadCoinList();
    
    qCritical() << "CryptoRunner: INITIALIZATION COMPLETE";
}

CryptoRunner::~CryptoRunner()
{
    qDebug() << "CryptoRunner: Destructor called";
}

QString CryptoRunner::getCacheKey(const QString &from, const QString &to)
{
    return QStringLiteral("%1_%2").arg(from.toLower(), to.toLower());
}

PriceCache CryptoRunner::getCachedPrice(const QString &key)
{
    if (m_priceCache.contains(key)) {
        PriceCache cached = m_priceCache[key];
        if (cached.isValid()) {
            qDebug() << "CryptoRunner: Using cached price for" << key << ":" << cached.price;
            return cached;
        } else {
            qDebug() << "CryptoRunner: Cache expired for" << key;
        }
    }
    return PriceCache{0, QDateTime()};
}

void CryptoRunner::setCachedPrice(const QString &key, double price)
{
    PriceCache cache;
    cache.price = price;
    cache.timestamp = QDateTime::currentDateTime();
    m_priceCache[key] = cache;
    qDebug() << "CryptoRunner: Cached price for" << key << ":" << price;
}

void CryptoRunner::loadCoinList()
{
    qDebug() << "CryptoRunner: Loading coin list...";
    
    QString apiUrl = QStringLiteral("https://api.coingecko.com/api/v3/coins/list");
    
    QNetworkRequest request{QUrl(apiUrl)};
    QNetworkReply *reply = m_networkManager->get(request);
    
    connect(reply, &QNetworkReply::finished, this, [this, reply]() {
        if (reply->error() == QNetworkReply::NoError) {
            QByteArray data = reply->readAll();
            QJsonDocument doc = QJsonDocument::fromJson(data);
            QJsonArray array = doc.array();
            
            m_coinCache.clear();
            for (const QJsonValue &value : array) {
                QJsonObject coin = value.toObject();
                QString id = coin[QStringLiteral("id")].toString();
                QString symbol = coin[QStringLiteral("symbol")].toString().toLower();
                QString name = coin[QStringLiteral("name")].toString().toLower();
                
                m_coinCache[symbol] = id;
                m_coinCache[name] = id;
            }
            
            m_coinListLoaded = true;
            qCritical() << "CryptoRunner: Loaded" << m_coinCache.size() << "coin mappings";
        } else {
            qWarning() << "CryptoRunner: Error loading coin list:" << reply->errorString();
        }
        
        reply->deleteLater();
    });
}

QString CryptoRunner::findCoinId(const QString &symbol)
{
    QString lowerSymbol = symbol.toLower();
    
    if (m_coinCache.contains(lowerSymbol)) {
        return m_coinCache[lowerSymbol];
    }
    
    static const QMap<QString, QString> fallbackMap = {
        {QStringLiteral("btc"), QStringLiteral("bitcoin")},
        {QStringLiteral("eth"), QStringLiteral("ethereum")},
        {QStringLiteral("usdt"), QStringLiteral("tether")},
        {QStringLiteral("usdc"), QStringLiteral("usd-coin")},
        {QStringLiteral("bnb"), QStringLiteral("binancecoin")},
        {QStringLiteral("xrp"), QStringLiteral("ripple")},
        {QStringLiteral("ada"), QStringLiteral("cardano")},
        {QStringLiteral("sol"), QStringLiteral("solana")},
        {QStringLiteral("doge"), QStringLiteral("dogecoin")},
        {QStringLiteral("dot"), QStringLiteral("polkadot")}
    };
    
    return fallbackMap.value(lowerSymbol, lowerSymbol);
}

bool CryptoRunner::isFiatCurrency(const QString &currency)
{
    return m_fiatCurrencies.contains(currency.toLower());
}

void CryptoRunner::match(KRunner::RunnerContext &context)
{
    qCritical() << "========================================";
    qCritical() << "CryptoRunner::match() CALLED!!!";
    qCritical() << "Query:" << context.query();
    qCritical() << "========================================";
    
    // if (!context.isValid()) {
    //     return;
    // }

    QString query = context.query();
    
    // Match pattern: <amount> <currency1> to <currency2>
    QRegularExpression regex(QStringLiteral("^([0-9.]+)\\s+(\\w+)\\s+to\\s+(\\w+)$"), 
                             QRegularExpression::CaseInsensitiveOption);
    QRegularExpressionMatch match = regex.match(query.trimmed());
    
    if (!match.hasMatch()) {
        qDebug() << "CryptoRunner: Regex did NOT match";
        return;
    }
    
    QString amount = match.captured(1);
    QString fromCurrency = match.captured(2).toLower();
    QString toCurrency = match.captured(3).toLower();
    
    qCritical() << "MATCHED - Amount:" << amount << "From:" << fromCurrency << "To:" << toCurrency;
    
    // Check cache first
    QString cacheKey = getCacheKey(fromCurrency, toCurrency);
    PriceCache cached = getCachedPrice(cacheKey);
    
    if (cached.isValid()) {
        // Use cached rate
        double result = cached.price * amount.toDouble();
        qCritical() << "Using CACHED rate:" << cached.price << "Result:" << result;
        
        KRunner::QueryMatch queryMatch(this);
        queryMatch.setCategoryRelevance(KRunner::QueryMatch::CategoryRelevance::Highest);
        queryMatch.setIconName(QStringLiteral("bitcoin-sign"));
        queryMatch.setText(QStringLiteral("%1 %2 = %L3 %4")
            .arg(amount, fromCurrency.toUpper())
            .arg(result, 0, 'f', 8)
            .arg(toCurrency.toUpper()));
        queryMatch.setSubtext(i18n("Cached • Click to copy"));
        queryMatch.setData(QString::number(result, 'f', 8));
        queryMatch.setRelevance(1.0);
        
        context.addMatch(queryMatch);
        return; // Don't make API call
    }
    
    bool fromIsFiat = isFiatCurrency(fromCurrency);
    bool toIsFiat = isFiatCurrency(toCurrency);
    
    qDebug() << "Cache miss - making API call";
    qDebug() << "From is fiat:" << fromIsFiat << "To is fiat:" << toIsFiat;
    
    QString apiUrl;
    QString cryptoId;
    
    if (!fromIsFiat && toIsFiat) {
        // Crypto to Fiat: 1 btc to usd
        cryptoId = findCoinId(fromCurrency);
        apiUrl = QStringLiteral("https://api.coingecko.com/api/v3/simple/price?ids=%1&vs_currencies=%2")
                     .arg(cryptoId, toCurrency);
        
    } else if (fromIsFiat && !toIsFiat) {
        // Fiat to Crypto: 100000 vnd to btc
        cryptoId = findCoinId(toCurrency);
        apiUrl = QStringLiteral("https://api.coingecko.com/api/v3/simple/price?ids=%1&vs_currencies=%2")
                     .arg(cryptoId, fromCurrency);
        
    } else if (!fromIsFiat && !toIsFiat) {
        // Crypto to Crypto: 1 btc to eth
        cryptoId = findCoinId(fromCurrency);
        QString toCryptoId = findCoinId(toCurrency);
        apiUrl = QStringLiteral("https://api.coingecko.com/api/v3/simple/price?ids=%1,%2&vs_currencies=usd")
                     .arg(cryptoId, toCryptoId);
        
    } else {
        // Fiat to Fiat - use BTC as intermediary
        apiUrl = QStringLiteral("https://api.coingecko.com/api/v3/simple/price?ids=bitcoin&vs_currencies=%1,%2")
                     .arg(fromCurrency, toCurrency);
        cryptoId = QStringLiteral("bitcoin");
    }
    
    qCritical() << "API URL:" << apiUrl;
    
    QNetworkRequest request{QUrl(apiUrl)};
    QNetworkReply *reply = m_networkManager->get(request);
    
    connect(reply, &QNetworkReply::finished, this, 
        [this, reply, context, amount, fromCurrency, toCurrency, cryptoId, fromIsFiat, toIsFiat, cacheKey]() mutable {
        
        if (!context.isValid()) {
            reply->deleteLater();
            return;
        }
        
        if (reply->error() != QNetworkReply::NoError) {
            qWarning() << "API Error:" << reply->errorString();
            reply->deleteLater();
            return;
        }
        
        QByteArray data = reply->readAll();
        qDebug() << "API Response:" << data;
        
        QJsonDocument doc = QJsonDocument::fromJson(data);
        QJsonObject obj = doc.object();
        
        double result = 0;
        double rate = 0;
        bool success = false;
        QString resultText;
        
        if (!fromIsFiat && toIsFiat) {
            // Crypto to Fiat
            if (obj.contains(cryptoId)) {
                QJsonObject priceObj = obj[cryptoId].toObject();
                if (priceObj.contains(toCurrency)) {
                    rate = priceObj[toCurrency].toDouble();
                    result = rate * amount.toDouble();
                    success = true;
                    resultText = QStringLiteral("%1 %2 = %L3 %4")
                        .arg(amount, fromCurrency.toUpper())
                        .arg(result, 0, 'f', 2)
                        .arg(toCurrency.toUpper());
                    
                    // Cache the rate (not the result, so it works for any amount)
                    setCachedPrice(cacheKey, rate);
                }
            }
            
        } else if (fromIsFiat && !toIsFiat) {
            // Fiat to Crypto (invert)
            // Fiat to Crypto: 1 usd to eth
            if (obj.contains(cryptoId)) {
                QJsonObject priceObj = obj[cryptoId].toObject();
                if (priceObj.contains(fromCurrency)) {
                    double cryptoPriceInFiat = priceObj[fromCurrency].toDouble();
                    
                    qCritical() << "=== FIAT TO CRYPTO DEBUG ===";
                    qCritical() << "API returned:" << cryptoId << "=" << cryptoPriceInFiat << fromCurrency;
                    qCritical() << "This means: 1" << cryptoId.toUpper() << "=" << cryptoPriceInFiat << fromCurrency.toUpper();
                    qCritical() << "We want: 1" << fromCurrency.toUpper() << "to" << toCurrency.toUpper();
                    
                    if (cryptoPriceInFiat > 0) {
                        double conversionRate = 1.0 / cryptoPriceInFiat;
                        result = amount.toDouble() * conversionRate;
                        
                        qCritical() << "Calculation:";
                        qCritical() << "  conversionRate = 1.0 /" << cryptoPriceInFiat << "=" << conversionRate;
                        qCritical() << "  result =" << amount.toDouble() << "*" << conversionRate << "=" << result;
                        qCritical() << "=== END DEBUG ===";
                        
                        success = true;
                        resultText = QStringLiteral("%1 %2 = %3 %4")
                            .arg(amount, fromCurrency.toUpper())
                            .arg(QString::number(result, 'f', 8))
                            .arg(toCurrency.toUpper());
                        
                        setCachedPrice(cacheKey, conversionRate);  // Cache 0.000293, NOT 3412.87!
                    }
                }
            }
            
        } else if (!fromIsFiat && !toIsFiat) {
            // Crypto to Crypto
            QString fromId = cryptoId;
            QString toId = findCoinId(toCurrency);
            
            if (obj.contains(fromId) && obj.contains(toId)) {
                double fromPrice = obj[fromId].toObject()[QStringLiteral("usd")].toDouble();
                double toPrice = obj[toId].toObject()[QStringLiteral("usd")].toDouble();
                
                if (toPrice > 0) {
                    rate = fromPrice / toPrice;
                    result = rate * amount.toDouble();
                    success = true;
                    resultText = QStringLiteral("%1 %2 = %L3 %4")
                        .arg(amount, fromCurrency.toUpper())
                        .arg(result, 0, 'f', 8)
                        .arg(toCurrency.toUpper());
                    
                    setCachedPrice(cacheKey, rate);
                }
            }
            
        } else {
            // Fiat to Fiat via BTC
            if (obj.contains(QStringLiteral("bitcoin"))) {
                QJsonObject btcObj = obj[QStringLiteral("bitcoin")].toObject();
                if (btcObj.contains(fromCurrency) && btcObj.contains(toCurrency)) {
                    double fromRate = btcObj[fromCurrency].toDouble();
                    double toRate = btcObj[toCurrency].toDouble();
                    
                    if (fromRate > 0) {
                        rate = toRate / fromRate;
                        result = rate * amount.toDouble();
                        success = true;
                        resultText = QStringLiteral("%1 %2 = %L3 %4")
                            .arg(amount, fromCurrency.toUpper())
                            .arg(result, 0, 'f', 2)
                            .arg(toCurrency.toUpper());
                        
                        setCachedPrice(cacheKey, rate);
                    }
                }
            }
        }
        
        if (success) {
            qCritical() << "SUCCESS - Rate:" << rate << "Result:" << result;
            
            KRunner::QueryMatch queryMatch(this);
            queryMatch.setCategoryRelevance(KRunner::QueryMatch::CategoryRelevance::Highest);
            queryMatch.setIconName(QStringLiteral("bitcoin-sign"));
            queryMatch.setText(resultText);
            queryMatch.setSubtext(i18n("Click to copy"));
            queryMatch.setData(QString::number(result, 'f', 8));
            queryMatch.setRelevance(1.0);
            
            context.addMatch(queryMatch);
        } else {
            qWarning() << "Conversion failed";
        }
        
        reply->deleteLater();
    });
}

void CryptoRunner::run(const KRunner::RunnerContext &context, const KRunner::QueryMatch &match)
{
    Q_UNUSED(context)
    Q_UNUSED(match)
}

K_PLUGIN_CLASS_WITH_JSON(CryptoRunner, "cryptorunner.json")

#include "cryptorunner.moc"
