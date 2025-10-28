#ifndef __INI_DOCUMENT_HPP
#define __INI_DOCUMENT_HPP

#include "Document.hpp"
#include "Node.hpp"
    
class INIDocument final : public Document {
public:
    INIDocument() : Document(DocumentType::INI) {}

    bool decode(std::istream &is);
    std::string encode() const;

protected:
    // Ces méthodes sont moins pertinentes pour INI, qui n'est pas un format
    // à valeur unique comme JSON, mais nous devons les implémenter.
    std::shared_ptr<Node> parse(const std::string& value) override;
    std::string stringfy(std::shared_ptr<Node> node) const override;

private:
    // Fonctions utilitaires pour le parsing
    std::string trim(const std::string& str) const;
    std::shared_ptr<Node> parseValue(const std::string& value) const;
    
    // Fonction utilitaire pour la sérialisation
    void stringfyValue(std::stringstream& ss, std::shared_ptr<Node> node) const;
};

#endif // __INI_DOCUMENT_HPP