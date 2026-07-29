#pragma once
#include "parser.h"
#include <random>

class GenerationEngine {
private:
    Grammar grammar;
    std::mt19937 rng;
    int current_tokens = 0;
    int current_depth = 0;
    std::string evaluate(const std::shared_ptr<ASTNode>& node, int token_budget);

public:
    GenerationEngine(const Grammar& g);
    void set_seed(unsigned int seed);
    std::string generate(const std::string& start_rule);
};