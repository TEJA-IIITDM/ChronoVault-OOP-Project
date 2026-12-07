// ---------------------------------------------------------------------------
// main.cpp  --  small HTTP server: the website talks to ChronoVault through these routes
// ---------------------------------------------------------------------------
#include <algorithm>
#include <filesystem>
#include <functional>
#include <iostream>
#include <mutex>
#include <numeric>

#include "ChronoVault.h"
#include "httplib.h"
#include "json.hpp"

using json = nlohmann::json;

static json missionJson(const Mission& m) {
    return json{{"id", m.id()},           {"name", m.name()},     {"timeline", m.timeline()},
                {"explorerType", m.explorerType()}, {"energy", m.energy()},
                {"status", m.status()},   {"result", m.result()}};
}

static json explorerJson(const Explorer& e) {
    return json{{"name", e.name()},   {"type", e.type()},
                {"action", e.action()}, {"ability", e.specialAbility()},
                {"available", e.isAvailable()}};
}

static json mapJson(const std::map<std::string, int>& counts) {
    json j = json::object();
    for (const auto& pair : counts) j[pair.first] = pair.second;
    return j;
}

int main(int argc, char** argv) {
    std::string publicDir = argc > 1 ? argv[1] : "public";
    std::string dataFile = argc > 2 ? argv[2] : "data/missions.json";

    ChronoVault vault;
    httplib::Server server;
    std::mutex mutex;

    // --- FILE HANDLING: load saved missions when the server starts ----------
    try {
        if (vault.loadFromFile(dataFile))
            std::cout << "Loaded " << vault.missions().size() << " mission(s) from " << dataFile << "\n";
        else
            std::cout << "No saved data found. Starting with an empty vault (" << dataFile << " will be created).\n";
    } catch (const std::exception& e) {
        std::cerr << "Warning: " << e.what() << " Starting with an empty vault.\n";
    }

    // Save after every change so nothing is lost when the server stops.
    auto persist = [&]() {
        try {
            vault.saveToFile(dataFile);
        } catch (const std::exception& e) {
            std::cerr << "Warning: could not save data: " << e.what() << "\n";
        }
    };

    auto sendError = [](httplib::Response& res, int status, const std::string& message) {
        res.status = status;
        res.set_content(json{{"error", message}}.dump(), "application/json");
    };

    // Runs one request inside a try/catch. The custom exceptions are turned into clear messages.
    auto guarded = [&](httplib::Response& res, int okStatus, const std::function<json()>& action) {
        try {
            std::lock_guard<std::mutex> lock(mutex);
            json body = action();
            res.status = okStatus;
            res.set_content(body.dump(), "application/json");
        } catch (const InvalidMissionException& e) {
            sendError(res, 400, e.what());
        } catch (const InsufficientEnergyException& e) {
            sendError(res, 409, e.what());
        } catch (const ExplorerUnavailableException& e) {
            sendError(res, 409, e.what());
        } catch (const json::exception&) {
            sendError(res, 400, "The request data is not valid.");
        } catch (const std::exception& e) {
            sendError(res, 500, e.what());
        }
    };

    // ------------------------------ read-only routes ------------------------
    server.Get("/api/dashboard", [&](const httplib::Request&, httplib::Response& res) {
        guarded(res, 200, [&]() {
            auto byStatus = vault.countByStatus();
            int completed = byStatus["Completed"];
            int planned = byStatus["Planned"];
            json recent = json::array();
            const auto& all = vault.missions();
            for (auto it = all.rbegin(); it != all.rend() && recent.size() < 4; ++it)
                recent.push_back(missionJson(*it));
            return json{{"missions", all.size()},     {"energy", vault.energy()},
                        {"maxEnergy", ChronoVault::MAX_ENERGY}, {"explorers", vault.explorers().size()},
                        {"completed", completed},     {"planned", planned},
                        {"recent", recent}};
        });
    });

    // Search / filter: /api/missions?search=archive&status=Planned&explorer=Historian
    server.Get("/api/missions", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 200, [&]() {
            std::string text = req.has_param("search") ? req.get_param_value("search") : "";
            std::string status = req.has_param("status") ? req.get_param_value("status") : "";
            std::string explorer = req.has_param("explorer") ? req.get_param_value("explorer") : "";
            json list = json::array();
            for (const auto& m : vault.searchMissions(text, status, explorer)) list.push_back(missionJson(m));
            return list;
        });
    });

    server.Get("/api/explorers", [&](const httplib::Request&, httplib::Response& res) {
        guarded(res, 200, [&]() {
            json list = json::array();
            for (const auto& e : vault.explorers()) list.push_back(explorerJson(*e));
            return list;
        });
    });

    server.Get("/api/stats", [&](const httplib::Request&, httplib::Response& res) {
        guarded(res, 200, [&]() {
            const auto& all = vault.missions();
            int total = static_cast<int>(all.size());
            int totalEnergy = std::accumulate(all.begin(), all.end(), 0,
                                              [](int sum, const Mission& m) { return sum + m.energy(); });
            auto byStatus = vault.countByStatus();
            json largest = nullptr;
            if (!all.empty()) {
                // uses the overloaded operator< of Mission
                auto biggest = std::max_element(all.begin(), all.end());
                largest = missionJson(*biggest);
            }
            return json{{"total", total},
                        {"byStatus", mapJson(byStatus)},
                        {"byExplorer", mapJson(vault.countByExplorer())},
                        {"byTimeline", mapJson(vault.countByTimeline())},
                        {"averageEnergy", total ? totalEnergy / total : 0},
                        {"completionRate", total ? byStatus["Completed"] * 100 / total : 0},
                        {"plannedEnergy", vault.energyWithStatus("Planned")},
                        {"completedEnergy", vault.energyWithStatus("Completed")},
                        {"largestMission", largest},
                        {"createdThisSession", Mission::totalCreated()},   // static member
                        {"energyReport", energyReport(vault)}};            // friend function
        });
    });

    // ------------------------------ changing routes -------------------------
    server.Post("/api/missions", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 201, [&]() {
            json b = json::parse(req.body);
            std::string name = b.value("name", std::string{});
            std::string timeline = b.value("timeline", std::string{});
            std::string type = b.value("explorerType", std::string{});
            // Overloaded createMission: with an energy value, or with the default energy.
            Mission& m = b.contains("energy") ? vault.createMission(name, timeline, type, b["energy"].get<int>())
                                              : vault.createMission(name, timeline, type);
            std::cout << "[created]   " << m << "\n";
            persist();
            return missionJson(m);
        });
    });

    server.Put(R"(/api/missions/(\d+))", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 200, [&]() {
            int id = std::stoi(req.matches[1]);
            json b = json::parse(req.body);
            vault.editMission(id, b.value("name", std::string{}), b.value("timeline", std::string{}),
                              b.value("explorerType", std::string{}), b.value("energy", 0));
            persist();
            return missionJson(*std::find_if(vault.missions().begin(), vault.missions().end(),
                                             [id](const Mission& m) { return m.id() == id; }));
        });
    });

    server.Post(R"(/api/missions/(\d+)/launch)", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 200, [&]() {
            int id = std::stoi(req.matches[1]);
            vault.launchMission(id);
            persist();
            for (const auto& m : vault.missions())
                if (m.id() == id) {
                    std::cout << "[launched]  " << m << "\n";
                    return missionJson(m);
                }
            return json::object();
        });
    });

    server.Post(R"(/api/missions/(\d+)/cancel)", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 200, [&]() {
            int id = std::stoi(req.matches[1]);
            vault.cancelMission(id);
            persist();
            for (const auto& m : vault.missions())
                if (m.id() == id) return missionJson(m);
            return json::object();
        });
    });

    server.Post(R"(/api/missions/(\d+)/duplicate)", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 201, [&]() {
            Mission& copy = vault.duplicateMission(std::stoi(req.matches[1]));
            std::cout << "[duplicated] " << copy << "\n";
            persist();
            return missionJson(copy);
        });
    });

    server.Post(R"(/api/explorers/(\w+)/availability)", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 200, [&]() {
            std::string type = req.matches[1];
            json b = json::parse(req.body);
            vault.setExplorerAvailable(type, b.value("available", true));
            persist();
            return json{{"type", type}, {"available", b.value("available", true)}};
        });
    });

    // Recharge: with {"amount": N} adds N CU, without amount refills the reserve (overloads).
    server.Post("/api/energy/recharge", [&](const httplib::Request& req, httplib::Response& res) {
        guarded(res, 200, [&]() {
            json b = req.body.empty() ? json::object() : json::parse(req.body);
            int added = b.contains("amount") ? vault.rechargeEnergy(b["amount"].get<int>())
                                             : vault.rechargeEnergy();
            persist();
            return json{{"added", added}, {"energy", vault.energy()}};
        });
    });

    // Manual save / load buttons on the dashboard.
    server.Post("/api/save", [&](const httplib::Request&, httplib::Response& res) {
        guarded(res, 200, [&]() {
            vault.saveToFile(dataFile);
            return json{{"saved", vault.missions().size()}, {"file", dataFile}};
        });
    });
    server.Post("/api/load", [&](const httplib::Request&, httplib::Response& res) {
        guarded(res, 200, [&]() {
            if (!vault.loadFromFile(dataFile)) throw ChronoVaultException("No saved file found yet. Press Save first.");
            return json{{"loaded", vault.missions().size()}, {"file", dataFile}};
        });
    });

    server.set_mount_point("/", publicDir);
    std::cout << "ChronoVault website: http://localhost:8099\nData file: " << dataFile
              << "\nPress Ctrl+C to stop.\n";
    if (!server.listen("127.0.0.1", 8099)) {
        std::cerr << "Could not start on port 8099. Close another app using it and retry.\n";
        return 1;
    }
    return 0;
}
