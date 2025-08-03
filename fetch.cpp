#include "fetch.hpp"
#include </usr/include/x86_64-linux-gnu/curl/curl.h>
#include <nlohmann/json.hpp>
#include <sstream>
#include "json/include/nlohmann/json.hpp"

using json = nlohmann::json;

std::string to_iso8601(const std::chrono::system_clock::time_point &tp)
{
    using namespace std::chrono;

    std::time_t t = system_clock::to_time_t(tp);
    auto ms = duration_cast<milliseconds>(tp.time_since_epoch()) % 1000;

    std::tm tm = *std::gmtime(&t);

    std::ostringstream oss;
    oss << std::put_time(&tm, "%Y-%m-%dT%H:%M:%S");
    oss << '.' << std::setfill('0') << std::setw(3) << ms.count() << "Z";
    return oss.str();
}

Fetch::Fetch(const std::string &baseDefault, const std::string &baseFallback)
    : principal(baseDefault), fallback(baseFallback) {}

bool Fetch::sendPayment(Payment &payment, std::string &errorOut)
{
    payment.attempts++;

    if (!send(principal, payment, errorOut))
    {
        if (payment.attempts > 2)
        {
            bool success = send(fallback, payment, errorOut);
            if (success)
            {
                payment.isDefault = false;
            }
            return success;
        }
        return false;
    }

    return true;
}

bool Fetch::send(const std::string &urlBase, Payment &payment, std::string &errorOut)
{
    if (urlBase.empty())
    {
        errorOut = "URL is empty";
        return false;
    }

    CURL *curl = curl_easy_init();
    if (!curl)
    {
        errorOut = "Failed to initialize curl";
        return false;
    }

    payment.timestamp = std::chrono::system_clock::now();

    std::string timeStamp = to_iso8601(payment.timestamp);

    std::string url = urlBase + "/payments";
    std::string jsonStr = json({{"correlationId", payment.correlationId},
                                {"amount", payment.amount},
                                {"requestedAt", timeStamp}})
                              .dump();
    struct curl_slist *headers = nullptr;
    headers = curl_slist_append(headers, "Content-Type: application/json");

    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, jsonStr.c_str());
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 10L);

    CURLcode res = curl_easy_perform(curl);
    long httpCode = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &httpCode);

    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);

    if (res != CURLE_OK)
    {
        errorOut = "curl error: " + std::string(curl_easy_strerror(res));
        return false;
    }

    if (httpCode == 422)
    {
        return true;
    }

    if (httpCode < 200 || httpCode >= 300)
    {
        return false;
    }

    return true;
}
