#ifndef __XML_DOCUMENT_HPP
#define __XML_DOCUMENT_HPP

#include "Document.hpp"
#include "Node.hpp"
    
class XMLDocument final : public Document {
public:
    XMLDocument() : Document(DocumentType::XML) {}

    bool decode(std::istream &is);
    std::string encode() const;

protected:
    std::shared_ptr<Node> parse(const std::string& value) override;
    std::string stringfy(std::shared_ptr<Node> node) const override;
};

#endif // __XML_DOCUMENT_HPP