#include "types.hpp"
#include "memory.hpp"
#include <iostream>
#include <list>
#include <mutex>
#include <chrono>
#include <string>
#include <sstream>
#include <ctime>
#include </usr/include/x86_64-linux-gnu/curl/curl.h>

#include "json/include/nlohmann/json.hpp"

using json = nlohmann::json;

std::chrono::system_clock::time_point parse(const std::string &timeStr)
{
    std::istringstream ss(timeStr);
    std::tm tm = {};
    char dot = 0;
    int millis = 0;

    // Parse: YYYY-MM-DDTHH:MM:SS
    ss >> std::get_time(&tm, "%Y-%m-%dT%H:%M:%S");

    if (ss.fail())
    {
        throw std::runtime_error("Invalid time format");
    }

    // Se tiver milissegundos, ler
    if (ss.peek() == '.')
    {
        ss >> dot >> millis;
    }

    // Ignorar 'Z'
    if (ss.peek() == 'Z')
    {
        ss.ignore();
    }

    time_t tt = timegm(&tm); // Linux/macOS

    if (tt == -1)
    {
        throw std::runtime_error("Invalid time conversion");
    }

    auto tp = std::chrono::system_clock::from_time_t(tt);
    tp += std::chrono::milliseconds(millis);
    return tp;
}

static size_t WriteCallback(void *contents, size_t size, size_t nmemb, std::string *output)
{
    size_t totalSize = size * nmemb;
    output->append((char *)contents, totalSize);
    return totalSize;
}

Memory::Memory(const std::string &instanceUrl) : instanceUrl_(instanceUrl) {}

void Memory::addPayment(Payment &p)
{
    std::lock_guard<std::mutex> lock(paymentsMutex_);
    payments_.push_back(std::move(p));
}

bool Memory::getNextUnprocessed(Payment &out)
{
    std::lock_guard<std::mutex> lock(paymentsMutex_);
    if (payments_.empty())
        return false;

    for (auto it = payments_.begin(); it != payments_.end(); ++it)
    {
        if (!it->processed)
        {
            out = *it;
            return true;
        }
    }
    return false;
}

void Memory::markAsProcessed(Payment &p)
{
    std::lock_guard<std::mutex> lock(paymentsMutex_);
    p.processed = true;
}

// size_t Memory::pendingCount()
// {
//     std::lock_guard<std::mutex> lock(paymentsMutex_);
//     return payments_.size();
// }

// size_t Memory::processedCount()
// {
//     std::lock_guard<std::mutex> lock(processedMutex_);
//     return processed_.size();
// }

PaymentSummary Memory::getPaymentSummary(const std::string &internal, const std::string &from, const std::string &to)
{
    PaymentSummary summary;
    std::lock_guard<std::mutex> lock(paymentsMutex_);

    bool hasInternal = !internal.empty();
    bool hasFrom = !from.empty();
    bool hasTo = !to.empty();

    std::chrono::system_clock::time_point fromTime;
    std::chrono::system_clock::time_point toTime;

    if (hasFrom)
    {
        fromTime = parse(from);
    }

    if (hasTo)
    {
        toTime = parse(to);
    }

    for (const auto &payment : payments_)
    {
        if (!payment.processed)
            continue;
        if (hasFrom && payment.timestamp < fromTime)
            continue;
        if (hasTo && payment.timestamp > toTime)
            continue;

        if (payment.isDefault)
        {

            summary.defaultSummary.totalRequests++;
            summary.defaultSummary.totalAmount += payment.amount;
        }
        else
        {
            summary.fallbackSummary.totalRequests++;
            summary.fallbackSummary.totalAmount += payment.amount;
        }
    }

    if (hasInternal)
    {
        CURL *curl;
        CURLcode res;
        std::string readBuffer;

        std::string url = instanceUrl_ + "/payments-summary";

        if (hasFrom)
        {
            url += "?from=" + from;
        }
        if (hasTo)
        {
            url += (hasFrom ? "&" : "?") + std::string("to=") + to;
        }

        curl = curl_easy_init();
        if (curl)
        {
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 2L); // opcional, timeout de 2s

            res = curl_easy_perform(curl);
            if (res == CURLE_OK)
            {
                try
                {
                    auto json = nlohmann::json::parse(readBuffer);
                    summary.defaultSummary.totalRequests += json["default.totalRequests"].get<int>();
                    summary.defaultSummary.totalAmount += json["default.totalAmount"].get<double>();
                    summary.fallbackSummary.totalRequests += json["fallback.totalRequests"].get<int>();
                    summary.fallbackSummary.totalAmount += json["fallback.totalAmount"].get<double>();
                }
                catch (const std::exception &e)
                {
                    std::cerr << "Erro ao processar resposta JSON: " << e.what() << std::endl;
                }
            }
            curl_easy_cleanup(curl);
        }
    }

    return summary;
}
