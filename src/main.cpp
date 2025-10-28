#include "JSONDocument.hpp"
#include <iostream>
#include <memory>

int main() {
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