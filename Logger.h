#ifndef LOGGER_H
#define LOGGER_H

/*
 * Logger.h - the single log.txt shared by all ATMs and the bank thread.
 * Each call to write() must put one full line in the file before any
 * other thread may write.
 */

#include <pthread.h>
#include <fstream>
#include <string>

class Logger {
public:
    explicit Logger(const std::string& path);  // "log.txt"
    ~Logger();

    void write(const std::string& line);  // writes line + '\n' atomically

private:
    std::ofstream   file_;
    pthread_mutex_t mutex_;

    Logger(const Logger&);
    Logger& operator=(const Logger&);
};

#endif /* LOGGER_H */
