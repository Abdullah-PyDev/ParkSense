// ParkSense HTTP bridge: exposes ParkingLot as a JSON API for the frontend.
// The core stays untouched by I/O; this file only translates HTTP <-> ParkingLot.
#include "httplib.h"
#include "../managers/Parking_Lot.h"
#include "../managers/FileManager.h"

#include <mutex>
#include <sstream>
#include <cstdlib>

static ParkingLot* lot = nullptr;      // filled from the data file at startup
static FileManager fm("parksense.txt");
static std::mutex lotMutex;   // ParkingLot is not thread-safe; serialize every call

// Save to the data file. Call this while lotMutex is held, after a change.
static void persist()
{
    if (!fm.save(*lot))
        std::cerr << "WARNING: could not save to " << fm.filePath() << std::endl;
}

// ---------- tiny JSON helpers (no external dependency) ----------

static std::string esc(const std::string& s)
{
    std::string o;
    for (size_t i = 0; i < s.size(); i++)
    {
        unsigned char c = s[i];
        if (c == '"') o += "\\\"";
        else if (c == '\\') o += "\\\\";
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else if (c == '\t') o += "\\t";
        else if (c < 0x20) { char b[8]; snprintf(b, sizeof b, "\\u%04x", c); o += b; }
        else o += (char)c;
    }
    return o;
}

static std::string q(const std::string& s) { return "\"" + esc(s) + "\""; }

// Find the value of "key" in a flat JSON object body. Returns false if absent.
static bool rawValue(const std::string& body, const std::string& key, std::string& out, bool& isString)
{
    size_t k = body.find("\"" + key + "\"");
    if (k == std::string::npos) return false;
    size_t c = body.find(':', k + key.size() + 2);
    if (c == std::string::npos) return false;
    size_t i = c + 1;
    while (i < body.size() && isspace((unsigned char)body[i])) i++;
    if (i >= body.size()) return false;
    out.clear();
    if (body[i] == '"')
    {
        isString = true;
        for (i++; i < body.size() && body[i] != '"'; i++)
        {
            if (body[i] == '\\' && i + 1 < body.size()) { i++; out += body[i]; }
            else out += body[i];
        }
        return true;
    }
    isString = false;
    while (i < body.size() && body[i] != ',' && body[i] != '}' && !isspace((unsigned char)body[i])) out += body[i++];
    return true;
}

static std::string jStr(const std::string& body, const std::string& key)
{
    std::string v; bool s;
    return (rawValue(body, key, v, s) && s) ? v : "";
}

static bool jBool(const std::string& body, const std::string& key)
{
    std::string v; bool s;
    return rawValue(body, key, v, s) && !s && v == "true";
}

static void send(httplib::Response& res, int code, const std::string& json)
{
    res.status = code;
    res.set_content(json, "application/json");
}

static void sendError(httplib::Response& res, int code, const std::string& status, const std::string& msg)
{
    send(res, code, "{\"status\":" + q(status) + ",\"message\":" + q(msg) + "}");
}

static std::string recordJson(const ParkingRecord& r)
{
    std::ostringstream o;
    o << "{\"ticketId\":" << r.getTicketId()
      << ",\"regNo\":" << q(r.getRegNo())
      << ",\"ownerName\":" << q(r.getOwnerName())
      << ",\"slotId\":" << r.getSpotId()
      << ",\"entryTime\":" << r.getEntryTime()
      << ",\"exitTime\":" << r.getExitTime()
      << ",\"fee\":" << r.getFee()
      << ",\"active\":" << (r.isActive() ? "true" : "false") << "}";
    return o.str();
}

static const char* parkName(ParkStatus s)
{
    switch (s) {
        case PARK_OK: return "PARK_OK";
        case PARK_QUEUED: return "PARK_QUEUED";
        case PARK_INVALID: return "PARK_INVALID";
        case PARK_INVALID_OWNER: return "PARK_INVALID_OWNER";
        case PARK_DUPLICATE: return "PARK_DUPLICATE";
        case PARK_FULL: return "PARK_FULL";
        default: return "PARK_ERROR";
    }
}

static const char* leaveName(LeaveStatus s)
{
    switch (s) {
        case LEAVE_OK: return "LEAVE_OK";
        case LEAVE_INVALID: return "LEAVE_INVALID";
        case LEAVE_NOT_FOUND: return "LEAVE_NOT_FOUND";
        default: return "LEAVE_ERROR";
    }
}

static bool toLL(const std::string& s, long long& out)
{
    if (s.empty()) return false;
    char* end = nullptr;
    out = strtoll(s.c_str(), &end, 10);
    return end && *end == '\0';
}

// ---------- routes ----------

int main(int argc, char** argv)
{
    int port = argc > 1 ? atoi(argv[1]) : 8080;
    std::string webRoot = argc > 2 ? argv[2] : "../frontend/dist";
    if (argc > 3) fm = FileManager(argv[3]);      // optional: path of the data file

    // Load saved data. If there is none (or it is damaged), start empty.
    lot = new ParkingLot();
    if (fm.load(*lot))
        std::cout << "Saved data loaded from " << fm.filePath() << std::endl;
    else
    {
        delete lot;                 // may be half filled, so start again
        lot = new ParkingLot();
        std::cout << "No saved data. Starting with an empty lot." << std::endl;
    }

    httplib::Server svr;

    // Dev convenience: allow the Vite dev server (different origin) to call the API.
    svr.set_default_headers({
        {"Access-Control-Allow-Origin", "*"},
        {"Access-Control-Allow-Methods", "GET, POST, DELETE, OPTIONS"},
        {"Access-Control-Allow-Headers", "Content-Type"}
    });
    svr.Options(R"(/api/.*)", [](const httplib::Request&, httplib::Response& res) { res.status = 204; });

    svr.set_exception_handler([](const httplib::Request&, httplib::Response& res, std::exception_ptr) {
        sendError(res, 500, "SERVER_ERROR", "Unexpected server error");
    });

    svr.Get("/api/status", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> g(lotMutex);
        std::ostringstream o;
        o << "{\"totalSlots\":" << ParkingLot::TOTAL_SLOTS
          << ",\"free\":" << lot->freeCount()
          << ",\"occupied\":" << lot->occupiedCount()
          << ",\"waiting\":" << lot->waitingCount()
          << ",\"maxWaiting\":" << PriorityQueue::MAX_WAITING
          << ",\"records\":" << lot->recordCount()
          << ",\"hourlyRate\":" << ParkingLot::HOURLY_RATE
          << ",\"serverTime\":" << (long long)time(NULL) << "}";
        send(res, 200, o.str());
    });

    svr.Get("/api/slots", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> g(lotMutex);
        const ParkingRecord* byslot[ParkingLot::TOTAL_SLOTS + 1] = {nullptr};
        ParkingRecord active[ParkingLot::TOTAL_SLOTS + 1];

        ResultNode* head = lot->history();
        for (ResultNode* n = head; n; n = n->next)
        {
            const ParkingRecord& r = n->data;
            int s = r.getSpotId();
            if (r.isActive() && s >= 1 && s <= ParkingLot::TOTAL_SLOTS)
            {
                active[s] = r;
                byslot[s] = &active[s];
            }
        }
        freeResults(head);

        std::ostringstream o;
        o << "[";
        for (int i = 1; i <= ParkingLot::TOTAL_SLOTS; i++)
        {
            if (i > 1) o << ",";
            o << "{\"slotId\":" << i << ",\"distance\":" << lot->slotDistance(i)
              << ",\"occupied\":" << (byslot[i] ? "true" : "false");
            if (byslot[i])
                o << ",\"ticketId\":" << byslot[i]->getTicketId()
                  << ",\"regNo\":" << q(byslot[i]->getRegNo())
                  << ",\"ownerName\":" << q(byslot[i]->getOwnerName())
                  << ",\"entryTime\":" << byslot[i]->getEntryTime();
            o << "}";
        }
        o << "]";
        send(res, 200, o.str());
    });

    svr.Get("/api/waiting", [](const httplib::Request&, httplib::Response& res) {
        std::lock_guard<std::mutex> g(lotMutex);
        std::ostringstream o;
        o << "[";
        ParkingRequest r;
        for (int i = 0; lot->waitingAt(i, r); i++)
        {
            if (i) o << ",";
            o << "{\"position\":" << (i + 1)
              << ",\"regNo\":" << q(r.vehicleNumber)
              << ",\"ownerName\":" << q(r.ownerName)
              << ",\"priority\":" << q(r.priority == PriorityQueue::PRIORITY_URGENT ? "urgent" : "regular")
              << ",\"age\":" << r.agingCounter << "}";
        }
        o << "]";
        send(res, 200, o.str());
    });

    svr.Post("/api/park", [](const httplib::Request& req, httplib::Response& res) {
        std::string reg = jStr(req.body, "regNo");
        std::string owner = jStr(req.body, "ownerName");
        bool urgent = jBool(req.body, "urgent");

        std::lock_guard<std::mutex> g(lotMutex);
        ParkResult r = lot->parkVehicle(reg, owner, urgent, (long long)time(NULL));
        if (r.status == PARK_OK || r.status == PARK_QUEUED) persist();

        std::ostringstream o;
        o << "{\"status\":" << q(parkName(r.status))
          << ",\"ticketId\":" << r.ticketId << ",\"slotId\":" << r.slotId << "}";

        int code = 500;
        switch (r.status) {
            case PARK_OK: code = 201; break;
            case PARK_QUEUED: code = 202; break;
            case PARK_INVALID: code = 400; break;
            case PARK_INVALID_OWNER: code = 400; break;
            case PARK_DUPLICATE: code = 409; break;
            case PARK_FULL: code = 409; break;
            default: code = 500;
        }
        send(res, code, o.str());
    });

    svr.Post("/api/leave", [](const httplib::Request& req, httplib::Response& res) {
        std::string reg = jStr(req.body, "regNo");

        std::lock_guard<std::mutex> g(lotMutex);
        LeaveResult r = lot->removeVehicle(reg, (long long)time(NULL));
        if (r.status == LEAVE_OK) persist();

        std::ostringstream o;
        o << "{\"status\":" << q(leaveName(r.status))
          << ",\"ticketId\":" << r.ticketId << ",\"slotId\":" << r.slotId
          << ",\"entryTime\":" << r.entryTime << ",\"exitTime\":" << r.exitTime
          << ",\"fee\":" << r.fee
          << ",\"nextParked\":" << (r.nextParked ? "true" : "false")
          << ",\"nextRegNo\":" << q(r.nextRegNo)
          << ",\"nextTicketId\":" << r.nextTicketId
          << ",\"nextSlotId\":" << r.nextSlotId << "}";

        int code = 500;
        if (r.status == LEAVE_OK) code = 200;
        else if (r.status == LEAVE_INVALID) code = 400;
        else if (r.status == LEAVE_NOT_FOUND) code = 404;
        send(res, code, o.str());
    });

    svr.Delete(R"(/api/waiting/([A-Za-z0-9\-]+))", [](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(lotMutex);
        if (lot->cancelWaiting(req.matches[1]))
        {
            persist();
            send(res, 200, "{\"cancelled\":true}");
        }
        else
            sendError(res, 404, "NOT_WAITING", "No waiting vehicle with that registration number");
    });

    svr.Get("/api/history", [](const httplib::Request& req, httplib::Response& res) {
        long long from = 0, to = 9223372036854775807LL;
        if (req.has_param("from") && !toLL(req.get_param_value("from"), from))
            return sendError(res, 400, "BAD_RANGE", "'from' must be a unix time in seconds");
        if (req.has_param("to") && !toLL(req.get_param_value("to"), to))
            return sendError(res, 400, "BAD_RANGE", "'to' must be a unix time in seconds");

        std::lock_guard<std::mutex> g(lotMutex);
        ResultNode* head = lot->historyBetween(from, to);
        std::ostringstream o;
        o << "[";
        bool first = true;
        for (ResultNode* n = head; n; n = n->next)
        {
            if (!first) o << ",";
            first = false;
            o << recordJson(n->data);
        }
        o << "]";
        freeResults(head);
        send(res, 200, o.str());
    });

    // /api/search?ticket=12  or  /api/search?reg=ABC-123
    svr.Get("/api/search", [](const httplib::Request& req, httplib::Response& res) {
        std::lock_guard<std::mutex> g(lotMutex);

        if (req.has_param("ticket"))
        {
            long long t;
            if (!toLL(req.get_param_value("ticket"), t) || t <= 0 || t > 2147483647LL)
                return sendError(res, 400, "BAD_TICKET", "Ticket must be a positive number");
            ParkingRecord* r = lot->searchTicket((int)t);
            if (!r) return sendError(res, 404, "NOT_FOUND", "No record with that ticket");
            return send(res, 200, "{\"records\":[" + recordJson(*r) + "],\"waiting\":false}");
        }

        if (req.has_param("reg"))
        {
            std::string reg = req.get_param_value("reg");
            for (size_t i = 0; i < reg.size(); i++) reg[i] = toupper((unsigned char)reg[i]);

            bool waiting = lot->isWaiting(reg);
            std::ostringstream o;
            o << "{\"records\":[";
            bool first = true;
            ResultNode* head = lot->history();   // newest first
            for (ResultNode* n = head; n; n = n->next)
            {
                if (n->data.getRegNo() != reg) continue;
                if (!first) o << ",";
                first = false;
                o << recordJson(n->data);
            }
            freeResults(head);
            o << "],\"waiting\":" << (waiting ? "true" : "false") << "}";
            if (first && !waiting) return sendError(res, 404, "NOT_FOUND", "No record for that vehicle");
            return send(res, 200, o.str());
        }

        sendError(res, 400, "BAD_QUERY", "Provide ?reg= or ?ticket=");
    });

    svr.Get(R"(/api/directions/(\d+))", [](const httplib::Request& req, httplib::Response& res) {
        long long slot;
        if (!toLL(req.matches[1], slot) || slot < 1 || slot > ParkingLot::TOTAL_SLOTS)
            return sendError(res, 404, "BAD_SLOT", "Slot must be between 1 and 50");

        std::lock_guard<std::mutex> g(lotMutex);
        int path[64];
        int n = lot->pathTo((int)slot, path, 64);
        if (n == 0) return sendError(res, 404, "NO_PATH", "No path to that slot");

        std::ostringstream o;
        o << "{\"slotId\":" << slot << ",\"distance\":" << lot->slotDistance((int)slot) << ",\"path\":[";
        for (int i = 0; i < n; i++)
        {
            std::string label = path[i] == 0 ? "Entrance"
                              : path[i] <= ParkingLot::TOTAL_SLOTS ? "Slot " + std::to_string(path[i])
                              : "Junction " + std::to_string(path[i]);
            if (i) o << ",";
            o << "{\"id\":" << path[i] << ",\"label\":" << q(label) << "}";
        }
        o << "]}";
        send(res, 200, o.str());
    });

    // Serve the built frontend from the same origin (no CORS needed in production).
    if (svr.set_mount_point("/", webRoot))
        std::cout << "Serving frontend from " << webRoot << std::endl;
    else
        std::cout << "No frontend build at " << webRoot << " (API only)" << std::endl;

    std::cout << "ParkSense listening on http://localhost:" << port << std::endl;
    if (!svr.listen("0.0.0.0", port))
    {
        std::cerr << "Could not bind port " << port << std::endl;
        return 1;
    }
    return 0;
}