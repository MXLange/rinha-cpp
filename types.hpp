#ifndef TYPES_HPP
#define TYPES_HPP

#include <string>
#include <chrono>

struct Payment
{
    std::string correlationId;
    double amount;
    std::chrono::system_clock::time_point timestamp;
    bool isDefault = true;
    std::string errorMessage;
    int attempts = 0;
    bool processed = false;
};

struct Summary
{
    int totalRequests = 0;
    double totalAmount = 0.0;
};

struct PaymentSummary
{
    Summary defaultSummary;
    Summary fallbackSummary;
};

#endif // TYPES_HPP
