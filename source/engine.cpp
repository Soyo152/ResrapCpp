#include "engine.h"
#include "config.h"
#include <stdexcept>

GenerationEngine::GenerationEngine(const Grammar& g)
    : grammar(g), rng(Config::random_seed) {}

void GenerationEngine::set_seed(unsigned int seed) {
    rng.seed(seed);
}

std::string GenerationEngine::generate(const std::string& start_rule) {
    auto it = grammar.find(start_rule);
    if (it == grammar.end()) return "[Error: Start rule not found]";
    if (it->second->min_cost > Config::token_limit) return "[Error: Token limit too low for start rule]";
    if (it->second->min_depth > Config::depth_limit) return "[Error: Depth limit too low for start rule]";
    return evaluate(grammar[start_rule], Config::token_limit);
}

std::string GenerationEngine::evaluate(const std::shared_ptr<ASTNode>& node, int token_budget) {
    switch (node->type) {
        case NodeType::TERMINAL:
            if (node->value == "{") current_depth++;
            else if (node->value == "}") current_depth--;
            return node->value + " ";
        case NodeType::NON_TERMINAL:
            if (grammar.find(node->value) != grammar.end()) return evaluate(grammar[node->value], token_budget);
            return "[Missing Rule: " + node->value + "] ";
        case NodeType::SEQUENCE: {
            std::vector<int> suffix_min_cost(node->children.size(), 0);
            for (int i = (int)node->children.size() - 2; i >= 0; i--) {
                suffix_min_cost[i] = suffix_min_cost[i + 1] + node->children[i + 1]->min_cost;
            }
            std::string res = "";
            for (size_t i = 0; i < node->children.size(); i++) {
                int future_cost = suffix_min_cost[i];
                int child_budget = token_budget - future_cost;

                std::string child_result = evaluate(node->children[i], child_budget);
                res += child_result;
                int consumed_tokens = (int)std::count(child_result.begin(), child_result.end(), ' ');
                token_budget -= consumed_tokens;
            }
            return res;
        }
        case NodeType::CHOICE: {
            std::vector<size_t> valid_choices;
            std::vector<double> valid_weights;

            for (size_t i = 0; i < node->children.size(); i++) {
                if (node->children[i]->min_cost <= token_budget && node->children[i]->min_depth <= Config::depth_limit - current_depth) {
                    valid_choices.push_back(i);
                    valid_weights.push_back(node->weights[i]);
                }
            }
            std::discrete_distribution<int> dist(valid_weights.begin(), valid_weights.end());
            return evaluate(node->children[valid_choices[dist(rng)]], token_budget);
        }
        case NodeType::REPETITION: {
            std::string res = "";
            int child_cost = node->children[0]->min_cost;
            int remaining_budget = token_budget;

            switch (node->rep_op) {
                case '+': {
                    std::string first_result = evaluate(node->children[0], token_budget);
                    res += first_result;
                    int consumed_tokens = (int)std::count(first_result.begin(), first_result.end(), ' ');
                    remaining_budget -= consumed_tokens;

                    while (remaining_budget >= child_cost) {
                        if (!std::bernoulli_distribution(0.5)(rng)) break;
                        std::string child_result = evaluate(node->children[0], remaining_budget);
                        res += child_result;
                        consumed_tokens = (int)std::count(child_result.begin(), child_result.end(), ' ');
                        remaining_budget -= consumed_tokens;
                    }
                    break;
                }
                case '*': {
                    while (remaining_budget >= child_cost) {
                        if (!std::bernoulli_distribution(0.5)(rng)) break;
                        std::string child_result = evaluate(node->children[0], remaining_budget);
                        res += child_result;
                        int consumed_tokens = (int)std::count(child_result.begin(), child_result.end(), ' ');
                        remaining_budget -= consumed_tokens;
                    }
                    break;
                }
                case '?': {
                    if (child_cost > remaining_budget) break;
                    if (std::bernoulli_distribution(0.5)(rng)) res += evaluate(node->children[0], remaining_budget);
                    break;
                }
                case '^': {
                    if (child_cost > remaining_budget) break;
                    while (remaining_budget >= child_cost) {
                        std::string child_result = evaluate(node->children[0], remaining_budget);
                        res += child_result;
                        int consumed_tokens = (int)std::count(child_result.begin(), child_result.end(), ' ');
                        remaining_budget -= consumed_tokens;
                    }
                    break;
                }
            }
            return res;
        }
    }
    return "";
}