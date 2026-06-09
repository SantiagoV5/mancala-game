// motor/src/http_server.cpp
//
// Servidor HTTP para el motor Kalah(6,4).
// Expone endpoints:
//   POST /move    → calcula la mejor jugada
//   GET  /healthz  → verificación de salud

#include <chrono>
#include <cstdint>
#include <iomanip>
#include <iostream>
#include <nlohmann/json.hpp>
#include <omp.h>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>

#include "board.h"
#include "engine.h"

// cpp-httplib header
#include "httplib.h"

using json = nlohmann::json;

// ─────────────────────────────────────────────────────────────────────────────
// Utilidades de serialización
// ─────────────────────────────────────────────────────────────────────────────

json board_to_json(const Board::State& state) {
    json arr = json::array();
    for (int i = 0; i < Board::kBoardSize; ++i) {
        arr.push_back(state[i]);
    }
    return arr;
}

Board::State json_to_board(const json& arr) {
    Board::State state{};
    if (arr.size() != Board::kBoardSize) {
        throw std::invalid_argument(
            "Board array must have exactly " + std::to_string(Board::kBoardSize) +
            " elements");
    }
    for (int i = 0; i < Board::kBoardSize; ++i) {
        if (!arr[i].is_number_integer()) {
            throw std::invalid_argument("Board values must be integers");
        }
        int val = arr[i].get<int>();
        if (val < 0) {
            throw std::invalid_argument("Board values must be non-negative");
        }
        state[i] = val;
    }
    return state;
}

// ─────────────────────────────────────────────────────────────────────────────
// Endpoint: POST /move
// ─────────────────────────────────────────────────────────────────────────────

void handle_move(const httplib::Request& req, httplib::Response& res) {
    try {
        if (req.body.empty()) {
            res.set_header("Content-Type", "application/json");
            json error_resp;
            error_resp["error"] = "Empty request body";
            res.set_content(error_resp.dump(), "application/json");
            res.status = 400;
            return;
        }

        json data = json::parse(req.body);

        // Validar entrada
        if (!data.contains("board")) {
            throw std::invalid_argument("Missing 'board' field");
        }
        if (!data.contains("side")) {
            throw std::invalid_argument("Missing 'side' field");
        }

        Board::State board_state = json_to_board(data["board"]);
        int side                 = data["side"].get<int>();
        int depth                = data.value("depth", 8);
        int threads              = data.value("threads", 1);

        if (side != 0 && side != 1) {
            throw std::invalid_argument("'side' must be 0 or 1");
        }
        if (depth < 1 || depth > 20) {
            throw std::invalid_argument("'depth' must be between 1 and 20");
        }
        if (threads < 1 || threads > 16) {
            throw std::invalid_argument("'threads' must be between 1 and 16");
        }

        Board board(board_state);
        Board::Player player = (side == 0) ? Board::Player::Player1
                                           : Board::Player::Player2;

        // Ejecutar búsqueda
        auto start = std::chrono::steady_clock::now();

        Engine engine;
        Engine::Result result = engine.alpha_beta(board, player, depth, threads);

        auto end      = std::chrono::steady_clock::now();
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            end - start);

        // Respuesta JSON
        json response;
        response["move"]         = result.best_move;
        response["evaluation"]   = result.evaluation;
        response["elapsed_ms"]   = duration.count();
        response["stats"]["nodes"] = result.nodes_visited;
        response["stats"]["prunes"] = result.prunes;
        response["threads_used"] = threads;

        res.set_header("Content-Type", "application/json");
        res.set_content(response.dump(), "application/json");
        res.status = 200;

    } catch (const json::exception& e) {
        res.set_header("Content-Type", "application/json");
        json error_resp;
        error_resp["error"] = std::string("JSON parse error: ") + e.what();
        res.set_content(error_resp.dump(), "application/json");
        res.status = 400;

    } catch (const std::invalid_argument& e) {
        res.set_header("Content-Type", "application/json");
        json error_resp;
        error_resp["error"] = std::string("Validation error: ") + e.what();
        res.set_content(error_resp.dump(), "application/json");
        res.status = 422;

    } catch (const std::exception& e) {
        res.set_header("Content-Type", "application/json");
        json error_resp;
        error_resp["error"] =
            std::string("Internal server error: ") + e.what();
        res.set_content(error_resp.dump(), "application/json");
        res.status = 500;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
// Endpoint: GET /healthz
// ─────────────────────────────────────────────────────────────────────────────

void handle_health(const httplib::Request& /*req*/, httplib::Response& res) {
    json response;
    int max_threads = 1;
#ifdef _OPENMP
    max_threads = omp_get_max_threads();
#endif
    response["status"]      = "healthy";
    response["max_threads"] = max_threads;

    res.set_header("Content-Type", "application/json");
    res.set_content(response.dump(), "application/json");
    res.status = 200;
}

// ─────────────────────────────────────────────────────────────────────────────
// Punto de entrada: servidor HTTP
// ─────────────────────────────────────────────────────────────────────────────

int main(int /*argc*/, char** /*argv*/) {
    httplib::Server svr;

    // Rutas
    svr.Post("/move", handle_move);
    svr.Get("/healthz", handle_health);

    // Logging
    svr.set_post_routing_handler([](const httplib::Request& req,
                                     httplib::Response& res) {
        std::cerr << "[" << req.method << "] " << req.path << " -> "
                  << res.status << "\n";
    });

    std::cout << "Mancala Motor HTTP Server starting on port 9001...\n";
    std::cout << "Max threads: " << omp_get_max_threads() << "\n";
    std::cout << "Endpoints:\n"
              << "  POST /move    (calcular movimiento)\n"
              << "  GET  /healthz  (verificar estado)\n";

    if (!svr.listen("0.0.0.0", 9001)) {
        std::cerr << "Failed to start server\n";
        return 1;
    }

    return 0;
}
