#include "Node.hpp"
#include "Document.hpp"

// ===================================================================
// ArrayNode
// ===================================================================

std::shared_ptr<Node> ArrayNode::clone() const {
    auto newArr = std::make_shared<ArrayNode>();
    for (const auto& child : _array) {
        newArr->add(child->clone());
    }
    return newArr;
}

void ArrayNode::link(std::shared_ptr<Document> doc) {
    Node::link(doc);
    for (auto& child : _array) {
        if (child) child->link(doc);
    }
}

std::shared_ptr<Node> ArrayNode::pop() {
    if (_array.empty()) return nullptr;
    auto last = _array.back();
    _array.pop_back();
    return last;
}

std::shared_ptr<ArrayNode> ArrayNode::add(std::shared_ptr<Node> node) {
    node->setParent(shared_from_this());
    if (_doc) node->link(_doc);
    _array.push_back(node);
    return std::dynamic_pointer_cast<ArrayNode>(shared_from_this());
}

std::shared_ptr<Node> ArrayNode::get(size_t index) {
    if (_array.empty() || index >= _array.size()) return nullptr;
    return _array[index];
}

std::shared_ptr<ArrayNode> ArrayNode::set(size_t index, std::shared_ptr<Node> node) {
    if (index < _array.size()) {
        node->setParent(shared_from_this());
        if (_doc) node->link(_doc);
        _array[index] = node;
    }
    return std::dynamic_pointer_cast<ArrayNode>(shared_from_this());
}

std::shared_ptr<ArrayNode> ArrayNode::cut(size_t begin, size_t end) {
    auto result = std::make_shared<ArrayNode>();
    if (begin >= end || begin >= _array.size()) return result;

    end = std::min(end, _array.size());
    for (size_t i = begin; i < end; i++) {
        result->add(_array[i]);
    }
    return result;
}

std::shared_ptr<ArrayNode> ArrayNode::invert() {
    auto result = std::make_shared<ArrayNode>();
    for (size_t i = _array.size(); i > 0; i--) {
        result->add(_array[i-1]);
    }
    return result;
}

// ===================================================================
// ObjevtNode
// ===================================================================

std::shared_ptr<Node> ObjectNode::clone() const {
    auto newObj = std::make_shared<ObjectNode>();
    for (const auto& pair : _map) {
        newObj->set(pair.first, pair.second->clone());
    }
    return newObj;
}

void ObjectNode::link(std::shared_ptr<Document> doc) {
    Node::link(doc);
    for (auto& pair : _map) {
        if (pair.second) pair.second->link(doc);
    }
}

std::shared_ptr<ObjectNode> ObjectNode::set(const std::string &key, std::shared_ptr<Node> value) {
    value->setParent(shared_from_this());
    if (_doc) value->link(_doc);
    _map[key] = value;
    return std::dynamic_pointer_cast<ObjectNode>(shared_from_this());
}

std::shared_ptr<Node> ObjectNode::get(const std::string &key) const {
    auto it = _map.find(key);
    return (it != _map.end()) ? it->second : nullptr;
}