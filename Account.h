#ifndef ACCOUNT_H
#define ACCOUNT_H

/*
 * Account.h - a single bank account: id, password, current balance.
 */

#include <string>
#include "RWLock.h"

class Account {
public:
    Account(int id, const std::string& password, int balance);

    int  getId() const { return id_; }
    const std::string& getPassword() const { return password_; }
    bool checkPassword(const std::string& password) const { return password_ == password; }
    int  getBalance() const { return balance_; }
    void setBalance(int balance) { balance_ = balance; }
    

    RWLock& lock() { return lock_; }  // caller must hold it around get/set

private:
    const int         id_;
    const std::string password_;  // string keeps leading zeros ("0234")
    int               balance_;
    RWLock            lock_;
};

#endif /* ACCOUNT_H */
