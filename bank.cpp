#include "Bank.h"
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>

/* ================= Log message helpers ================= */

namespace {

// HW.pdf shows "–" (en dash) in every message; it is probably a Word
// auto-format of " - ". Change here in one place if the checker expects "–".
const char* const DASH = "-";

std::string errPrefix(int atmId) {
    std::ostringstream os;
    os << "Error " << atmId << ": Your transaction failed " << DASH << " ";
    return os.str();
}

std::string notExistMsg(int atmId, int acc) {
    std::ostringstream os;
    os << errPrefix(atmId) << "account id " << acc << " does not exist";
    return os.str();
}

std::string wrongPasswordMsg(int atmId, int acc) {
    std::ostringstream os;
    os << errPrefix(atmId) << "password for account id " << acc << " is incorrect";
    return os.str();
}

}  // namespace

/* ================= Bank ================= */

Bank::Bank(const std::string& logPath)
    : bankBalance_(0), log_(logPath), bankThread_(), done_(false) {
    // עבור גביית עמלה והצגת מצב הבנק אנחנו יוצרים תנאי ומנעול 
    //מממשים יצרן צרכן כאשר הבנק הוא צרכן והכספומטים הם היצרנים 
    //הם יוצרים בקשות
    pthread_cond_init(&request_are_pending,NULL);
    pthread_mutex_init(&q_lock,NULL);
}

Bank::~Bank() {
    for (std::map<int, Account*>::iterator it = accounts_.begin();
         it != accounts_.end(); ++it) {
        delete it->second;
    }
    accounts_.clear();
    // TODO: destroy request mutex/cond
}

bool Bank::account_exists(int acc) {
    // TODO (sync): caller must hold accountsLock_ (read)
    return accounts_.find(acc) != accounts_.end();
}

bool Bank::openAccount(int atmId, int acc, const std::string& password, int initial) {  // 1 O
    accountsLock_.writeLock();
    if (account_exists(acc)) {
        std::ostringstream os;
        os << errPrefix(atmId) << "account with the same id exists";
        log_.write(os.str());
        accountsLock_.writeUnlock();
        return false;
    }
    accounts_[acc] = new Account(acc, password, initial);

    std::ostringstream os;
    os << atmId << ": New account id is " << acc << " with password " << password
       << " and initial balance " << initial << " ILS";
    log_.write(os.str());
    accountsLock_.writeUnlock();
    return true;
}

bool Bank::closeAccount(int atmId, int acc, const std::string& password) {  // 2 Q
    accountsLock_.writeLock();
    if (!account_exists(acc)) {
        log_.write(notExistMsg(atmId, acc));
        accountsLock_.writeUnlock();
        return false;
    }
    Account* a = accounts_[acc];  // exists -> [] does not create
    // TODO (sync): a->lock().writeLock() - wait for ops already on this account
    if (!a->checkPassword(password)) {
        log_.write(wrongPasswordMsg(atmId, acc));
        accountsLock_.writeUnlock();
        return false;
    }
    int bal = a->getBalance();
    if (bal != 0) {
        std::ostringstream os;
        os << errPrefix(atmId) << "Account " << acc << " balance is " << bal
           << " ILS, must be empty to close.";
        log_.write(os.str());
        accountsLock_.writeUnlock();
        return false;
    }
    std::ostringstream os;
    os << atmId << ": Account " << acc << " is now closed. Balance was " << bal << " ILS";
    log_.write(os.str());
    accounts_.erase(acc);
    delete a;
    accountsLock_.writeUnlock();
    return true;
}

bool Bank::deposit(int atmId, int acc, const std::string& password, int amount) {  // 3 D
    accountsLock_.readLock();
    if (!account_exists(acc)) {
        log_.write(notExistMsg(atmId, acc));
        accountsLock_.readUnlock();
        return false;
    }
    Account* a = accounts_[acc];  // exists -> [] does not create
    a->lock().writeLock();
    if (!a->checkPassword(password)) {
        log_.write(wrongPasswordMsg(atmId, acc));
        a->lock().writeUnlock();
        accountsLock_.readUnlock();
        return false;
    }
    a->setBalance(a->getBalance() + amount);
    //אם היינו משחררים פה את המנעול פעולה אחרת על החשבון היית העלולה לדווח ב"לוג" כאילו היא קרתה לפני(בעייה!)
    std::ostringstream os;
    os << atmId << ": Account " << acc << " new balance is " << a->getBalance()
       << " ILS after " << amount << " was deposited";
    log_.write(os.str());
    //נשחרר פה את המנעולים, תמיד אנחנו מחזיקים במנעול קורא על המבנה נתונים אז נשחרר אותו ואז את מנעול החשבון 
    //משחררים בסדר הופכי מהנעילה
    a->lock().writeUnlock();
    accountsLock_.readUnlock();
    
    return true;
}

bool Bank::withdraw(int atmId, int acc, const std::string& password, int amount) {  // 4 W
    accountsLock_.readLock();//תמיד אנחנו מבקשים את מנעול הקריאה על מבנה הנתונים CLAUDE תעתיק את זה לכל מקום שיש בו את השורה הזאת בהקשר הזה
    if (!account_exists(acc)) {
        log_.write(notExistMsg(atmId, acc));
        accountsLock_.readUnlock();
        return false;
    }
    Account* a = accounts_[acc];  // exists -> [] does not create
    a->lock().writeLock();
    if (!a->checkPassword(password)) {
        log_.write(wrongPasswordMsg(atmId, acc));
        a->lock().writeUnlock();
        accountsLock_.readUnlock();
        return false;
    }
    if (a->getBalance() < amount) {
        std::ostringstream os;
        os << errPrefix(atmId) << "account id " << acc << " balance is "
           << a->getBalance() << " ILS and is lower than " << amount;
        log_.write(os.str());
        a->lock().writeUnlock();
         accountsLock_.readUnlock();
        return false;
    }
    a->setBalance(a->getBalance() - amount);
    //לא נשחרר את המנעול כדי שלא ידפיסו לפנינו!
    std::ostringstream os;
    os << atmId << ": Account " << acc << " new balance is " << a->getBalance()
       << " ILS after " << amount << " was withdrawn";
    log_.write(os.str());
    a->lock().writeUnlock();
     accountsLock_.readUnlock();
    return true;
}

bool Bank::balance(int atmId, int acc, const std::string& password) {  // 5 B
    accountsLock_.readLock();
    if (!account_exists(acc)) {
        log_.write(notExistMsg(atmId, acc));
        accountsLock_.readUnlock();
        return false;
    }
    Account* a = accounts_[acc];  // exists -> [] does not create
    a->lock().readLock();
    if (!a->checkPassword(password)) {
        log_.write(wrongPasswordMsg(atmId, acc));
        a->lock().readUnlock();
        accountsLock_.readUnlock();
        return false;
    }
    std::ostringstream os;
    os << atmId << ": Account " << acc << " balance is " << a->getBalance() << " ILS";
    log_.write(os.str());
    a->lock().readUnlock();
    accountsLock_.readUnlock();
    return true;
}

bool Bank::transfer(int atmId, int src, const std::string& password,
                    int dst, int amount) {  // 6 T
    accountsLock_.readLock();//בנוהל
    // checking if source exists -> target exists -> password -> balance
    if (!account_exists(src)) {
        log_.write(notExistMsg(atmId, src));
        accountsLock_.readUnlock();
        return false;
    }
    if (!account_exists(dst)) {
        log_.write(notExistMsg(atmId, dst));
        accountsLock_.readUnlock();
        return false;
    }
    Account* s = accounts_[src];
    Account* d = accounts_[dst];
    // נועלים שני מנעולים בסדר מספר זיוהי עולה כדי להמנע מדדלוק
    if(s->getId()<d->getId()){
        d->lock().writeLock();
        s->lock().writeLock();
    }
    else{
        s->lock().writeLock();
        d->lock().writeLock();
    }

    if (!s->checkPassword(password)) {
        log_.write(wrongPasswordMsg(atmId, src));
        
        //=====================
        if(s->getId()<d->getId()){//משחררים את האחד עם המספר הכי נמוך קודם הפוך מהנעילה
        s->lock().writeUnlock();
        d->lock().writeUnlock();
        
    }
    else{
        d->lock().writeUnlock();
        s->lock().writeUnlock();
    }
        //=====================
        accountsLock_.readUnlock();
        return false;
    }
    if (s->getBalance() < amount) {
        std::ostringstream os;
        os << errPrefix(atmId) << "balance of account id " << src
           << " is lower than " << amount;
        log_.write(os.str());
         //=====================
        if(s->getId()<d->getId()){//משחררים את האחד עם המספר הכי נמוך קודם הפוך מהנעילה
        s->lock().writeUnlock();
        d->lock().writeUnlock();
        
    }
    else{
        d->lock().writeUnlock();
        s->lock().writeUnlock();
    }
        //=====================
        accountsLock_.readUnlock();

        return false;
    }
    s->setBalance(s->getBalance() - amount);
    d->setBalance(d->getBalance() + amount);

    std::ostringstream os;
    os << atmId << ": Transfer " << amount << " from account " << src
       << " to account " << dst << " new account balance is " << s->getBalance()
       << " ILS new target account balance is " << d->getBalance() << " ILS";
    log_.write(os.str());
    
    if(s->getId()<d->getId()){//משחררים את האחד עם המספר הכי נמוך קודם הפוך מהנעילה
        s->lock().writeUnlock();
        d->lock().writeUnlock();
        
    }
    else{
        d->lock().writeUnlock();
        s->lock().writeUnlock();
    }
    accountsLock_.readUnlock();
    return true;
}

void Bank::requestCommission(int atmId, int percentage) {  // 7 C (ATM side)
    (void)atmId; (void)percentage;
    Request * new_request;
    new_request->atm_id=atmId;
    new_request->type='c';
    new_request->done=false;
    new_request->precentage=percentage;
    pthread_mutex_lock(&q_lock);
    requests.push(new_request);
    /*להלן קטע קוד בעייתי, משתי סיבות עיקירות, אחד הוא משתמש בהמתנה פעילה
    שנית אנחנו קוראים את דלג ה"עסוק" כאשר זה משאב משותף שחוט הבנק כותב אליו 
    ואילו הפונקצייה הנוכחית תרוץ בחוט הכספומט לכן קריאה של הדגל צריכה א */
    // pthread_cond_signal(&request_are_pending);
    // pthread_mutex_unlock(&q_lock);
    // while(!new_request->done);//הכספומט 
    //להמשיך מפה!!!!!!
    // TODO: enqueue request, signal bank thread, wait until it is done
}

void Bank::requestStatus(int atmId) {  // 8 P (ATM side)
    (void)atmId;
    // TODO: enqueue request, signal bank thread, wait until it is done
}

bool Bank::startBankThread() {
    // TODO: pthread_create(&bankThread_, NULL, bankThreadEntry, this)
    return false;
}

void Bank::stopBankThread() {
    // TODO: set done_ (under lock), wake bank thread, pthread_join
}

void* Bank::bankThreadEntry(void* self) {
    static_cast<Bank*>(self)->bankThreadLoop();
    return NULL;
}

void Bank::bankThreadLoop() {
    // TODO: wait for requests; for each one call takeCommission / printStatus,
    //       then wake the ATM that sent it. Exit when done_ and queue empty.
}

void Bank::takeCommission(int atmId, int percentage) {  // 7 (bank thread)
    // TODO (sync): accountsLock_.readLock(); then for each account (ascending id)
    //              a->lock().writeLock() ... writeUnlock()
    for (std::map<int, Account*>::iterator it = accounts_.begin();
         it != accounts_.end(); ++it) {
        Account* a = it->second;
        int bal = a->getBalance();
        int fee = static_cast<int>(std::floor(bal * percentage / 100.0 + 0.5));  // nearest int
        a->setBalance(bal - fee);
        bankBalance_ += fee;

        std::ostringstream os;
        os << atmId << ": Commission charged " << DASH << " Account " << a->getId()
           << ": " << fee << " ILS charged (" << percentage << "%), new balance is "
           << a->getBalance() << " ILS";
        log_.write(os.str());
    }
    // TODO (sync): accountsLock_.readUnlock()
}

void Bank::printStatus(int atmId) {  // 8 (bank thread)
    // TODO (sync): accountsLock_.readLock(); readLock ALL accounts (ascending id)
    //              before printing, release all only after screen + log are done
    std::ostringstream screen;
    screen << "\033[2J" << "\033[1;1H" << "Current Bank Status" << std::endl;
    for (std::map<int, Account*>::iterator it = accounts_.begin();
         it != accounts_.end(); ++it) {
        Account* a = it->second;
        screen << "Account " << a->getId() << ": Balance - " << a->getBalance()
               << " ILS, Account Password - " << a->getPassword() << std::endl;
    }
    std::cout << screen.str() << std::flush;

    if (accounts_.empty()) {
        log_.write("Current Bank Status");
    }
    for (std::map<int, Account*>::iterator it = accounts_.begin();
         it != accounts_.end(); ++it) {
        Account* a = it->second;
        std::ostringstream os;
        os << atmId << ": Status snapshot " << DASH << " Account " << a->getId()
           << ": Balance - " << a->getBalance() << " ILS";
        log_.write(os.str());
    }
    // TODO (sync): readUnlock all accounts; accountsLock_.readUnlock()
}

/* ================= ATM ================= */

ATM::ATM(int id, const std::string& inputFile, Bank& bank)
    : id_(id), inputFile_(inputFile), bank_(bank), thread_() {}

bool ATM::start() {
    // TODO: pthread_create(&thread_, NULL, threadEntry, this)
    return false;
}

void ATM::join() {
    // TODO: pthread_join(thread_, NULL)
}

void* ATM::threadEntry(void* self) {
    static_cast<ATM*>(self)->run();
    return NULL;
}

void ATM::run() {
    std::ifstream in(inputFile_.c_str());
    if (!in.is_open()) {  // main already checks this; kept as a safety net
        std::cerr << "Bank error: illegal arguments" << std::endl;
        exit(1);
    }

    std::string line;
    while (std::getline(in, line)) {
        std::istringstream iss(line);
        char cmd;
        if (!(iss >> cmd)) {
            continue;  // empty line
        }

        int acc = 0, dst = 0, amount = 0;
        std::string pass;

        switch (cmd) {
        case 'O':  // O <account> <password> <initial amount>
            iss >> acc >> pass >> amount;
            bank_.openAccount(id_, acc, pass, amount);
            break;
        case 'Q':  // Q <account> <password>
            iss >> acc >> pass;
            bank_.closeAccount(id_, acc, pass);
            break;
        case 'D':  // D <account> <password> <amount>
            iss >> acc >> pass >> amount;
            bank_.deposit(id_, acc, pass, amount);
            break;
        case 'W':  // W <account> <password> <amount>
            iss >> acc >> pass >> amount;
            bank_.withdraw(id_, acc, pass, amount);
            break;
        case 'B':  // B <account> <password>
            iss >> acc >> pass;
            bank_.balance(id_, acc, pass);
            break;
        case 'T':  // T <source account> <password> <target account> <amount>
            iss >> acc >> pass >> dst >> amount;
            bank_.transfer(id_, acc, pass, dst, amount);
            break;
        case 'C':  // C <percentage>
            iss >> amount;
            bank_.requestCommission(id_, amount);
            break;
        case 'P':  // P
            bank_.requestStatus(id_);
            break;
        default:   // input is guaranteed valid
            break;
        }
        // TODO: sleep between commands if required
    }
}
