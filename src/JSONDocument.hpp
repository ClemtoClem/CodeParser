#ifndef __JSON_DOCUMENT_HPP
#define __JSON_DOCUMENT_HPP

#include "Document.hpp"
#include "Node.hpp"
    
class JSONDocument final : public Document {
public:
    JSONDocument() : Document(DocumentType::JSON) {}

    bool decode(std::istream &is);
    std::string encode() const;
    
protected:
    std::shared_ptr<Node> parse(const std::string& value) override;
    std::string stringfy(std::shared_ptr<Node> node) const override;

private:
    // --- Aides pour l'encodage (Stringify) ---
    void stringfyNode(std::stringstream &ss, std::shared_ptr<Node> node, int indent, bool pretty) const;
    void stringfyObject(std::stringstream &ss, std::shared_ptr<ObjectNode> node, int indent, bool pretty) const;
    void stringfyArray(std::stringstream &ss, std::shared_ptr<ArrayNode> node, int indent, bool pretty) const;
    void stringfyString(std::stringstream &ss, std::shared_ptr<StringNode> node) const;
    void writeIndent(std::stringstream &ss, int indent, bool pretty) const;

    // --- Aides pour le décodage (Parse) ---
    std::shared_ptr<Node> parseNode(std::istream &is);
    std::shared_ptr<ObjectNode> parseObject(std::istream &is);
    std::shared_ptr<ArrayNode> parseArray(std::istream &is);
    std::shared_ptr<StringNode> parseString(std::istream &is);
    std::shared_ptr<Node> parseNumberOrLiteral(std::istream &is);
    void skipWhitespace(std::istream &is) const;
    char getNextChar(std::istream &is) const;
};

#endif // __JSON_DOCUMENT_HPP