// ---------------------------------------------------------------------------
// tests/test_chronovault.cpp -- simple unit tests (no external framework).
// Build target: ChronoVaultTests      Run: ctest  or  ./build/ChronoVaultTests
// ---------------------------------------------------------------------------
#include <cstdio>
#include <iostream>
#include <sstream>

#include "ChronoVault.h"

static int checks = 0, failures = 0;

#define CHECK(cond)                                                                   \
    do {                                                                              \
        ++checks;                                                                     \
        if (!(cond)) { ++failures; std::cout << "  FAILED line " << __LINE__ << ": " #cond "\n"; } \
    } while (0)

// Runs code that must throw exception type E.
#define CHECK_THROWS(E, code)                                                         \
    do {                                                                              \
        ++checks;                                                                     \
        bool caught = false;                                                          \
        try { code; } catch (const E&) { caught = true; } catch (...) {}              \
        if (!caught) { ++failures; std::cout << "  FAILED line " << __LINE__ << ": expected " #E "\n"; } \
    } while (0)

static void test(const char* name, void (*fn)()) {
    std::cout << "[test] " << name << "\n";
    fn();
}

void testStartState() {
    ChronoVault v;
    CHECK(v.energy() == 500);
    CHECK(v.missions().empty());
    CHECK(v.explorers().size() == 4);
}

void testCreateAndOverload() {
    ChronoVault v;
    Mission& a = v.createMission("Restore", "Steam Age", "Engineer", 80);
    CHECK(a.id() == 1 && a.status() == "Planned" && v.energy() == 420);
    Mission& b = v.createMission("Default energy", "Future City", "Guardian");   // overload
    CHECK(b.energy() == ChronoVault::DEFAULT_MISSION_ENERGY && v.energy() == 370);
}

void testExceptions() {
    ChronoVault v;
    CHECK_THROWS(InvalidMissionException, v.createMission("", "Steam Age", "Engineer", 50));
    CHECK_THROWS(InvalidMissionException, v.createMission("x", "Steam Age", "Engineer", 10));
    CHECK_THROWS(InvalidMissionException, v.createMission("x", "Steam Age", "Engineer", 250));
    CHECK_THROWS(ExplorerUnavailableException, v.createMission("x", "Steam Age", "Wizard", 50));
    v.createMission("a", "Steam Age", "Engineer", 200);
    v.createMission("b", "Steam Age", "Engineer", 200);
    CHECK_THROWS(InsufficientEnergyException, v.createMission("c", "Steam Age", "Engineer", 150));
    CHECK_THROWS(InvalidMissionException, v.launchMission(99));
    // all custom exceptions share one base class
    CHECK_THROWS(ChronoVaultException, v.launchMission(99));
}

void testLaunchPolymorphism() {
    ChronoVault v;
    v.createMission("h", "Ancient Library", "Historian", 50);
    v.createMission("s", "Lost Ocean", "Scientist", 100);
    v.launchMission(1);
    CHECK(v.missions()[0].result() == "Verified historical records");
    int before = v.energy();   // 350
    v.launchMission(2);
    CHECK(v.energy() == before + 20);   // Scientist refunds 20% of 100 CU
    CHECK(v.missions()[1].result().find("20 CU refunded") != std::string::npos);
    CHECK_THROWS(InvalidMissionException, v.launchMission(1));   // already launched
}

void testExplorerUnavailable() {
    ChronoVault v;
    v.setExplorerAvailable("Guardian", false);
    CHECK_THROWS(ExplorerUnavailableException, v.createMission("g", "Steam Age", "Guardian", 50));
    v.setExplorerAvailable("Guardian", true);
    CHECK(v.createMission("g", "Steam Age", "Guardian", 50).id() == 1);
}

void testEditCancelDuplicate() {
    ChronoVault v;
    v.createMission("Old", "Steam Age", "Engineer", 50);   // energy 450
    v.editMission(1, "New", "Future City", "Historian", 100);
    CHECK(v.missions()[0].name() == "New" && v.energy() == 400);
    v.createMission("Filler 1", "Steam Age", "Engineer", 200);   // energy 200
    v.createMission("Filler 2", "Steam Age", "Engineer", 200);   // energy 0
    CHECK_THROWS(InsufficientEnergyException, v.editMission(1, "New", "Future City", "Historian", 150));
    CHECK_THROWS(InsufficientEnergyException, v.duplicateMission(1));
    v.cancelMission(3);                                          // energy 200 again
    CHECK(v.missions()[2].status() == "Cancelled" && v.energy() == 200);
    v.duplicateMission(1);                                       // costs 100
    CHECK(v.missions().size() == 4 && v.missions()[3].name() == "New (Copy)" && v.energy() == 100);
    CHECK_THROWS(InvalidMissionException, v.launchMission(3));   // cancelled
    CHECK_THROWS(InvalidMissionException, v.editMission(3, "x", "Steam Age", "Engineer", 50));
    CHECK_THROWS(InvalidMissionException, v.cancelMission(3));   // already cancelled
}

void testRechargeOverloads() {
    ChronoVault v;
    CHECK_THROWS(InvalidMissionException, v.rechargeEnergy());   // already full
    v.createMission("a", "Steam Age", "Engineer", 200);
    CHECK(v.rechargeEnergy(50) == 50 && v.energy() == 350);
    CHECK(v.rechargeEnergy() == 150 && v.energy() == 500);
}

void testCopyConstructorAndStatic() {
    Mission::resetCounter();
    Mission a(7, "Original", "Lost Ocean", "Guardian", 60);
    CHECK(Mission::totalCreated() == 1);
    Mission copy(a);   // copy constructor
    CHECK(copy == a && copy.name() == "Original" && copy.energy() == 60);
    CHECK(Mission::totalCreated() == 1);   // plain copy does not count as a new mission
    Mission dup = a.duplicate(8);
    CHECK(dup.id() == 8 && dup.name() == "Original (Copy)" && !(dup == a));
    CHECK(Mission::totalCreated() == 2);
}

void testOperators() {
    Mission small(1, "s", "Steam Age", "Engineer", 30), big(2, "b", "Steam Age", "Engineer", 90);
    CHECK(small < big && !(big < small));
    std::ostringstream os;
    os << small;
    CHECK(os.str().find("Mission #1") != std::string::npos);
}

void testSearchAndStats() {
    ChronoVault v;
    v.createMission("Restore the Archive", "Ancient Library", "Historian", 50);
    v.createMission("Fix the Engine", "Steam Age", "Engineer", 70);
    v.createMission("Deep Dive", "Lost Ocean", "Scientist", 40);
    v.launchMission(2);
    CHECK(v.searchMissions("archive", "", "").size() == 1);   // case-insensitive text
    CHECK(v.searchMissions("", "Completed", "").size() == 1);
    CHECK(v.searchMissions("", "", "Scientist").size() == 1);
    CHECK(v.searchMissions("", "Planned", "Engineer").empty());
    auto byStatus = v.countByStatus();
    CHECK(byStatus["Planned"] == 2 && byStatus["Completed"] == 1);
    CHECK(v.countByExplorer()["Historian"] == 1);
    CHECK(v.energyWithStatus("Planned") == 90);
}

void testFriendReport() {
    ChronoVault v;
    v.createMission("a", "Steam Age", "Engineer", 100);
    std::string r = energyReport(v);   // friend function
    CHECK(r.find("400/500") != std::string::npos);
    CHECK(r.find("planned missions: 100") != std::string::npos);
}

void testFilePersistence() {
    const std::string path = "test_data_tmp.json";
    {
        ChronoVault v;
        v.createMission("Saved A", "Steam Age", "Engineer", 60);
        v.createMission("Saved B", "Lost Ocean", "Scientist", 100);
        v.launchMission(2);
        v.setExplorerAvailable("Guardian", false);
        v.saveToFile(path);
    }
    ChronoVault w;
    CHECK(w.loadFromFile(path));
    CHECK(w.missions().size() == 2);
    CHECK(w.missions()[1].status() == "Completed");
    CHECK(w.energy() == 500 - 60 - 100 + 20);
    CHECK_THROWS(ExplorerUnavailableException, w.createMission("g", "Steam Age", "Guardian", 50));
    CHECK(w.createMission("Next", "Steam Age", "Engineer", 50).id() == 3);   // ids continue
    CHECK(!w.loadFromFile("does_not_exist.json"));
    std::remove(path.c_str());
}

void testDamagedFile() {
    const std::string path = "test_bad_tmp.json";
    FILE* f = std::fopen(path.c_str(), "w");
    std::fputs("{ this is not json", f);
    std::fclose(f);
    ChronoVault v;
    CHECK_THROWS(ChronoVaultException, v.loadFromFile(path));
    std::remove(path.c_str());
}

void testRepositoryTemplate() {
    Repository<Mission> repo;
    repo.add(Mission(1, "a", "Steam Age", "Engineer", 30));
    repo.add(Mission(2, "b", "Steam Age", "Guardian", 90));
    CHECK(repo.size() == 2);
    CHECK(repo.findById(2) != nullptr && repo.findById(3) == nullptr);
    CHECK(repo.countIf([](const Mission& m) { return m.energy() > 50; }) == 1);
    CHECK(repo.filter([](const Mission& m) { return m.explorerType() == "Engineer"; }).size() == 1);
}

int main() {
    test("start state", testStartState);
    test("create + overloaded createMission", testCreateAndOverload);
    test("custom exceptions", testExceptions);
    test("launch + runtime polymorphism", testLaunchPolymorphism);
    test("explorer unavailable", testExplorerUnavailable);
    test("edit / cancel / duplicate", testEditCancelDuplicate);
    test("overloaded recharge", testRechargeOverloads);
    test("copy constructor + static counter", testCopyConstructorAndStatic);
    test("operator overloading", testOperators);
    test("search, filter and statistics (STL)", testSearchAndStats);
    test("friend function energyReport", testFriendReport);
    test("file save / load", testFilePersistence);
    test("damaged data file", testDamagedFile);
    test("Repository<T> template", testRepositoryTemplate);
    std::cout << "\n" << (checks - failures) << " of " << checks << " checks passed.\n";
    return failures == 0 ? 0 : 1;
}
