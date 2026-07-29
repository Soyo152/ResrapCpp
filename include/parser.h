#pragma once
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>

enum class NodeType {
    TERMINAL, NON_TERMINAL, CHOICE, SEQUENCE, REPETITION
};

struct ASTNode {
    NodeType type;
    std::string value;
    std::vector<std::shared_ptr<ASTNode>> children;
    std::vector<double> weights;
    char rep_op = '\0';
    int min_cost = 0;
    int min_depth = 0;
};

using Grammar = std::unordered_map<std::string, std::shared_ptr<ASTNode>>;

class ABNFParser {
private:
    std::string src;
    size_t pos = 0;
    void skip_whitespace();
    bool match(char c);
    std::shared_ptr<ASTNode> parse_choice();
    std::shared_ptr<ASTNode> parse_sequence();
    std::shared_ptr<ASTNode> parse_factor();

public:
    ABNFParser(const std::string& input);
    Grammar parse();
    static void compute_min_cost(Grammar& grammar);
    static void compute_min_depth(Grammar& grammar);
};