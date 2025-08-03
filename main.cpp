#include "civetweb/include/civetweb.h"
#include "civetweb/include/CivetServer.h"
#include "types.hpp"
#include "handler.hpp"
#include "memory.hpp"

#include <cstdlib>
#include <iostream>
#include <list>
#include <mutex>
#include <thread>

#include <thread>
#include <chrono>
#include <iostream>
#include "memory.hpp"
#include "fetch.hpp" // sua classe Fetch com send()

void paymentWorker(Memory &memory, Fetch &fetch, std::mutex &mutex)
{
    while (true)
    {
        Payment p;
        bool hasPayment = false;

        {
            std::lock_guard<std::mutex> lock(mutex);
            hasPayment = memory.getNextUnprocessed(p);
        }

        if (!hasPayment)
        {
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        std::string errorOut;
        bool sentOk = fetch.sendPayment(p, errorOut);

        {
            std::lock_guard<std::mutex> lock(mutex);
            if (sentOk)
            {
                memory.markAsProcessed(p);
            }
            else
            {
                memory.addPayment(p);
            }
        }
    }
}

int main()
{

    const char *apiInstances = std::getenv("API_INSTANCES");
    const char *processorDefault = std::getenv("BASE_URL_DEFAULT");
    const char *processorFallback = std::getenv("BASE_URL_FALLBACK");
    if (apiInstances == nullptr || processorDefault == nullptr || processorFallback == nullptr)
    {
        std::cout << "API_INSTANCES, BASE_URL_DEFAULT e BASE_URL_FALLBACK devem ser definidos como variáveis de ambiente." << std::endl;
        return 1;
    }
    else
    {
        std::cout << "Variáveis de ambiente definidas corretamente." << std::endl;
        std::cout << "API_INSTANCES: " << apiInstances << std::endl;
        std::cout << "BASE_URL_DEFAULT: " << processorDefault << std::endl;
        std::cout << "BASE_URL_FALLBACK: " << processorFallback << std::endl;
    }

    const char *options[] = {
        "listening_ports", "8080",
        "num_threads", "4",
        "request_timeout_ms", "5000",
        "keep_alive_timeout_ms", "30000",
        "max_request_size", "1048576",
        nullptr};

    CivetServer server(options);

    std::string instanceUrl = std::string(apiInstances);

    std::mutex mutex = std::mutex();

    Memory memory(instanceUrl);
    PostHandler postHandler(std::ref(memory));
    GetHandler getHandler(std::ref(memory), std::ref(mutex));
    HealthHandler healthHandler;
    Fetch fetch(processorDefault, processorFallback);

    std::thread worker(paymentWorker, std::ref(memory), std::ref(fetch), std::ref(mutex));

    server.addHandler("/payments", postHandler);
    server.addHandler("/payments-summary", getHandler);
    server.addHandler("/health", healthHandler);

    std::cout << "Servidor ouvindo em http://localhost:8080\n";

    worker.join();
    return 0;
}
