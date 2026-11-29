#pragma once
#include <initializer_list>
#include <string>

namespace dm {

// Chronicle categories: one bit each in the filter mask, picked from the words of the log line.
enum LogCat { LC_WAR, LC_DIPLOMACY, LC_REALMS, LC_FAITH, LC_DISASTER, LC_NATURE, LC_COUNT };
inline const char* const kLogCatNames[LC_COUNT] = {"War", "Diplomacy", "Realms", "Faith and culture", "Disasters", "Nature and other"};

inline bool logHas(const std::string& t, std::initializer_list<const char*> words) {
    for (const char* w : words)
        if (t.find(w) != std::string::npos) return true;
    return false;
}

inline int logCategory(const std::string& t) {
    if (logHas(t, {"declared war", "driven to war", "War began", "joined the war", "battle", "Battle", "besieg", "Soldiers of", "host of", "Marines of", "battering ram", "siege", "raided", "Raiders", "Assassins", "betrayed", "bandit"})) return LC_WAR;
    if (logHas(t, {"made peace", "Peace talks", "alliance", "royal marriage", "Trade ties", "Caravans", "caravan", "trading ship", "Pilgrims", "merchant", "cold war"})) return LC_DIPLOMACY;
    if (logHas(t, {"has fallen", "grew into", "broke away", "now rules", "raised a wonder", "crowned", "The realm of", "heir", "Discord", "discovered", "statue", "Settlers", "expedition"})) return LC_REALMS;
    if (logHas(t, {"prophet", "schism", "adopted the", "turned to the", "festival", "Tongues", "tongue", "tome", "Readers", "books", "faith", "Followers", "ways of the", "whisper"})) return LC_FAITH;
    if (logHas(t, {"meteor", "earthquake", "volcano", "tsunami", "Famine", "Sickness", "plague", "Antimatter", "bomb", "descends on", "Demons", "drew a dragon", "Grey goo", "Napalm", "Infinity", "whirlpool", "missile", "fell from the sky", "UFO", "star fell", "curse", "dead walk", "horrors"})) return LC_DISASTER;
    return LC_NATURE;
}

// Pause-on-event triggers (the options window's "Pause on big events").
inline bool logIsWarDeclared(const std::string& t) { return logHas(t, {"declared war", "driven to war", "War began"}); }
inline bool logIsRealmFall(const std::string& t) { return t.find(" has fallen") != std::string::npos; }
inline bool logIsDisaster(const std::string& t) { return logCategory(t) == LC_DISASTER; }

} // namespace dm
