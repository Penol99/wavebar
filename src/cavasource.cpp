// SPDX-License-Identifier: MIT
#include "cavasource.h"

#include <QDir>
#include <QStandardPaths>

#include <algorithm>
#include <csignal>
#include <sys/prctl.h>

namespace
{
int intOf(const QVariantMap &m, const char *key, int def, int lo, int hi)
{
    bool ok = false;
    const int v = m.value(QLatin1String(key)).toInt(&ok);
    return std::clamp(ok ? v : def, lo, hi);
}
bool boolOf(const QVariantMap &m, const char *key, bool def)
{
    const auto it = m.constFind(QLatin1String(key));
    return it == m.cend() ? def : it->toBool();
}
QString strOf(const QVariantMap &m, const char *key, const QString &def)
{
    QString s = m.value(QLatin1String(key), def).toString().trimmed();
    s.remove(QLatin1Char('\n')).remove(QLatin1Char('\r'));
    return s.isEmpty() ? def : s;
}
}

CavaSource::CavaSource(QObject *parent)
    : QObject(parent)
{
    m_restartTimer.setSingleShot(true);
    connect(&m_restartTimer, &QTimer::timeout, this, &CavaSource::restart);
}

CavaSource::~CavaSource()
{
    if (m_proc) {
        m_proc->disconnect(this);
        m_proc->kill();
        m_proc->waitForFinished(200);
    }
}

void CavaSource::componentComplete()
{
    m_complete = true;
    restart();
}

void CavaSource::setActive(bool a)
{
    if (m_active == a)
        return;
    m_active = a;
    Q_EMIT activeChanged();
    scheduleRestart();
}

void CavaSource::setSettings(const QVariantMap &s)
{
    if (m_settings == s)
        return;
    m_settings = s;
    Q_EMIT settingsChanged();
    scheduleRestart();
}

void CavaSource::scheduleRestart()
{
    if (m_complete)
        m_restartTimer.start(150);
}

bool CavaSource::writeConfig()
{
    const QVariantMap &s = m_settings;
    m_framerate = intOf(s, "framerate", 60, 10, 240);
    const bool stereo = boolOf(s, "stereo", false);
    int bars = intOf(s, "bars", 64, 2, 512);
    if (stereo && (bars % 2))
        ++bars;
    const int lower = intOf(s, "lowerCutoff", 50, 20, 19000);
    const int higher = std::max(intOf(s, "higherCutoff", 12000, 100, 22000), lower + 100);

    QString runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
    if (runtime.isEmpty())
        runtime = QDir::tempPath();
    m_config = std::make_unique<QTemporaryFile>(runtime + QStringLiteral("/wavebar-cava-XXXXXX.conf"));
    if (!m_config->open()) {
        setError(QStringLiteral("Cannot write cava config: ") + m_config->errorString());
        return false;
    }

    QString c;
    c += QStringLiteral("[general]\n");
    c += QStringLiteral("framerate = %1\n").arg(m_framerate);
    c += QStringLiteral("autosens = %1\n").arg(boolOf(s, "autosens", true) ? 1 : 0);
    c += QStringLiteral("sensitivity = %1\n").arg(intOf(s, "sensitivity", 100, 1, 1000));
    c += QStringLiteral("bars = %1\n").arg(bars);
    c += QStringLiteral("lower_cutoff_freq = %1\n").arg(lower);
    c += QStringLiteral("higher_cutoff_freq = %1\n").arg(higher);
    c += QStringLiteral("sleep_timer = %1\n").arg(intOf(s, "sleepTimer", 2, 0, 60));
    c += QStringLiteral("[input]\n");
    c += QStringLiteral("method = %1\n").arg(strOf(s, "inputMethod", QStringLiteral("pipewire")));
    c += QStringLiteral("source = %1\n").arg(strOf(s, "source", QStringLiteral("auto")));
    c += QStringLiteral("[output]\n");
    c += QStringLiteral("method = raw\n");
    c += QStringLiteral("raw_target = /dev/stdout\n");
    c += QStringLiteral("data_format = ascii\n");
    c += QStringLiteral("ascii_max_range = 1000\n");
    c += QStringLiteral("bar_delimiter = 59\n");
    c += QStringLiteral("frame_delimiter = 10\n");
    c += QStringLiteral("channels = %1\n").arg(stereo ? QStringLiteral("stereo") : QStringLiteral("mono"));
    c += QStringLiteral("mono_option = average\n");
    c += QStringLiteral("[smoothing]\n");
    c += QStringLiteral("noise_reduction = %1\n").arg(intOf(s, "noiseReduction", 77, 0, 100));
    c += QStringLiteral("monstercat = %1\n").arg(boolOf(s, "monstercat", false) ? 1 : 0);
    c += QStringLiteral("waves = %1\n").arg(boolOf(s, "waves", false) ? 1 : 0);

    m_config->write(c.toUtf8());
    m_config->flush();
    return true;
}

void CavaSource::restart()
{
    stopProcess();
    if (!m_active || !m_complete)
        return;

    const QString exe = QStandardPaths::findExecutable(QStringLiteral("cava"));
    if (exe.isEmpty()) {
        setError(QStringLiteral("cava not found in PATH (install the 'cava' package)"));
        return;
    }
    if (!writeConfig())
        return;

    m_buf.clear();
    m_proc = new QProcess(this);
    m_proc->setProgram(exe);
    m_proc->setArguments({QStringLiteral("-p"), m_config->fileName()});
    // Die with plasmashell instead of lingering if it crashes.
    m_proc->setChildProcessModifier([] {
        ::prctl(PR_SET_PDEATHSIG, SIGTERM);
    });
    connect(m_proc, &QProcess::readyReadStandardOutput, this, &CavaSource::onReadyRead);
    connect(m_proc, &QProcess::finished, this, &CavaSource::onFinished);
    m_proc->start(QIODevice::ReadOnly);
    setRunning(true);
}

void CavaSource::stopProcess()
{
    m_restartTimer.stop();
    if (!m_proc)
        return;
    QProcess *p = m_proc;
    m_proc = nullptr;
    p->disconnect(this);
    connect(p, &QProcess::finished, p, &QObject::deleteLater);
    p->terminate();
    QTimer::singleShot(1000, p, [p] {
        p->kill();
    });
    setRunning(false);
}

void CavaSource::onFinished(int code, QProcess::ExitStatus status)
{
    QString err = QString::fromLocal8Bit(m_proc ? m_proc->readAllStandardError() : QByteArray()).trimmed();
    if (m_proc) {
        m_proc->deleteLater();
        m_proc = nullptr;
    }
    setRunning(false);
    if (err.size() > 300)
        err = err.left(300) + QStringLiteral("…");
    setError(QStringLiteral("cava exited (%1%2)%3")
                 .arg(status == QProcess::CrashExit ? QStringLiteral("crash, ") : QString())
                 .arg(code)
                 .arg(err.isEmpty() ? QString() : QStringLiteral(": ") + err));
    // Back off and retry (e.g. PipeWire not up yet at login).
    m_restartTimer.start(m_retryMs);
    m_retryMs = std::min(m_retryMs * 2, 30000);
}

void CavaSource::onReadyRead()
{
    if (!m_proc)
        return;
    m_buf.append(m_proc->readAllStandardOutput());
    const qsizetype lastNl = m_buf.lastIndexOf('\n');
    if (lastNl < 0) {
        if (m_buf.size() > 65536)
            m_buf.clear();
        return;
    }
    // Newest complete frame is between the previous newline and lastNl.
    const qsizetype prevNl = lastNl > 0 ? m_buf.lastIndexOf('\n', lastNl - 1) : -1;
    parseLine(m_buf.constData() + prevNl + 1, m_buf.constData() + lastNl);
    m_buf.remove(0, lastNl + 1);
}

void CavaSource::parseLine(const char *p, const char *end)
{
    m_values.resize(0);
    int acc = 0;
    bool have = false;
    bool allZero = true;
    for (; p < end; ++p) {
        const char ch = *p;
        if (ch >= '0' && ch <= '9') {
            acc = acc * 10 + (ch - '0');
            have = true;
        } else if (ch == ';') {
            if (have) {
                m_values.append(std::min(acc, 1000) / 1000.0f);
                allZero = allZero && acc == 0;
            }
            acc = 0;
            have = false;
        }
    }
    if (have) {
        m_values.append(std::min(acc, 1000) / 1000.0f);
        allZero = allZero && acc == 0;
    }
    if (m_values.isEmpty())
        return;

    if (!m_error.isEmpty())
        setError(QString());
    m_retryMs = 2000;

    m_zeroFrames = allZero ? m_zeroFrames + 1 : 0;
    setSilent(m_zeroFrames >= m_framerate);
    Q_EMIT frame();
}

void CavaSource::setRunning(bool r)
{
    if (m_running == r)
        return;
    m_running = r;
    Q_EMIT runningChanged();
}

void CavaSource::setSilent(bool s)
{
    if (m_silent == s)
        return;
    m_silent = s;
    Q_EMIT silentChanged();
}

void CavaSource::setError(const QString &e)
{
    if (m_error == e)
        return;
    m_error = e;
    Q_EMIT errorStringChanged();
}
