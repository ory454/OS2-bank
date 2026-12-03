#ifndef RWLOCK_H
#define RWLOCK_H

/*
 * RWLock.h - readers/writers lock built on pthread_mutex_t + pthread_cond_t.
 * pthread_rwlock_t is forbidden by the assignment.
 * The submission has no RWLock.cpp, so the implementation is inline here.
 */
//אנחנו ניתן עדיפות לWRITERS
#include <pthread.h>

class RWLock {
public:
    RWLock() : readers_(0), writerActive_(false), writersWaiting_(0) {
        // TODO: pthread_mutex_init(&mutex_), pthread_cond_init(&canRead_/&canWrite_)
    }

    ~RWLock() {
        // TODO: destroy mutex_ and condition variables
    }

    void readLock() {
        // TODO (OS core)
    }

    void readUnlock() {
        // TODO (OS core)
    }

    void writeLock() {
        // TODO (OS core)
    }

    void writeUnlock() {
        // TODO (OS core)
    }

private:
    pthread_mutex_t mutex_;
    pthread_cond_t  canRead_;
    pthread_cond_t  canWrite_;
    int  readers_;
    bool writerActive_;
    int  writersWaiting_;  // for writer priority (design choice)

    RWLock(const RWLock&);             // locks must not be copied
    RWLock& operator=(const RWLock&);
};

#endif /* RWLOCK_H */
