# © Angel — Textos cortos del menú en los 7 idiomas de Cry of Fear
# Número de cof_subtitlelanguage: 1 inglés, 2 neerlandés, 3 francés, 4 alemán, 5 noruego, 6 español, 7 sueco
IDIOMAS = {"en": 1, "nl": 2, "fr": 3, "de": 4, "no": 5, "es": 6, "sv": 7}

T = {
 "newgame":     {"en": "New Game", "es": "Nueva partida", "fr": "Nouvelle partie", "de": "Neues Spiel", "nl": "Nieuw spel", "sv": "Nytt spel", "no": "Nytt spill"},
 "loadgame":    {"en": "Load Game", "es": "Cargar partida", "fr": "Charger", "de": "Spiel laden", "nl": "Spel laden", "sv": "Ladda spel", "no": "Last inn spill"},
 "customc":     {"en": "Custom Campaign", "es": "Campañas extra", "fr": "Campagnes perso", "de": "Eigene Kampagne", "nl": "Eigen campagne", "sv": "Egen kampanj", "no": "Egen kampanje"},
 "jserver":     {"en": "Join Server", "es": "Unirse a partida", "fr": "Rejoindre", "de": "Server beitreten", "nl": "Server joinen", "sv": "Gå med", "no": "Bli med"},
 "hserver":     {"en": "Host Server", "es": "Crear partida", "fr": "Héberger", "de": "Server erstellen", "nl": "Server hosten", "sv": "Skapa server", "no": "Lag server"},
 "language":    {"en": "Language", "es": "Idioma", "fr": "Langue", "de": "Sprache", "nl": "Taal", "sv": "Språk", "no": "Språk"},
 "unlockables": {"en": "Unlockables", "es": "Desbloqueables", "fr": "Bonus", "de": "Freischaltbares", "nl": "Ontgrendelbaar", "sv": "Upplåsbart", "no": "Opplåsbart"},
 "extras":      {"en": "Extras", "es": "Extras", "fr": "Extras", "de": "Extras", "nl": "Extra's", "sv": "Extra", "no": "Ekstra"},
 "options":     {"en": "Options", "es": "Opciones", "fr": "Options", "de": "Optionen", "nl": "Opties", "sv": "Inställningar", "no": "Innstillinger"},
 "cancel":      {"en": "Cancel", "es": "Cancelar", "fr": "Annuler", "de": "Abbrechen", "nl": "Annuleren", "sv": "Avbryt", "no": "Avbryt"},
 "saved":       {"en": "Saved Games", "es": "Partidas guardadas", "fr": "Sauvegardes", "de": "Spielstände", "nl": "Opgeslagen spellen", "sv": "Sparade spel", "no": "Lagrede spill"},
 "langtitle":   {"en": "Language", "es": "Idioma", "fr": "Langue", "de": "Sprache", "nl": "Taal", "sv": "Språk", "no": "Språk"},
 "langnote":    {"en": "Subtitles change now · menus on next start", "es": "Subtítulos al instante · menús al volver a abrir el juego",
                 "fr": "Sous-titres tout de suite · menus au prochain lancement", "de": "Untertitel sofort · Menüs beim nächsten Start",
                 "nl": "Ondertitels direct · menu's bij volgende start", "sv": "Undertexter direkt · menyer vid nästa start", "no": "Undertekster med en gang · menyer ved neste start"},
 "mainmenu":    {"en": "Main Menu", "es": "Menú principal", "fr": "Menu principal", "de": "Hauptmenü", "nl": "Hoofdmenu", "sv": "Huvudmeny", "no": "Hovedmeny"},
 "quit":        {"en": "Quit", "es": "Salir", "fr": "Quitter", "de": "Beenden", "nl": "Afsluiten", "sv": "Avsluta", "no": "Avslutt"},
 "advanced":    {"en": "Advanced", "es": "Avanzado", "fr": "Avancé", "de": "Erweitert", "nl": "Geavanceerd", "sv": "Avancerat", "no": "Avansert"},
 "lobby":       {"en": "Co-op Lobby", "es": "Sala cooperativa", "fr": "Salon coop", "de": "Koop-Lobby", "nl": "Co-op lobby", "sv": "Co-op-lobby", "no": "Co-op-lobby"},
 "player":      {"en": "Player", "es": "Jugador", "fr": "Joueur", "de": "Spieler", "nl": "Speler", "sv": "Spelare", "no": "Spiller"},
 "upto4":       {"en": "Up to 4 players", "es": "Hasta 4 jugadores", "fr": "Jusqu'à 4 joueurs", "de": "Bis zu 4 Spieler", "nl": "Tot 4 spelers", "sv": "Upp till 4 spelare", "no": "Opptil 4 spillere"},
}

def t(clave, idioma):
    return T[clave].get(idioma) or T[clave]["en"]
