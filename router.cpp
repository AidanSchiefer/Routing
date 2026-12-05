// Aidan Schiefer: CSCI471 Programming Project #4: Routing
#include "router.h"

// Regular expressions for each type of line (based off of suggestions)
const std::regex INTERFACE_REGEX(R"(\s*([a-zA-Z0-9]+)\s+(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})/(\d{1,2})\s*)");
const std::regex ROUTE_REGEX(R"(\s*(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})/(\d{1,2})\s+(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})\s*)");
const std::regex ADDRESS_REGEX(R"(\s*(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})\s*)");

// Largest valid prefix length
const int MAX_PREFIX_LENGTH = 32;

// ----- IP Address Helpers -----

// Convert a dotted decimal string to a 32-bit integer
bool parseIP(const std::string &text, uint32_t &address) {
    // Integer array to store the 4 octets in the address
    unsigned int octets[4];

    // Use sscanf to split the string address based on the regex
    if (sscanf(text.c_str(), "%u.%u.%u.%u", &octets[0], &octets[1], &octets[2], &octets[3]) != 4) {
        // Return false if there are more or less than 4 octets
        return false;
    }

    // Build out the address one octet at a time. Reject values over 255
    address = 0;
    for (int i = 0; i < 4; i++) {
        // If the value in the octet is greater than 255, return false
        if (octets[i] > 255) {
            return false;
        }
        // Shift the address value left 8 bits, then add the bits in the current octet to the address
        address = (address << 8) | octets[i];
    }

    // Everything completed successfully, return true
    return true;
}

// Convert a 32-bit integer to a dotted decimal string
std::string ipToString(uint32_t address) {
    // Print out the values of the IP address by shifting bits and extracting decimal values
    return std::to_string((address >> 24) & 0xFF) + "." + std::to_string((address >> 16) & 0xFF) + "." + std::to_string((address >> 8) & 0xFF) + "." + std::to_string(address & 0xFF);
}

// Convert a prefix length into a mask
uint32_t prefixToMask(int prefixLength) {
    // Shifting a 32-bit value by 32 is undefined, handle /0 
    if (prefixLength == 0) {
        return 0;
    }

    // Prefix is not /0, shift the value by 32 - prefixLength
    return 0xFFFFFFFFu << (MAX_PREFIX_LENGTH - prefixLength);
}


// ----- Route Methods -----

// Returns true if the address is inside the route's network
bool Route::containsAddress(uint32_t address) const {
    // Mask off the host bits and compare to the network address
    return (address & mask) == network;
}


// ----- RouteTable Methods -----

// Add a directly connected subnet
void RouteTable::addInterface(const std::string &name, uint32_t address, int prefixLength){
    // Create a Route instance, then populate its attributes
    Route route;
    route.mask = prefixToMask(prefixLength);
    route.network = address & route.mask;
    route.prefixLength = prefixLength;
    route.isDirect = true;
    route.nextHop = 0;
    route.interfaceName = name;
    routes.push_back(route);

    DEBUG << "Added interface " << name << " " << ipToString(route.network) << "/" << prefixLength << ENDL;
}

// Method to add a remote network
void RouteTable::addRoute(uint32_t network, int prefixLength, uint32_t nextHop) {
    // Create a route instance, then populate its attributes
    Route route;
    route.mask = prefixToMask(prefixLength);
    route.network = network & route.mask;
    route.prefixLength = prefixLength;
    route.isDirect = false;
    route.nextHop = nextHop;
    routes.push_back(route);

    DEBUG << "Added route " << ipToString(route.network) << "/" << prefixLength << " via " << ipToString(nextHop) << ENDL;
}

// Longest prefix match over whether the direct or remote routes
const Route* RouteTable::findBest(uint32_t address, bool wantDirect) const {
    // Create a tracker Route instance to hold the best route
    const Route* best = nullptr;

    // Loop through the routes vector
    for (const Route &route: routes) {
        // Skip the wrong kind of route and anything that doesn't match
        if (route.isDirect != wantDirect || !route.containsAddress(address)) {
            continue;
        }

        // Keep the route with the longest prefix
        if (best == nullptr || route.prefixLength > best->prefixLength) {
            best = &route;
        }
    }

    // Return the best route
    return best;
}

// Decide where a packet for the destination should go
bool RouteTable::lookup(uint32_t destination, std::string &interfaceName, uint32_t &nextHop) const {
    // Create a route instance to hold a direct route
    const Route* direct = findBest(destination, true);

    // Create a route instance to hold a remote route
    const Route* remote = findBest(destination, false);

    // A directly connected subnet wins out unless a remote route is more specific
    if (direct != nullptr && (remote == nullptr || direct->prefixLength >= remote->prefixLength)) {
        TRACE << "Destination " << ipToString(destination) << " is already connected" << ENDL;

        interfaceName = direct->interfaceName;
        nextHop = destination;
        return true;
    }

    // No route means that the destination is unreachable
    if (remote == nullptr) {
        TRACE << "No route for " << ipToString(destination) << ENDL;
        return false;
    }

    // The next hop must be on a directly connected subnet. The subnet tells us which interface to use
    const Route* hopSubnet = findBest(remote->nextHop, true);
    // Check to see if the hopSubnet is null
    if (hopSubnet == nullptr) {
        WARNING << "Next hop " << ipToString(remote->nextHop) << " is not on a connected subnet" << ENDL;
        return false;
    }

    // The interface is the hopSubnet interface name, and the next hop is the next hop for the remote route
    interfaceName = hopSubnet->interfaceName;
    nextHop = remote->nextHop;
    return true;
}

// Print out the whole table
// Note: outputs go to cerr so it does not interfere with any outputs to srdout
void RouteTable::printTable() const {
    // Loop through each route in the RouteTable
    for (const Route &route: routes) {
        // Print out the current routes IP address and subnet
        std::cerr << ipToString(route.network) << "/" << route.prefixLength;

        // Print whether the route is direct or remote
        if (route.isDirect) {
            std::cerr << " direct via " << route.interfaceName << std::endl;
        }
        else {
            std::cerr << " next hop " << ipToString(route.nextHop) << std::endl;
        }
    }
}

// ----- File Processing Helper Methods -----

// Returns true if the line is blank or a comment
bool isSkippable(const std::string &line) {
    // Extract the first piece that is not an empty character
    size_t first = line.find_first_not_of(" \t\r\n");

    // If the line is empty or a comment, it is skippable
    if (first == std::string::npos || line[first] == '#'){
        return true;
    }
    else {
        return false;
    }
}

// Read the interface configuration file into the route table
bool readInterface(const std::string &fileName, RouteTable &table) {
    // Open the configuration file
    std::ifstream file(fileName);

    // Check to make sure the file is openable
    if (!file.is_open()) {
        ERROR << "Unable to open interface configuration file: " << fileName << ENDL;
        return false;
    }

    // Create a string variable to hold the current file line and a match variable
    std::string line;
    std::smatch match;

    // Loop through each line of the file
    while (std::getline(file, line)) {
        // Check if the current line is skippable
        if (isSkippable(line)) {
            continue;
        }

        // Generate the line format: InterfaceName IPAddress/netmask
        uint32_t address = 0;
        int prefixLength = 0;

        // Set the prefix length if it matches the interface regex
        if (std::regex_match(line, match, INTERFACE_REGEX)) {
            prefixLength = std::stoi(match[3]);
        }

        // Check to see if the match is empty or if the prefix length does not fit the requirements
        if (match.empty() || prefixLength > MAX_PREFIX_LENGTH || !parseIP(match[2], address)) {
            WARNING << "Ignoring malformed interface line: " << line << ENDL;
            continue;
        }

        // Add the address to the table
        table.addInterface(match[1], address, prefixLength);
    }

    return true;
}

// Method to read the route table file into the route table class object
bool readRoutes(const std::string &fileName, RouteTable &table) {
    // Open the route table file
    std::ifstream file(fileName);

    // Check to make sure the file can be opened
    if (!file.is_open()) {
        ERROR << "Unable to open route table file: " << fileName << ENDL;
        return false; 
    }

    // Create a string variable to hold the current line and a match variable
    std::string line;
    std::smatch match;

    // Loop through each line of the file
    while (std::getline(file, line)) {
        // Check to see if the current line is skippable
        if (isSkippable(line)) {
            continue;
        }

        // Generate the line format: network/netmask nexthop
        uint32_t network = 0;
        uint32_t nextHop = 0;
        int prefixLength = 0;

        // Set the prefix length if it matched the route regex
        if (std::regex_match(line, match, ROUTE_REGEX)) {
            prefixLength = std::stoi(match[2]);
        }

        // If there is no match or the prefix length is greater than 32 or if the matches don't match the current network or the next hop, ignore
        if (match.empty() || prefixLength > MAX_PREFIX_LENGTH || !parseIP(match[1], network) || !parseIP(match[3], nextHop)) {
            WARNING << "Ignoring malformed route line: " << line << ENDL;
            continue;
        }

        // Add the route to the table
        table.addRoute(network, prefixLength, nextHop);
    }

    return true;
}

// Method that routes every destination in the input stream and print the result
void routePackets(std::istream &in, std::ostream &out, const RouteTable &table) {
    // Create string variable to read the input lines and a match variable
    std::string line;
    std::smatch match;

    // Loop through each line of the input
    while (std::getline(in, line)) {
        // Check to see if the current line is skippable
        if (isSkippable(line)) {
            continue;
        }

        // Create the line format: destination IP
        uint32_t destination = 0;

        // Check to see if the line doesn't match the address or the match doesn't match the destination
        if(!std::regex_match(line, match, ADDRESS_REGEX) || !parseIP(match[1], destination)) {
            WARNING << "Ignoring malformed destination line: " << line << ENDL;
            continue;
        }

        // Print the output with either its interface or unreachable state
        std::string interfaceName;
        uint32_t nextHop = 0;
        if (table.lookup(destination, interfaceName, nextHop)) {
            // Destination, interfaceName, and nextHop are valid, send it to the output
            out << ipToString(destination) << ": " << interfaceName << " -> " << ipToString(nextHop) << std::endl;
        }
        else {
            // Destination is unreachable, send it to the output
            out << ipToString(destination) << ": unreachable" << std::endl;
        }
    }
}

//----- Main method (input processing copied from previous assignments) -----

int main(int argc, char *argv[]) {
    // String to hold name of configuration file
    std::string configurationFile;

    // String to hold the route table file name
    std::string routeTableFile;

    // String to hold input file
    std::string inputFile;

    // String to hold output file
    std::string outputFile;

    // Process command line arguments
    int opt = 0;
    while ((opt = getopt(argc, argv, "c:r:i:o:d:")) != -1) {
        switch (opt){
            case 'c':
               configurationFile = optarg;
               break;
            case 'r':
                routeTableFile = optarg;
                break; 
            case 'i':
                inputFile = optarg;
                break;
            case 'o':
                outputFile = optarg;
                break;
            case 'd':
                LOG_LEVEL = atoi(optarg);
                break;
            default:
                std::cout << "Usage: " << argv[0] << " -c [config file] -r [route table file] -i [input file] -o [output file] -d [debug level]" << std::endl;
                exit(-1);
        }
    }

    // The configuration and route tables are required
    if (configurationFile.empty() || routeTableFile.empty()){
        std::cout << "Usage: " << argv[0] << " -c [config file] -r [route table file] -i [input file] -o [output file] -d [debug level]" << std::endl;
        exit(-1);
    }

    // fstream variables for reading and writing if -i and -o arguments are used
    std::ifstream readIn;
    std::ofstream writeOut;

    // Check if inputFile is empty. Read from stdin if so
    if (inputFile.empty()) {
        TRACE << "No -i argument added, reading from stdin" << ENDL;
    }
    else {
        TRACE << "Input file provided, reading from file: " << inputFile << ENDL;

        // Open the input file the file
        readIn.open(inputFile);

        // Check if the open failed
        if (!readIn.is_open()) {
            ERROR << "Unable to open input file: " << inputFile << ENDL;
            exit(-1);
        }
    }


    // Check if output file is empty. Write to stdout if so
    if (outputFile.empty()){
        TRACE << "No -o argument added, writing to stdout" << ENDL;
    }
    else {
        TRACE << "Output file provided, writing to file: " << outputFile << ENDL;

        // Open the output file
        writeOut.open(outputFile);

        // Check if the open failed
        if (!writeOut.is_open()) {
            ERROR << "Unable to open output file: " << outputFile << ENDL;
            exit(-1);
        }
    }

    // Build the route table from the two configuration files
    RouteTable table;

    // If the interface configuration and route table cannot be read, exit the program
    if (!readInterface(configurationFile, table) || !readRoutes(routeTableFile, table)) {
        ERROR << "Error in configuration or route table" << ENDL;
        exit(-1);
    }

    // If the log level is greater than 4, print the route table
    if (LOG_LEVEL > 4) {
        table.printTable();
    }

    // Pick which output streams to use
    std::istream* in = NULL;
    if (inputFile.empty()) {
        // Input file wasn't provided, read from cin
        in = &std::cin;
    }
    else {
        // Input file provided, read from file
        in = &readIn;
    }

    std::ostream* out = NULL;
    if (outputFile.empty()){
        // Output file wasn't provided, write to cout
        out = &std::cout;
    }
    else {
        // Output file provided, write to file
        out = &writeOut;
    }

    // Route the packets
    routePackets(*in, *out, table);

    return 0;
}