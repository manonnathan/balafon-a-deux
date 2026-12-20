// =============================================================================
// regles/Sauvegarde.h — S4 : la sauvegarde versionnée et la reprise d'une partie.
//
// Un fichier TEXTE (lisible, voir FORMAT.md, section « La sauvegarde ») :
//   balafon-sauvegarde 1          <- la version du format
//   volume_musique 60             <- les réglages
//   ...
//   partie 8450 9f3c...e1 ressources/morceaux/premier.txt   <- la partie en cours
//   f 3 2010                      <- son journal : frappes (lame, temps)...
//   a 2350                        <- ...et avancées du temps qui ont changé l'état
//   fin 1a2b3c4d                  <- somme de contrôle de tout ce qui précède
//
// La partie n'est pas recopiée : son JOURNAL est rejoué sur le morceau (la logique est
// déterministe, voir tests/test_deux_copies.cpp) et l'empreinte de l'état obtenu doit
// être celle qui a été enregistrée : sinon la reprise est refusée.
//
// Écriture sûre (EcrireSauvegardeSure) : fichier .tmp relu et vérifié, l'ancien fichier
// valide est renommé en .bak, puis le .tmp prend sa place. Une fermeture brutale à n'importe
// quel moment laisse toujours un fichier valide (voir ChargerSauvegarde, tests/test_sauvegarde.cpp et MESURES.md).
//
// Pas de fenêtre, de son ni de réseau ici.
// AUTEUR : ASSAKO MANON KARIM NATHAN (A) — préparé avec l'aide de Claude (voir CREDITS.md)
// =============================================================================
#pragma once

#include "NKContainers/Sequential/NkVector.h"
#include "NKContainers/String/NkString.h"
#include "NKCore/NkTypes.h"
#include "Morceau.h"
#include "Partie.h"

namespace balafon {
	using namespace nkentseu;

	constexpr int32 SAUVEGARDE_VERSION = 1;
	constexpr int64 DECALAGE_MAX_MS = 500;        ///< un décalage plus grand est refusé
	constexpr usize JOURNAL_MAX_EVENEMENTS = 20000;

	struct Reglages {
		int32 volumeMusiquePct = 60;
		int32 volumeEffetsPct = 90;
		bool coupe = false;
		bool calibre = false;     ///< le décalage vient d'un calibrage
		int64 decalageMs = 0;
	};

	struct MeilleurScore {
		NkString morceau;
		int32 score = 0;
	};

	/// Un événement du journal d'une partie, dans l'ordre où il a eu lieu.
	struct EvenementPartie {
		enum class Type : uint8 { Frappe, Avancer };
		Type type = Type::Avancer;
		int32 lame = 0;           ///< Frappe seulement
		int64 tempsMs = 0;
	};

	struct PartieEnCours {
		bool presente = false;
		NkString morceau;         ///< chemin du fichier du morceau
		int64 tempsMs = 0;        ///< instant du morceau au moment de l'enregistrement
		uint64 empreinte = 0;     ///< Partie::Empreinte() à ce moment-là
		NkVector<EvenementPartie> evenements;

		void Effacer() {
			presente = false;
			morceau = "";
			tempsMs = 0;
			empreinte = 0;
			evenements.Clear();
		}
	};

	struct Sauvegarde {
		Reglages reglages;
		NkVector<MeilleurScore> meilleurs;
		PartieEnCours partie;

		/// Le meilleur score enregistré pour ce morceau (0 si aucun).
		int32 MeilleurPour(const char *morceau) const noexcept;
		/// Enregistre le score s'il bat le précédent ; vrai si c'est un record.
		bool NoterScore(const char *morceau, int32 score);
	};

	enum class ErreurSauvegarde : uint8 {
		Aucune,
		Vide,
		Tronquee,             ///< pas de ligne « fin » : écriture interrompue
		SommeFausse,          ///< le contenu a changé depuis l'écriture
		EnTeteAbsente,        ///< ce n'est pas une sauvegarde du balafon
		VersionTropRecente,   ///< écrite par une version plus récente du jeu
		LigneInvalide,
	};
	const char *NomErreurSauvegarde(ErreurSauvegarde e) noexcept;

	struct ResultatSauvegarde {
		ErreurSauvegarde erreur = ErreurSauvegarde::Aucune;
		int32 ligne = 0;      ///< pour LigneInvalide
		int32 version = 0;    ///< version lue dans l'en-tête
		bool Ok() const noexcept { return erreur == ErreurSauvegarde::Aucune; }
	};

	/// Le texte complet du fichier, somme de contrôle comprise.
	NkString EcrireSauvegarde(const Sauvegarde &s);

	/// Lit `texte` dans `s`. En cas d'erreur, `s` est remis aux valeurs par défaut.
	/// Une ligne de mot-clé inconnu est ignorée (un fichier de la même version, enrichi plus tard, reste lisible).
	ResultatSauvegarde LireSauvegarde(const char *texte, Sauvegarde &s);

	/// Somme de contrôle FNV-1a 32 bits (aussi utilisée par les tests).
	uint32 SommeControle(const char *debut, usize taille) noexcept;

	// ── Fichiers ────────────────────────────────────────────────────────────

	/// D'où vient la sauvegarde chargée.
	enum class SourceSauvegarde : uint8 {
		Aucune,        ///< aucun fichier : réglages par défaut (premier lancement)
		Principale,
		Temporaire,    ///< le .tmp complet d'une écriture interrompue juste avant la fin
		Secours,       ///< le .bak : le fichier principal était abîmé
		Illisible,     ///< des fichiers existent mais aucun n'est valide : réglages par défaut
	};
	const char *NomSourceSauvegarde(SourceSauvegarde s) noexcept;

	/// Écrit la sauvegarde sans jamais laisser le joueur sans fichier valide.
	bool EcrireSauvegardeSure(const char *chemin, const Sauvegarde &s);

	/// Charge la sauvegarde valide la plus récente parmi chemin.tmp, chemin, chemin.bak.
	SourceSauvegarde ChargerSauvegarde(const char *chemin, Sauvegarde &s);

	// ── Reprise ─────────────────────────────────────────────────────────────

	/// Recharge `morceau` dans `partie` et rejoue le journal. Vrai si l'état obtenu a la même
	/// empreinte que celle enregistrée (sinon `partie` est rechargée à zéro).
	bool RejouerPartie(const PartieEnCours &enCours, const Morceau &morceau, Partie &partie);

	/// Tient le journal d'une partie en cours : à appeler à la place de Partie::Frapper / Avancer.
	/// Une avancée qui ne change rien n'est pas notée (c'est presque toutes les images).
	class JournalPartie {
		public:
			void Commencer(const char *morceau);
			void Arreter() { mEnCours.Effacer(); }
			bool Actif() const noexcept { return mEnCours.presente; }

			ResultatFrappe Frapper(Partie &p, int32 lame, int64 tempsMs);
			int32 Avancer(Partie &p, int64 tempsMs);

			/// Reprend un journal chargé (après RejouerPartie).
			void Reprendre(const PartieEnCours &enCours) { mEnCours = enCours; }

			/// Ce qu'il faut enregistrer maintenant ; `Change()` dit s'il y a du neuf depuis le dernier appel.
			const PartieEnCours &Etat(const Partie &p, int64 tempsMs);
			bool Change() const noexcept { return mChange; }

		private:
			PartieEnCours mEnCours;
			bool mChange = false;
	};

} // namespace balafon
