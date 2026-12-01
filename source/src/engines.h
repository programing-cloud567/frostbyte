#pragma once

#include <QObject>
#include <QList>
#include <QQueue>
#include <QSet>
#include <QMutex>
#include <QWaitCondition>
#include <QThread>
#include <QString>
#include <QStringList>

#include <windows.h>

#include "config.h"
#include "engine_catalog.h"

// Один движок = одна загруженная копия DLL + один поток.
class EngineWorker : public QThread
{
    Q_OBJECT
public:
    struct Job {
        quint32 pid = 0;
        quint32 exitCode = kHardExitCode;
        int flags = 0;
        int delayMs = 0;
    };

    EngineWorker(int index, QString dllPath, int flags, QObject* parent = nullptr);
    ~EngineWorker() override;

    void submit(const Job& job);
    void shutdown();
    QString dllPath() const { return m_path; }
    bool alive() const { return m_loaded; }

signals:
    void ready(int index, bool ok, QString detail);
    void fired(int index, quint32 pid, int result, int elapsedMs, int flags);
    void loadedState(int index, bool loaded);

protected:
    void run() override;

private:
    int m_index;
    int m_flags;
    QString m_path;
    QMutex m_mutex;
    QWaitCondition m_wait;
    QQueue<Job> m_queue;
    bool m_stop = false;
    bool m_loaded = false;
};

// Пул движков: готовит копии DLL по каталогу, грузит их, раздаёт работу волной.
class EnginePool : public QObject
{
    Q_OBJECT
public:
    explicit EnginePool(QObject* parent = nullptr);
    ~EnginePool() override;

    // Возвращает false и текст ошибки, если копии/загрузка не удались.
    bool prepare(int count, QString* error);
    int count() const { return m_workers.size(); }
    int readyCount() const { return m_ready.size(); }
    bool isReady(int index) const { return m_ready.contains(index); }

    static QString title(int index);
    static QString role(int index);
    static QString fileName(int index);

    // Жёсткое завершение: по каждой цели бьют все движки волной.
    void volley(const QList<quint32>& pids);
    void stopAll();

signals:
    void engineReady(int index, bool ok, QString detail);
    void engineFired(int index, quint32 pid, int result, int elapsedMs, int flags);
    void logLine(QString text);

private:
    QVector<EngineWorker*> m_workers;
    QSet<int> m_ready;
};
