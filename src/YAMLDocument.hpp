#ifndef __YAML_DOCUMENT_HPP
#define __YAML_DOCUMENT_HPP

#include "Document.hpp"
#include "Node.hpp"
    
class YAMLDocument final : public Document {
public:
    YAMLDocument() : Document(DocumentType::YAML) {}

    bool decode(std::istream &is);
    std::string encode() const;

protected:
    std::shared_ptr<Node> parse(const std::string& value) override;
    std::string stringfy(std::shared_ptr<Node> node) const override;
};

#endif // __YAML_DOCUMENT_HPP