// Spanish bot surnames (esES): tapas and the bar, cuñado humour, "de la" puns, Spanish gamer slang and a few heroic ones.
// Not consumed: bots may share a surname.

#include "../BotLocaleNames.h"

namespace Playerbot::V2::Fleet::LocaleNames {

std::vector<Name> const& SpanishSurnames()
{
    static std::vector<Name> const names = {
        // ---- tapas and the bar ---------------------------------------------------------------------------------------------
        { "Croqueta", kAny }, { "de la Tortilla", kAny }, { "Paella", kAny }, { "Jamón", kAny }, { "Chorizo", kAny },
        { "Calamares", kAny }, { "Gazpacho", kAny }, { "Bravas", kAny }, { "Churros", kAny }, { "Sangría", kAny },
        { "Cañas", kAny }, { "Vermut", kAny }, { "Pincho", kAny }, { "Boquerón", kAny }, { "Salmorejo", kAny },
        { "Torrezno", kAny }, { "del Bocata", kAny }, { "Callos", kAny }, { "Ensaimada", kAny }, { "Turrón", kAny },
        // ---- cuñado and everyday ------------------------------------------------------------------------------------------
        { "Cuñadez", kAny }, { "Siesta", kAny }, { "Chanclas", kAny }, { "Pijama", kAny }, { "Botijo", kAny },
        { "Sobremesa", kAny }, { "del Sofá", kAny }, { "Madrugón", kAny }, { "Tupper", kAny }, { "Mandao", kAny },
        { "Liante", kAny }, { "Pelmazo", kAny }, { "Fiestero", kAny }, { "Vacilón", kAny }, { "Tardón", kAny },
        { "Gruñón", kAny }, { "Gafe", kAny }, { "Chapuzas", kAny }, { "Mañoso", kAny }, { "Cabezón", kAny },
        // ---- gamer slang --------------------------------------------------------------------------------------------------
        { "Mancoso", kAny }, { "Lagueado", kAny }, { "Looteador", kAny }, { "Pulleador", kAny }, { "Wipeado", kAny },
        { "Tanquete", kAny }, { "Curandero", kAny }, { "Afkero", kAny }, { "Rusheador", kAny }, { "Noobete", kAny },
        // ---- "de" places and puns -----------------------------------------------------------------------------------------
        { "de la Mancha", kAny }, { "del Botellón", kAny }, { "de Ventormenta", kAny }, { "del Bar", kAny }, { "de la Siesta", kAny },
        { "de Cuenca", kAny }, { "del Pueblo", kAny }, { "de la Feria", kAny }, { "del Tapeo", kAny }, { "de Albacete", kAny },
        // ---- heroic -------------------------------------------------------------------------------------------------------
        { "Rompehierro", kAny }, { "Mataleones", kAny }, { "Tizona", kAny }, { "Campeador", kAny }, { "Corazón-de-Acero", kAny },
        { "Llamaroja", kAny }, { "Sombranegra", kAny }, { "Vientonorte", kAny }, { "Lunaplata", kAny }, { "Peñafuerte", kAny },
    };
    return names;
}

} // namespace Playerbot::V2::Fleet::LocaleNames
