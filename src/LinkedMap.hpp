#ifndef __LINKED_MAP_HPP
#define __LINKED_MAP_HPP

#include <list>
#include <unordered_map>
#include <string>
#include <iostream>

template<typename K, typename V>
class LinkedMap {
    using ListIt = typename std::list<std::pair<K,V>>::iterator;
    std::list<std::pair<K,V>> list;
    std::unordered_map<K, ListIt> map;

public:
    using iterator = typename std::list<std::pair<K,V>>::iterator;
    using const_iterator = typename std::list<std::pair<K,V>>::const_iterator;

    /// @brief Insertion ou mise à jour
    void insert(const K& key, const V& value) {
        auto it = map.find(key);
        if (it == map.end()) {
            list.emplace_back(key, value);
            map[key] = std::prev(list.end());
        } else {
            it->second->second = value;
        }
    }

    /// @brief Recherche (retourne un itérateur sur la liste)
    iterator find(const K& key) {
        auto it = map.find(key);
        if (it != map.end()) return it->second;
        return list.end();
    }

    const_iterator find(const K& key) const {
        auto it = map.find(key);
        if (it != map.end()) return it->second;
        return list.end();
    }

    /// @brief Accès / création automatique comme std::map
    V& operator[](const K& key) {
        auto it = map.find(key);
        if (it == map.end()) {
            list.emplace_back(key, V{});
            map[key] = std::prev(list.end());
            return list.back().second;
        }
        return it->second->second;
    }

    /// @brief Supprimer une clé
    bool erase(const K& key) {
        auto it = map.find(key);
        if (it == map.end()) return false;
        list.erase(it->second);
        map.erase(it);
        return true;
    }

    /// @brief Nombre d’occurrences (0 ou 1)
    size_t count(const K& key) const {
        return map.count(key);
    }

    // Itérateurs
    iterator begin() { return list.begin(); }
    iterator end() { return list.end(); }

    const_iterator begin() const { return list.begin(); }
    const_iterator end() const { return list.end(); }

    const_iterator cbegin() const { return list.cbegin(); }
    const_iterator cend() const { return list.cend(); }

    // Taille et vide
    size_t size() const { return list.size(); }
    bool empty() const { return list.empty(); }
};

#endif /* __LINKED_MAP_HPP */