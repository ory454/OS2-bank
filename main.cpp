#include "Bank.h"
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <vector>

/*
 * Usage: ./bank <ATM input file 1> <ATM input file 2> ...
 * ATM i reads file i (ATM ids start at 1).
 */
int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Bank error: illegal arguments" << std::endl;
        return 1;
    }
    for (int i = 1; i < argc; ++i) {
        std::ifstream f(argv[i]);
        if (!f.is_open()) {
            std::cerr << "Bank error: illegal arguments" << std::endl;
            return 1;
        }
    }

    Bank bank("log.txt");

    std::vector<ATM*> atms;
    for (int i = 1; i < argc; ++i) {
        atms.push_back(new ATM(i, argv[i], bank));
    }

    // TODO: bank.startBankThread()

    // TODO: start all ATM threads (atms[i]->start())

    // TODO: join all ATM threads (atms[i]->join())

    // TODO: bank.stopBankThread()

    for (size_t i = 0; i < atms.size(); ++i) {
        delete atms[i];
    }
    return 0;
}
