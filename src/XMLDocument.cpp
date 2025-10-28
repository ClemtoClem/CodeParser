#include "XMLDocument.hpp"
#include <iostream>

bool XMLDocument::decode(std::istream &is) {
    std::cerr << "XMLDocument::decode n'est pas implémenté." << std::endl;
    return false;
}

std::string XMLDocument::encode() const {
    std::stringstream ss;
    std::cerr << "XMLDocument::encode n'est pas implémenté." << std::endl;
    // STUB
    if (getRoot()) {
        ss << "<?xml version=\"1.0\"?>\n";
        ss << "<root>...encodage non supporté...</root>\n";
    }
    return ss.str();
}

std::shared_ptr<Node> XMLDocument::parse(const std::string& value) {
    std::cerr << "XMLDocument::parse n'est pas implémenté." << std::endl;
    return nullptr;
}

std::string XMLDocument::stringfy(std::shared_ptr<Node> node) const {
    std::cerr << "XMLDocument::stringfy n'est pas implémenté." << std::endl;
    return "<unsupported_xml/>";
}