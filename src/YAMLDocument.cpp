#include "YAMLDocument.hpp"
#include <iostream>

bool YAMLDocument::decode(std::istream &is) {
    std::cerr << "YAMLDocument::decode n'est pas implémenté." << std::endl;
    return false;
}

std::string YAMLDocument::encode() const {
    std::stringstream ss;
    std::cerr << "YAMLDocument::encode n'est pas implémenté." << std::endl;
    if (getRoot()) {
        ss << "# Encodage YAML non supporté\n";
        ss << "root: ...\n";
    }
    return ss.str();
}

std::shared_ptr<Node> YAMLDocument::parse(const std::string& value) {
    std::cerr << "YAMLDocument::parse n'est pas implémenté." << std::endl;
    return nullptr;
}

std::string YAMLDocument::stringfy(std::shared_ptr<Node> node) const {
    std::cerr << "YAMLDocument::stringfy n'est pas implémenté." << std::endl;
    return "unsupported: yaml";
}