#pragma once
// ---------------------------------------------------------------------------
// ChronoVault.h  --  class declarations (END-SEMESTER VERSION)
//
// Classes in this file:
//   Explorer (abstract) -> Historian, Engineer, Guardian, Scientist
//   Mission             (stores one mission; copy constructor, static counter)
//   ChronoVault         (owns the explorers and the mission repository)
// ---------------------------------------------------------------------------
#include <iosfwd>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "Exceptions.h"
#include "Repository.h"

// ===========================================================================
// ABSTRACTION: Explorer is an ABSTRACT CLASS.
// It has pure virtual functions (= 0), so an Explorer object cannot be created
// directly. Every concrete explorer must provide its own type(), action(),
// specialAbility() and energyRefund(). This is the common "interface".
// ===========================================================================
class Explorer {
protected:
    std::string name_;
    bool available_ = true;   // an explorer can be put "on leave"

public:
    explicit Explorer(std::string name) : name_(std::move(name)) {}
    virtual ~Explorer() = default;   // virtual destructor: safe delete through Explorer*

    std::string name() const { return name_; }
    bool isAvailable() const { return available_; }
    void setAvailable(bool value) { available_ = value; }

    // Pure virtual functions -> runtime polymorphism through Explorer pointers.
    virtual std::string type() const = 0;
    virtual std::string action() const = 0;
    virtual std::string specialAbility() const = 0;
    virtual int energyRefund(int allocatedEnergy) const = 0;   // CU returned after a launch
};

class Historian : public Explorer {
public:
    using Explorer::Explorer;
    std::string type() const override { return "Historian"; }
    std::string action() const override { return "Verified historical records"; }
    std::string specialAbility() const override { return "Cross-checks archives; no energy bonus"; }
    int energyRefund(int) const override { return 0; }
};

class Engineer : public Explorer {
public:
    using Explorer::Explorer;
    std::string type() const override { return "Engineer"; }
    std::string action() const override { return "Repaired timeline equipment"; }
    std::string specialAbility() const override { return "Repairs equipment; no energy bonus"; }
    int energyRefund(int) const override { return 0; }
};

class Guardian : public Explorer {
public:
    using Explorer::Explorer;
    std::string type() const override { return "Guardian"; }
    std::string action() const override { return "Protected the timeline"; }
    std::string specialAbility() const override { return "Shields the timeline; no energy bonus"; }
    int energyRefund(int) const override { return 0; }
};

// NEW explorer type with distinct behaviour: a Scientist recovers 20% of the
// mission energy after a successful launch.
class Scientist : public Explorer {
public:
    using Explorer::Explorer;
    std::string type() const override { return "Scientist"; }
    std::string action() const override { return "Analysed temporal anomalies"; }
    std::string specialAbility() const override { return "Recovers 20% of mission energy after launch"; }
    int energyRefund(int allocatedEnergy) const override { return allocatedEnergy / 5; }
};

// ===========================================================================
// Mission: one temporal operation.
// ===========================================================================
class Mission {
private:
    int id_;
    std::string name_, timeline_, explorerType_, status_, result_;
    int energy_;

    static int totalCreated_;   // STATIC MEMBER: one value shared by all Mission objects

public:
    // CONSTRUCTOR OVERLOADING: two ways to build a Mission.
    // 1) a brand-new mission (status = Planned) - increases the static counter
    Mission(int id, std::string name, std::string timeline, std::string explorerType, int energy);
    // 2) restore a mission read from the data file (keeps its saved status/result)
    Mission(int id, std::string name, std::string timeline, std::string explorerType, int energy,
            std::string status, std::string result);
    // COPY CONSTRUCTOR (written by hand so it can be explained and demonstrated)
    Mission(const Mission& other);
    Mission& operator=(const Mission& other) = default;

    int id() const { return id_; }
    std::string name() const { return name_; }
    std::string timeline() const { return timeline_; }
    std::string explorerType() const { return explorerType_; }
    std::string status() const { return status_; }
    std::string result() const { return result_; }
    int energy() const { return energy_; }

    // FUNCTION OVERLOADING: same name, different parameter lists.
    void launch(const Explorer& explorer);                   // normal launch
    void launch(const Explorer& explorer, int refundedCU);   // launch that also records a refund

    void edit(const std::string& name, const std::string& timeline,
              const std::string& explorerType, int energy);   // only for Planned missions
    void cancel();
    Mission duplicate(int newId) const;   // uses the copy constructor

    static int totalCreated() { return totalCreated_; }
    static void resetCounter() { totalCreated_ = 0; }

    // OPERATOR OVERLOADING (compile-time polymorphism)
    bool operator==(const Mission& other) const { return id_ == other.id_; }   // same id
    bool operator<(const Mission& other) const { return energy_ < other.energy_; }   // smaller energy
};

// Overloaded stream operator: lets a Mission be printed with std::cout << mission.
std::ostream& operator<<(std::ostream& os, const Mission& mission);

// ===========================================================================
// ChronoVault: the mission-control system.
// COMPOSITION: it owns the explorers (unique_ptr) and the Repository<Mission>.
// ===========================================================================
class ChronoVault {
private:
    int energy_ = MAX_ENERGY;
    int nextId_ = 1;
    Repository<Mission> missions_;                   // class template (see Repository.h)
    std::vector<std::unique_ptr<Explorer>> explorers_;

    Explorer* findExplorer(const std::string& type) const;
    void validateDetails(const std::string& name, const std::string& timeline, int energy) const;
    void checkExplorer(const std::string& type) const;   // throws ExplorerUnavailableException
    void addEnergy(int amount);                          // capped at MAX_ENERGY

public:
    static constexpr int MAX_ENERGY = 500;
    static constexpr int MIN_MISSION_ENERGY = 20;
    static constexpr int MAX_MISSION_ENERGY = 200;
    static constexpr int DEFAULT_MISSION_ENERGY = 50;

    ChronoVault();
    ~ChronoVault();
    ChronoVault(const ChronoVault&) = delete;
    ChronoVault& operator=(const ChronoVault&) = delete;

    int energy() const { return energy_; }
    const std::vector<Mission>& missions() const { return missions_.all(); }
    const std::vector<std::unique_ptr<Explorer>>& explorers() const { return explorers_; }

    // FUNCTION OVERLOADING: create a mission with an explicit or a default energy.
    Mission& createMission(const std::string& name, const std::string& timeline,
                           const std::string& type, int energy);
    Mission& createMission(const std::string& name, const std::string& timeline,
                           const std::string& type);   // uses DEFAULT_MISSION_ENERGY

    void editMission(int id, const std::string& name, const std::string& timeline,
                     const std::string& type, int energy);
    void launchMission(int id);
    void cancelMission(int id);
    Mission& duplicateMission(int id);

    // FUNCTION OVERLOADING (energy operations).
    int rechargeEnergy(int amount);   // add a chosen amount of CU
    int rechargeEnergy();             // refill the reserve completely

    void setExplorerAvailable(const std::string& type, bool available);

    // Search and filter (any argument may be empty = "do not filter").
    std::vector<Mission> searchMissions(const std::string& text, const std::string& status,
                                        const std::string& explorerType) const;

    // Statistics using std::map.
    std::map<std::string, int> countByStatus() const;
    std::map<std::string, int> countByExplorer() const;
    std::map<std::string, int> countByTimeline() const;
    int energyWithStatus(const std::string& status) const;

    // FILE HANDLING: persistence in a JSON text file.
    void saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);   // false when the file does not exist

    // FRIEND FUNCTION: not a member, but allowed to read the private energy data.
    friend std::string energyReport(const ChronoVault& vault);
};

std::string energyReport(const ChronoVault& vault);
