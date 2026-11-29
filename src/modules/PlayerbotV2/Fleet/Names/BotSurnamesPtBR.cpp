// Brazilian Portuguese bot surnames (ptBR): boteco and padaria food, "da Silva" puns, Brazilian memes and slang, folklore and
// a few heroic ones. Not consumed: bots may share a surname.

#include "../BotLocaleNames.h"

namespace Playerbot::V2::Fleet::LocaleNames {

std::vector<Name> const& BrazilianSurnames()
{
    static std::vector<Name> const names = {
        // ---- boteco and padaria ---------------------------------------------------------------------------------------------
        { "Coxinha", kAny }, { "Brigadeiro", kAny }, { "Pão-de-Queijo", kAny }, { "Feijoada", kAny }, { "Pastel", kAny },
        { "Farofa", kAny }, { "Açaí", kAny }, { "Caipirinha", kAny }, { "Guaraná", kAny }, { "Mortadela", kAny },
        { "Tapioca", kAny }, { "Moqueca", kAny }, { "Churrasco", kAny }, { "Picanha", kAny }, { "Paçoca", kAny },
        { "Quindim", kAny }, { "Esfiha", kAny }, { "Cuscuz", kAny }, { "Pamonha", kAny }, { "Torresmo", kAny },
        // ---- "da Silva" and family puns ------------------------------------------------------------------------------------
        { "da Silva Sauro", kAny }, { "dos Santos Loot", kAny }, { "da Farofa", kAny }, { "do Churrasco", kAny }, { "da Esquina", kAny },
        { "do Boteco", kAny }, { "da Padaria", kAny }, { "do Pagode", kAny }, { "da Laje", kAny }, { "dos Anjos", kAny },
        // ---- memes and slang ----------------------------------------------------------------------------------------------
        { "Sextou", kAny }, { "Malandro", kAny }, { "Gambiarra", kAny }, { "Jeitinho", kAny }, { "Zoeiro", kAny },
        { "Brabo", kAny }, { "Firmeza", kAny }, { "Mitou", kAny }, { "Tranquilão", kAny }, { "Preguiçoso", kAny },
        { "Fofoqueiro", kAny }, { "Pão-Duro", kAny }, { "Cabeça-Dura", kAny }, { "Boa-Praça", kAny }, { "Gente-Fina", kAny },
        { "Treteiro", kAny }, { "Resenha", kAny }, { "Rolezeiro", kAny }, { "Marrento", kAny }, { "Fominha", kAny },
        // ---- gamer slang --------------------------------------------------------------------------------------------------
        { "Noobão", kAny }, { "Lagado", kAny }, { "Lootador", kAny }, { "Puxador", kAny }, { "Wipador", kAny },
        { "Tanqueiro", kAny }, { "Curandeiro", kAny }, { "Afkeiro", kAny }, { "Carregado", kAny }, { "Tryhard", kAny },
        // ---- folklore and heroic -------------------------------------------------------------------------------------------
        { "Saci", kAny }, { "Curupira", kAny }, { "Boitatá", kAny }, { "Iara", kAny }, { "Mapinguari", kAny },
        { "Mula-sem-Cabeça", kAny }, { "Boto-Cor-de-Rosa", kAny }, { "Lobisomem", kAny }, { "Cuca", kAny }, { "Caipora", kAny },
        { "Coração-de-Ferro", kAny }, { "Quebra-Aço", kAny }, { "Lua-de-Prata", kAny }, { "Sombra-Negra", kAny }, { "Ventania", kAny },
    };
    return names;
}

} // namespace Playerbot::V2::Fleet::LocaleNames
