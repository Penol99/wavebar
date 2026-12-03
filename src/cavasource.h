// SPDX-License-Identifier: MIT
#pragma once

#include <QObject>
#include <QProcess>
#include <QQmlParserStatus>
#include <QTemporaryFile>
#include <QTimer>
#include <QVariantMap>
#include <QVector>

#include <memory>

// Runs `cava` with raw ASCII output and exposes the newest frame of bar values
// (0..1). Only the most recent complete frame is kept, so a slow consumer never
// builds latency. Settings come in as one QVariantMap so QML can bind a single
// object literal; any change restarts cava (debounced).
class CavaSource : public QObject, public QQmlParserStatus
{
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    Q_PROPERTY(bool active READ active WRITE setActive NOTIFY activeChanged)
    Q_PROPERTY(QVariantMap settings READ settings WRITE setSettings NOTIFY settingsChanged)
    Q_PROPERTY(bool running READ running NOTIFY runningChanged)
    Q_PROPERTY(bool silent READ silent NOTIFY silentChanged)
    Q_PROPERTY(QString errorString READ errorString NOTIFY errorStringChanged)

public:
    explicit CavaSource(QObject *parent = nullptr);
    ~CavaSource() override;

    bool active() const { return m_active; }
    void setActive(bool a);
    QVariantMap settings() const { return m_settings; }
    void setSettings(const QVariantMap &s);
    bool running() const { return m_running; }
    bool silent() const { return m_silent; }
    QString errorString() const { return m_error; }

    const QVector<float> &values() const { return m_values; }

    void classBegin() override {}
    void componentComplete() override;

Q_SIGNALS:
    void activeChanged();
    void settingsChanged();
    void runningChanged();
    void silentChanged();
    void errorStringChanged();
    void frame();

private:
    void scheduleRestart();
    void restart();
    void stopProcess();
    bool writeConfig();
    void onReadyRead();
    void onFinished(int code, QProcess::ExitStatus status);
    void parseLine(const char *begin, const char *end);
    void setRunning(bool r);
    void setSilent(bool s);
    void setError(const QString &e);

    bool m_complete = false;
    bool m_active = true;
    QVariantMap m_settings;
    bool m_running = false;
    bool m_silent = true;
    QString m_error;

    QProcess *m_proc = nullptr;
    std::unique_ptr<QTemporaryFile> m_config;
    QByteArray m_buf;
    QVector<float> m_values;
    int m_zeroFrames = 0;
    int m_framerate = 60;
    int m_retryMs = 2000;
    QTimer m_restartTimer;
};
