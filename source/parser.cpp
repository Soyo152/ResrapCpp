#include "parser.h"
#include <stdexcept>
#include <cctype>

ABNFParser::ABNFParser(const std::string& input) : src(input) {}

void ABNFParser::skip_whitespace() {
    while (pos < src.size() && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\n' || src[pos] == '\r')) {
        pos++;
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