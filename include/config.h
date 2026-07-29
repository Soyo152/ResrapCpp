#pragma once
#include <string>

class Config {
public:
    Config() = delete;
    
    static bool parse_args(int argc, char* argv[]);
    static void print_help();
    static void print_config();
    
    static int token_limit;
    static int depth_limit;
    static unsigned int random_seed;
    static std::string grammar_file;
    static std::string output_file;
    static bool verbose;
    static int sample_count;
    
private:
    static void set_defaults();
};