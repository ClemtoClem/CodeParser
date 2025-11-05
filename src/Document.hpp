#ifndef __DOCUMENT_HPP
#define __DOCUMENT_HPP

#include <string>
#include <fstream>
#include <sstream>
#include <memory>

enum class DocumentType {
    INI,
    YAML,
    JSON,
    XML,
};

class Node;
class ObjectNode;

class Document : public std::enable_shared_from_this<Document> {
public:
    friend class Node;

    Document(DocumentType type) : _type(type), _root(nullptr) {}

    virtual ~Document() {}

    DocumentType getType() const { return _type; }

    virtual bool decode(std::istream &is) = 0;
    virtual std::string encode() const = 0;

    bool decodeStr(const std::string &content);

    bool load(const std::string &filename);

    bool save(const std::string &filename) const;
    
    std::shared_ptr<ObjectNode> getRoot() const { return _root; };

    void setRoot(std::shared_ptr<ObjectNode> node);

    void clear() { _root = nullptr; };

protected:
    virtual std::shared_ptr<Node> parse(const std::string& value) = 0;
    virtual std::string stringfy(std::shared_ptr<Node> node) const = 0;

private:
    DocumentType _type;
    std::shared_ptr<ObjectNode> _root;
};

#endif // __DOCUMENT_HPP