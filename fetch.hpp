#ifndef FETCH_HPP
#define FETCH_HPP

#include <string>
#include <memory>
#include "types.hpp"

class Fetch
{
public:
    Fetch(const std::string &baseDefault, const std::string &baseFallback);
    bool sendPayment(Payment &payment, std::string &errorOut);

private:
    bool send(const std::string &url, Payment &payment, std::string &errorOut);

    std::string principal;
    std::string fallback;
};

#endif
