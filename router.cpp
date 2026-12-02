// Aidan Schiefer: CSCI471 Programming Project #4: Routing
#include "router.h"

// Main method (input processing copied from previous assignments)
int main(int argc, char *argv[]){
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
    while ((opt = getopt(argc, argv, "c:r:i:o:d:")) != -1){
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
}