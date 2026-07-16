#pragma once
#include "parser.h"
#include <random>

class GenerationEngine {
private:
    Grammar grammar;
    std::mt19937 rng;
    int token_limit;
    int current_tokens = 0;
    std::string evaluate(const std::shared_ptr<ASTNode>& node);

public:
    GenerationEngine(const Grammar& g, unsigned int seed, int limit);
    void set_seed(unsigned int seed);
    std::string generate(const std::string& start_rule);
};