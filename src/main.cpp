#include "JSONDocument.hpp"
#include "XMLDocument.hpp"
#include <iostream>
#include <memory>
#include <string>

int test_json() {
    // 1. Construit la structure de nœuds
    auto rootNode = ObjectNode::Build()
        ->set("name", StringNode::Build("Clément"))
        ->set("age", U8Node::Build(24)) // U8 est géré par le stringifier
        ->set("skills", ArrayNode::Build()
            ->add(StringNode::Build("C++"))
            ->add(StringNode::Build("Python"))
            ->add(StringNode::Build("Go"))
        )
        ->set("active", BoolNode::Build(true))
        ->set("license", NoneNode::Build()); // Ajout d'un null

    // 2. Crée un document et lie la racine
    //    std::make_shared est requis car Document hérite de enable_shared_from_this
    auto jsonDoc = std::make_shared<JSONDocument>();
    jsonDoc->setRoot(rootNode); // setRoot lie récursivement le doc à tous les nœuds

    // 3. Encode le document vers std::cout (format "pretty" par défaut)
    std::cout << "--- Encodage Document (Joli) ---" << std::endl;
    std::cout << jsonDoc->encode() << std::endl;

    // 4. Récupère la représentation en chaîne (via Document::encode() -> JSONDocument::encode)
    std::string prettyJson = jsonDoc->encode();
    
    // 5. Démontre Node::toString() (qui utilise stringfy, format compact)
    std::cout << "\n--- Node::toString() (sur le noeud 'skills') ---" << std::endl;
    auto skillsNode = rootNode->get("skills");
    if (skillsNode) {
        // Cela appelle jsonDoc->stringfy(skillsNode)
        std::cout << skillsNode->toString() << std::endl;
    }

    // 6. Démontre le décodage
    std::cout << "\n--- Decodage de la chaine JSON ---" << std::endl;
    auto decodedDoc = std::make_shared<JSONDocument>();
    if (decodedDoc->decodeStr(prettyJson)) {
        std::cout << "Decodage reussi. Re-encodage :" << std::endl;
        std::cout << decodedDoc->encode() << std::endl;
    } else {
        std::cout << "Echec du decodage." << std::endl;
    }

    // 7. Démontre l'échec du décodage
    std::cout << "\n--- Test d'echec de decodage ---" << std::endl;
    auto failedDoc = std::make_shared<JSONDocument>();
    if (!failedDoc->decodeStr("{ \"key\": [ 1, 2, }")) { // Erreur de syntaxe
        std::cout << "Echec de decodage (attendu) reussi." << std::endl;
    }

    return 0;
}

int test_XML() {
    // 1. Définir la chaîne XML d'exemple
    // Note : J'ai corrigé vos balises </label> qui manquaient
    std::string xmlContent = R"xml(
<?xml version="1.0" encoding="UTF-8"?>
<!-- 1 page -->
<container id="page-1" active="true">
    <label id="title" color="white" font-size="16">This is an title</label>
    <button id="next-page-btn" color="white" font-size="12">Next page</button>
    <label id="page-number">1</label>
</container>

<!-- 2 page -->
<container id="page-2" active="false">
    <label id="title" color="white" font-size="16">This is an title</label>
    <container id="message">Hello <label id="user-name" font-style="bold"></label>! How are you?</container>
    <button id="next-page-btn" color="white" font-size="12">Previous page</button>
    <label id="page-number">2</label>
</container>
)xml";

    std::cout << "--- Contenu XML Original ---" << std::endl;
    std::cout << xmlContent << std::endl;

    // 2. Créer un document XML et décoder la chaîne
    auto xmlDoc = std::make_shared<XMLDocument>();
    
    if (xmlDoc->decodeStr(xmlContent)) {
        std::cout << "\n--- Decodage XML Reussi ---" << std::endl;
    } else {
        std::cout << "\n--- ECHEC Decodage XML ---" << std::endl;
        return 1; // Échec
    }

    // 3. Ré-encoder le document pour vérifier la structure
    std::string reEncodedXml = xmlDoc->encode();
    std::cout << "\n--- XML Re-Encode ---" << std::endl;
    std::cout << reEncodedXml << std::endl;

    // 4. Accéder aux nœuds pour vérification (selon la nouvelle structure)
    std::cout << "\n--- Verification de la Structure des Noeuds ---" << std::endl;
    auto root = xmlDoc->getRoot();
    if (!root) {
        std::cout << "Erreur: Racine (root) est null." << std::endl;
        return 1;
    }

    auto containerNode = root->get("container");
    if (!containerNode || containerNode->getType() != NodeType::ARRAY) {
        std::cout << "Erreur: 'container' n'est pas un ArrayNode." << std::endl;
        return 1;
    }
    
    auto containerArray = std::dynamic_pointer_cast<ArrayNode>(containerNode);
    std::cout << "Trouve " << containerArray->getSize() << " elements <container>." << std::endl;

    // Vérifier le premier container
    auto firstContainer = std::dynamic_pointer_cast<ObjectNode>(containerArray->get(0));
    auto firstContainerAttrs = std::dynamic_pointer_cast<ObjectNode>(firstContainer->get("_attributs"));
    
    if (firstContainerAttrs) {
        auto idNode = std::dynamic_pointer_cast<StringNode>(firstContainerAttrs->get("id"));
        if (idNode) {
            std::cout << "Attribut du 1er container [id]: " << idNode->getValue() << std::endl;
        }
    }

    // Vérifier le container "message" dans le deuxième container
    auto secondContainer = std::dynamic_pointer_cast<ObjectNode>(containerArray->get(1));
    auto messageContainer = std::dynamic_pointer_cast<ObjectNode>(secondContainer->get("container"));
    if (messageContainer) {
        std::cout << "Trouve le <container id='message'>." << std::endl;
        auto textNodes = messageContainer->get("string");
        if (textNodes && textNodes->getType() == NodeType::ARRAY) {
            std::cout << "Contenu texte mixte trouve (ArrayNode 'string')." << std::endl;
            auto textArray = std::dynamic_pointer_cast<ArrayNode>(textNodes);
            auto firstText = std::dynamic_pointer_cast<StringNode>(textArray->get(0));
            auto secondText = std::dynamic_pointer_cast<StringNode>(textArray->get(1));
            std::cout << "Texte 1: '" << firstText->getValue() << "'" << std::endl;
            std::cout << "Texte 2: '" << secondText->getValue() << "'" << std::endl;
        }
    }


    return 0;
}

int main() {
    puts("----------------------------------------");
    puts("TEST JSON");
    puts("----------------------------------------");
    if (test_json()) {
        perror("Test json failed\n");
    } else {
        perror("Test json success");
    }

    puts("\n----------------------------------------");
    puts("TEST XML");
    puts("----------------------------------------");
    if (test_XML()) {
        perror("Test XML failed\n");
    } else {
        perror("Test XML success");
    }

    return 0;
}