#include "parser.h"
#include <stdexcept>
#include <cctype>
#include <unordered_set>
#include <iostream>

ABNFParser::ABNFParser(const std::string& input) : src(input) {}

void ABNFParser::skip_whitespace() {
    while (pos < src.size()) {
        if (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\r' || src[pos] == '\n') {
            pos++;
        }
        else if (pos + 1 < src.size() && src[pos] == '/' && src[pos + 1] == '/') {
            pos += 2;
            while (pos < src.size() && src[pos] != '\n' && src[pos] != '\r') {
                pos++;
            }
        }
        else {
            break;
        }
    }
}

bool ABNFParser::match(char c) {
    skip_whitespace();
    if (pos < src.size() && src[pos] == c) {
        pos++;
        return true;
    }
    return false;
}

Grammar ABNFParser::parse() {
    Grammar grammar;
    while (pos < src.size()) {
        skip_whitespace();
        if (pos >= src.size()) break;

        size_t start = pos;
        while (pos < src.size() && (std::isalnum(src[pos]) || src[pos] == '_')) pos++;
        std::string rule_name = src.substr(start, pos - start);
        if (rule_name.empty()) break;

        if (!match(':')) throw std::runtime_error("Expected ':' after rule: " + rule_name);
        auto expr = parse_choice();
        if (!match(';')) throw std::runtime_error("Expected ';' at end of rule: " + rule_name);

        grammar[rule_name] = expr;
    }
    return grammar;
}

std::shared_ptr<ASTNode> ABNFParser::parse_choice() {
    auto node = std::make_shared<ASTNode>();
    node->type = NodeType::CHOICE;
    do {
        auto seq_node = parse_sequence();
        node->children.push_back(seq_node);
        if (match('<')) {
            size_t start = pos;
            while (pos < src.size() && src[pos] != '>') pos++;
            double w = std::stod(src.substr(start, pos - start));
            match('>');
            node->weights.push_back(w);
        } else {
            node->weights.push_back(1.0);
        }
    } while (match('|'));

    return node->children.size() == 1 ? node->children[0] : node;
}

std::shared_ptr<ASTNode> ABNFParser::parse_sequence() {
    auto node = std::make_shared<ASTNode>();
    node->type = NodeType::SEQUENCE;
    while (true) {
        auto factor = parse_factor();
        if (!factor) break;
        node->children.push_back(factor);
    }
    return node->children.size() == 1 ? node->children[0] : node;
}

std::shared_ptr<ASTNode> ABNFParser::parse_factor() {
    skip_whitespace();
    if (pos >= src.size() || src[pos] == '|' || src[pos] == ';' || src[pos] == ')') return nullptr;

    std::shared_ptr<ASTNode> base_node;
    if (match('\'')) {
        size_t start = pos;
        while (pos < src.size() && src[pos] != '\'') pos++;
        base_node = std::make_shared<ASTNode>();
        base_node->type = NodeType::TERMINAL;
        base_node->value = src.substr(start, pos - start);
        match('\'');
    } else if (match('(')) {
        base_node = parse_choice();
        match(')');
    } else {
        size_t start = pos;
        while (pos < src.size() && (std::isalnum(src[pos]) || src[pos] == '_')) pos++;
        std::string name = src.substr(start, pos - start);
        if (name.empty()) return nullptr;
        base_node = std::make_shared<ASTNode>();
        base_node->type = NodeType::NON_TERMINAL;
        base_node->value = name;
    }

    skip_whitespace();
    if (pos < src.size() && (src[pos] == '+' || src[pos] == '*' || src[pos] == '?' || src[pos] == '^')) {
        auto rep_node = std::make_shared<ASTNode>();
        rep_node->type = NodeType::REPETITION;
        rep_node->rep_op = src[pos];
        rep_node->children.push_back(base_node);
        pos++;
        return rep_node;
    }
    return base_node;
}

static int compute_node_cost(const std::shared_ptr<ASTNode>& node, const Grammar& grammar) {
    if (!node) return 0;

    switch (node->type){
        case NodeType::TERMINAL:
            return 1;
        case NodeType::NON_TERMINAL: {
            auto it = grammar.find(node->value);
            if (it != grammar.end()) {
                return it->second->min_cost;
            }
            return 0;
        }
        case NodeType::CHOICE: {
            int min_cost = INT_MAX;
            for (const auto& child : node->children) {
                int cost = compute_node_cost(child, grammar);
                if (cost < min_cost) min_cost = cost;
            }
            return min_cost == INT_MAX ? 0 : min_cost;
        }
        case NodeType::SEQUENCE: {
            int total_cost = 0;
            for (const auto& child : node->children) {
                total_cost += compute_node_cost(child, grammar);
            }
            return total_cost;
        }
        case NodeType::REPETITION: {
            int child_cost = compute_node_cost(node->children[0], grammar);
            switch (node->rep_op) {
                case '+':
                    return child_cost;
                case '*':
                    return 0;
                case '?':
                    return 0;
                default:
                    return child_cost;
            }
        }
        default:
            return 0;
    }
}

static void update_node_cost(const std::shared_ptr<ASTNode>& node, const Grammar& grammar) {
    if (!node) return;
    
    switch (node->type) {
        case NodeType::TERMINAL:
            node->min_cost = 1;
            break;
        case NodeType::NON_TERMINAL: {
            auto it = grammar.find(node->value);
            if (it != grammar.end()) {
                node->min_cost = it->second->min_cost;
            }
            break;
        }
        case NodeType::CHOICE: {
            int min_cost = INT_MAX;
            for (const auto& child : node->children) {
                update_node_cost(child, grammar);
                int cost = child->min_cost;
                if (cost < min_cost) min_cost = cost;
            }
            node->min_cost = (min_cost == INT_MAX) ? 0 : min_cost;
            break;
        }
        case NodeType::SEQUENCE: {
            int total_cost = 0;
            for (const auto& child : node->children) {
                update_node_cost(child, grammar);
                total_cost += child->min_cost;
            }
            node->min_cost = total_cost;
            break;
        }
        case NodeType::REPETITION: {
            if (!node->children.empty()) {
                update_node_cost(node->children[0], grammar);
                int child_cost = node->children[0]->min_cost;
                
                switch (node->rep_op) {
                    case '+': node->min_cost = child_cost; break;
                    case '*': node->min_cost = 0; break;
                    case '?': node->min_cost = 0; break;
                    case '^': node->min_cost = 0; break;
                    default:  node->min_cost = child_cost; break;
                }
            }
            break;
        }
        default:
            break;
    }
}

void ABNFParser::compute_min_cost(Grammar& grammar) {
    bool changed = true;
    int max_iterations = 100;
    int iteration = 0;
    
    while (changed && iteration < max_iterations) {
        changed = false;
        iteration++;
        
        for (auto& kv_pair : grammar) {
            auto& node = kv_pair.second;
            int new_cost = compute_node_cost(node, grammar);
            if (new_cost != node->min_cost) {
                node->min_cost = new_cost;
                changed = true;
            }
        }
    }

    for (auto& kv_pair : grammar) {
        update_node_cost(kv_pair.second, grammar);
    }
}

static int compute_node_depth(const std::shared_ptr<ASTNode>& node, const Grammar& grammar) {
    if (!node) return 0;

    switch (node->type) {
        case NodeType::TERMINAL:
            return (node->value == "{") ? 1 : 0;
        case NodeType::NON_TERMINAL: {
            auto it = grammar.find(node->value);
            if (it != grammar.end()) {
                return it->second->min_depth;
            }
            return 0;
        }
        case NodeType::CHOICE: {
            int min_depth = INT_MAX;
            for (const auto& child : node->children) {
                int depth = compute_node_depth(child, grammar);
                if (depth < min_depth) min_depth = depth;
            }
            return min_depth == INT_MAX ? 0 : min_depth;
        }
        case NodeType::SEQUENCE: {
            int current_depth = 0;
            int max_depth = 0;

            for (const auto& child : node->children) {
                if (child->type == NodeType::TERMINAL && child->value == "{") {
                    current_depth++;
                    max_depth = std::max(max_depth, current_depth);
                } else if (child->type == NodeType::TERMINAL && child->value == "}") {
                    current_depth--;
                } else {
                    int child_depth = compute_node_depth(child, grammar);
                    max_depth = std::max(max_depth, current_depth + child_depth);
                }
            }
            return max_depth;
        }
        case NodeType::REPETITION: {
            int child_depth = compute_node_depth(node->children[0], grammar);
            switch (node->rep_op) {
                case '+': return child_depth;
                case '*': return 0;
                case '?': return 0;
                case '^': return child_depth;
                default:  return child_depth;
            }
        }
        default:
            return 0;
    }
}

static void update_node_depth(const std::shared_ptr<ASTNode>& node, const Grammar& grammar) {
    if (!node) return;
    
    switch (node->type) {
        case NodeType::TERMINAL:
            node->min_depth = (node->value == "{") ? 1 : 0;
            break;
            
        case NodeType::NON_TERMINAL: {
            auto it = grammar.find(node->value);
            if (it != grammar.end()) {
                node->min_depth = it->second->min_depth;
            }
            break;
        }
        
        case NodeType::CHOICE: {
            int min_depth = INT_MAX;
            for (const auto& child : node->children) {
                update_node_depth(child, grammar);
                if (child->min_depth < min_depth) {
                    min_depth = child->min_depth;
                }
            }
            node->min_depth = (min_depth == INT_MAX) ? 0 : min_depth;
            break;
        }
        
        case NodeType::SEQUENCE: {
            int current_depth = 0;
            int max_depth = 0;
            
            for (const auto& child : node->children) {
                update_node_depth(child, grammar);
                
                if (child->type == NodeType::TERMINAL && child->value == "{") {
                    current_depth++;
                    max_depth = std::max(max_depth, current_depth);
                } else if (child->type == NodeType::TERMINAL && child->value == "}") {
                    current_depth--;
                } else {
                    max_depth = std::max(max_depth, current_depth + child->min_depth);
                }
            }
            node->min_depth = max_depth;
            break;
        }
        
        case NodeType::REPETITION: {
            if (!node->children.empty()) {
                update_node_depth(node->children[0], grammar);
                int child_depth = node->children[0]->min_depth;
                switch (node->rep_op) {
                    case '+': node->min_depth = child_depth; break;
                    case '*': node->min_depth = 0; break;
                    case '?': node->min_depth = 0; break;
                    case '^': node->min_depth = child_depth; break;
                    default:  node->min_depth = child_depth; break;
                }
            }
            break;
        }
    }
}

void ABNFParser::compute_min_depth(Grammar& grammar) {
    bool changed = true;
    int max_iterations = 100;
    int iteration = 0;

    while (changed && iteration < max_iterations) {
        changed = false;
        iteration++;

        for (auto& kv_pair : grammar) {
            auto& node = kv_pair.second;
            int new_depth = compute_node_depth(node, grammar);
            if (new_depth != node->min_depth) {
                node->min_depth = new_depth;
                changed = true;
            }
        }
    }

    for (auto& kv_pair : grammar) {
        update_node_depth(kv_pair.second, grammar);
    }
}