#include "engines.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QElapsedTimer>
#include <QDebug>

#include "hardkill_api.h"

namespace {

QString specFile(int index)
{
    return QString::fromLatin1(kEngineCatalog[index].file) + QStringLiteral(".dll");
}

} // namespace

EngineWorker::EngineWorker(int index, QString dllPath, int flags, QObject* parent)
    : QThread(parent), m_index(index), m_flags(flags), m_path(std::move(dllPath))
{
    setObjectName(QStringLiteral("frostbyte-engine-%1").arg(index + 1));
}

EngineWorker::~EngineWorker()
{
    shutdown();
    wait(3000);
}

void EngineWorker::submit(const Job& job)
{
    {
        QMutexLocker lock(&m_mutex);
        m_queue.enqueue(job);
    }
    m_wait.wakeOne();
}

void EngineWorker::shutdown()
{
    {
        QMutexLocker lock(&m_mutex);
        m_stop = true;
        m_queue.clear();
    }
    m_wait.wakeAll();
}

void EngineWorker::run()
{
    HMODULE module = LoadLibraryExW(reinterpret_cast<LPCWSTR>(m_path.utf16()), nullptr,
                                    LOAD_WITH_ALTERED_SEARCH_PATH);
    if (!module) {
        emit ready(m_index, false, QStringLiteral("LoadLibrary: %1").arg(GetLastError()));
        return;
    }

    auto abiFn = reinterpret_cast<FbAbiFn>(GetProcAddress(module, "frostbyte_abi"));
    auto killFn = reinterpret_cast<FbKillFn>(GetProcAddress(module, "frostbyte_engine_kill"));

    if (!abiFn || !killFn || abiFn() != FROSTBYTE_ENGINE_ABI) {
        emit ready(m_index, false, QStringLiteral("несовместимый ABI"));
        FreeLibrary(module);
        return;
    }

    m_loaded = true;
    emit ready(m_index, true, QFileInfo(m_path).fileName());
    emit loadedState(m_index, true);

    for (;;) {
        Job job;
        {
            QMutexLocker lock(&m_mutex);
            while (m_queue.isEmpty() && !m_stop)
                m_wait.wait(&m_mutex);
            if (m_stop && m_queue.isEmpty())
                break;
            job = m_queue.dequeue();
        }

        if (job.delayMs > 0)
            QThread::msleep(static_cast<unsigned long>(job.delayMs));

        QElapsedTimer timer;
        timer.start();
        const int result = killFn(job.pid, job.exitCode, job.flags);
        emit fired(m_index, job.pid, result, static_cast<int>(timer.elapsed()), job.flags);
    }

    emit loadedState(m_index, false);
    FreeLibrary(module);
    m_loaded = false;
}

EnginePool::EnginePool(QObject* parent)
    : QObject(parent)
{
}

EnginePool::~EnginePool()
{
    stopAll();
    qDeleteAll(m_workers);
    m_workers.clear();
}

QString EnginePool::title(int index)
{
    if (index < 0 || index >= kEngineCatalogSize)
        return QStringLiteral("движок");
    return QString::fromUtf8(kEngineCatalog[index].title);
}

QString EnginePool::role(int index)
{
    if (index < 0 || index >= kEngineCatalogSize)
        return QString();
    return QString::fromUtf8(kEngineCatalog[index].role);
}

QString EnginePool::fileName(int index)
{
    if (index < 0 || index >= kEngineCatalogSize)
        return QString();
    return specFile(index);
}

bool EnginePool::prepare(int count, QString* error)
{
    stopAll();
    qDeleteAll(m_workers);
    m_workers.clear();
    m_ready.clear();

    count = qBound(kEngineMin, count, kEngineMax);

    const QString appDir = QCoreApplication::applicationDirPath();
    const QString sourcePath = QDir(appDir).filePath(QStringLiteral("frostbyte_engine.dll"));
    QDir enginesDir(QDir(appDir).filePath(QStringLiteral("engines")));
    if (!enginesDir.exists() && !QDir().mkpath(enginesDir.absolutePath())) {
        if (error) *error = QStringLiteral("не удалось создать папку engines");
        return false;
    }

    // Убираем копии, которых нет в каталоге (старые engine_01.dll и прочее).
    QSet<QString> expected;
    for (int i = 0; i < count; ++i)
        expected.insert(specFile(i));

    const QStringList existing =
        enginesDir.entryList({ QStringLiteral("engine_*.dll") }, QDir::Files);
    for (const QString& old : existing) {
        if (!expected.contains(old))
            QFile::remove(enginesDir.filePath(old));
    }

    const QFileInfo source(sourcePath);
    for (int i = 0; i < count; ++i) {
        const QString destPath = enginesDir.filePath(specFile(i));
        const QFileInfo dest(destPath);

        bool needCopy = !dest.exists();
        if (dest.exists() && source.exists())
            needCopy = dest.size() != source.size() || dest.lastModified() < source.lastModified();

        if (needCopy && source.exists()) {
            QFile::remove(destPath);
            if (!QFile::copy(sourcePath, destPath) && !QFile::exists(destPath)) {
                if (error) *error = QStringLiteral("не удалось скопировать движок: %1").arg(destPath);
                return false;
            }
        }

        if (!QFile::exists(destPath)) {
            if (error) *error = QStringLiteral("движок не найден: %1").arg(destPath);
            return false;
        }

        auto* worker = new EngineWorker(i, destPath, kEngineCatalog[i].flags, this);
        connect(worker, &EngineWorker::ready, this, &EnginePool::engineReady);
        connect(worker, &EngineWorker::fired, this, &EnginePool::engineFired);
        connect(worker, &EngineWorker::loadedState, this, [this](int index, bool loaded) {
            if (loaded) m_ready.insert(index);
            else m_ready.remove(index);
        });
        m_workers.push_back(worker);
        worker->start();
    }

    return true;
}

void EnginePool::volley(const QList<quint32>& pids)
{
    if (m_workers.isEmpty())
        return;

    int slot = 0;
    for (quint32 pid : pids) {
        for (int i = 0; i < m_workers.size(); ++i) {
            EngineWorker::Job job;
            job.pid = pid;
            job.exitCode = kHardExitCode;
            job.flags = kEngineCatalog[i].flags;
            job.delayMs = slot * kVolleyStaggerMs;
            ++slot;
            m_workers[i]->submit(job);
        }
    }
}

void EnginePool::stopAll()
{
    for (EngineWorker* worker : std::as_const(m_workers))
        worker->shutdown();
    for (EngineWorker* worker : std::as_const(m_workers))
        worker->wait(3000);
}
