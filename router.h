// Header taken from Project 3 - Traceroute
#ifndef HEADER_H
#define HEADER_H 

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <regex>
#include <iostream>
#include <fstream>
#include <unistd.h>

//----- Logging lines taken from previous assignments -----
inline int LOG_LEVEL = 0;
#define TRACE   if (LOG_LEVEL > 5) { std::cout << "TRACE: "
#define DEBUG   if (LOG_LEVEL > 4) { std::cout << "DEBUG: "
#define INFO    if (LOG_LEVEL > 3) { std::cout << "INFO: "
#define WARNING if (LOG_LEVEL > 2) { std::cout << "WARNING: "
#define ERROR   if (LOG_LEVEL > 1) { std::cout << "ERROR: "
#define FATAL   if (LOG_LEVEL > 0) { std::cout << "FATAL: "
#define ENDL  " (" << __FILE__ << ":" << __LINE__ << ")" << std::endl; }

//----- IP Address helper method definitions -----

// Method that will convert a dotted decimal string to a 32-bit integer
// Returns false if any octet is greater than 255
bool parseIP(const std::string &text, uint32_t &address);

// Method that will convert a prefix length (0 - 32) into a mask
uint32_t prefixToMask(int prefixLength);

// Method to convert a 32-bit integer to a dotted decimal string
std::string ipToString(uint32_t address);

//----- A struct that represetnts one entry in the routing table -----
struct Route {
    // Network address (host bits cleared)
    uint32_t network;

    // Number of bits in the mask
    int prefixLength;

    // mask
    uint32_t mask;

    // True if a directly connected subnet
    bool isDirect;

    // Next hop router (unused for direct routes)
    uint32_t nextHop;

    // Interface name (only set for direct routes)
    std::string interfaceName;

    // Method that returns true if the given IP address is inside this route's network
    bool containsAddress(uint32_t address) const;
};


// ----- The routing table class -----

class RouteTable {
    public:
        // Method that adds a directly connected subnet, taken from the configuration
        void addInterface(const std::string &name, uint32_t address, int prefixLength);

        // Method that adds a remote network that is reachable through a next hop router
        void addRoute(uint32_t network, int prefixLength, uint32_t nextHop);

        // Method that finds the outging interface and next hop for a destination address
        // Returns false if the destination is unreachable
        bool lookup(uint32_t destination, std::string &interfaceName, uint32_t &nextHop) const;

        // Print out the whole table
        void printTable() const;

    private:
        // Method that finds the longest prefix match restricted to either the direct or remote routes
        // Returns nullptr if nothing matches
        const Route* findBest(uint32_t address, bool wantDirect) const;

        // Local array that hold Route struct instances
        std::vector<Route> routes;
};

#endif