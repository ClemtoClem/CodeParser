#include "XMLDocument.hpp"
#include <iostream>
#include <sstream>
#include <string>
#include <stack>
#include <stdexcept> // Pour std::runtime_error
#include <functional> // Pour std::function (utilisé dans stringfy)

// ===================================================================
// API Publique (implémentation des virtuelles)
// ===================================================================

bool XMLDocument::decode(std::istream &is) {
    try {
        // Le nœud racine du document contient *tous* les éléments
        // de haut niveau, *regroupés par nom de balise*.
        auto documentRoot = ObjectNode::Build();
        setRoot(documentRoot); // setRoot lie le document

        // 1. Ignorer l'en-tête <?xml ... ?>
        skipWhitespace(is);
        if (is.peek() == '<') {
            is.get(); // consomme <
            if (is.peek() == '?') {
                is.get(); // consomme ?
                while (is.good()) {
                    if (is.get() == '?' && is.peek() == '>')
                        break; // Fin de l'en-tête ?>
                }
                is.get(); // consomme >
            } else {
                is.putback('<'); // Ce n'était pas un en-tête, remet <
            }
        }

        // 2. Parser tous les éléments de haut niveau
        while (is.good()) {
            skipWhitespace(is);
            if (is.peek() == EOF) {
                break; // Fin du fichier
            }

            if (is.peek() == '<') {
                is.get(); // consomme <
                if (is.peek() == '!') {
                    skipComment(is);
                    continue;
                }
                is.putback('<'); // remet '<'
                
                std::string tagName;
                auto elementNode = parseElement(is, tagName);
                if (elementNode) {
                    // Au niveau racine, nous *regroupons* les balises (Req A)
                    mergeChildNode(documentRoot, tagName, elementNode);
                }
            } else {
                // Ignore le texte en dehors des balises à la racine
                std::string text = readTextContent(is);
                if (is.peek() == EOF)
                    break;
            }
        }

        return true;
    }
    catch (const std::exception &e) {
        std::cerr << "XMLDocument::decode failed: " << e.what() << std::endl;
        return false;
    }
}

std::string XMLDocument::encode() const
{
    std::stringstream ss;
    if (!getRoot())
        return "";

    // Le "pretty" est activé par défaut
    bool pretty = true;

    ss << "<?xml version=\"1.0\" encoding=\"UTF-8\"?>";
    if (pretty)
        ss << "\n";

    // La racine (getRoot()) est un ObjectNode contenant toutes les balises de haut niveau
    auto rootObj = std::dynamic_pointer_cast<ObjectNode>(getRoot());
    if (!rootObj)
        return ss.str();

    // Sérialise chaque enfant de la racine
    // (Gère la structure groupée : { "container": ArrayNode[...] })
    for (const auto &pair : rootObj->getValues()) {
        std::string rootTagName = pair.first;
        std::shared_ptr<Node> childNode = pair.second;
        // La clé est le nom de la balise
        stringfyNode(ss, rootTagName, childNode, 0, pretty);
    }

    return ss.str();
}

// ===================================================================
// API Protégée (virtuelles pour parse/stringfy de nœuds)
// ===================================================================

std::shared_ptr<Node> XMLDocument::parse(const std::string &value) {
    std::istringstream ss(value);
    try {
        std::string tagName;
        return parseElement(ss, tagName);
    }
    catch (const std::exception &e) {
        std::cerr << "XMLDocument::parse failed: " << e.what() << std::endl;
        return nullptr;
    }
}

std::string XMLDocument::stringfy(std::shared_ptr<Node> node) const
{
    std::stringstream ss;
    // Utilise "root" comme balise générique, format compact
    stringfyNode(ss, "root", node, 0, false); 
    return ss.str();
}

// ===================================================================
// Aides Privées : Décodage (Parse)
// ===================================================================

/**
 * @brief Parse un élément XML complet (ex: <tag ...>...</tag> ou <tag .../>)
 */
std::shared_ptr<ObjectNode> XMLDocument::parseElement(std::istream &is, std::string &outTagName) {
    if (getNextChar(is) != '<') {
        throw std::runtime_error("XML Parse: Expected '<' at the beginning of the element.");
    }

    outTagName = readName(is);
    if (outTagName.empty()) {
        throw std::runtime_error("XML Parse: Missing tag name.");
    }

    auto elementNode = ObjectNode::Build();

    // 1. Parser les attributs
    auto attributesNode = parseAttributes(is);
    if (attributesNode->getValues().size() > 0) {
        elementNode->set("_attributs", attributesNode);
    }

    skipWhitespace(is);
    char c = is.peek();

    if (c == '/') {
        // --- Balise auto-fermante ---
        is.get(); // consomme /
        if (is.get() != '>') {
            throw std::runtime_error("XML Parse: Expected '>' for the self-closing tag.");
        }
        return elementNode; // Retourne le nœud (avec attributs, mais sans enfants)
    }

    if (c == '>') {
        is.get(); // consomme >
        // --- Balise avec contenu ---
        // parseContent gère la lecture jusqu'à la balise fermante
        parseContent(is, elementNode); 
        
        // Lire la balise fermante
        if (getNextChar(is) != '<') throw std::runtime_error("XML Parse: Expected '<' for closing tag.");
        if (is.get() != '/') throw std::runtime_error("XML Parse: Expected '/' for closing tag.");
        std::string closingTag = readName(is);
        if (closingTag != outTagName) {
            std::string err = "XML Parse: Inconsistent tags. Expected '" + outTagName + "', obtained '" + closingTag + "'.";
            throw std::runtime_error(err);
        }
        if (getNextChar(is) != '>') throw std::runtime_error("XML Parse: Expected '>' for closing tag.");

        return elementNode;
    }

    throw std::runtime_error("XML Parse: Malformed tag after attributes.");
}

/**
 * @brief Parse les attributs (cle="valeur") d'une balise.
 * @return Un ObjectNode contenant les attributs.
 */
std::shared_ptr<ObjectNode> XMLDocument::parseAttributes(std::istream &is) {
    // Les attributs sont stockés dans un ObjectNode (avec LinkedMap)
    // pour préserver leur ordre également.
    auto attributesNode = ObjectNode::Build();
    while (is.good()) {
        skipWhitespace(is);
        char c = is.peek();
        if (c == '>' || c == '/' || c == EOF) {
            break; // Fin de la liste d'attributs
        }

        std::string attrName = readName(is);
        if (attrName.empty()) {
            break; // Pas un attribut, c'est un > ou /
        }

        skipWhitespace(is);
        if (is.get() != '=') {
            throw std::runtime_error("XML Parse: Expected '=' after the attribute name.");
        }

        std::string attrValue = readAttributeValue(is);
        attributesNode->set(attrName, StringNode::Build(attrValue));
    }
    return attributesNode;
}

/**
 * @brief (NOUVELLE LOGIQUE) Parse le contenu d'un élément (entre > et </tag>)
 * Gère les enfants et le texte en préservant l'ordre.
 */
void XMLDocument::parseContent(std::istream &is, std::shared_ptr<ObjectNode> parent) {
    int childIndex = 0; // Pour garantir des clés uniques

    while (is.good()) {
        skipWhitespace(is);
        char c = is.peek();

        if (c == '<') {
            is.get(); // consomme <
            
            if (is.peek() == '/') {
                // --- Balise Fermante ---
                is.putback('<'); // Remet le '<' pour que parseElement puisse le lire
                return; // Fin du contenu de cet élément

            } else if (is.peek() == '!') {
                // --- Commentaire ---
                skipComment(is);

            } else {
                // --- Balise Ouvrante (Enfant) ---
                is.putback('<'); // Remet le '<' pour parseElement
                std::string childTagName;
                auto childElement = parseElement(is, childTagName);
                if (childElement) {
                    // Clé unique pour préserver l'ordre dans le LinkedMap
                    std::string uniqueKey = childTagName + "_" + std::to_string(childIndex++);
                    parent->set(uniqueKey, childElement);
                }
            }
        } else if (c == EOF) {
            throw std::runtime_error("XML Parse: Unexpected end of stream, missing closing tag.");
        } else {
            // --- Contenu Texte ---
            std::string text = readTextContent(is);
            // On n'ajoute pas de nœuds pour du texte qui n'est que de l'espace
            if (text.find_first_not_of(" \t\n\r") != std::string::npos) {
                 // Clé unique pour préserver l'ordre
                std::string uniqueKey = "string_" + std::to_string(childIndex++);
                parent->set(uniqueKey, StringNode::Build(text));
            }
        }
    }
}

/**
 * @brief (Ancienne logique) Utilisé SEULEMENT par decode() au niveau racine.
 * Regroupe les nœuds par clé (nom de balise).
 */
void XMLDocument::mergeChildNode(std::shared_ptr<ObjectNode> parent, const std::string &key, std::shared_ptr<Node> newNode) {
    if (!parent->has(key)) {
        // La clé n'existe pas, il suffit de la définir
        parent->set(key, newNode);
    } else {
        // La clé existe, il faut fusionner
        auto existingNode = parent->get(key);
        if (existingNode->getType() == NodeType::ARRAY) {
            // Déjà un tableau, il suffit d'ajouter
            std::dynamic_pointer_cast<ArrayNode>(existingNode)->add(newNode);
        } else {
            // Pas un tableau. Créer un nouveau tableau, ajouter l'ancien, puis le nouveau.
            auto newArray = ArrayNode::Build();
            newArray->add(existingNode); // Ajouter l'original
            newArray->add(newNode);      // Ajouter le nouveau
            parent->set(key, newArray);  // Écraser la clé avec le tableau
        }
    }
}

// --- Helpers de lecture (inchangés) ---

void XMLDocument::skipWhitespace(std::istream &is) const
{
    while (std::isspace(is.peek())) {
        is.get();
    }
}

char XMLDocument::getNextChar(std::istream &is) {
    skipWhitespace(is);
    return is.get();
}

void XMLDocument::skipComment(std::istream &is) {
    // is.peek() était '!'
    is.get(); // consomme !
    if (is.peek() == '-') {
        is.get(); // consomme -
        if (is.get() != '-')
            throw std::runtime_error("XML Parse: Incorrectly formatted comment (expected '<!--').");
        int dashes = 0;
        while (is.good()) {
            char c = is.get();
            if (c == '-')
                dashes++;
            else if (c == '>' && dashes >= 2)
                break; // Fin du commentaire -->
            else
                dashes = 0;
        }
    } else {
        // CDATA ou autre non géré
        throw std::runtime_error("XML Parse: CDATA or other unmanaged XML directives.");
    }
}

std::string XMLDocument::readName(std::istream &is) {
    std::string name;
    // XML 1.0 (simplifié) : autorise lettres, chiffres, _, -, :
    while (std::isalnum(is.peek()) || is.peek() == '_' || is.peek() == '-' || is.peek() == ':') {
        name += is.get();
    }
    return name;
}

std::string XMLDocument::readAttributeValue(std::istream &is) {
    std::string value;
    skipWhitespace(is);
    char quote = is.get(); // ' ou "
    if (quote != '"' && quote != '\'') {
        throw std::runtime_error("XML Parse: Expected ' or \" for the attribute value.");
    }

    while (is.peek() != quote && is.good()) {
        // Simplifié : ne gère pas les entités XML (&lt;, &amp;, etc.) dans les attributs
        value += is.get();
    }
    if (is.get() != quote) {
        throw std::runtime_error("XML Parse: Attribute value not completed.");
    }
    return value;
}

std::string XMLDocument::readTextContent(std::istream &is) {
    std::string text;
    while (is.peek() != '<' && is.good()) {
        // Simplifié : ne gère pas les entités XML
        text += is.get();
    }
    return text;
}

// ===================================================================
// Aides Privées : Encodage (Stringify)
// ===================================================================

void XMLDocument::writeIndent(std::stringstream &ss, int indent, bool pretty) const
{
    if (!pretty)
        return;
    for (int i = 0; i < indent; ++i) {
        ss << "  "; // 2 espaces
    }
}

void XMLDocument::stringfyAttributes(std::stringstream &ss, const std::shared_ptr<ObjectNode> &attributes) const
{
    // Itère sur le LinkedMap des attributs pour préserver l'ordre
    for (const auto &pair : attributes->getValues()) {
        ss << " " << pair.first << "=\"";
        if (pair.second->getType() == NodeType::STRING) {
            // TODO: Échapper les caractères spéciaux XML (<, >, &, ", ')
            ss << std::dynamic_pointer_cast<StringNode>(pair.second)->getValue();
        } else {
            ss << pair.second->toString(); // Fallback
        }
        ss << "\"";
    }
}

/**
 * @brief (NOUVELLE LOGIQUE) Helper récursif principal pour stringfy/encode.
 * Gère les deux structures : regroupée (racine) et ordonnée (enfants).
 */
void XMLDocument::stringfyNode(std::stringstream &ss, const std::string &tagName, std::shared_ptr<Node> node, int indent, bool pretty) const
{
    if (!node)
        return;

    switch (node->getType()) {
    case NodeType::OBJECT: {
        auto objNode = std::dynamic_pointer_cast<ObjectNode>(node);
        writeIndent(ss, indent, pretty);
        ss << "<" << tagName;

        // 1. Gérer les attributs
        if (objNode->has("_attributs")) {
            auto attrs = std::dynamic_pointer_cast<ObjectNode>(objNode->get("_attributs"));
            stringfyAttributes(ss, attrs);
        }

        // 2. Gérer le contenu (enfants)
        bool hasChildren = false;
        for (const auto& pair : objNode->getValues()) {
            if (pair.first != "_attributs") {
                hasChildren = true;
                break;
            }
        }

        if (!hasChildren) {
            ss << " />";
            if (pretty) ss << "\n";
        } else {
            ss << ">";

            // Vérifier si le contenu n'est que du texte (pas d'autres éléments)
            bool onlyText = true;
            bool hasText = false;
            for (const auto& pair : objNode->getValues()) {
                if (pair.first == "_attributs") continue;
                hasText = true;
                // Clé "string_..."
                if (pair.first.rfind("string_", 0) != 0) { 
                    onlyText = false;
                    break;
                }
            }

            if (!onlyText && pretty) ss << "\n";

            // --- BOUCLE D'ITÉRATION UNIQUE ---
            // Itère sur le LinkedMap, l'ordre est préservé
            for (const auto &pair : objNode->getValues()) {
                const std::string& key = pair.first;
                std::shared_ptr<Node> childNode = pair.second;

                if (key == "_attributs") continue;

                // Structure ORDONNÉE (enfants) : "string_0", "label_1", etc.
                if (key.rfind("string_", 0) == 0) {
                    // C'est un nœud texte
                    if (childNode->getType() == NodeType::STRING) {
                        if (!onlyText) writeIndent(ss, indent + 1, pretty);
                        ss << std::dynamic_pointer_cast<StringNode>(childNode)->getValue();
                        if (!onlyText && pretty) ss << "\n";
                    }
                }
                else if (key.find('_') != std::string::npos) {
                     // C'est un nœud élément : "tag_index"
                    size_t underscorePos = key.rfind('_');
                    std::string childTagName = key.substr(0, underscorePos);
                    stringfyNode(ss, childTagName, childNode, indent + 1, pretty);
                }
                // Structure REGROUPÉE (racine) : "container", "label", etc.
                else {
                    // La clé est le nom de la balise
                    stringfyNode(ss, key, childNode, indent + 1, pretty);
                }
            }
            // --- FIN BOUCLE ---

            if (!onlyText) {
                writeIndent(ss, indent, pretty);
            }
            ss << "</" << tagName << ">";
            if (pretty) ss << "\n";
        }
        break;
    }
    case NodeType::ARRAY: {
        // Un tableau est sérialisé comme une *série* de balises avec le *même nom*
        auto arrNode = std::dynamic_pointer_cast<ArrayNode>(node);
        for (const auto &item : arrNode->getValues()) {
            // Le nom de la balise (tagName) est fourni par l'appelant
            stringfyNode(ss, tagName, item, indent, pretty); 
        }
        break;
    }
    case NodeType::STRING:
        // Cas pour <tag>texte</tag>
        writeIndent(ss, indent, pretty);
        ss << "<" << tagName << ">";
        // TODO: Échapper les caractères XML
        ss << std::dynamic_pointer_cast<StringNode>(node)->getValue();
        ss << "</" << tagName << ">";
        if (pretty)
            ss << "\n";
        break;
    case NodeType::NONE:
        writeIndent(ss, indent, pretty);
        ss << "<" << tagName << " />";
        if (pretty)
            ss << "\n";
        break;

    // Gérer les autres types (bool, num) comme du texte
    default:
        writeIndent(ss, indent, pretty);
        ss << "<" << tagName << ">";
        // Utilise la conversion de base (identique à JSON)
        std::stringstream temp_ss;
        if (node->getType() == NodeType::BOOLEAN)
            temp_ss << (std::dynamic_pointer_cast<BoolNode>(node)->getValue() ? "true" : "false");
        else if (node->getType() == NodeType::U8)
            temp_ss << static_cast<unsigned int>(std::dynamic_pointer_cast<U8Node>(node)->getValue());
        else if (node->getType() == NodeType::S8)
            temp_ss << static_cast<int>(std::dynamic_pointer_cast<S8Node>(node)->getValue());
        else if (node->getType() == NodeType::U16)
            temp_ss << std::dynamic_pointer_cast<U16Node>(node)->getValue();
        else if (node->getType() == NodeType::S16)
            temp_ss << std::dynamic_pointer_cast<S16Node>(node)->getValue();
        else if (node->getType() == NodeType::U32)
            temp_ss << std::dynamic_pointer_cast<U32Node>(node)->getValue();
        else if (node->getType() == NodeType::S32)
            temp_ss << std::dynamic_pointer_cast<S32Node>(node)->getValue();
        else if (node->getType() == NodeType::U64)
            temp_ss << std::dynamic_pointer_cast<U64Node>(node)->getValue();
        else if (node->getType() == NodeType::S64)
            temp_ss << std::dynamic_pointer_cast<S64Node>(node)->getValue();
        else if (node->getType() == NodeType::F32)
            temp_ss << std::dynamic_pointer_cast<F32Node>(node)->getValue();
        else if (node->getType() == NodeType::F64)
            temp_ss << std::dynamic_pointer_cast<F64Node>(node)->getValue();

        ss << temp_ss.str();
        ss << "</" << tagName << ">";
        if (pretty)
            ss << "\n";
        break;
    }
}