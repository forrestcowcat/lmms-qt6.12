#ifndef ZYNSEMA_H
#define ZYNSEMA_H

// One standard-C++ semaphore (std::mutex + std::condition_variable) on every platform; the POSIX
// sem_t branch for Linux is gone -- requested by Forrest Cowcat

// ThreadShims.h (only these standard includes) removed -- requested by Forrest Cowcat
#include <condition_variable>
#include <mutex>

class ZynSema
{
public:
    ZynSema (void) : _count (0)
    {
    }

    int init (int, int v)
    {
        _count = v;
        return 0;
    }

    int post (void)
    {
        _mutex.lock();
        if (++_count == 1) _cond.notify_one();
        _mutex.unlock();
        return 0;
    }

    int wait (void)
    {
        auto lock = std::unique_lock{_mutex};
        while (_count < 1) _cond.wait(lock);
        --_count;
        return 0;
    }

    int trywait (void)
    {
        if (!_mutex.try_lock()) return -1;
        if (_count < 1)
        {
            _mutex.unlock();
            return -1;
        }
        --_count;
        _mutex.unlock();
        return 0;
    }

    int getvalue (void) const
    {
        // read under the lock (it was read unlocked while other threads change it: a data race)
        // -- requested by Forrest Cowcat
        std::lock_guard<std::mutex> lock(_mutex);
        return _count;
    }


private:
    int              _count;
    mutable std::mutex _mutex;
    std::condition_variable _cond;
};


#endif // ZYNSEMA_H
