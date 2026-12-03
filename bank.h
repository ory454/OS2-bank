#ifndef BANK_H
#define BANK_H

/*
 * Bank.h - the bank (all accounts) and the ATMs that operate on it.
 *
 * Commands 1-6 (O, Q, D, W, B, T) run in the ATM's own thread.
 * Commands 7-8 (C, P) are sent by an ATM to the bank's dedicated thread,
 * which executes them; the ATM waits until it finished (synchronous).
 * Every request is handled separately - requests must not be coalesced.
 */

#include <pthread.h>
#include <map>
#include <queue>
#include <string>
#include "Account.h"
#include "Logger.h"
#include "RWLock.h"

/* ---------- Bank ---------- */
struct Request{
    char type;// C/P
    int atm_id;
    int precentage;
    bool done;// a signal for the individual atm for them to know that bank finashed the request
};
class Bank {
public:
    explicit Bank(const std::string& logPath);
    ~Bank();

    /* ATM commands, executed in the ATM thread.
       Return true on success; each one writes its own log line. */
    bool openAccount (int atmId, int acc, const std::string& password, int initial);  // 1 O
    bool closeAccount(int atmId, int acc, const std::string& password);               // 2 Q
    bool deposit     (int atmId, int acc, const std::string& password, int amount);   // 3 D
    bool withdraw    (int atmId, int acc, const std::string& password, int amount);   // 4 W
    bool balance     (int atmId, int acc, const std::string& password);               // 5 B
    bool transfer    (int atmId, int src, const std::string& password,
                      int dst, int amount);                                            // 6 T

    /* ATM side of commands 7-8: hand the request to the bank thread
       and block until it was executed. */
    void requestCommission(int atmId, int percentage);  // 7 C
    void requestStatus(int atmId);                      // 8 P

    /* Bank thread */
    bool startBankThread();  // pthread_create(bankThreadEntry)
    void stopBankThread();   // tell it to finish + pthread_join
    bool account_exists(int acc);
private:
    static void* bankThreadEntry(void* self);
    void bankThreadLoop();                          // waits for C/P requests
    void takeCommission(int atmId, int percentage); // 7: runs in bank thread
    void printStatus(int atmId);                    // 8: runs in bank thread

    std::map<int, Account*> accounts_;  // sorted by id -> fixed lock order, sorted print
    RWLock    accountsLock_;            // protects the map itself
    int       bankBalance_;             // money collected from commissions
    Logger    log_;
    pthread_t bankThread_;
    bool      done_;
    
    //מנגנון צצרכן יצרן עבור צריכת בקשות 
    pthread_cond_t request_are_pending;//האם יש בקשה מסוג C/P
    pthread_mutex_t q_lock;//גם חלק ממנגנון הצכרן
    std::queue <Request*> requests;
    Bank(const Bank&);
    Bank& operator=(const Bank&);
};

/* ---------- ATM ---------- */
class ATM {
public:
    ATM(int id, const std::string& inputFile, Bank& bank);

    bool start();  // pthread_create(threadEntry)
    void join();   // pthread_join
    
private:
    static void* threadEntry(void* self);  // pthread needs a static function
    void run();                            // read file, call Bank per command

    int         id_;
    std::string inputFile_;
    Bank&       bank_;
    pthread_t   thread_;
};



#endif /* BANK_H */
