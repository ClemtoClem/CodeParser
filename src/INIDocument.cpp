#include "INIDocument.hpp"
#include <string>
#include <iostream>
#include <stdexcept>
#include <algorithm>

// ===================================================================
// Utilitaires privés
// ===================================================================

// Enlève les espaces blancs au début et à la fin
std::string INIDocument::trim(const std::string& str) const {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (std::string::npos == first) {
        return str;
    }
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, (last - first + 1));
}

// Tente de deviner le type de la valeur
std::shared_ptr<Node> INIDocument::parseValue(const std::string& value) const {
    // Tester bool
    std::string upper_val = value;
    std::transform(upper_val.begin(), upper_val.end(), upper_val.begin(), ::toupper);
    if (upper_val == "TRUE") return BoolNode::Build(true);
    if (upper_val == "FALSE") return BoolNode::Build(false);

    // Tester nombre (simplifié : on utilise S64 ou F64)
    char* endptr;
    long lval = std::strtol(value.c_str(), &endptr, 10);
    if (*endptr == '\0') {
        return S64Node::Build(lval);
    }
    
    double dval = std::strtod(value.c_str(), &endptr);
    if (*endptr == '\0') {
        return F64Node::Build(dval);
    }

    // Par défaut, c'est une chaîne
    return StringNode::Build(value);
}

// Convertit un nœud en sa valeur INI
void INIDocument::stringfyValue(std::stringstream& ss, std::shared_ptr<Node> node) const {
    switch (node->getType()) {
        case NodeType::BOOLEAN:
            ss << (std::dynamic_pointer_cast<BoolNode>(node)->getValue() ? "true" : "false");
            break;
        case NodeType::STRING:
            ss << std::dynamic_pointer_cast<StringNode>(node)->getValue();
            break;
        case NodeType::S8:  ss << static_cast<int>(std::dynamic_pointer_cast<S8Node>(node)->getValue()); break;
        case NodeType::U8:  ss << static_cast<unsigned int>(std::dynamic_pointer_cast<U8Node>(node)->getValue()); break;
        case NodeType::S16: ss << std::dynamic_pointer_cast<S16Node>(node)->getValue(); break;
        case NodeType::U16: ss << std::dynamic_pointer_cast<U16Node>(node)->getValue(); break;
        case NodeType::S32: ss << std::dynamic_pointer_cast<S32Node>(node)->getValue(); break;
        case NodeType::U32: ss << std::dynamic_pointer_cast<U32Node>(node)->getValue(); break;
        case NodeType::S64: ss << std::dynamic_pointer_cast<S64Node>(node)->getValue(); break;
        case NodeType::U64: ss << std::dynamic_pointer_cast<U64Node>(node)->getValue(); break;
        case NodeType::F32: ss << std::dynamic_pointer_cast<F32Node>(node)->getValue(); break;
        case NodeType::F64: ss << std::dynamic_pointer_cast<F64Node>(node)->getValue(); break;
        case NodeType::NONE:
            ss << "null"; // "null" n'est pas standard INI, mais cohérent
            break;
        default:
            ss << "<unsupported>"; // Les Arrays/Objects ne sont pas des valeurs INI
    }
}

// ===================================================================
// API Publique (implémentation des virtuelles)
// ===================================================================

bool INIDocument::decode(std::istream &is) {
    auto root = ObjectNode::Build();
    setRoot(root); // Lie le document
    
    std::shared_ptr<ObjectNode> currentSection = root;
    std::string line;
    
    while (std::getline(is, line)) {
        line = trim(line);
        if (line.empty() || line[0] == ';' || line[0] == '#') {
            continue; // Ligne vide ou commentaire
        }

        if (line[0] == '[' && line.back() == ']') {
            // C'est une section
            std::string sectionName = line.substr(1, line.length() - 2);
            sectionName = trim(sectionName);
            
            // Crée une nouvelle section (ObjectNode)
            auto newSection = ObjectNode::Build();
            root->set(sectionName, newSection);
            currentSection = newSection; // C'est maintenant la section active
            
        } else {
            // C'est une clé-valeur
            size_t eqPos = line.find('=');
            if (eqPos == std::string::npos) continue; // Ligne malformée
            
            std::string key = trim(line.substr(0, eqPos));
            std::string value = trim(line.substr(eqPos + 1));
            
            // Si nous sommes dans une section (ou à la racine), ajoutez la valeur
            currentSection->set(key, parseValue(value));
        }
    }
    return true;
}

std::string INIDocument::encode() const {
    std::stringstream ss;
    auto root = getRoot();
    if (!root || root->getType() != NodeType::OBJECT) {
        return ""; // L'encodeur INI ne supporte qu'un objet en racine
    }

    auto rootObj = std::dynamic_pointer_cast<ObjectNode>(root);
    
    // 1. Écrire les clés globales (clés de la racine qui ne sont PAS des sections)
    for (const auto& pair : rootObj->getValues()) {
        if (pair.second->getType() != NodeType::OBJECT) {
            ss << pair.first << " = ";
            stringfyValue(ss, pair.second);
            ss << "\n";
        }
    }
    
    // 2. Écrire les sections
    for (const auto& pair : rootObj->getValues()) {
        if (pair.second->getType() == NodeType::OBJECT) {
            ss << "\n[" << pair.first << "]\n"; // Nom de la section
            auto sectionObj = std::dynamic_pointer_cast<ObjectNode>(pair.second);
            
            for (const auto& secPair : sectionObj->getValues()) {
                // Les sections ne peuvent pas contenir d'autres sections en INI
                if (secPair.second->getType() != NodeType::OBJECT) {
                    ss << secPair.first << " = ";
                    stringfyValue(ss, secPair.second);
                    ss << "\n";
                }
            }
        }
    }
    return ss.str();
}


// --- Méthodes protégées (moins utiles pour INI) ---

std::shared_ptr<Node> INIDocument::parse(const std::string& value) {
    // L'analyse d'une seule chaîne n'a pas beaucoup de sens pour INI,
    // mais nous pourrions la traiter comme un seul fichier.
    std::istringstream ss(value);
    if (decode(ss)) {
        return getRoot();
    }
    return nullptr;
}

std::string INIDocument::stringfy(std::shared_ptr<Node> node) const {
    // Cette méthode est censée sérialiser un *seul* nœud.
    // Pour INI, nous ne pouvons que sérialiser la valeur d'un nœud.
    std::stringstream ss;
    stringfyValue(ss, node);
    return ss.str();
}