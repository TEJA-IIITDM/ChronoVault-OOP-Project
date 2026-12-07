// ---------------------------------------------------------------------------
// ChronoVault.cpp  --  implementation of the classes declared in ChronoVault.h
// ---------------------------------------------------------------------------
#include "ChronoVault.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <numeric>
#include <ostream>
#include <sstream>
#include <utility>

#include "json.hpp"

using json = nlohmann::json;

namespace {
// Helper: lower-case copy of a string (used for case-insensitive search).
std::string toLower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}
// Helper: true when the text contains something other than spaces.
bool hasText(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](unsigned char c) { return !std::isspace(c); });
}
}  // namespace

// ===========================================================================
// Mission
// ===========================================================================

// STATIC MEMBER definition: storage for the shared counter lives here (once).
int Mission::totalCreated_ = 0;

// Constructor 1: new mission.
Mission::Mission(int id, std::string name, std::string timeline, std::string explorerType, int energy)
    : id_(id), name_(std::move(name)), timeline_(std::move(timeline)),
      explorerType_(std::move(explorerType)), status_("Planned"), result_("Awaiting launch"),
      energy_(energy) {
    ++totalCreated_;   // every newly created mission increases the application-wide count
}

// Constructor 2 (overload): restore a saved mission. It does NOT change the counter,
// because the mission was not created in this session.
Mission::Mission(int id, std::string name, std::string timeline, std::string explorerType, int energy,
                 std::string status, std::string result)
    : id_(id), name_(std::move(name)), timeline_(std::move(timeline)),
      explorerType_(std::move(explorerType)), status_(std::move(status)),
      result_(std::move(result)), energy_(energy) {}

// COPY CONSTRUCTOR: builds a new Mission as an exact copy of another one.
// (std::vector also uses it whenever it needs to copy a Mission, so it must copy faithfully.)
Mission::Mission(const Mission& other)
    : id_(other.id_), name_(other.name_), timeline_(other.timeline_),
      explorerType_(other.explorerType_), status_(other.status_), result_(other.result_),
      energy_(other.energy_) {}

void Mission::launch(const Explorer& explorer) {
    launch(explorer, 0);
}

void Mission::launch(const Explorer& explorer, int refundedCU) {
    status_ = "Completed";
    result_ = explorer.action();   // RUNTIME POLYMORPHISM: the real explorer type decides the text
    if (refundedCU > 0) result_ += " (" + std::to_string(refundedCU) + " CU refunded)";
}

void Mission::edit(const std::string& name, const std::string& timeline,
                   const std::string& explorerType, int energy) {
    name_ = name;
    timeline_ = timeline;
    explorerType_ = explorerType;
    energy_ = energy;
}

void Mission::cancel() {
    status_ = "Cancelled";
    result_ = "Cancelled - energy returned to reserve";
}

// Uses the copy constructor to make a new planned mission with a new id.
Mission Mission::duplicate(int newId) const {
    Mission copy(*this);            // <-- copy constructor is called here
    copy.id_ = newId;
    copy.name_ = name_ + " (Copy)";
    copy.status_ = "Planned";
    copy.result_ = "Awaiting launch";
    ++totalCreated_;                // the duplicate counts as a newly created mission
    return copy;
}

std::ostream& operator<<(std::ostream& os, const Mission& m) {
    return os << "Mission #" << m.id() << " [" << m.name() << ", " << m.timeline() << ", "
              << m.explorerType() << ", " << m.energy() << " CU, " << m.status() << "]";
}

// ===========================================================================
// ChronoVault
// ===========================================================================
ChronoVault::ChronoVault() {
    explorers_.push_back(std::make_unique<Historian>("Ada"));
    explorers_.push_back(std::make_unique<Engineer>("Nikola"));
    explorers_.push_back(std::make_unique<Guardian>("Mira"));
    explorers_.push_back(std::make_unique<Scientist>("Marie"));
}

ChronoVault::~ChronoVault() = default;   // unique_ptr releases the explorers automatically

Explorer* ChronoVault::findExplorer(const std::string& type) const {
    for (const auto& e : explorers_)
        if (e->type() == type) return e.get();
    return nullptr;
}

void ChronoVault::validateDetails(const std::string& name, const std::string& timeline, int energy) const {
    if (!hasText(name) || timeline.empty())
        throw InvalidMissionException("Enter a mission name and choose a timeline.");
    if (name.size() > 60)
        throw InvalidMissionException("Mission name must be 60 characters or fewer.");
    if (energy < MIN_MISSION_ENERGY || energy > MAX_MISSION_ENERGY)
        throw InvalidMissionException("Energy must be between 20 and 200 CU.");
}

void ChronoVault::checkExplorer(const std::string& type) const {
    Explorer* e = findExplorer(type);
    if (!e) throw ExplorerUnavailableException("Choose a valid explorer type.");
    if (!e->isAvailable())
        throw ExplorerUnavailableException(type + " " + e->name() + " is on leave and cannot be assigned.");
}

void ChronoVault::addEnergy(int amount) {
    energy_ = std::min(MAX_ENERGY, energy_ + amount);
}

Mission& ChronoVault::createMission(const std::string& name, const std::string& timeline,
                                    const std::string& type, int energy) {
    validateDetails(name, timeline, energy);
    if (energy > energy_) throw InsufficientEnergyException("Not enough energy available for this mission.");
    checkExplorer(type);
    energy_ -= energy;
    return missions_.add(Mission(nextId_++, name, timeline, type, energy));
}

// Overload: no energy given -> use the standard 50 CU.
Mission& ChronoVault::createMission(const std::string& name, const std::string& timeline,
                                    const std::string& type) {
    return createMission(name, timeline, type, DEFAULT_MISSION_ENERGY);
}

void ChronoVault::editMission(int id, const std::string& name, const std::string& timeline,
                              const std::string& type, int energy) {
    Mission* m = missions_.findById(id);
    if (!m) throw InvalidMissionException("Mission not found.");
    if (m->status() != "Planned") throw InvalidMissionException("Only planned missions can be edited.");
    validateDetails(name, timeline, energy);
    int extra = energy - m->energy();   // positive = needs more energy, negative = gives some back
    if (extra > energy_) throw InsufficientEnergyException("Not enough energy available for this change.");
    if (type != m->explorerType()) checkExplorer(type);
    energy_ -= extra;
    m->edit(name, timeline, type, energy);
}

void ChronoVault::launchMission(int id) {
    Mission* m = missions_.findById(id);
    if (!m) throw InvalidMissionException("Mission not found.");
    if (m->status() == "Cancelled") throw InvalidMissionException("This mission was cancelled and cannot be launched.");
    if (m->status() != "Planned") throw InvalidMissionException("This mission has already been launched.");
    checkExplorer(m->explorerType());
    Explorer* e = findExplorer(m->explorerType());
    int refund = e->energyRefund(m->energy());   // polymorphic call: Scientist returns 20%
    m->launch(*e, refund);
    addEnergy(refund);
}

void ChronoVault::cancelMission(int id) {
    Mission* m = missions_.findById(id);
    if (!m) throw InvalidMissionException("Mission not found.");
    if (m->status() != "Planned") throw InvalidMissionException("Only planned missions can be cancelled.");
    addEnergy(m->energy());
    m->cancel();
}

Mission& ChronoVault::duplicateMission(int id) {
    const Mission* original = missions_.findById(id);
    if (!original) throw InvalidMissionException("Mission not found.");
    if (original->energy() > energy_) throw InsufficientEnergyException("Not enough energy available to duplicate this mission.");
    checkExplorer(original->explorerType());
    energy_ -= original->energy();
    return missions_.add(original->duplicate(nextId_++));
}

int ChronoVault::rechargeEnergy(int amount) {
    if (amount <= 0) throw InvalidMissionException("Recharge amount must be greater than zero.");
    if (energy_ >= MAX_ENERGY) throw InvalidMissionException("Energy reserve is already full.");
    int before = energy_;
    addEnergy(amount);
    return energy_ - before;
}

int ChronoVault::rechargeEnergy() {
    return rechargeEnergy(MAX_ENERGY - energy_ > 0 ? MAX_ENERGY - energy_ : 1);
}

void ChronoVault::setExplorerAvailable(const std::string& type, bool available) {
    Explorer* e = findExplorer(type);
    if (!e) throw ExplorerUnavailableException("Choose a valid explorer type.");
    e->setAvailable(available);
}

std::vector<Mission> ChronoVault::searchMissions(const std::string& text, const std::string& status,
                                                 const std::string& explorerType) const {
    const std::string needle = toLower(text);
    return missions_.filter([&](const Mission& m) {
        if (!status.empty() && m.status() != status) return false;
        if (!explorerType.empty() && m.explorerType() != explorerType) return false;
        if (needle.empty()) return true;
        return toLower(m.name()).find(needle) != std::string::npos ||
               toLower(m.timeline()).find(needle) != std::string::npos ||
               std::to_string(m.id()) == needle;
    });
}

std::map<std::string, int> ChronoVault::countByStatus() const {
    std::map<std::string, int> counts;
    for (const auto& m : missions_.all()) ++counts[m.status()];
    return counts;
}
std::map<std::string, int> ChronoVault::countByExplorer() const {
    std::map<std::string, int> counts;
    for (const auto& m : missions_.all()) ++counts[m.explorerType()];
    return counts;
}
std::map<std::string, int> ChronoVault::countByTimeline() const {
    std::map<std::string, int> counts;
    for (const auto& m : missions_.all()) ++counts[m.timeline()];
    return counts;
}
int ChronoVault::energyWithStatus(const std::string& status) const {
    return std::accumulate(missions_.all().begin(), missions_.all().end(), 0,
                           [&](int sum, const Mission& m) { return m.status() == status ? sum + m.energy() : sum; });
}

// ---------------------------------------------------------------------------
// FILE HANDLING (std::ofstream / std::ifstream + JSON text)
// ---------------------------------------------------------------------------
void ChronoVault::saveToFile(const std::string& path) const {
    json data;
    data["energy"] = energy_;
    data["nextId"] = nextId_;
    data["missions"] = json::array();
    for (const auto& m : missions_.all())
        data["missions"].push_back({{"id", m.id()}, {"name", m.name()}, {"timeline", m.timeline()},
                                    {"explorerType", m.explorerType()}, {"energy", m.energy()},
                                    {"status", m.status()}, {"result", m.result()}});
    data["explorers"] = json::array();
    for (const auto& e : explorers_)
        data["explorers"].push_back({{"type", e->type()}, {"available", e->isAvailable()}});

    std::filesystem::path p(path);
    if (p.has_parent_path()) std::filesystem::create_directories(p.parent_path());
    std::ofstream out(path);
    if (!out) throw ChronoVaultException("Could not open " + path + " for writing.");
    out << data.dump(2);
    if (!out) throw ChronoVaultException("Could not write to " + path + ".");
}

bool ChronoVault::loadFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;   // no file yet: start with an empty vault
    json data;
    try {
        data = json::parse(in);
        int energy = data.at("energy").get<int>();
        int nextId = data.at("nextId").get<int>();
        std::vector<Mission> loaded;
        for (const auto& j : data.at("missions"))
            loaded.emplace_back(j.at("id").get<int>(), j.at("name").get<std::string>(),
                                j.at("timeline").get<std::string>(), j.at("explorerType").get<std::string>(),
                                j.at("energy").get<int>(), j.at("status").get<std::string>(),
                                j.at("result").get<std::string>());
        // Only replace the current data after the whole file was read successfully.
        energy_ = std::clamp(energy, 0, MAX_ENERGY);
        nextId_ = nextId;
        missions_.clear();
        for (const auto& m : loaded) missions_.add(m);
        if (data.contains("explorers"))
            for (const auto& j : data["explorers"])
                if (Explorer* e = findExplorer(j.value("type", std::string{})))
                    e->setAvailable(j.value("available", true));
    } catch (const json::exception&) {
        throw ChronoVaultException("The data file " + path + " is damaged and could not be loaded.");
    }
    return true;
}

// ---------------------------------------------------------------------------
// FRIEND FUNCTION: a normal function that may read ChronoVault's private members.
// ---------------------------------------------------------------------------
std::string energyReport(const ChronoVault& vault) {
    int planned = vault.energyWithStatus("Planned");
    int spent = vault.energyWithStatus("Completed");
    int percent = vault.energy_ * 100 / ChronoVault::MAX_ENERGY;   // private member energy_
    std::ostringstream os;
    os << "Reserve " << vault.energy_ << "/" << ChronoVault::MAX_ENERGY << " CU (" << percent
       << "%) | Reserved for planned missions: " << planned << " CU | Spent on completed missions: "
       << spent << " CU";
    return os.str();
}
