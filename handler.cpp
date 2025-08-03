#include "handler.hpp"
#include "json/include/nlohmann/json.hpp"

using json = nlohmann::json;

PostHandler::PostHandler(Memory &memory) : memory_(memory) {}

bool PostHandler::handlePost(CivetServer *, struct mg_connection *conn)
{
    char buffer[1024];
    int bytes_read = mg_read(conn, buffer, sizeof(buffer));
    std::string body(buffer, bytes_read);

    auto j = json::parse(body);
    Payment p;
    p.correlationId = j["correlationId"];
    p.amount = j["amount"];
    p.timestamp = std::chrono::system_clock::now();

    memory_.addPayment(p); // supondo que você tenha esse método
    mg_printf(conn,
              "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n"
              "{\"status\":\"received\"}");

    return true;
}

double round2(double value)
{
    return std::round(value * 100.0) / 100.0;
}

GetHandler::GetHandler(Memory &memory, std::mutex &mutex) : memory_(memory), mutex_(mutex) {}

bool GetHandler::handleGet(CivetServer *, struct mg_connection *conn)
{
    std::string internal, from, to;

    // Extrai query params
    const struct mg_request_info *req = mg_get_request_info(conn);
    std::string query = req->query_string ? req->query_string : "";

    if (!query.empty())
    {
        char internalBuf[64]{}, fromBuf[64]{}, toBuf[64]{};
        const char *data = query.c_str();
        std::size_t len = query.length();

        mg_get_var(data, len, "internal", internalBuf, sizeof(internalBuf));
        mg_get_var(data, len, "from", fromBuf, sizeof(fromBuf));
        mg_get_var(data, len, "to", toBuf, sizeof(toBuf));
        internal = internalBuf;
        from = fromBuf;
        to = toBuf;
    }

    std::lock_guard<std::mutex> lock(mutex_);

    PaymentSummary summary;

    summary = memory_.getPaymentSummary(internal, from, to);

    // Monta JSON e responde fora do lock
    json j = {
        {"default", {{"totalRequests", summary.defaultSummary.totalRequests}, {"totalAmount", round2(summary.defaultSummary.totalAmount)}}},
        {"fallback", {{"totalRequests", summary.fallbackSummary.totalRequests}, {"totalAmount", round2(summary.fallbackSummary.totalAmount)}}}};

    mg_printf(conn,
              "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n%s",
              j.dump().c_str());

    return true;
}

bool HealthHandler::handleGet(CivetServer *, struct mg_connection *conn)
{
    const char *response = "{\"status\":\"ok\"}";

    mg_printf(conn,
              "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\n\r\n%s",
              response);
    return true;
}