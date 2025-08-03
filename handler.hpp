#ifndef HANDLER_HPP
#define HANDLER_HPP

#include "civetweb/include/civetweb.h"
#include "civetweb/include/CivetServer.h"
#include "memory.hpp" // Inclua sua classe Memory
#include "json/include/nlohmann/json.hpp"

class PostHandler : public CivetHandler
{
public:
    explicit PostHandler(Memory &memory);
    bool handlePost(CivetServer *server, struct mg_connection *conn) override;

private:
    Memory &memory_;
};

class GetHandler : public CivetHandler
{
public:
    explicit GetHandler(Memory &memory, std::mutex &mutex);
    bool handleGet(CivetServer *server, struct mg_connection *conn) override;

private:
    Memory &memory_;
    std::mutex &mutex_;
};

class HealthHandler : public CivetHandler
{
public:
    bool handleGet(CivetServer *server, struct mg_connection *conn) override;
};

#endif // HANDLER_HPP
