#ifndef MEMORY_HPP
#define MEMORY_HPP

#include "types.hpp"
#include <list>
#include <mutex>
#include <chrono>
#include <string>
#include <sstream>
#include <iomanip>
#include <ctime>

class Memory
{
public:
    explicit Memory(const std::string &instanceUrl);
    void addPayment(Payment &p);
    bool getNextUnprocessed(Payment &out);
    void markAsProcessed(Payment &p);
    PaymentSummary getPaymentSummary(const std::string &internal, const std::string &from, const std::string &to);

    size_t pendingCount();
    size_t processedCount();

private:
    std::list<Payment> payments_;
    std::mutex paymentsMutex_;

    std::list<Payment> executedPayments_;
    std::mutex executedPaymentsMutex_;

    std::string instanceUrl_;
};

#endif // MEMORY_HPP
