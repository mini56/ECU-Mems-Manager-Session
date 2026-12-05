#pragma once
#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QMap>
#include <QSet>
#include <QStringList>
#include <QDebug>
#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>

// One shared budget for application-owned CSV and TX/RX payloads.
// The budget counts accepted bytes, including an in-flight batch; allocator
// overhead and the application's unrelated memory are not part of this count.
class SessionBufferedWriter {
public:
    static constexpr qint64 capacityBytes(){return 128LL*1024*1024;}
    explicit SessionBufferedWriter(qint64 capacity=capacityBytes()):
        m_capacity(capacity),m_worker([this]{work();}){}
    ~SessionBufferedWriter(){
        drainDirectory(QString());
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            if(m_bytes||!m_rejected.isEmpty())
                qCritical()<<"Incomplete session journals; unsaved bytes:"<<m_bytes
                           <<"paths with rejected data:"<<m_rejected;
            m_stop=true;m_cv.notify_all();
        }
        m_worker.join();
    }
    static SessionBufferedWriter &instance(){static SessionBufferedWriter writer;return writer;}
    bool enqueue(const QString &path,const QByteArray &bytes){
        if(bytes.isEmpty())return true;
        std::unique_lock<std::mutex> lock(m_mutex);
        if(path.isEmpty()||bytes.size()>m_capacity){
            m_rejected.insert(path);return false;
        }
        // Slow/full disk is exceptional. Never silently overwrite queued data.
        // Backpressure is permitted only at the shared hard payload limit.
        while(m_bytes+bytes.size()>m_capacity){
            if(!m_errors.isEmpty()||m_stop){
                m_rejected.insert(path);return false;
            }
            m_urgent=true;m_cv.notify_all();
            m_cv.wait(lock,[&]{return m_bytes+bytes.size()<=m_capacity||!m_errors.isEmpty()||m_stop;});
        }
        if(m_stop){m_rejected.insert(path);return false;}
        m_pending[path].append(bytes);
        m_bytes+=bytes.size();
        m_cv.notify_all();
        return true;
    }
    bool healthy(const QString &path){
        std::lock_guard<std::mutex> lock(m_mutex);
        return !m_errors.contains(path)&&!m_rejected.contains(path);
    }
    // A temporary disk error does not invalidate bytes already accepted
    // into RAM. The explicit final drain checks disk status separately.
    bool accepting(const QString &path){
        std::lock_guard<std::mutex> lock(m_mutex);
        return !m_rejected.contains(path);
    }
    void reject(const QString &path){
        std::lock_guard<std::mutex> lock(m_mutex);
        m_rejected.insert(path);
        m_cv.notify_all();
    }
    qint64 pendingBytes(){
        std::lock_guard<std::mutex> lock(m_mutex);
        return m_bytes;
    }
    bool drainFiles(const QStringList &paths){
        // Only one final-drain barrier may clear/retry a prior error at a time.
        std::lock_guard<std::mutex> drainLock(m_drainMutex);
        std::unique_lock<std::mutex> lock(m_mutex);
        // Retry any retained unwritten suffix on an explicit final save.
        for(const auto &path:paths)m_errors.remove(path);
        m_urgent=true;m_cv.notify_all();
        m_cv.wait(lock,[&]{
            // A failed path must never let a healthy path escape this
            // barrier before its accepted bytes have actually been written.
            for(const auto &path:paths)
                if(m_writing.contains(path)||
                   (m_pending.contains(path)&&!m_errors.contains(path)))return false;
            return true;
        });
        for(const auto &path:paths)
            if(m_errors.contains(path)||m_rejected.contains(path))return false;
        return true;
    }
    bool drainDirectory(const QString &directory){
        QStringList paths;
        {
            std::lock_guard<std::mutex> lock(m_mutex);
            auto add=[&](const QString &path){
                if((directory.isEmpty()||QFileInfo(path).absolutePath()==QDir(directory).absolutePath())&&!paths.contains(path))
                    paths.append(path);
            };
            for(auto it=m_pending.cbegin();it!=m_pending.cend();++it)add(it.key());
            for(const auto &path:m_writing)add(path);
            for(const auto &path:m_errors)add(path);
            for(const auto &path:m_rejected)add(path);
        }
        return drainFiles(paths);
    }
    // Serialize the switch from the original application trace writer to
    // the queued writer. Never mix delayed and direct writes to the same
    // file after switching. The native DLL remains outside this switch.
    void setBufferedTrace(const QString &path){
        std::lock_guard<std::mutex> lock(m_traceMutex);
        m_tracePath=path;
    }
    template<class Direct> bool trace(const QString &path,const QByteArray &line,Direct direct){
        std::lock_guard<std::mutex> lock(m_traceMutex);
        if(!path.isEmpty()&&path==m_tracePath)return enqueue(path,line);
        direct();
        return true;
    }
private:
    void work(){
        std::unique_lock<std::mutex> lock(m_mutex);
        while(!m_stop){
            m_cv.wait(lock,[&]{return m_stop||!m_pending.isEmpty();});
            if(m_stop)break;
            // Small writes are grouped for up to one second; a full budget
            // or final save wakes the disk writer immediately.
            if(!m_urgent&&m_bytes<1024*1024)
                m_cv.wait_for(lock,std::chrono::seconds(1),[&]{return m_stop||m_urgent||m_bytes>=1024*1024;});
            if(m_stop)break;
            m_urgent=false;
            QMap<QString,QByteArray> batch;
            batch.swap(m_pending);
            for(auto it=batch.cbegin();it!=batch.cend();++it)m_writing.insert(it.key());
            lock.unlock();
            bool failed=false;
            for(auto it=batch.begin();it!=batch.end();++it){
                const QString path=it.key();
                auto &bytes=it.value();
                qint64 written=0;
                {
                    QFile file(path);
                    if(file.open(QIODevice::WriteOnly|QIODevice::Append|QIODevice::Unbuffered|QIODevice::ExistingOnly)){
                        while(written<bytes.size()){
                            const qint64 n=file.write(bytes.constData()+written,bytes.size()-written);
                            if(n<=0)break;
                            written+=n;
                        }
                        file.close();
                    }
                }
                const qint64 total=bytes.size();
                if(written<total)bytes.remove(0,int(written));
                else bytes.clear();
                lock.lock();
                m_bytes-=written;
                if(written<total){
                    // Prepend only the unwritten suffix before newer records.
                    m_pending[path].prepend(bytes);
                    m_errors.insert(path);
                    failed=true;
                }else m_errors.remove(path);
                bytes.clear();
                m_writing.remove(path);
                m_cv.notify_all();
                lock.unlock();
                if(written<total)qWarning()<<"Session journal write incomplete:"<<path;
            }
            lock.lock();
            if(failed&&!m_stop)
                m_cv.wait_for(lock,std::chrono::seconds(1),[&]{return m_stop||m_urgent;});
        }
    }
    const qint64 m_capacity;
    std::mutex m_mutex,m_traceMutex,m_drainMutex;
    std::condition_variable m_cv;
    QMap<QString,QByteArray> m_pending;
    QSet<QString> m_writing,m_errors,m_rejected;
    QString m_tracePath;
    qint64 m_bytes=0;
    bool m_stop=false,m_urgent=false;
    std::thread m_worker;
};

// QTextStream still performs the existing conversion/serialization, but
// its flush writes into RAM, not the disk. Reserve the actual name at open
// with the same exclusive/append semantics as before.
class SessionBufferedFile : public QIODevice {
public:
    void setFileName(const QString &path){m_path=path;}
    bool open(OpenMode mode) override{
        if(isOpen())return false;
        QFile file(m_path);
        if(!file.open(mode))return false;
        file.close();
        return QIODevice::open(QIODevice::WriteOnly);
    }
    bool isSequential() const override{return true;}
    bool flush(){return !isOpen()||SessionBufferedWriter::instance().accepting(m_path);}
protected:
    qint64 readData(char *,qint64) override{return -1;}
    qint64 writeData(const char *data,qint64 size) override{
        auto &writer=SessionBufferedWriter::instance();
        if(size<0||size>SessionBufferedWriter::capacityBytes()){
            writer.reject(m_path);
            return -1;
        }
        return writer.enqueue(m_path,QByteArray(data,int(size)))?size:-1;
    }
private:
    QString m_path;
};
