#include <iostream>
#include <string>
#include <fstream>
#include <sstream>
#include <cstdlib>
#include "parser.h"
#include "engine.h"
#include "config.h"

std::string read_file(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "[Error: Cannot open file '" << path << "']" << std::endl;
        return "";
    }
    std::stringstream buffer;
    buffer << file.rdbuf();
    return buffer.str();
}

void print_node_cost(const std::shared_ptr<ASTNode>& node, int depth = 0) {
    if (!node) return;
    
    std::string indent(depth * 2, ' ');
    
    switch (node->type) {
        case NodeType::TERMINAL:
            std::cout << indent << "TERMINAL: '" << node->value << "' [cost=" << node->min_cost << "]" << std::endl;
            break;
        case NodeType::NON_TERMINAL:
            std::cout << indent << "NON_TERMINAL: " << node->value << " [cost=" << node->min_cost << "]" << std::endl;
            break;
        case NodeType::CHOICE:
            std::cout << indent << "CHOICE [cost=" << node->min_cost << "]";
            if (!node->weights.empty()) {
                std::cout << " weights: ";
                for (size_t i = 0; i < node->weights.size(); i++) {
                    if (i > 0) std::cout << ", ";
                    std::cout << node->weights[i];
                }
            }
            std::cout << std::endl;
            break;
        case NodeType::SEQUENCE:
            std::cout << indent << "SEQUENCE [cost=" << node->min_cost << "]" << std::endl;
            break;
        case NodeType::REPETITION:
            std::cout << indent << "REPETITION '" << node->rep_op << "' [cost=" << node->min_cost << "]" << std::endl;
            break;
    }
    
    for (const auto& child : node->children) {
        print_node_cost(child, depth + 1);
    }
}

void print_grammar_costs(const Grammar& grammar) {
    for (const auto& kv_pair : grammar) {
        std::cout << "\nRule: " << kv_pair.first << " [cost=" << kv_pair.second->min_cost << "]" << std::endl;
        print_node_cost(kv_pair.second, 1);
    }
}

void print_node_depth(const std::shared_ptr<ASTNode>& node, int depth = 0) {
    if (!node) return;
    
    std::string indent(depth * 2, ' ');
    
    switch (node->type) {
        case NodeType::TERMINAL:
            std::cout << indent << "TERMINAL: '" << node->value << "' [depth=" << node->min_depth << "]" << std::endl;
            break;
        case NodeType::NON_TERMINAL:
            std::cout << indent << "NON_TERMINAL: " << node->value << " [depth=" << node->min_depth << "]" << std::endl;
            break;
        case NodeType::CHOICE:
            std::cout << indent << "CHOICE [depth=" << node->min_depth << "]";
            if (!node->weights.empty()) {
                std::cout << " weights: ";
                for (size_t i = 0; i < node->weights.size(); i++) {
                    if (i > 0) std::cout << ", ";
                    std::cout << node->weights[i];
                }
            }
            std::cout << std::endl;
            break;
        case NodeType::SEQUENCE:
            std::cout << indent << "SEQUENCE [depth=" << node->min_depth << "]" << std::endl;
            break;
        case NodeType::REPETITION:
            std::cout << indent << "REPETITION '" << node->rep_op << "' [depth=" << node->min_depth << "]" << std::endl;
            break;
    }
    
    for (const auto& child : node->children) {
        print_node_depth(child, depth + 1);
    }
}

void print_grammar_depths(const Grammar& grammar) {
    for (const auto& kv_pair : grammar) {
        std::cout << "\nRule: " << kv_pair.first << " [depth=" << kv_pair.second->min_depth << "]" << std::endl;
        print_node_depth(kv_pair.second, 1);
    }
}

int main(int argc, char* argv[]) {
    if (!Config::parse_args(argc, argv)) {
        return 1;
    }

    std::string abnf_text = read_file(Config::grammar_file);
    if (abnf_text.empty()) {
        std::cerr << "[Error: Grammar file is empty or could not be read]" << std::endl;
        return 1;
    }

    ABNFParser parser(abnf_text);
    Grammar grammar = parser.parse();
    ABNFParser::compute_min_cost(grammar);
    ABNFParser::compute_min_depth(grammar);
    //print_grammar_costs(grammar);
    //print_grammar_depths(grammar);
    GenerationEngine engine(grammar);

    std::cout << "Generated code:\n" << engine.generate("program") << std::endl;
    return 0;
}