// Aidan Schiefer: CSCI471 Programming Project #4: Routing
#include "router.h"

// Regular expressions for each type of line (based off of suggestions)
const std::regex INTERFACE_REGEX(R"(\s*([a-zA-Z0-9]+)\s+(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})/(\d{1,2})\s*)");
const std::regex ROUTE_REGEX(R"(\s*(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})/(\d{1,2})\s+(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})\s*)");
const std::regex ADDRESS_REGEX(R"(\s*(\d{1,3}\.\d{1,3}\.\d{1,3}\.\d{1,3})\s*)");

// Largest valid prefix length
const int MAX_PREFIX_LENGTH = 32;

// Main method (input processing copied from previous assignments)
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
        std:: cout << "Usage: " << argv[0] << " -c [config file] -r [route table file] -i [input file] -o [output file] -d [debug level]" << std::endl;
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
}