#include <QDebug>
#include <QGuiApplication>
#include <QLocale>
#include <QLoggingCategory>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QSurfaceFormat>
#include <QTranslator>

Q_LOGGING_CATEGORY(lcApp, "hsmeter.app")

class LocaleSwitch : public QObject
{
    Q_OBJECT
public:
    LocaleSwitch(QGuiApplication &app, QQmlApplicationEngine &engine, QObject *parent = nullptr)
        : QObject(parent), m_app(app), m_engine(engine) {}

public slots:
    void apply(const QString &locale)
    {
        if (m_translator) {
            m_app.removeTranslator(m_translator);
            delete m_translator;
            m_translator = nullptr;
        }
        if (!locale.isEmpty() && !locale.startsWith(QStringLiteral("en"))) {
            auto *t = new QTranslator(this);
            if (t->load(QStringLiteral(":/i18n/hsmeter_") + locale + QStringLiteral(".qm"))) {
                m_app.installTranslator(t);
                m_translator = t;
            } else {
                delete t;
                qCWarning(lcApp) << "[App][WARN] reason=translation_missing" << "locale=" << locale;
            }
        }
        m_engine.rootContext()->setContextProperty("initialLocale", locale);
        if (m_loaded) reload();
    }

    void reload()
    {
        const bool night = m_engine.rootObjects().isEmpty()
            ? true : m_engine.rootObjects().first()->property("night").toBool();
        for (QObject *root : m_engine.rootObjects())
            root->deleteLater();
        m_engine.rootContext()->setContextProperty("initialNight", night);
        m_engine.clearComponentCache();
        m_engine.loadFromModule("HSMeterUI", "Main");
        if (m_engine.rootObjects().isEmpty()) {
            qCCritical(lcApp) << "[App][ERROR] reason=qml_load_failed" << "module=HSMeterUI";
            return;
        }
        QObject::connect(m_engine.rootObjects().first(), SIGNAL(languageChanged(QString)),
                         this, SLOT(apply(QString)));
        m_loaded = true;
    }

private:
    QGuiApplication &m_app;
    QQmlApplicationEngine &m_engine;
    QTranslator *m_translator = nullptr;
    bool m_loaded = false;
};

int main(int argc, char *argv[])
{
    // Wayland / EGLFS on Yocto ARM64: force OpenGL(ES) RHI unless overridden
    if (!qEnvironmentVariableIsSet("QSG_RHI_BACKEND"))
        qputenv("QSG_RHI_BACKEND", "opengl");

    // 4x MSAA by default; override with HS_MSAA=0 on low-end GLES targets
    bool msaaOk = false;
    const int msaa = qEnvironmentVariableIntValue("HS_MSAA", &msaaOk);
    QSurfaceFormat fmt = QSurfaceFormat::defaultFormat();
    fmt.setSamples(msaaOk ? qBound(0, msaa, 8) : 4);
    QSurfaceFormat::setDefaultFormat(fmt);

    QGuiApplication app(argc, argv);
    app.setOrganizationName("HSMeter");
    app.setApplicationName("HSMeterUI");

    QQmlApplicationEngine engine;
    LocaleSwitch localeSwitch(app, engine);
    localeSwitch.apply(qEnvironmentVariable("HS_LANG", QLocale::system().name()));

    localeSwitch.reload();
    if (engine.rootObjects().isEmpty())
        return -1;

    qCInfo(lcApp) << "[App][INFO] reason=started" << "backend=" << qgetenv("QSG_RHI_BACKEND");
    return app.exec();
}

#include "main.moc"
