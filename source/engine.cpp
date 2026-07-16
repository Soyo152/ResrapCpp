#include "engine.h"
#include <stdexcept>

GenerationEngine::GenerationEngine(const Grammar& g, unsigned int seed, int limit)
    : grammar(g), rng(seed), token_limit(limit) {}

void GenerationEngine::set_seed(unsigned int seed) {
    rng.seed(seed);
}

std::string GenerationEngine::generate(const std::string& start_rule) {
    current_tokens = 0;
    if (grammar.find(start_rule) == grammar.end()) return "[Error: Start rule not found]";
    return evaluate(grammar[start_rule]);
}

std::string GenerationEngine::evaluate(const std::shared_ptr<ASTNode>& node) {
    if (current_tokens >= token_limit || !node) return "";

    switch (node->type) {
        case NodeType::TERMINAL:
            current_tokens++;
            return node->value + " ";
        case NodeType::NON_TERMINAL:
            if (grammar.find(node->value) != grammar.end()) return evaluate(grammar[node->value]);
            return "[Missing Rule: " + node->value + "] ";
        case NodeType::SEQUENCE: {
            std::string res = "";
            for (auto& child : node->children) res += evaluate(child);
            return res;
        }
        case NodeType::CHOICE: {
            std::discrete_distribution<int> dist(node->weights.begin(), node->weights.end());
            return evaluate(node->children[dist(rng)]);
        }
        case NodeType::REPETITION: {
            std::string res = "";
            if (node->rep_op == '?') {
                if (std::bernoulli_distribution(0.5)(rng)) res += evaluate(node->children[0]);
            } else if (node->rep_op == '*' || node->rep_op == '+') {
                int loops = std::geometric_distribution<int>(0.4)(rng);
                if (node->rep_op == '+') res += evaluate(node->children[0]);
                for (int i = 0; i < loops && current_tokens < token_limit; ++i) res += evaluate(node->children[0]);
            } else if (node->rep_op == '^') {
                while (current_tokens < token_limit) res += evaluate(node->children[0]);
            }
            return res;
        }
    }
    return "";
}