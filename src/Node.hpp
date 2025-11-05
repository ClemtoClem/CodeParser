#ifndef __NODE_HPP
#define __NODE_HPP

#include <cstdint>
#include <memory>
#include <string>
#include <sstream>
#include <vector>
#include <algorithm>
#include "LinkedMap.hpp"
#include "Document.hpp"

inline bool strToLong(const std::string &value, long &result) {
    char *endptr;
    result = std::strtol(value.c_str(), &endptr, 0);
    return *endptr == '\0';
}

inline bool strToULong(const std::string &value, unsigned long &result) {
    char *endptr;
    result = std::strtoul(value.c_str(), &endptr, 0);
    return *endptr == '\0';
}

enum class NodeType {
    NONE,
    ARRAY,
    OBJECT,
    STRING,
    BOOLEAN,
    S8,  U8,
    S16, U16,
    S32, U32,
    S64, U64,
    F32, F64
};

class Node: public std::enable_shared_from_this<Node> {
public:
    friend class Document;

    Node(NodeType type) : _type(type) {}
    virtual ~Node() {}

    NodeType getType() const { return _type; };

    std::string toString() {
        if (_doc)
            return _doc->stringfy(shared_from_this());
        return "<unlinked Node>";
    }

    virtual std::shared_ptr<Node> clone() const = 0;

    void setParent(std::shared_ptr<Node> parent) { _parent = parent; }
    std::shared_ptr<Node> getParent() const { return _parent; }

    // lier récursivement un nœud à un document
    virtual void link(std::shared_ptr<Document> doc) {
        _doc = doc;
    }
protected:
    NodeType _type;
    std::shared_ptr<Node> _parent;
    std::shared_ptr<Document> _doc;
};

class NoneNode: public Node {
public:
    static std::shared_ptr<NoneNode> Build() {
        return std::make_shared<NoneNode>();
    }
    NoneNode() : Node(NodeType::NONE) {}

    std::shared_ptr<Node> clone() const override {
        return std::make_shared<NoneNode>();
    }
};

template<typename T>
class ValueNode : public Node {
public:
    ValueNode(NodeType type, T value) : Node(type), _value(value) {}

    /*std::shared_ptr<Node> clone() const override {
        auto newNode = std::make_shared<ValueNode<T>>(_type, _value);
        return std::static_pointer_cast<Node>(std::make_shared<std::remove_reference_t<decltype(*this)>>(*this));
    }*/

    virtual bool parse(const std::string &value) = 0;

    T &getValue() { return _value; }
    const T &getValue() const { return _value; }
    void setValue(const T &newValue) { _value = newValue; }

protected:
    T _value;
};

class BoolNode final : public ValueNode<bool> {
public:
    static std::shared_ptr<BoolNode> Build(bool value = false) {
        return std::make_shared<BoolNode>(value);
    }
    BoolNode(bool value = false) : ValueNode(NodeType::BOOLEAN, value) {}
    bool parse(const std::string &value) override {
        std::string str = value;
        std::transform(str.begin(), str.end(), str.begin(), ::toupper);
        if (str == "TRUE") _value = true;
        else if (str == "FALSE") _value = false;
        else return false;
        return true;
    }

    std::shared_ptr<Node> clone() const override {
        return Build(_value);
    }
};

class StringNode final : public ValueNode<std::string> {
public:
    static std::shared_ptr<StringNode> Build(const std::string &value = "") {
        return std::make_shared<StringNode>(value);
    }
    StringNode(const std::string &value = "") : ValueNode(NodeType::STRING, value) {}
    bool parse(const std::string &value) {
        _value = value;
        return true;
    }
    std::shared_ptr<Node> clone() const override {
        return Build(_value);
    }
};


// (Macro pour générer les nœuds numériques pour la concision)
#define NUMERIC_NODE_IMPL(ClassName, Type, NodeTypeEnum, DefaultValue) \
class ClassName final : public ValueNode<Type> { \
public: \
    static std::shared_ptr<ClassName> Build(Type value = DefaultValue) { \
        return std::make_shared<ClassName>(value); \
    } \
    ClassName(Type value = DefaultValue) : ValueNode(NodeTypeEnum, value) {} \
    bool parse(const std::string &value) override { \
        long result; \
        if(!strToLong(value, result)) return false; \
        _value = static_cast<Type>(result); \
        return true; \
    } \
    std::shared_ptr<Node> clone() const override { return Build(_value); } \
};

#define UNUMERIC_NODE_IMPL(ClassName, Type, NodeTypeEnum, DefaultValue) \
class ClassName final : public ValueNode<Type> { \
public: \
    static std::shared_ptr<ClassName> Build(Type value = DefaultValue) { \
        return std::make_shared<ClassName>(value); \
    } \
    ClassName(Type value = DefaultValue) : ValueNode(NodeTypeEnum, value) {} \
    bool parse(const std::string &value) override { \
        unsigned long result; \
        if(!strToULong(value, result)) return false; \
        _value = static_cast<Type>(result); \
        return true; \
    } \
    std::shared_ptr<Node> clone() const override { return Build(_value); } \
};

#define FLOAT_NODE_IMPL(ClassName, Type, NodeTypeEnum, DefaultValue, parseFunc) \
class ClassName final : public ValueNode<Type> { \
public: \
    static std::shared_ptr<ClassName> Build(Type value = DefaultValue) { \
        return std::make_shared<ClassName>(value); \
    } \
    ClassName(Type value = DefaultValue) : ValueNode(NodeTypeEnum, value) {} \
    bool parse(const std::string &value) override { \
        try { _value = parseFunc(value); return true; } \
        catch (...) { return false; } \
    } \
    std::shared_ptr<Node> clone() const override { return Build(_value); } \
};

NUMERIC_NODE_IMPL(S8Node, int8_t, NodeType::S8, 0)
UNUMERIC_NODE_IMPL(U8Node, uint8_t, NodeType::U8, 0U)
NUMERIC_NODE_IMPL(S16Node, int16_t, NodeType::S16, 0)
UNUMERIC_NODE_IMPL(U16Node, uint16_t, NodeType::U16, 0U)
NUMERIC_NODE_IMPL(S32Node, int32_t, NodeType::S32, 0)
UNUMERIC_NODE_IMPL(U32Node, uint32_t, NodeType::U32, 0U)
NUMERIC_NODE_IMPL(S64Node, int64_t, NodeType::S64, 0)
UNUMERIC_NODE_IMPL(U64Node, uint64_t, NodeType::U64, 0U)
FLOAT_NODE_IMPL(F32Node, float, NodeType::F32, 0.0f, std::stof)
FLOAT_NODE_IMPL(F64Node, double, NodeType::F64, 0.0, std::stod)


class ArrayNode : public Node {
public:
    static std::shared_ptr<ArrayNode> Build() {
        return std::make_shared<ArrayNode>();
    }

    ArrayNode() : Node(NodeType::ARRAY) {}

    std::shared_ptr<Node> clone() const override;

    void link(std::shared_ptr<Document> doc) override;

    size_t getSize() const { return _array.size(); }

    const std::vector<std::shared_ptr<Node>>& getValues() const { return _array; }

    void resize(size_t n) { _array.resize(n); }

    std::shared_ptr<Node> pop();

    std::shared_ptr<ArrayNode> add(std::shared_ptr<Node> node);

    std::shared_ptr<Node> get(size_t index);

    std::shared_ptr<ArrayNode> set(size_t index, std::shared_ptr<Node> node);

    std::shared_ptr<ArrayNode> cut(size_t begin, size_t end);
    
    std::shared_ptr<ArrayNode> invert();

private:
    std::vector<std::shared_ptr<Node>> _array;
};


class ObjectNode : public Node {
public:
    static std::shared_ptr<ObjectNode> Build() {
        return std::make_shared<ObjectNode>();
    }

    ObjectNode() : Node(NodeType::OBJECT) {}

    std::shared_ptr<Node> clone() const override;

    void link(std::shared_ptr<Document> doc) override;

    const LinkedMap<std::string, std::shared_ptr<Node>>& getValues() const { return _map; }

    std::shared_ptr<ObjectNode> set(const std::string &key, std::shared_ptr<Node> value);

    std::shared_ptr<Node> get(const std::string &key) const;

    bool has(const std::string &key) const {
        return _map.count(key) > 0;
    }

    void remove(const std::string &key) {
        _map.erase(key);
    }


private:
    LinkedMap<std::string, std::shared_ptr<Node>> _map;
};

#endif // __NODE_HPP
