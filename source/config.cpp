#include "Config.h"
#include <iostream>
#include <cstring>
#include <random>

int Config::token_limit = 100;
int Config::depth_limit = 3;
unsigned int Config::random_seed = 0;
std::string Config::grammar_file = "";
std::string Config::output_file = "";
bool Config::verbose = false;
int Config::sample_count = 1;

void Config::set_defaults() {
    token_limit = 100;
    depth_limit = 3;
    random_seed = std::random_device{}();
    grammar_file = "";
    output_file = "";
    verbose = false;
    sample_count = 1;
}

bool Config::parse_args(int argc, char* argv[]) {
    set_defaults();

    if (argc < 2) {
        print_help();
        return false;
    }
    
    grammar_file = argv[1];

    for (int i = 2; i < argc; i++) {
        std::string arg = argv[i];
        
        if (arg == "-h" || arg == "--help") {
            print_help();
            return false;
        }
        else if (arg == "-t" || arg == "--tokens") {
            if (i + 1 < argc) {
                token_limit = std::stoi(argv[++i]);
            }
        }
        else if (arg == "-d" || arg == "--depth") {
            if (i + 1 < argc) {
                depth_limit = std::stoi(argv[++i]);
            }
        }
        else if (arg == "-s" || arg == "--seed") {
            if (i + 1 < argc) {
                random_seed = std::stoul(argv[++i]);
            }
        }
        else if (arg == "-o" || arg == "--output") {
            if (i + 1 < argc) {
                output_file = argv[++i];
            }
        }
        else if (arg == "-n" || arg == "--samples") {
            if (i + 1 < argc) {
                sample_count = std::stoi(argv[++i]);
            }
        }
        else if (arg == "-v" || arg == "--verbose") {
            verbose = true;
        }
        else {
            std::cerr << "Unknown argument: " << arg << std::endl;
            print_help();
            return false;
        }
    }
    
    if (verbose) {
        print_config();
    }
    
    return true;
}

void Config::print_help() {
    std::cout << "Usage: resrap <grammar_file> [options]\n"
              << "Options:\n"
              << "  -h, --help           Show this help message\n"
              << "  -t, --tokens <n>     Token limit (default: " << token_limit << ")\n"
              << "  -d, --depth <n>      Nesting depth limit (default: " << depth_limit << ")\n"
              << "  -s, --seed <n>       Random seed (default: random)\n"
              << "  -o, --output <file>  Output file (default: stdout)\n"
              << "  -n, --samples <n>    Number of samples (default: " << sample_count << ")\n"
              << "  -v, --verbose        Verbose output\n";
}

void Config::print_config() {
    std::cout << "Token limit:   " << token_limit << "\n"
              << "Depth limit:   " << depth_limit << "\n"
              << "Random seed:   " << random_seed << "\n"
              << "Grammar file:  " << grammar_file << "\n"
              << "Output file:   " << (output_file.empty() ? "stdout" : output_file) << "\n"
              << "Sample count:  " << sample_count << "\n"
              << "Verbose:       " << (verbose ? "yes" : "no") << std::endl;
}