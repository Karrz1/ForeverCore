// French bot surnames (frFR): cheese, bakery and terroir, "de la" nobility puns, French gamer slang and a few heroic ones.
// Not consumed: bots may share a surname.

#include "../BotLocaleNames.h"

namespace Playerbot::V2::Fleet::LocaleNames {

std::vector<Name> const& FrenchSurnames()
{
    static std::vector<Name> const names = {
        // ---- cheese, bakery and terroir -----------------------------------------------------------------------------------
        { "Camembert", kAny }, { "Fromageot", kAny }, { "Dupain", kAny }, { "Baguette", kAny }, { "Croissant", kAny },
        { "Tartiflette", kAny }, { "Raclette", kAny }, { "Cassoulet", kAny }, { "Ratatouille", kAny }, { "Pain-Perdu", kAny },
        { "Saucisson", kAny }, { "Roquefort", kAny }, { "Comté", kAny }, { "Brioche", kAny }, { "Chocolatine", kAny },
        { "Crêpe-Suzette", kAny }, { "Gratin", kAny }, { "Pot-au-Feu", kAny }, { "Escargot", kAny }, { "Vinrouge", kAny },
        // ---- "de la" nobility ----------------------------------------------------------------------------------------------
        { "de la Patate", kAny }, { "de la Raclette", kAny }, { "du Fromage", kAny }, { "de Roquefort", kAny }, { "du Pinard", kAny },
        { "de la Sieste", kAny }, { "du Loot", kAny }, { "de la Cave", kAny }, { "du Bistrot", kAny }, { "de Saint-Pull", kAny },
        { "de Montwipe", kAny }, { "de la Fondue", kAny }, { "du Gratin", kAny }, { "de Bourguignon", kAny }, { "le Magnifique", kAny },
        // ---- characters ---------------------------------------------------------------------------------------------------
        { "Lebourrin", kAny }, { "Grosbras", kAny }, { "Bonvivant", kAny }, { "Fortiche", kAny }, { "Lepoilu", kAny },
        { "Lagrogne", kAny }, { "Râleur", kAny }, { "Flemmard", kAny }, { "Bricoleur", kAny }, { "Débrouillard", kAny },
        { "Gaffeur", kAny }, { "Rigolo", kAny }, { "Farceur", kAny }, { "Ronchon", kAny }, { "Pantouflard", kAny },
        { "Tête-en-l'Air", kAny }, { "Ventre-à-Terre", kAny }, { "Casse-Cou", kAny }, { "Fine-Lame", kAny }, { "Gros-Malin", kAny },
        // ---- gamer slang --------------------------------------------------------------------------------------------------
        { "Kikoolol", kAny }, { "Noobinet", kAny }, { "Lootard", kAny }, { "Afkiste", kAny }, { "Wipeur", kAny },
        { "Pulleur", kAny }, { "Tankard", kAny }, { "Soigneau", kAny }, { "Critique", kAny }, { "Rezurrect", kAny },
        // ---- heroic -------------------------------------------------------------------------------------------------------
        { "Coeur-de-Lion", kAny }, { "Brisefer", kAny }, { "Ventdenord", kAny }, { "Montfort", kAny }, { "Lamebrûlée", kAny },
        { "Fleur-de-Lys", kAny }, { "Ombrelune", kAny }, { "Ferdragon", kAny }, { "Clairbois", kAny }, { "Sombreval", kAny },
    };
    return names;
}

} // namespace Playerbot::V2::Fleet::LocaleNames
