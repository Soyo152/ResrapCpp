#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include "parser.h"
#include "engine.h"

std::string read_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        throw std::runtime_error("failed to open file: " + path);
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <abnf_file> <seed>" << std::endl;
        return 1;
    }

    std::string abnf_text = read_file(argv[1]);
    int seed = std::atoi(argv[2]);


    ABNFParser parser(abnf_text);
    Grammar grammar = parser.parse();
    GenerationEngine engine(grammar, seed, 50);

    std::cout << "Generated code: " << engine.generate("program") << std::endl;
    return 0;
}