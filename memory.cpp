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

    out = std::move(payments_.front());
    payments_.pop_front();
    out.processed = false; // Garantir que o pagamento não está marcado como processado

    return true;
}

void Memory::markAsProcessed(Payment &p)
{
    std::lock_guard<std::mutex> lock(executedPaymentsMutex_);
    p.processed = true; // Marcar como processado
    executedPayments_.push_back(std::move(p));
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

template <typename T>
T safeGet(const json &j, const std::string &key, T fallback = T{})
{
    return (j.contains(key) && !j[key].is_null()) ? j[key].get<T>() : fallback;
}

PaymentSummary Memory::getPaymentSummary(const std::string &internal, const std::string &from, const std::string &to)
{
    PaymentSummary summary;

    bool hasInternal = !internal.empty();
    bool hasFrom = !from.empty();
    bool hasTo = !to.empty();

    std::chrono::system_clock::time_point fromTime;
    std::chrono::system_clock::time_point toTime;

    if (hasFrom)
        fromTime = parse(from);
    if (hasTo)
        toTime = parse(to);

    {
        std::lock_guard<std::mutex> lock(executedPaymentsMutex_);
        for (const auto &payment : executedPayments_)
        {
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
    }

    if (!hasInternal)
    {
        CURL *curl;
        CURLcode res;
        std::string readBuffer;

        std::string url = instanceUrl_ + "/payments-summary?internal=true";
        if (hasFrom)
            url += "&from=" + from;
        if (hasTo)
            url += "&to=" + to;

        curl = curl_easy_init();
        if (curl)
        {
            curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCallback);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &readBuffer);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT, 2L);

            res = curl_easy_perform(curl);

            long httpCode = 0;
            char *contentType = nullptr;

            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);
            curl_easy_getinfo(curl, CURLINFO_CONTENT_TYPE, &contentType);

            if (res == CURLE_OK &&
                httpCode >= 200 && httpCode < 300 &&
                contentType != nullptr &&
                std::string(contentType).find("application/json") != std::string::npos)
            {
                try
                {
                    auto j = nlohmann::json::parse(readBuffer);

                    if (j.contains("default") && j["default"].is_object())
                    {
                        if (j["default"].contains("totalRequests"))
                            summary.defaultSummary.totalRequests += j["default"]["totalRequests"].get<int>();
                        if (j["default"].contains("totalAmount"))
                            summary.defaultSummary.totalAmount += j["default"]["totalAmount"].get<double>();
                    }

                    if (j.contains("fallback") && j["fallback"].is_object())
                    {
                        if (j["fallback"].contains("totalRequests"))
                            summary.fallbackSummary.totalRequests += j["fallback"]["totalRequests"].get<int>();
                        if (j["fallback"].contains("totalAmount"))
                            summary.fallbackSummary.totalAmount += j["fallback"]["totalAmount"].get<double>();
                    }
                }
                catch (const std::exception &e)
                {
                    std::cerr << "Erro ao processar resposta JSON: " << e.what() << std::endl;
                    std::cerr << "Conteúdo recebido (readBuffer): [" << readBuffer << "]\n";
                }
            }
            else
            {
                std::cerr << "[WARN] Resposta inválida da instância remota:\n"
                          << "  URL: " << url << "\n"
                          << "  Status HTTP: " << httpCode << "\n"
                          << "  Content-Type: " << (contentType ? contentType : "NULL") << "\n"
                          << "  Conteúdo bruto: [" << readBuffer << "]\n";
            }

            curl_easy_cleanup(curl);
        }
    }

    return summary;
}
