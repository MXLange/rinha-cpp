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

void paymentWorker(Memory &memory, Fetch &fetch)
{
    while (true)
    {
        Payment p;
        bool hasPayment = memory.getNextUnprocessed(std::ref(p));

        if (!hasPayment)
        {
            // Nenhum pagamento pendente, espera um pouco
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
            continue;
        }

        std::string errorOut;

        bool sentOk = fetch.sendPayment(std::ref(p), errorOut);
        if (sentOk)
        {
            memory.markAsProcessed(std::ref(p));
        }
        else
        {
            memory.addPayment(std::ref(p));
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

    Memory memory(instanceUrl);
    PostHandler postHandler(std::ref(memory));
    GetHandler getHandler(std::ref(memory));
    HealthHandler healthHandler;
    Fetch fetch(processorDefault, processorFallback);

    std::thread worker(paymentWorker, std::ref(memory), std::ref(fetch));

    server.addHandler("/payments", postHandler);
    server.addHandler("/payments-summary", getHandler);
    server.addHandler("/health", healthHandler);

    std::cout << "Servidor ouvindo em http://localhost:8080\n";

    worker.join();
    return 0;
}
