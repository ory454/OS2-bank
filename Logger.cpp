#include "Logger.h"
#include <cstdio>
#include <cstdlib>

Logger::Logger(const std::string& path) {
    file_.open(path.c_str(), std::ios::out | std::ios::trunc);
    if (!file_.is_open()) {
        perror("Bank error: open failed");
        exit(1);
    }
    // TODO (sync): pthread_mutex_init(&mutex_, NULL)
    //              on failure: perror("Bank error: pthread_mutex_init failed"); exit(1);
}

Logger::~Logger() {
    file_.close();
    // TODO (sync): pthread_mutex_destroy(&mutex_)
}

void Logger::write(const std::string& line) {
    // TODO (sync): pthread_mutex_lock(&mutex_)
    file_ << line << std::endl;  // endl flushes -> nothing lost if exit() is called
    // TODO (sync): pthread_mutex_unlock(&mutex_)
}
