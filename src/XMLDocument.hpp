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

private:
    // --- Aides pour l'encodage (Stringify) ---
    void stringfyNode(std::stringstream &ss, const std::string& tagName, std::shared_ptr<Node> node, int indent, bool pretty) const;
    void stringfyAttributes(std::stringstream &ss, const std::shared_ptr<ObjectNode>& attributes) const;
    void writeIndent(std::stringstream &ss, int indent, bool pretty) const;

    // --- Aides pour le décodage (Parse) ---
    std::shared_ptr<ObjectNode> parseElement(std::istream &is, std::string& outTagName);
    std::shared_ptr<ObjectNode> parseAttributes(std::istream &is);
    void parseContent(std::istream &is, std::shared_ptr<ObjectNode> parent);
    void mergeChildNode(std::shared_ptr<ObjectNode> parent, const std::string& key, std::shared_ptr<Node> newNode);
    
    // Helpers de lecture
    std::string readName(std::istream &is);
    std::string readAttributeValue(std::istream &is);
    std::string readTextContent(std::istream &is);
    void skipWhitespace(std::istream &is) const;
    void skipComment(std::istream &is);
    char getNextChar(std::istream &is);

};

#endif // __XML_DOCUMENT_HPP