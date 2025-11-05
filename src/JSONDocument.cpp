#include "JSONDocument.hpp"
#include <stdexcept>
#include <iomanip> // Pour std::setprecision
#include <limits>

// ===================================================================
// API Publique (implémentation des virtuelles)
// ===================================================================

bool JSONDocument::decode(std::istream &is) {
    try {
        auto node = parseNode(is);
        if (node != nullptr && node->getType() == NodeType::OBJECT) {
            setRoot(std::dynamic_pointer_cast<ObjectNode>(node)); // setRoot lie aussi le document
            return true;
        }
        return false;
    } catch (...) {
        return false;
    }
}

std::string JSONDocument::encode() const {
    if (!getRoot()) return "";
    // Par défaut, l'encodage stream est "pretty"
    std::stringstream ss;
    stringfyNode(ss, getRoot(), 0, true);
    return ss.str();
}

// Parse une *valeur* JSON depuis une chaîne
std::shared_ptr<Node> JSONDocument::parse(const std::string& value) {
    std::istringstream ss(value);
    return parseNode(ss);
}

// Stringify un *nœud* en chaîne (compact)
std::string JSONDocument::stringfy(std::shared_ptr<Node> node) const {
    std::stringstream ss;
    // Par défaut, Node::toString() (via stringfy) est compact
    stringfyNode(ss, node, 0, false);
    return ss.str();
}


// ===================================================================
// Aides Privées : Encodage (Stringify)
// ===================================================================

void JSONDocument::writeIndent(std::stringstream &ss, int indent, bool pretty) const {
    if (!pretty) return;
    for (int i = 0; i < indent; ++i) {
        ss << "  "; // 2 espaces par niveau
    }
}

void JSONDocument::stringfyString(std::stringstream &ss, std::shared_ptr<StringNode> node) const {
    ss << '"';
    std::string s = node->getValue();
    for (char c : s) {
        switch (c) {
            case '"':  ss << "\\\""; break;
            case '\\': ss << "\\\\"; break;
            case '\b': ss << "\\b";  break;
            case '\f': ss << "\\f";  break;
            case '\n': ss << "\\n";  break;
            case '\r': ss << "\\r";  break;
            case '\t': ss << "\\t";  break;
            default:
                if ('\x00' <= c && c <= '\x1f') {
                    // Caractères de contrôle non imprimables
                    ss << "\\u" << std::hex << std::setw(4) << std::setfill('0') << static_cast<int>(c) << std::dec;
                } else {
                    ss << c;
                }
        }
    }
    ss << '"';
}

void JSONDocument::stringfyArray(std::stringstream &ss, std::shared_ptr<ArrayNode> node, int indent, bool pretty) const {
    ss << '[';
    if (pretty) ss << '\n';
    
    const auto& values = node->getValues();
    for (size_t i = 0; i < values.size(); ++i) {
        writeIndent(ss, indent + 1, pretty);
        stringfyNode(ss, values[i], indent + 1, pretty);
        if (i < values.size() - 1) {
            ss << ',';
        }
        if (pretty) ss << '\n';
    }

    writeIndent(ss, indent, pretty);
    ss << ']';
}

void JSONDocument::stringfyObject(std::stringstream &ss, std::shared_ptr<ObjectNode> node, int indent, bool pretty) const {
    ss << '{';
    if (pretty) ss << '\n';

    const auto& map = node->getValues();
    size_t i = 0;
    for (const auto& pair : map) {
        writeIndent(ss, indent + 1, pretty);
        ss << '"' << pair.first << "\":";
        if (pretty) ss << ' ';
        stringfyNode(ss, pair.second, indent + 1, pretty);
        if (i < map.size() - 1) {
            ss << ',';
        }
        if (pretty) ss << '\n';
        i++;
    }

    writeIndent(ss, indent, pretty);
    ss << '}';
}

void JSONDocument::stringfyNode(std::stringstream &ss, std::shared_ptr<Node> node, int indent, bool pretty) const {
    if (!node) {
        ss << "null";
        return;
    }
    
    // Gère la précision pour les flottants
    ss << std::setprecision(std::numeric_limits<double>::max_digits10);

    switch (node->getType()) {
        case NodeType::NONE:    ss << "null"; break;
        case NodeType::BOOLEAN: ss << (std::dynamic_pointer_cast<BoolNode>(node)->getValue() ? "true" : "false"); break;
        case NodeType::STRING:  stringfyString(ss, std::dynamic_pointer_cast<StringNode>(node)); break;
        case NodeType::ARRAY:   stringfyArray(ss, std::dynamic_pointer_cast<ArrayNode>(node), indent, pretty); break;
        case NodeType::OBJECT:  stringfyObject(ss, std::dynamic_pointer_cast<ObjectNode>(node), indent, pretty); break;
        
        // Nœuds numériques
        // Corrigé : U8/S8 doivent être castés en (unsigned) int pour l'impression
        case NodeType::U8:  ss << static_cast<unsigned int>(std::dynamic_pointer_cast<U8Node>(node)->getValue()); break;
        case NodeType::S8:  ss << static_cast<int>(std::dynamic_pointer_cast<S8Node>(node)->getValue()); break;
        case NodeType::U16: ss << std::dynamic_pointer_cast<U16Node>(node)->getValue(); break;
        case NodeType::S16: ss << std::dynamic_pointer_cast<S16Node>(node)->getValue(); break;
        case NodeType::U32: ss << std::dynamic_pointer_cast<U32Node>(node)->getValue(); break;
        case NodeType::S32: ss << std::dynamic_pointer_cast<S32Node>(node)->getValue(); break;
        case NodeType::U64: ss << std::dynamic_pointer_cast<U64Node>(node)->getValue(); break;
        case NodeType::S64: ss << std::dynamic_pointer_cast<S64Node>(node)->getValue(); break;
        case NodeType::F32: ss << std::dynamic_pointer_cast<F32Node>(node)->getValue(); break;
        case NodeType::F64: ss << std::dynamic_pointer_cast<F64Node>(node)->getValue(); break;
    }
}


// ===================================================================
// Aides Privées : Décodage (Parse)
// ===================================================================

void JSONDocument::skipWhitespace(std::istream &is) const {
    while (std::isspace(is.peek())) {
        is.get();
    }
}

char JSONDocument::getNextChar(std::istream &is) const {
    skipWhitespace(is);
    return is.get();
}

std::shared_ptr<StringNode> JSONDocument::parseString(std::istream &is) {
    std::string value;
    char c = is.get(); // Consomme le " d'ouverture
    while (is.peek() != '"' && is.good()) {
        c = is.get();
        if (c == '\\') {
            char next = is.get();
            switch (next) {
                case '"':  value += '"';  break;
                case '\\': value += '\\'; break;
                case 'b':  value += '\b'; break;
                case 'f':  value += '\f'; break;
                case 'n':  value += '\n'; break;
                case 'r':  value += '\r'; break;
                case 't':  value += '\t'; break;
                case 'u': // Gérer les échappements unicode (simplifié)
                    is.ignore(4); // Ignore les 4 caractères hex
                    break;
                default: value += next; // Ignore la barre oblique
            }
        } else {
            value += c;
        }
    }
    if (is.get() != '"') throw std::runtime_error("JSON Parse: Unterminated string.");
    return StringNode::Build(value);
}

std::shared_ptr<Node> JSONDocument::parseNumberOrLiteral(std::istream &is) {
    std::string token;
    // Lit le mot (true, false, null, ou un nombre)
    while (std::isalnum(is.peek()) || is.peek() == '-' || is.peek() == '.') {
        token += is.get();
    }

    if (token.empty()) throw std::runtime_error("JSON Parse: Expected value.");
    
    // Lituraux
    if (token == "true")  return BoolNode::Build(true);
    if (token == "false") return BoolNode::Build(false);
    if (token == "null")  return NoneNode::Build();
    
    // Nombre
    try {
        // Vérifie si c'est un flottant
        if (token.find('.') != std::string::npos || token.find('e') != std::string::npos || token.find('E') != std::string::npos) {
            return F64Node::Build(std::stod(token));
        }
        // Sinon, c'est un entier
        // Tente de le parser en U64 (si pas de signe négatif)
        if (token[0] != '-') {
            return U64Node::Build(std::stoull(token));
        }
        // Tente de le parser en S64
        return S64Node::Build(std::stoll(token));

    } catch (...) {
        throw std::runtime_error("JSON Parse: Invalid number or literal.");
    }
}

std::shared_ptr<ArrayNode> JSONDocument::parseArray(std::istream &is) {
    auto arrayNode = ArrayNode::Build();
    char c = getNextChar(is); // Consomme le [
    
    skipWhitespace(is);
    if (is.peek() == ']') {
        is.get(); // Consomme le ]
        return arrayNode;
    }

    while (is.good()) {
        arrayNode->add(parseNode(is));
        c = getNextChar(is);
        if (c == ']') break;
        if (c != ',') throw std::runtime_error("JSON Parse: Expected comma in array.");
    }
    return arrayNode;
}

std::shared_ptr<ObjectNode> JSONDocument::parseObject(std::istream &is) {
    auto objectNode = ObjectNode::Build();
    char c = getNextChar(is); // Consomme le {

    skipWhitespace(is);
    if (is.peek() == '}') {
        is.get(); // Consomme le }
        return objectNode;
    }

    while (is.good()) {
        // Parse Clé (doit être un string)
        skipWhitespace(is);
        if (is.peek() != '"') throw std::runtime_error("JSON Parse: Expected string key in object.");
        std::string key = parseString(is)->getValue();

        // Parse :
        if (getNextChar(is) != ':') throw std::runtime_error("JSON Parse: Expected colon in object.");

        // Parse Valeur
        objectNode->set(key, parseNode(is));
        
        c = getNextChar(is);
        if (c == '}') break;
        if (c != ',') throw std::runtime_error("JSON Parse: Expected comma in object.");
    }
    return objectNode;
}

std::shared_ptr<Node> JSONDocument::parseNode(std::istream &is) {
    skipWhitespace(is);
    char c = is.peek();
    
    switch (c) {
        case '{': return parseObject(is);
        case '[': return parseArray(is);
        case '"': return parseString(is);
        case 't': // true
        case 'f': // false
        case 'n': // null
        case '-': // nombre
        case '0'...'9': // nombre
            return parseNumberOrLiteral(is);
        default:
            throw std::runtime_error("JSON Parse: Unexpected token.");
    }
}