#pragma once
// ---------------------------------------------------------------------------
// Exceptions.h  --  CUSTOM EXCEPTION CLASSES
//
// All ChronoVault errors derive from one base class (which itself derives from
// std::runtime_error). The HTTP layer catches ChronoVaultException and turns
// the message into a clear error shown on the website.
// ---------------------------------------------------------------------------
#include <stdexcept>
#include <string>

// Base class for every ChronoVault-specific error.
class ChronoVaultException : public std::runtime_error {
public:
    explicit ChronoVaultException(const std::string& message) : std::runtime_error(message) {}
};

// Thrown when mission details are invalid (empty name, bad energy range, unknown id...).
class InvalidMissionException : public ChronoVaultException {
public:
    explicit InvalidMissionException(const std::string& message) : ChronoVaultException(message) {}
};

// Thrown when the energy reserve cannot pay for the requested operation.
class InsufficientEnergyException : public ChronoVaultException {
public:
    explicit InsufficientEnergyException(const std::string& message) : ChronoVaultException(message) {}
};

// Thrown when the chosen explorer type does not exist or is on leave.
class ExplorerUnavailableException : public ChronoVaultException {
public:
    explicit ExplorerUnavailableException(const std::string& message) : ChronoVaultException(message) {}
};
