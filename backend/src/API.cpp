#include "API.hpp"
#include "Game.hpp"
#include <crow.h>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <mutex>
#include <random>
#include <sstream>
#include <unordered_map>

namespace battleship {
namespace {
using Json = crow::json::wvalue;
std::string environment(const char* name, const char* fallback) {
    const char* value = std::getenv(name);
    return value ? value : fallback;
}
crow::response response(int code, Json body) {
    crow::response result(code, body.dump());
    result.set_header("Content-Type", "application/json");
    result.set_header("Cache-Control", "no-store");
    return result;
}
crow::response error(int code, const std::string& message) { return response(code, Json{{"error", message}}); }
struct LocalCors {
    struct context {};
    std::string origin = environment("BATTLESHIP_ORIGIN", "http://localhost:5173");
    void before_handle(crow::request& req, crow::response& res, context&) {
        const auto supplied = req.get_header_value("Origin");
        if (!supplied.empty() && supplied != origin) {
            res = error(403, "Origin is not allowed."); res.end(); return;
        }
    }
    void after_handle(crow::request&, crow::response& res, context&) {
        // Emit only the configured origin, never untrusted input or a wildcard.
        res.set_header("Access-Control-Allow-Origin", origin);
        res.set_header("Access-Control-Allow-Methods", "GET, POST, OPTIONS");
        res.set_header("Access-Control-Allow-Headers", "Content-Type");
        res.set_header("Cache-Control", "no-store");
        res.set_header("X-Content-Type-Options", "nosniff");
    }
};
struct BadRequest : std::runtime_error { using std::runtime_error::runtime_error; };
std::int64_t integer(const crow::json::rvalue& body, const char* key, std::int64_t max) {
    if (!body.has(key) || body[key].t() != crow::json::type::Number) throw BadRequest(std::string(key) + " must be an integer.");
    const double value = body[key].d();
    if (!std::isfinite(value) || std::floor(value) != value || value < 0 || value > static_cast<double>(max))
        throw BadRequest(std::string(key) + " is out of range.");
    return static_cast<std::int64_t>(value);
}
Position position(const crow::json::rvalue& body) {
    return {static_cast<int>(integer(body, "row", 9)), static_cast<int>(integer(body, "col", 9))};
}
Json boardJson(const Board& board, bool hidden) {
    std::vector<Json> rows;
    for (int row = 0; row < GridSize; ++row) {
        std::vector<Json> cells;
        for (int col = 0; col < GridSize; ++col) {
            auto cell = board.at({row, col});
            if (hidden && cell == Cell::Ship) cell = Cell::Water;
            const char* name = cell == Cell::Water ? "water" : cell == Cell::Ship ? "ship" : cell == Cell::Hit ? "hit" : "miss";
            cells.emplace_back(name);
        }
        rows.emplace_back(std::move(cells));
    }
    return Json(std::move(rows));
}
Json snapshot(const std::string& id, const Game& game) {
    Json result;
    result["id"] = id;
    result["revision"] = game.revision();
    result["phase"] = game.phase() == Phase::Placement ? "placement" : game.phase() == Phase::Battle ? "battle" : "finished";
    result["currentPlayer"] = game.current() + 1;
    result["handoff"] = game.handoff();
    result["message"] = game.message();
    result["gridSize"] = GridSize;
    if (game.winner()) result["winner"] = *game.winner() + 1;
    else result["winner"] = nullptr;
    // Handoff and victory responses contain NO board or private fleet information.
    if (game.handoff() || game.phase() == Phase::Finished) return result;
    result["orientation"] = game.orientation() == Orientation::Horizontal ? "horizontal" : "vertical";
    const auto& own = game.player(game.current()).board();
    result["ownBoard"] = boardJson(own, false);
    result["enemyBoard"] = boardJson(game.player(1-game.current()).board(), true);
    result["placedCount"] = own.fleet().size();
    std::vector<Json> fleet;
    for (std::size_t i = 0; i < Fleet.size(); ++i) {
        const bool placed = i < own.fleet().size();
        fleet.emplace_back(Json{{"name", std::string(Fleet[i].name)}, {"size", Fleet[i].size},
            {"placed", placed}, {"sunk", placed && own.fleet()[i].sunk()}});
    }
    result["fleet"] = std::move(fleet);
    return result;
}
struct Session { Game game; std::chrono::steady_clock::time_point touched = std::chrono::steady_clock::now(); };
class Sessions {
public:
    std::mutex mutex;
    std::unordered_map<std::string, Session> games;
    void expire() {
        const auto cutoff = std::chrono::steady_clock::now() - std::chrono::hours(4);
        std::erase_if(games, [&](const auto& pair) { return pair.second.touched < cutoff; });
    }
    std::string newId() {
        std::random_device random;
        std::ostringstream out;
        for (int i = 0; i < 4; ++i) out << std::hex << std::setw(8) << std::setfill('0') << random();
        return out.str();
    }
};
}
void runServer() {
    crow::App<LocalCors> app;
    Sessions sessions;
    CROW_ROUTE(app, "/api/health")([] { return response(200, Json{{"status", "ok"}}); });
    CROW_ROUTE(app, "/api/games").methods(crow::HTTPMethod::Post)([&](const crow::request&) {
        std::lock_guard lock(sessions.mutex);
        sessions.expire();
        if (sessions.games.size() >= 256) return error(503, "Session capacity reached. Try again later.");
        auto id = sessions.newId();
        while (sessions.games.contains(id)) id = sessions.newId();
        auto& session = sessions.games[id];
        return response(201, snapshot(id, session.game));
    });
    CROW_ROUTE(app, "/api/games/<string>")([&](const std::string& id) {
        std::lock_guard lock(sessions.mutex);
        sessions.expire();
        auto it = sessions.games.find(id);
        if (it == sessions.games.end()) return error(404, "Game not found or expired. Start a new game.");
        it->second.touched = std::chrono::steady_clock::now();
        return response(200, snapshot(id, it->second.game));
    });
    CROW_ROUTE(app, "/api/games/<string>/<string>").methods(crow::HTTPMethod::Post)(
        [&](const crow::request& req, const std::string& id, const std::string& action) {
        std::lock_guard lock(sessions.mutex);
        sessions.expire();
        auto it = sessions.games.find(id);
        if (it == sessions.games.end()) return error(404, "Game not found or expired. Start a new game.");
        auto& game = it->second.game;
        it->second.touched = std::chrono::steady_clock::now();
        try {
            if (req.body.size() > 2048) return error(413, "Request is too large.");
            auto body = crow::json::load(req.body);
            if (!body || body.t() != crow::json::type::Object) throw BadRequest("Expected a JSON object.");
            game.checkRevision(static_cast<std::uint64_t>(integer(body, "revision", 9007199254740991LL)));
            if (action == "handoff") game.acknowledgeHandoff();
            else if (action == "orientation") {
                if (!body.has("orientation") || body["orientation"].t() != crow::json::type::String) throw BadRequest("orientation is required.");
                const std::string value = body["orientation"].s();
                if (value != "horizontal" && value != "vertical") throw BadRequest("Use horizontal or vertical.");
                game.setOrientation(value == "horizontal" ? Orientation::Horizontal : Orientation::Vertical);
            } else if (action == "preview") {
                const auto preview = game.preview(position(body));
                std::vector<Json> cells;
                for (auto p : preview.cells) cells.emplace_back(Json{{"row", p.row}, {"col", p.col}});
                return response(200, Json{{"valid", preview.valid}, {"cells", std::move(cells)}, {"revision", game.revision()}});
            } else if (action == "ships") game.place(position(body));
            else if (action == "attacks") game.attack(position(body));
            else if (action == "reset") game.reset();
            else return error(404, "Unknown action.");
            return response(200, snapshot(id, game));
        } catch (const BadRequest& exception) { return error(400, exception.what()); }
          catch (const RuleError& exception) { return error(409, exception.what()); }
          catch (const std::exception&) { return error(500, "Unexpected server error."); }
    });
    const auto portString = environment("PORT", "18080");
    std::size_t consumed = 0;
    const int port = std::stoi(portString, &consumed);
    if (consumed != portString.size() || port < 1 || port > 65535) throw std::runtime_error("PORT must be 1-65535.");
    app.bindaddr("127.0.0.1").port(static_cast<std::uint16_t>(port)).concurrency(2).run();
}
}
