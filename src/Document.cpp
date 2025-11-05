#include "LinkedMap.hpp"
#include "Document.hpp"
#include "Node.hpp"

bool Document::decodeStr(const std::string &content) {
    std::istringstream ss(content);
    return decode(ss);
}

bool Document::load(const std::string &filename) {
    std::ifstream is(filename.c_str());
    if (is.is_open())
        return decode(is);
    return false;
}

bool Document::save(const std::string &filename) const {
    std::ofstream os(filename.c_str());
    if (os.is_open()) {
        std::string str = encode();
        os << str;
        return !str.empty();
    }
    return false;
}

void Document::setRoot(std::shared_ptr<ObjectNode> node) {
    _root = node;
    if (_root) {
        // Lie récursivement tous les nœuds à ce document
        _root->link(shared_from_this());
    }
}