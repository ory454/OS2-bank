#include "Account.h"

Account::Account(int id, const std::string& password, int balance)
    : id_(id), password_(password), balance_(balance) {}
