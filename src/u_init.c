/*	SCCS Id: @(#)u_init.c	3.4	2002/10/22	*/
/* Copyright (c) Stichting Mathematisch Centrum, Amsterdam, 1985. */
/* NetHack may be freely redistributed.  See license for details. */

#include "hack.h"

struct trobj {
	short trotyp;
	schar trspe;
	char trclass;
	Bitfield(trquan,6);
	Bitfield(trbless,2);
};

STATIC_DCL void FDECL(ini_inv, (struct trobj *));
STATIC_DCL void NDECL(u_init_roll);
STATIC_DCL boolean NDECL(pirate_legend);
STATIC_DCL void NDECL(u_init_shambler);
STATIC_DCL void NDECL(fit_inventory);
STATIC_DCL void FDECL(reroll_state, (BOOLEAN_P));
STATIC_DCL boolean NDECL(reroll_menu);
STATIC_DCL void FDECL(knows_object,(int));
STATIC_DCL void FDECL(knows_class,(CHAR_P));
STATIC_DCL boolean FDECL(restricted_spell_discipline, (int));
STATIC_DCL boolean FDECL(witch_book_school, (int));

/* random-item exclusions made while choosing a starting inventory;
   forgotten again when the character is rerolled */
static NEARDATA short nocreate = STRANGE_OBJECT, nocreate2 = STRANGE_OBJECT,
		      nocreate3 = STRANGE_OBJECT, nocreate4 = STRANGE_OBJECT;

#define UNDEF_TYP	0
#define UNDEF_SPE	'\177'
#define UNDEF_BLESS	2

/*
 *	Initial inventory for the various roles.
 */

static struct trobj Archeologist[] = {
	/* if adventure has a name...  idea from tan@uvm-gen */
	{ BULLWHIP, 2, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ LEATHER_JACKET, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ FEDORA, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ FOOD_RATION, 0, FOOD_CLASS, 3, 0 },
	{ PICK_AXE, UNDEF_SPE, TOOL_CLASS, 1, UNDEF_BLESS },
	{ TINNING_KIT, UNDEF_SPE, TOOL_CLASS, 1, UNDEF_BLESS },
	{ TOUCHSTONE, 0, GEM_CLASS, 1, 0 },
	{ SACK, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Barbarian[] = {
#define B_MAJOR	0	/* two-handed sword or battle-axe  */
#define B_MINOR	1	/* matched with axe or short sword */
	{ GREATSWORD, 0, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ HATCHET, 0, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ BUFFCOAT, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ FOOD_RATION, 0, FOOD_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Bard[] = {
#define BARD_WEAPON	0
	{ SHORT_SWORD, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ LEATHER_CLOAK, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
#define BARD_APPLES	2
	{ APPLE, 0, FOOD_CLASS, 3, 0 },		/* quan is variable */
#define BARD_ORANGES	3
	{ ORANGE, 0, FOOD_CLASS, 3, 0 },	/* quan is variable */
#define BARD_HEALING	4
	{ POT_HEALING, 0, POTION_CLASS, 2, UNDEF_BLESS },
#define BARD_WATER	5
	{ POT_WATER, 0, POTION_CLASS, 1, 0 },	/* blessed 25% of the time */
#define BARD_SCROLL	6
	{ SCR_IDENTIFY, 0, SCROLL_CLASS, 1, UNDEF_BLESS },	/* varies */
#define BARD_INSTRUMENT	7
	{ WOODEN_HARP, 0, TOOL_CLASS, 1, UNDEF_BLESS },
#define BARD_MINOR	8
	{ TIN_WHISTLE, 0, TOOL_CLASS, 1, UNDEF_BLESS },
	{ SPE_VICIOUS_MOCKERY, 0, SPBOOK_CLASS, 1, 1 },
	{ HIGH_BOOTS, 0, ARMOR_CLASS, 1, UNDEF_BLESS },	/* jackboots */
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Cave_man[] = {
#define C_AMMO	2
	{ CLUB, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ SLING, 2, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ FLINT, 0, GEM_CLASS, 15, UNDEF_BLESS },	/* quan is variable */
	{ ROCK, 0, GEM_CLASS, 3, 0 },			/* yields 18..33 */
	{ GAMBESON, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Healer[] = {
	{ SCALPEL, 2, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ LEATHER_GLOVES, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ STETHOSCOPE, 0, TOOL_CLASS, 1, 0 },
	{ POT_HEALING, 0, POTION_CLASS, 4, UNDEF_BLESS },
	{ POT_EXTRA_HEALING, 0, POTION_CLASS, 4, UNDEF_BLESS },
	{ WAN_SLEEP, UNDEF_SPE, WAND_CLASS, 1, UNDEF_BLESS },
	/* always blessed, so it's guaranteed readable */
	{ SPE_HEALING, 0, SPBOOK_CLASS, 1, 1 },
	{ SPE_EXTRA_HEALING, 0, SPBOOK_CLASS, 1, 1 },
	{ SPE_STONE_TO_FLESH, 0, SPBOOK_CLASS, 1, 1 },
	{ APPLE, 0, FOOD_CLASS, 5, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Knight[] = {
	{ LONG_SWORD, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ LANCE, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ STEEL_CUIRASS, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ HELMET, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ SMALL_SHIELD, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ LEATHER_GLOVES, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ APPLE, 0, FOOD_CLASS, 10, 0 },
	{ CARROT, 0, FOOD_CLASS, 10, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Monk[] = {
#define M_BOOK		2
	{ LEATHER_GLOVES, 2, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ ROBE, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ UNDEF_TYP, UNDEF_SPE, SPBOOK_CLASS, 1, 1 },
	{ UNDEF_TYP, UNDEF_SPE, SCROLL_CLASS, 1, UNDEF_BLESS },
	{ POT_HEALING, 0, POTION_CLASS, 3, UNDEF_BLESS },
	{ FOOD_RATION, 0, FOOD_CLASS, 3, 0 },
	{ APPLE, 0, FOOD_CLASS, 5, UNDEF_BLESS },
	{ ORANGE, 0, FOOD_CLASS, 5, UNDEF_BLESS },
	/* Yes, we know fortune cookies aren't really from China.  They were
	 * invented by George Jung in Los Angeles, California, USA in 1916.
	 */
	{ FORTUNE_COOKIE, 0, FOOD_CLASS, 3, UNDEF_BLESS },
	{ 0, 0, 0, 0, 0 }
};
/* the second cutlass of a Pirate who goes by a famous name */
static struct trobj Cutlass[] = {
	{ CUTLASS, 0, WEAPON_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Pirate[] = {
#define PIR_CUTLASS	0
	{ CUTLASS, 0, WEAPON_CLASS, 1, 0 },
#define PIR_KNIVES	1
	{ KNIFE, 0, WEAPON_CLASS, 5, 0 },	/* quan is variable */
#define PIR_ARMOR	2
	{ LEATHER_JACKET, 1, ARMOR_CLASS, 1, 0 },
	{ HIGH_BOOTS, 0, ARMOR_CLASS, 1, 0 },
#define PIR_CRAM	4
	{ CRAM_RATION, 0, FOOD_CLASS, 3, 0 },		/* quan is variable */
#define PIR_SNACK	5
	{ BANANA, 0, FOOD_CLASS, 5, 0 },		/* type and quan vary */
	{ POT_BOOZE, 0, POTION_CLASS, 3, 0 },
	{ UNDEF_TYP, UNDEF_SPE, RING_CLASS, 1, 0 },
	{ PICK_AXE, 0, TOOL_CLASS, 1, 0 },
	{ OILSKIN_SACK, 0, TOOL_CLASS, 1, 0 },
	{ SKELETON_KEY, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Priest[] = {
	{ MACE, 1, WEAPON_CLASS, 1, 1 },
	{ ROBE, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ SMALL_SHIELD, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ POT_WATER, 0, POTION_CLASS, 4, 1 },	/* holy water */
	{ CLOVE_OF_GARLIC, 0, FOOD_CLASS, 1, 0 },
	{ SPRIG_OF_WOLFSBANE, 0, FOOD_CLASS, 1, 0 },
	{ SPE_HEALING, 0, SPBOOK_CLASS, 1, 1 },
	/* two more, from the schools a Priest is not restricted in (see
	   ini_inv()), but not a second healing */
	{ UNDEF_TYP, UNDEF_SPE, SPBOOK_CLASS, 2, 1 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Ranger[] = {
#define RAN_BOW			1
#define RAN_TWO_ARROWS	2
#define RAN_ZERO_ARROWS	3
	{ MESSER, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ BOW, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ ARROW, 2, WEAPON_CLASS, 50, UNDEF_BLESS },
	{ ARROW, 0, WEAPON_CLASS, 30, UNDEF_BLESS },
	{ CLOAK_OF_DISPLACEMENT, 2, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ CRAM_RATION, 0, FOOD_CLASS, 4, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Ninja[] = {
#define N_SHURIKEN	1
	{ BROADSWORD, 0, WEAPON_CLASS, 1, UNDEF_BLESS },	/* ninja-to */
	{ SHURIKEN, 0, WEAPON_CLASS, 10, UNDEF_BLESS },	/* quan is variable */
	{ POT_SICKNESS, 0, POTION_CLASS, 1, 0 },
	{ POT_INVISIBILITY, 0, POTION_CLASS, 1, 1 },
	{ LOCK_PICK, 0, TOOL_CLASS, 1, 0 },	/* osaku; enchantment is meaningless */
	{ LEATHER_CLOAK, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
#define N_BOOTS		6
	{ LOW_BOOTS, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ GRAPPLING_HOOK, 1, TOOL_CLASS, 1, UNDEF_BLESS },	/* kaginawa */
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Rogue[] = {
#define R_DAGGERS	1
	{ STILETTO, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ DAGGER, 0, WEAPON_CLASS, 10, 0 },	/* quan is variable */
	{ GAMBESON, 1, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ POT_SICKNESS, 0, POTION_CLASS, 1, 0 },
	{ LOCK_PICK, 0, TOOL_CLASS, 1, 0 },	/* enchantment is meaningless */
	{ SACK, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Samurai[] = {
#define S_ARROWS	3
	{ KATANA, 0, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ SHORT_SWORD, 0, WEAPON_CLASS, 1, UNDEF_BLESS }, /* wakizashi */
	{ YUMI, 0, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ YA, 0, WEAPON_CLASS, 25, UNDEF_BLESS }, /* variable quan */
	{ BRIGANDINE, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ KNIFE, 0, WEAPON_CLASS, 1, UNDEF_BLESS },	/* for #twoweapon */
	{ 0, 0, 0, 0, 0 }
};
#ifdef TOURIST
static struct trobj Tourist[] = {
#define T_DARTS		0
	{ DART, 2, WEAPON_CLASS, 25, UNDEF_BLESS },	/* quan is variable */
	{ UNDEF_TYP, UNDEF_SPE, FOOD_CLASS, 10, 0 },
	{ POT_EXTRA_HEALING, 0, POTION_CLASS, 2, UNDEF_BLESS },
	{ SCR_MAGIC_MAPPING, 0, SCROLL_CLASS, 4, UNDEF_BLESS },
	{ HAWAIIAN_SHIRT, 2, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ EXPENSIVE_CAMERA, UNDEF_SPE, TOOL_CLASS, 1, 0 },
	{ CREDIT_CARD, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
#endif
static struct trobj Valkyrie[] = {
	{ SPEAR, 1, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ DAGGER, 0, WEAPON_CLASS, 1, UNDEF_BLESS },
	{ SMALL_SHIELD, 3, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ FOOD_RATION, 0, FOOD_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Wizard[] = {
#define W_MULTSTART	2
#define W_MULTEND	6
	{ QUARTERSTAFF, 1, WEAPON_CLASS, 1, 1 },
	{ CLOAK_OF_PROTECTION, 0, ARMOR_CLASS, 1, UNDEF_BLESS },
	{ UNDEF_TYP, UNDEF_SPE, WAND_CLASS, 1, UNDEF_BLESS },
	{ UNDEF_TYP, UNDEF_SPE, RING_CLASS, 2, UNDEF_BLESS },
	{ UNDEF_TYP, UNDEF_SPE, POTION_CLASS, 3, UNDEF_BLESS },
	{ UNDEF_TYP, UNDEF_SPE, SCROLL_CLASS, 3, UNDEF_BLESS },
	{ SPE_FORCE_BOLT, 0, SPBOOK_CLASS, 1, 1 },
	{ SPE_PROTECTION, 0, SPBOOK_CLASS, 1, 1},
	{ UNDEF_TYP, UNDEF_SPE, SPBOOK_CLASS, 1, UNDEF_BLESS },
	{ 0, 0, 0, 0, 0 }
};

static struct trobj Witch[] = {
	{ SICKLE, 1, WEAPON_CLASS, 1, 0 },	/* wielded */
	{ ATHAME, 0, WEAPON_CLASS, 1, 0 },	/* alternate weapon */
	{ BROOM, 0, TOOL_CLASS, 1, 0 },
	{ GAMBESON, 0, ARMOR_CLASS, 1, 0 },
	{ ROBE, 0, ARMOR_CLASS, 1, 0 },
#define WIT_HERB1	5	/* three random herbs: type and quantity set at start */
	{ CLOVE_OF_GARLIC, 0, FOOD_CLASS, 1, 0 },
	{ CLOVE_OF_GARLIC, 0, FOOD_CLASS, 1, 0 },
	{ CLOVE_OF_GARLIC, 0, FOOD_CLASS, 1, 0 },
	{ SACK, 0, TOOL_CLASS, 1, 0 },
	{ UNDEF_TYP, UNDEF_SPE, RING_CLASS, 1, UNDEF_BLESS },
	{ POT_HEALING, 0, POTION_CLASS, 1, UNDEF_BLESS },
	{ POT_EXTRA_HEALING, 0, POTION_CLASS, 1, UNDEF_BLESS },
	{ UNDEF_TYP, UNDEF_SPE, POTION_CLASS, 3, UNDEF_BLESS },
	{ UNDEF_TYP, UNDEF_SPE, SCROLL_CLASS, 3, UNDEF_BLESS },
	{ SPE_SLEEP, 0, SPBOOK_CLASS, 1, 1 },
	{ UNDEF_TYP, UNDEF_SPE, SPBOOK_CLASS, 1, 1 },	/* clerical, divination or healing */
	{ 0, 0, 0, 0, 0 }
};

/*
 *	Optional extra inventory items.
 */

static struct trobj Tinopener[] = {
	{ TIN_OPENER, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Lamp[] = {
	{ OIL_LAMP, 1, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Marker[] = {
	{ MAGIC_MARKER, 19, TOOL_CLASS, 1, 0 },	/* plus 0 to 3, as in vanilla */
	{ 0, 0, 0, 0, 0 }
};

static struct trobj Blindfold[] = {
	{ BLINDFOLD, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Instrument[] = {
	{ WOODEN_FLUTE, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Xtra_food[] = {
	{ UNDEF_TYP, UNDEF_SPE, FOOD_CLASS, 2, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Poison[] = {
	{ POT_SICKNESS, 0, POTION_CLASS, 2, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Pickaxe[] = {
	{ PICK_AXE, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
#ifdef TOURIST
static struct trobj Leash[] = {
	{ LEASH, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
static struct trobj Towel[] = {
	{ TOWEL, 0, TOOL_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
#endif	/* TOURIST */
static struct trobj Wishing[] = {
	{ WAN_WISHING, 3, WAND_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
#ifdef GOLDOBJ
static struct trobj Money[] = {
	{ GOLD_PIECE, 0 , COIN_CLASS, 1, 0 },
	{ 0, 0, 0, 0, 0 }
};
#endif

/* race-based substitutions for initial inventory;
   the weaker cloak for elven rangers is intentional--they shoot better */
static struct inv_sub { short race_pm, item_otyp, subs_otyp; } inv_subs[] = {
    { PM_ELF,	DAGGER,			ELVEN_DAGGER	      },
    { PM_ELF,	SPEAR,			ELVEN_SPEAR	      },
    { PM_ELF,	SHORT_SWORD,		ELVEN_SHORT_SWORD     },
    { PM_ELF,	BOW,			ELVEN_BOW	      },
    { PM_ELF,	ARROW,			ELVEN_ARROW	      },
    { PM_ELF,	HELMET,			ELVEN_LEATHER_HELM    },
 { PM_ELF,	SMALL_SHIELD,		ELVEN_SHIELD	      },
    { PM_ELF,	CLOAK_OF_DISPLACEMENT,	ELVEN_CLOAK	      },
    { PM_ELF,	CRAM_RATION,		LEMBAS_WAFER	      },
    { PM_ELF,	KNIFE,			ELVEN_DAGGER	      },
    { PM_ORC,	DAGGER,			ORCISH_DAGGER	      },
    { PM_ORC,	SPEAR,			ORCISH_SPEAR	      },
    { PM_ORC,	SCIMITAR,		ORCISH_SCIMITAR	      },
    { PM_ORC,	SHORT_SWORD,		ORCISH_SHORT_SWORD    },
    { PM_ORC,	BOW,			ORCISH_BOW	      },
    { PM_ORC,	ARROW,			ORCISH_ARROW	      },
    { PM_ORC,	HELMET,			ORCISH_HELM	      },
    { PM_ORC,	SMALL_SHIELD,		ORCISH_SHIELD	      },
    { PM_ORC,	BUFFCOAT,		ORCISH_GAMBESON      },
    { PM_ORC,	CHAIN_MAIL,		ORCISH_CHAIN_MAIL     },
    { PM_DWARF, SPEAR,			DWARVISH_SPEAR	      },
    { PM_DWARF, SHORT_SWORD,		DWARVISH_SHORT_SWORD  },
    { PM_DWARF, HELMET,			DWARVISH_IRON_HELM    },
    { PM_DWARF, LONG_SWORD,		DWARVISH_BEARDED_AXE  },
 { PM_DWARF, SMALL_SHIELD,		DWARVISH_ROUNDSHIELD  },
 /* { PM_DWARF, PICK_AXE,		DWARVISH_MATTOCK      }, */
    { PM_GNOME, BOW,			CROSSBOW	      },
    { PM_GNOME, ARROW,			CROSSBOW_BOLT	      },
	 { PM_GNOME, HELMET,	GNOMISH_HELM },
	 { PM_GNOME, LOW_BOOTS, GNOMISH_BOOTS },
	 { PM_GNOME, HIGH_BOOTS, GNOMISH_BOOTS },
	 { PM_GNOME, GAMBESON, GNOMISH_SUIT },
    { NON_PM,	STRANGE_OBJECT,		STRANGE_OBJECT	      }
};

static const struct def_skill Skill_A[] = {
    { P_DAGGER, P_BASIC },
    { P_PICK_AXE, P_EXPERT },		{ P_SHORT_SWORD, P_BASIC },
    { P_CURVED_SWORD, P_EXPERT },
    { P_QUARTERSTAFF, P_SKILLED },
    { P_SPEAR, P_EXPERT },
    { P_SLING, P_SKILLED },		{ P_DART, P_BASIC },
    { P_BOOMERANG, P_EXPERT },		{ P_WHIP, P_EXPERT },
    { P_UNICORN_HORN, P_SKILLED },
    { P_ATTACK_SPELL, P_BASIC },	{ P_HEALING_SPELL, P_BASIC },
    { P_DIVINATION_SPELL, P_EXPERT},	{ P_MATTER_SPELL, P_BASIC},
#ifdef STEED
    { P_RIDING, P_BASIC },
#endif
    { P_TWO_WEAPON_COMBAT, P_BASIC },
    { P_BARE_HANDED_COMBAT, P_EXPERT },
    { P_SHIELD, P_BASIC },
    { P_MACE, P_SKILLED },
    { P_NONE, 0 }
};

static const struct def_skill Skill_B[] = {
    { P_DAGGER, P_BASIC },		{ P_AXE, P_EXPERT },
    { P_PICK_AXE, P_SKILLED },	{ P_SHORT_SWORD, P_EXPERT },
    { P_LONG_SWORD, P_SKILLED },
    { P_TWO_HANDED_SWORD, P_EXPERT },	{ P_CURVED_SWORD, P_SKILLED },
    
    { P_MACE, P_SKILLED },		
    { P_FLAIL, P_BASIC },		{ P_HAMMER, P_EXPERT },
    { P_QUARTERSTAFF, P_BASIC },	{ P_SPEAR, P_SKILLED },
    { P_BOW, P_SKILLED },
    { P_ATTACK_SPELL, P_SKILLED }, { P_ESCAPE_SPELL, P_BASIC },
#ifdef STEED
    { P_RIDING, P_BASIC },
#endif
    { P_TWO_WEAPON_COMBAT, P_SKILLED },
    { P_BARE_HANDED_COMBAT, P_MASTER },
    { P_SHIELD, P_SKILLED },
    { P_NONE, 0 }
};

static const struct def_skill Skill_Bard[] = {
    { P_DAGGER, P_EXPERT },
    { P_SHORT_SWORD, P_EXPERT },	{ P_LONG_SWORD, P_BASIC },
    { P_CURVED_SWORD, P_SKILLED },
    { P_FLAIL, P_BASIC },
    { P_QUARTERSTAFF, P_SKILLED },	{ P_POLEARMS, P_BASIC },
    { P_SPEAR, P_SKILLED },		{ P_SLING, P_SKILLED },
    { P_BOW, P_SKILLED },
    { P_CROSSBOW, P_EXPERT },		{ P_DART, P_EXPERT },
    { P_UNICORN_HORN, P_BASIC },
    { P_HEALING_SPELL, P_SKILLED },	{ P_MATTER_SPELL, P_BASIC },
    { P_DIVINATION_SPELL, P_SKILLED },	{ P_ENCHANTMENT_SPELL, P_EXPERT },
    { P_BARDIC_LORE, P_EXPERT },
    { P_BARE_HANDED_COMBAT, P_SKILLED },
    { P_TWO_WEAPON_COMBAT, P_BASIC },
    { P_SHIELD, P_BASIC },
    { P_MACE, P_SKILLED },
    { P_NONE, 0 }
};

static const struct def_skill Skill_C[] = {
    { P_DAGGER, P_SKILLED },
    { P_AXE, P_SKILLED },		{ P_PICK_AXE, P_BASIC },
    { P_MACE, P_EXPERT },
    { P_FLAIL, P_SKILLED },
    { P_HAMMER, P_SKILLED },		{ P_QUARTERSTAFF, P_EXPERT },
    { P_POLEARMS, P_SKILLED },		{ P_SPEAR, P_EXPERT },
    
    { P_BOW, P_SKILLED },		{ P_SLING, P_EXPERT },
    { P_ESCAPE_SPELL, P_SKILLED },	{ P_MATTER_SPELL, P_SKILLED },
    { P_BOOMERANG, P_EXPERT }, { P_BARE_HANDED_COMBAT, P_MASTER },
    { P_TWO_WEAPON_COMBAT, P_BASIC },
    { P_SHIELD, P_BASIC },
    { P_NONE, 0 }
};

static const struct def_skill Skill_H[] = {
    { P_DAGGER, P_EXPERT },
    { P_SHORT_SWORD, P_SKILLED },	{ P_CURVED_SWORD, P_BASIC },
    
    { P_MACE, P_SKILLED },		{ P_QUARTERSTAFF, P_EXPERT },
    { P_POLEARMS, P_BASIC },		{ P_SPEAR, P_BASIC },
    
    { P_SLING, P_SKILLED },		{ P_DART, P_EXPERT },
    { P_UNICORN_HORN, P_EXPERT },
    { P_HEALING_SPELL, P_EXPERT }, { P_ATTACK_SPELL, P_BASIC },
    { P_MATTER_SPELL, P_BASIC },
    { P_ENCHANTMENT_SPELL, P_BASIC },
    { P_CLERIC_SPELL, P_SKILLED },
    { P_BARE_HANDED_COMBAT, P_BASIC },
    { P_BROOMSTICK, P_BASIC },
    { P_NONE, 0 }
};

static const struct def_skill Skill_K[] = {
    { P_DAGGER, P_BASIC },
    { P_AXE, P_EXPERT },		{ P_PICK_AXE, P_BASIC },
    { P_SHORT_SWORD, P_SKILLED },	
    { P_LONG_SWORD, P_EXPERT },	{ P_TWO_HANDED_SWORD, P_EXPERT },
    { P_CURVED_SWORD, P_EXPERT },
    { P_MACE, P_SKILLED },
    { P_FLAIL, P_BASIC },
    { P_HAMMER, P_BASIC },		{ P_POLEARMS, P_EXPERT },
    { P_SPEAR, P_EXPERT },		
    { P_LANCE, P_EXPERT },
    { P_BOW, P_BASIC },			{ P_CROSSBOW, P_SKILLED },
    { P_HEALING_SPELL, P_SKILLED }, { P_CLERIC_SPELL, P_SKILLED },
#ifdef STEED
    { P_RIDING, P_EXPERT },
#endif
    { P_TWO_WEAPON_COMBAT, P_SKILLED },
    { P_BARE_HANDED_COMBAT, P_EXPERT },
    { P_SHIELD, P_EXPERT },
    { P_NONE, 0 }
};

static const struct def_skill Skill_Mon[] = {
    { P_QUARTERSTAFF, P_BASIC },    { P_SPEAR, P_BASIC },
    { P_CROSSBOW, P_BASIC },
    
    { P_ATTACK_SPELL, P_BASIC },    { P_HEALING_SPELL, P_EXPERT },
    { P_DIVINATION_SPELL, P_BASIC },{ P_ENCHANTMENT_SPELL, P_BASIC },
    { P_CLERIC_SPELL, P_SKILLED },  { P_ESCAPE_SPELL, P_BASIC },
    { P_MATTER_SPELL, P_BASIC },
    { P_MARTIAL_ARTS, P_GRAND_MASTER },
    { P_DART, P_BASIC },
    { P_NONE, 0 }
};

static const struct def_skill Skill_N[] = {
    { P_DAGGER, P_EXPERT },
    { P_SHORT_SWORD, P_EXPERT },	{ P_LONG_SWORD, P_EXPERT },
    { P_TWO_HANDED_SWORD, P_BASIC },	{ P_CURVED_SWORD, P_SKILLED },
    { P_MACE, P_SKILLED },		{ P_FLAIL, P_EXPERT },
    { P_HAMMER, P_BASIC },		{ P_POLEARMS, P_SKILLED },
    { P_SPEAR, P_BASIC },
    { P_BOW, P_SKILLED },		{ P_CROSSBOW, P_SKILLED },
    { P_DART, P_EXPERT },
    { P_ATTACK_SPELL, P_BASIC },	{ P_ESCAPE_SPELL, P_SKILLED },
    { P_MATTER_SPELL, P_SKILLED },	{ P_ENCHANTMENT_SPELL, P_SKILLED },
#ifdef STEED
    { P_RIDING, P_BASIC },
#endif
    { P_TWO_WEAPON_COMBAT, P_EXPERT },
    { P_MARTIAL_ARTS, P_MASTER },
    { P_NONE, 0 }
};

static const struct def_skill Skill_Pir[] = {
    { P_DAGGER, P_EXPERT },
    { P_AXE, P_SKILLED },		{ P_PICK_AXE, P_SKILLED },
    { P_SHORT_SWORD, P_BASIC },		{ P_LONG_SWORD, P_EXPERT },
    { P_CURVED_SWORD, P_EXPERT },
    { P_MACE, P_EXPERT },		{ P_FLAIL, P_EXPERT },
    { P_SPEAR, P_EXPERT },
    { P_CROSSBOW, P_EXPERT },		{ P_DART, P_SKILLED },
    { P_WHIP, P_SKILLED },		{ P_UNICORN_HORN, P_BASIC },
    { P_ATTACK_SPELL, P_BASIC },	{ P_DIVINATION_SPELL, P_BASIC },
    { P_ENCHANTMENT_SPELL, P_BASIC },	{ P_ESCAPE_SPELL, P_SKILLED },
    { P_TWO_WEAPON_COMBAT, P_SKILLED },
    { P_BARE_HANDED_COMBAT, P_EXPERT },
    { P_NONE, 0 }
};

static const struct def_skill Skill_P[] = {
    { P_MACE, P_EXPERT },
    { P_FLAIL, P_EXPERT },
    { P_HAMMER, P_EXPERT },		{ P_QUARTERSTAFF, P_EXPERT },
    { P_POLEARMS, P_SKILLED },		{ P_SPEAR, P_SKILLED },
    { P_CURVED_SWORD, P_SKILLED },
    
    { P_LANCE, P_BASIC },		{ P_BOW, P_SKILLED },
    { P_SLING, P_BASIC },		{ P_CROSSBOW, P_EXPERT },
    { P_DART, P_BASIC },		
    { P_BOOMERANG, P_BASIC },		{ P_UNICORN_HORN, P_SKILLED },
    { P_HEALING_SPELL, P_EXPERT },	{ P_DIVINATION_SPELL, P_EXPERT },
    { P_CLERIC_SPELL, P_EXPERT }, { P_MATTER_SPELL, P_BASIC },
    { P_ATTACK_SPELL, P_BASIC },
    { P_BARE_HANDED_COMBAT, P_BASIC },
    { P_SHIELD, P_BASIC },
    { P_NONE, 0 }
};

static const struct def_skill Skill_R[] = {
    { P_DAGGER, P_EXPERT },
    { P_SHORT_SWORD, P_EXPERT },	
    { P_LONG_SWORD, P_SKILLED },	{ P_TWO_HANDED_SWORD, P_BASIC },
    { P_CURVED_SWORD, P_SKILLED },
    { P_MACE, P_SKILLED },
    { P_FLAIL, P_BASIC },
    { P_HAMMER, P_BASIC },		{ P_POLEARMS, P_BASIC },
    { P_SPEAR, P_BASIC },		{ P_CROSSBOW, P_EXPERT },
    { P_DART, P_EXPERT },		
    { P_DIVINATION_SPELL, P_SKILLED },	{ P_ESCAPE_SPELL, P_SKILLED },
    { P_MATTER_SPELL, P_SKILLED },
#ifdef STEED
    { P_RIDING, P_BASIC },
#endif
    { P_TWO_WEAPON_COMBAT, P_EXPERT },
    { P_BARE_HANDED_COMBAT, P_EXPERT },
    { P_SHIELD, P_BASIC },
    { P_NONE, 0 }
};

static const struct def_skill Skill_Ran[] = {
    { P_DAGGER, P_BASIC },
    { P_AXE, P_SKILLED },	 { P_PICK_AXE, P_BASIC },
    { P_SHORT_SWORD, P_SKILLED }, { P_LONG_SWORD, P_BASIC },
    { P_FLAIL, P_SKILLED },	 { P_HAMMER, P_BASIC },
    { P_QUARTERSTAFF, P_BASIC }, { P_POLEARMS, P_SKILLED },
    { P_SPEAR, P_EXPERT },	 
    { P_CURVED_SWORD, P_EXPERT },
    { P_BOW, P_EXPERT },
    { P_SLING, P_EXPERT },	 { P_CROSSBOW, P_EXPERT },
    { P_DART, P_EXPERT },	 
    { P_BOOMERANG, P_EXPERT },	 { P_WHIP, P_BASIC },
    { P_HEALING_SPELL, P_BASIC }, { P_MATTER_SPELL, P_BASIC },
    { P_DIVINATION_SPELL, P_EXPERT },
    { P_ESCAPE_SPELL, P_BASIC },
#ifdef STEED
    { P_RIDING, P_BASIC },
#endif
    { P_TWO_WEAPON_COMBAT, P_SKILLED },
    { P_BARE_HANDED_COMBAT, P_BASIC },
    { P_MACE, P_BASIC },
    { P_SHIELD, P_SKILLED },
    { P_NONE, 0 }
};

static const struct def_skill Skill_S[] = {
    { P_DAGGER, P_SKILLED },
    { P_SHORT_SWORD, P_EXPERT },	
    { P_LONG_SWORD, P_EXPERT },		{ P_TWO_HANDED_SWORD, P_EXPERT },
    { P_CURVED_SWORD, P_BASIC },
    { P_FLAIL, P_SKILLED },		{ P_QUARTERSTAFF, P_BASIC },
    { P_POLEARMS, P_SKILLED },		{ P_SPEAR, P_BASIC },
    { P_LANCE, P_SKILLED },
    { P_BOW, P_EXPERT },		
    { P_ATTACK_SPELL, P_SKILLED },	{ P_CLERIC_SPELL, P_SKILLED },
#ifdef STEED
    { P_RIDING, P_SKILLED },
#endif
    { P_TWO_WEAPON_COMBAT, P_EXPERT },
    { P_MARTIAL_ARTS, P_MASTER },
    { P_SHIELD, P_SKILLED },
    { P_DART, P_EXPERT },
    { P_NONE, 0 }
};

#ifdef TOURIST
static const struct def_skill Skill_T[] = {
    { P_DAGGER, P_EXPERT },
    { P_AXE, P_SKILLED },		{ P_PICK_AXE, P_BASIC },
    { P_SHORT_SWORD, P_EXPERT },	
    { P_LONG_SWORD, P_SKILLED },		{ P_TWO_HANDED_SWORD, P_BASIC },
    { P_CURVED_SWORD, P_SKILLED },
    { P_MACE, P_SKILLED },		
    { P_FLAIL, P_BASIC },		{ P_HAMMER, P_BASIC },
    { P_QUARTERSTAFF, P_BASIC },	{ P_POLEARMS, P_BASIC },
    { P_SPEAR, P_SKILLED },		
    { P_LANCE, P_BASIC },
    { P_BOW, P_BASIC },			{ P_SLING, P_BASIC },
    { P_CROSSBOW, P_BASIC },		{ P_DART, P_EXPERT },
    { P_BOOMERANG, P_BASIC },
    { P_WHIP, P_BASIC },		{ P_UNICORN_HORN, P_SKILLED },
    { P_DIVINATION_SPELL, P_BASIC },	{ P_ENCHANTMENT_SPELL, P_BASIC },
    { P_ESCAPE_SPELL, P_SKILLED }, { P_MATTER_SPELL, P_BASIC },
#ifdef STEED
    { P_RIDING, P_BASIC },
#endif
    { P_TWO_WEAPON_COMBAT, P_SKILLED },
    { P_BARE_HANDED_COMBAT, P_SKILLED },
    { P_SHIELD, P_BASIC },
    { P_BROOMSTICK, P_BASIC },
    { P_NONE, 0 }
};
#endif /* TOURIST */

static const struct def_skill Skill_V[] = {
    { P_DAGGER, P_EXPERT },		{ P_AXE, P_EXPERT },
    { P_PICK_AXE, P_SKILLED },		{ P_SHORT_SWORD, P_SKILLED },
    { P_LONG_SWORD, P_EXPERT },
    { P_TWO_HANDED_SWORD, P_EXPERT },	{ P_CURVED_SWORD, P_BASIC },
    { P_HAMMER, P_EXPERT },
    { P_QUARTERSTAFF, P_BASIC },	{ P_POLEARMS, P_SKILLED },
    { P_SPEAR, P_EXPERT },		
    { P_LANCE, P_SKILLED },
    { P_SLING, P_BASIC },
    { P_ATTACK_SPELL, P_BASIC },	{ P_ESCAPE_SPELL, P_BASIC },
#ifdef STEED
    { P_RIDING, P_SKILLED },
#endif
    { P_TWO_WEAPON_COMBAT, P_SKILLED },
    { P_BARE_HANDED_COMBAT, P_EXPERT },
    { P_SHIELD, P_EXPERT },
    { P_NONE, 0 }
};

static const struct def_skill Skill_Wit[] = {
    { P_DAGGER, P_EXPERT },
    { P_QUARTERSTAFF, P_EXPERT },	{ P_SHORT_SWORD, P_SKILLED },
    { P_UNICORN_HORN, P_SKILLED },	{ P_MACE, P_BASIC },
    { P_BOW, P_BASIC },			{ P_DART, P_SKILLED },
    { P_ENCHANTMENT_SPELL, P_EXPERT },	{ P_HEALING_SPELL, P_EXPERT },
    { P_DIVINATION_SPELL, P_EXPERT },	{ P_CLERIC_SPELL, P_SKILLED },
    { P_ESCAPE_SPELL, P_SKILLED },	{ P_MATTER_SPELL, P_BASIC },
    { P_ATTACK_SPELL, P_BASIC },
    { P_BARE_HANDED_COMBAT, P_BASIC },
    { P_BROOMSTICK, P_EXPERT },
    { P_NONE, 0 }
};

static const struct def_skill Skill_W[] = {
    { P_DAGGER, P_EXPERT },
    { P_QUARTERSTAFF, P_EXPERT },
    { P_DART, P_SKILLED },
    { P_ATTACK_SPELL, P_EXPERT },	{ P_HEALING_SPELL, P_EXPERT },
    { P_DIVINATION_SPELL, P_EXPERT },	{ P_ENCHANTMENT_SPELL, P_EXPERT },
    { P_CLERIC_SPELL, P_BASIC },	{ P_ESCAPE_SPELL, P_EXPERT },
    { P_MATTER_SPELL, P_EXPERT },
#ifdef STEED
    { P_RIDING, P_BASIC },
#endif
    { P_BARE_HANDED_COMBAT, P_BASIC },
    { P_MACE, P_BASIC },
    { P_BROOMSTICK, P_SKILLED },
    { P_NONE, 0 }
};


STATIC_OVL void
knows_object(obj)
register int obj;
{
	discover_object(obj,TRUE,FALSE);
	objects[obj].oc_pre_discovered = 1;	/* not a "discovery" */
}

/* Know ordinary (non-magical) objects of a certain class,
 * like all gems except the loadstone and luckstone.
 */
STATIC_OVL void
knows_class(sym)
register char sym;
{
	register int ct;
	for (ct = 1; ct < NUM_OBJECTS; ct++)
		if (objects[ct].oc_class == sym && !objects[ct].oc_magic)
			knows_object(ct);
}

/* Easter egg: a male Pirate named Edward Teach (Blackbeard), or a female
   one named Grainne Mhaol (Grace O'Malley), starts with a second cutlass.
   Case doesn't matter, and an underscore counts as a space. */
STATIC_OVL boolean
pirate_legend()
{
	char nm[PL_NSIZ];
	char *p;

	(void) strncpy(nm, plname, sizeof nm - 1);
	nm[sizeof nm - 1] = '\0';
	for (p = nm; *p; p++)
	    if (*p == '_') *p = ' ';
	return (boolean) (flags.female ? !strcmpi(nm, "Grainne Mhaol")
				       : !strcmpi(nm, "Edward Teach"));
}

STATIC_OVL void
u_init_roll()
{
	register int i;

	flags.female = flags.initgend;
	flags.beginner = 1;

	/* zero u, including pointer values --
	 * necessary when aborting from a failed restore */
	(void) memset((genericptr_t)&u, 0, sizeof(u));
	u.ustuck = (struct monst *)0;

#if 0	/* documentation of more zero values as desirable */
	u.usick_cause[0] = 0;
	u.uluck  = u.moreluck = 0;
# ifdef TOURIST
	uarmu = 0;
# endif
	uarm = uarmc = uarmh = uarms = uarmg = uarmf = 0;
	uwep = uball = uchain = uleft = uright = 0;
	uswapwep = uquiver = ulauncher = 0;
	u.twoweap = 0;
	u.ublessed = 0;				/* not worthy yet */
	u.ugangr   = 0;				/* gods not angry */
	u.ugifts   = 0;				/* no divine gifts bestowed */
# ifdef ELBERETH
	u.uevent.uhand_of_elbereth = 0;
# endif
	u.uevent.uheard_tune = 0;
	u.uevent.uopened_dbridge = 0;
	u.uevent.udemigod = 0;		/* not a demi-god yet... */
	u.udg_cnt = 0;
	u.mh = u.mhmax = u.mtimedone = 0;
	u.uz.dnum = u.uz0.dnum = 0;
	u.utotype = 0;
#endif	/* 0 */

	u.uz.dlevel = 1;
	u.uz0.dlevel = 0;
	u.utolev = u.uz;

	u.umoved = FALSE;
	u.umortality = 0;
	u.ugrave_arise = NON_PM;

	u.umonnum = u.umonster = (flags.female &&
			urole.femalenum != NON_PM) ? urole.femalenum :
			urole.malenum;
	set_uasmon();

	u.ulevel = 0;	/* set up some of the initial attributes */
	u.uhp = u.uhpmax = newhp();
	u.uenmax = urole.enadv.infix + urace.enadv.infix;
	if (urole.enadv.inrnd > 0)
	    u.uenmax += rnd(urole.enadv.inrnd);
	if (urace.enadv.inrnd > 0)
	    u.uenmax += rnd(urace.enadv.inrnd);
	/* casters always start with at least 5 Pw */
	if (u.uenmax < 5 && (Role_if(PM_BARD) || Role_if(PM_WIZARD) ||
		Role_if(PM_WITCH) || Role_if(PM_PRIEST) || Role_if(PM_HEALER)))
	    u.uenmax = 5;
	u.uen = u.uenmax;
	u.uenmaxpeak = u.uenmax;
	u.uspellprot = 0;
	u.uacdebuff = u.uacdebufftime = 0;
	adjabil(0,1);
	u.ulevel = u.ulevelmax = u.ulevelpeak = 1;

	u.u_telepathy_dist = 0;

	init_uhunger();
	for (i = 0; i <= MAXSPELL; i++) spl_book[i].sp_id = NO_SPELL;
	u.ublesscnt = 300;			/* no prayers just yet */
	u.ualignbase[A_CURRENT] = u.ualignbase[A_ORIGINAL] = u.ualign.type =
			aligns[flags.initalign].value;
	u.ulycn = NON_PM;

#if defined(BSD) && !defined(POSIX_TYPES)
	(void) time((long *)&u.ubirthday);
#else
	(void) time(&u.ubirthday);
#endif

	/* who has the Candelabrum of Invocation: Vlad one time in two, the
	   gugs one in twenty, and each of five demons nine in a hundred */
	{
	    int cand = rn2(100);
	    u.uevent.candholder = (cand < 50) ? 0 : (cand < 55) ? 1 : 2;
	}

	/*
	 *  For now, everyone starts out with a night vision range of 1 and
	 *  their xray range disabled.
	 */
	u.nv_range   =  1;
	u.xray_range = -1;

	/* Everyone knows what the scroll of identify is. */
	knows_object(SCR_IDENTIFY);
	knows_object(POT_WATER);	/* "clear potion" is plain to see */

	/*** Role-specific initializations ***/
	switch (Role_switch) {
	/* rn2(100) > 50 necessary for some choices because some
	 * random number generators are bad enough to seriously
	 * skew the results if we use rn2(2)...  --KAA
	 */
	case PM_ARCHEOLOGIST:
		ini_inv(Archeologist);
		if(!rn2(10)) ini_inv(Tinopener);
		else if(!rn2(4)) ini_inv(Lamp);
		else if(!rn2(5)) ini_inv(Marker);	/* NetHack 5.0 */
		knows_object(SACK);
		knows_object(TOUCHSTONE);
		skill_init(Skill_A);
		lore_init();	/* a lesser #lore: enchantments only */
		break;
	case PM_BARBARIAN:
		if (rn2(100) >= 50) {	/* see above comment */
		    Barbarian[B_MAJOR].trotyp = BATTLE_AXE;
		    Barbarian[B_MINOR].trotyp = SHORT_SWORD;
		}
		ini_inv(Barbarian);
		if(!rn2(6)) ini_inv(Lamp);
		knows_class(WEAPON_CLASS);
		knows_class(ARMOR_CLASS);
		skill_init(Skill_B);
		break;
	case PM_CAVEMAN:
		Cave_man[C_AMMO].trquan = rn1(11, 20);	/* 20..30 */
		ini_inv(Cave_man);
		skill_init(Skill_C);
		break;
	case PM_PIRATE:
		{
		    static const short snacks[] = { BANANA, ORANGE, JERKY,
						    GRAPEFRUIT };
		    struct obj *otmp;
		    boolean legend;

		    /* a little plunder: 100 + 5d10, so 105..150 */
#ifndef GOLDOBJ
		    u.ugold = u.ugold0 = 100 + d(5, 10);
#else
		    u.umoney0 = 100 + d(5, 10);
#endif
		    Pirate[PIR_KNIVES].trquan = 4 + rnd(4);		/* 5..8 */
		    Pirate[PIR_CRAM].trquan = rn1(3, 2);		/* 2..4 */
		    Pirate[PIR_SNACK].trotyp = snacks[rn2(SIZE(snacks))];
		    Pirate[PIR_SNACK].trquan = rn1(7, 3);		/* 3..9 */
		    /* an uncursed +1 leather jacket or +0 oilskin cloak */
		    if (rn2(2)) {
			Pirate[PIR_ARMOR].trotyp = OILSKIN_CLOAK;
			Pirate[PIR_ARMOR].trspe = 0;
		    }
		    ini_inv(Pirate);
		    legend = pirate_legend();
		    if (legend) ini_inv(Cutlass);
		    /* the cutlass, knives and pick-axe are rustproof */
		    for (otmp = invent; otmp; otmp = otmp->nobj)
			if (otmp->otyp == CUTLASS || otmp->otyp == KNIFE ||
			    otmp->otyp == ELVEN_DAGGER ||
			    otmp->otyp == PICK_AXE) {
			    otmp->oerodeproof = 1;
			    otmp->rknown = 1;
			}
		    /* the second cutlass is the off-hand one, ahead of the
		       pick-axe that would otherwise have the slot */
		    if (legend) {
			struct obj *second = (struct obj *) 0;

			for (otmp = invent; otmp; otmp = otmp->nobj)
			    if (otmp->otyp == CUTLASS && otmp != uwep)
				second = otmp;
			if (second) setuswapwep(second);
		    }
		    knows_object(OILSKIN_CLOAK);
		    knows_object(OILSKIN_SACK);
		    /* a Pirate knows every curved sword on sight */
		    for (i = 1; i < NUM_OBJECTS; i++)
			if (objects[i].oc_class == WEAPON_CLASS &&
			    objects[i].oc_skill == P_CURVED_SWORD)
			    knows_object(i);
		    skill_init(Skill_Pir);
		}
		break;
	case PM_BARD:
		/* a travelling minstrel carries a little money: 100..350 */
#ifndef GOLDOBJ
		u.ugold = u.ugold0 = rn1(251, 100);
#else
		u.umoney0 = rn1(251, 100);
#endif
		Bard[BARD_APPLES].trquan = rn1(4, 3);
		Bard[BARD_ORANGES].trquan = rn1(4, 3);
		/* a potion of water, blessed one time in four (never cursed) */
		Bard[BARD_WATER].trbless = !rn2(4);
		/* one scroll out of a handful of useful ones */
		switch (rn2(10)) {
		case 0: Bard[BARD_SCROLL].trotyp = SCR_IDENTIFY; break;
		case 1: Bard[BARD_SCROLL].trotyp = SCR_ENCHANT_WEAPON; break;
		case 2: Bard[BARD_SCROLL].trotyp = SCR_ENCHANT_ARMOR; break;
		case 3: Bard[BARD_SCROLL].trotyp = SCR_REMOVE_CURSE; break;
		case 4: Bard[BARD_SCROLL].trotyp = SCR_MAGIC_MAPPING; break;
		case 5: Bard[BARD_SCROLL].trotyp = SCR_FIRE; break;
		case 6: Bard[BARD_SCROLL].trotyp = SCR_ICE; break;
		case 7: Bard[BARD_SCROLL].trotyp = SCR_STINKING_CLOUD; break;
		case 8: Bard[BARD_SCROLL].trotyp = SCR_SHOCKING_GRASP; break;
		default: Bard[BARD_SCROLL].trotyp = SCR_CONFUSE_MONSTER; break;
		}
		if (Race_if(PM_ORC))
		    Bard[BARD_INSTRUMENT].trotyp = rn2(2) ? BUGLE : TOOLED_HORN;
		else
		    Bard[BARD_INSTRUMENT].trotyp =
				rn2(2) ? WOODEN_HARP : WOODEN_FLUTE;
		if (rn2(20) < 3) Bard[BARD_MINOR].trotyp = BELL;
		ini_inv(Bard);
		/* the starting spellbook of sleep teaches the spell Lullaby needs */
		/* bards know their instruments and a bardic repertoire */
		knows_object(WOODEN_FLUTE);
		knows_object(MAGIC_FLUTE);
		knows_object(TOOLED_HORN);
		knows_object(FROST_HORN);
		knows_object(FIRE_HORN);
		knows_object(HORN_OF_PLENTY);
		knows_object(WOODEN_HARP);
		knows_object(MAGIC_HARP);
		knows_object(BELL);
		knows_object(BUGLE);
		knows_object(LEATHER_DRUM);
		knows_object(DRUM_OF_EARTHQUAKE);
		knows_object(TIN_WHISTLE);
		knows_object(MAGIC_WHISTLE);
		knows_object(SPE_SLEEP);
		knows_object(SPE_VICIOUS_MOCKERY);
		knows_object(SPE_CONFUSE_MONSTER);
		knows_object(SPE_SLOW_MONSTER);
		knows_object(SPE_CAUSE_FEAR);
		knows_object(SPE_CHARM_MONSTER);
		{
		    /* a handful of random non-tool magical items */
		    int ct, tries;
		    for (ct = rn1(11, 5), tries = 0; ct > 0 && tries < 1000;
								tries++) {
			int otyp = rn2(NUM_OBJECTS);
			if (OBJ_NAME(objects[otyp]) &&
			    objects[otyp].oc_magic &&
			    objects[otyp].oc_class != TOOL_CLASS &&
			    objects[otyp].oc_class != ILLOBJ_CLASS &&
			    !objects[otyp].oc_unique &&
			    objects[otyp].oc_prob > 0 &&
			    !objects[otyp].oc_name_known) {
			    knows_object(otyp);
			    ct--;
			}
		    }
		}
		skill_init(Skill_Bard);
		lore_init();
		break;
	case PM_HEALER:
#ifndef GOLDOBJ
		u.ugold = u.ugold0 = rn1(1000, 1001);
#else
		u.umoney0 = rn1(1000, 1001);
#endif
		ini_inv(Healer);
		if(!rn2(25)) ini_inv(Lamp);
		knows_object(POT_FULL_HEALING);
		skill_init(Skill_H);
		break;
	case PM_KNIGHT:
		ini_inv(Knight);
		knows_class(WEAPON_CLASS);
		knows_class(ARMOR_CLASS);
		/* give knights chess-like mobility
		 * -- idea from wooledge@skybridge.scl.cwru.edu */
		HJumping |= FROMOUTSIDE;
		skill_init(Skill_K);
		break;
	case PM_MONK:
		switch (rn2(90) / 30) {
		case 0: Monk[M_BOOK].trotyp = SPE_HEALING; break;
		case 1: Monk[M_BOOK].trotyp = SPE_PROTECTION; break;
		case 2: Monk[M_BOOK].trotyp = SPE_SLEEP; break;
		}
		ini_inv(Monk);
		if(!rn2(4)) ini_inv(Marker);	/* NetHack 5.0 */
		else if(!rn2(10)) ini_inv(Lamp);
		knows_class(ARMOR_CLASS);
		skill_init(Skill_Mon);
		break;
	case PM_PRIEST:
		ini_inv(Priest);
		if(!rn2(5)) ini_inv(Marker);	/* NetHack 5.0 */
		else if(!rn2(10)) ini_inv(Lamp);
		knows_object(POT_WATER);
		skill_init(Skill_P);
		/* KMH, conduct --
		 * Some may claim that this isn't agnostic, since they
		 * are literally "priests" and they have holy water.
		 * But we don't count it as such.  Purists can always
		 * avoid playing priests and/or confirm another player's
		 * role in their YAAP.
		 */
		break;
	case PM_RANGER:
		/* one Ranger in four starts with lucky arrows instead */
		Ranger[RAN_TWO_ARROWS].trotyp = rn2(4) ? ARROW : LUCKY_ARROW;
		Ranger[RAN_TWO_ARROWS].trquan = rn1(10, 50);
		Ranger[RAN_ZERO_ARROWS].trquan = rn1(10, 30);
		ini_inv(Ranger);
		skill_init(Skill_Ran);
		break;
	case PM_ROGUE:
		Rogue[R_DAGGERS].trquan = rnd(8) + 8;	/* 9..16 */
#ifndef GOLDOBJ
		u.ugold = u.ugold0 = 0;
#else
		u.umoney0 = 0;
#endif
		ini_inv(Rogue);
		if(!rn2(5)) ini_inv(Blindfold);
		knows_object(SACK);
		skill_init(Skill_R);
		break;
	case PM_NINJA:
		Ninja[N_SHURIKEN].trquan = 10 + d(2,6);	/* 12..22 */
		/* one time in ten, +1 ninja tabi (elven boots) instead of the
		   low boots */
		if (!rn2(10)) Ninja[N_BOOTS].trotyp = ELVEN_BOOTS;
		ini_inv(Ninja);
		skill_init(Skill_N);
		break;
	case PM_SAMURAI:
		Samurai[S_ARROWS].trquan = rn1(20, 26);
		ini_inv(Samurai);
		if(!rn2(5)) ini_inv(Blindfold);
		knows_class(WEAPON_CLASS);
		knows_class(ARMOR_CLASS);
		skill_init(Skill_S);
		break;
#ifdef TOURIST
	case PM_TOURIST:
		Tourist[T_DARTS].trquan = rn1(20, 21);
		u.uluck = rnd(2);	/* a tourist starts out with some luck */
#ifndef GOLDOBJ
		u.ugold = u.ugold0 = rnd(1000);
#else
		u.umoney0 = rnd(1000);
#endif
		ini_inv(Tourist);
		if(!rn2(25)) ini_inv(Tinopener);
		else if(!rn2(25)) ini_inv(Leash);
		else if(!rn2(25)) ini_inv(Towel);
		else if(!rn2(20)) ini_inv(Marker);	/* NetHack 5.0 */
		skill_init(Skill_T);
		break;
#endif
	case PM_VALKYRIE:
		/* dwarvish Valkyries keep a dwarvish bearded axe (the old
		   long-sword substitute) rather than a dwarvish spear */
		if (Race_if(PM_DWARF)) Valkyrie[0].trotyp = DWARVISH_BEARDED_AXE;
		ini_inv(Valkyrie);
		if(!rn2(6)) ini_inv(Lamp);
		knows_class(WEAPON_CLASS);
		knows_class(ARMOR_CLASS);
		skill_init(Skill_V);
		break;
	case PM_WITCH: {
		static const short herbs[] = { CLOVE_OF_GARLIC, CARROT,
				EUCALYPTUS_LEAF, SPRIG_OF_WOLFSBANE };
		int h, k, j, otyp;

		/* three different herbs, one to three of each */
		for (h = 0; h < 3; h++) {
		    do {
			k = rn2(SIZE(herbs));
			for (j = 0; j < h; j++)
			    if (Witch[WIT_HERB1 + j].trotyp == herbs[k]) break;
		    } while (j < h);
		    Witch[WIT_HERB1 + h].trotyp = herbs[k];
		    Witch[WIT_HERB1 + h].trquan = rn1(3, 1);
		}
		ini_inv(Witch);
		if (!rn2(10)) ini_inv(Marker);	/* one witch in ten */
		/* a witch already knows 1d6 potions and a spellbook in
		   addition to what she carries (her starting scrolls are known
		   as well) */
		for (h = rnd(6); h > 0; h--) {
		    otyp = rnd_class(POT_GAIN_ABILITY, POT_WATER);
		    if (otyp) knows_object(otyp);
		}
		otyp = rnd_class(SPE_DIG, SPE_BLANK_PAPER);
		if (otyp) knows_object(otyp);
		skill_init(Skill_Wit);
		lore_init();
		break;
	}
	case PM_WIZARD:
		ini_inv(Wizard);
		if(!rn2(5)) ini_inv(Blindfold);
		if(!rn2(10)) ini_inv(Marker);	/* one wizard in ten */
		skill_init(Skill_W);
		break;

	default:	/* impossible */
		break;
	}


	/*** Race-specific initializations ***/
	switch (Race_switch) {
	case PM_HUMAN:
	    /* Nothing special */
	    break;

	case PM_ELF:
	    /*
	     * Elves are people of music and song, or they are warriors.
	     * Non-warriors get an instrument.  We use a kludge to
	     * get only non-magic instruments.
	     */
	    if (Role_if(PM_PRIEST) || Role_if(PM_WIZARD)) {
		static int trotyp[] = {
		    WOODEN_FLUTE, TOOLED_HORN, WOODEN_HARP,
		    BELL, BUGLE, LEATHER_DRUM
		};
		Instrument[0].trotyp = trotyp[rn2(SIZE(trotyp))];
		ini_inv(Instrument);
	    }

	    /* Elves can recognize all elvish objects */
	    knows_object(ELVEN_SHORT_SWORD);
	    knows_object(ELVEN_ARROW);
	    knows_object(ELVEN_BOW);
	    knows_object(ELVEN_SPEAR);
	    knows_object(ELVEN_DAGGER);
	    knows_object(ELVEN_BROADSWORD);
	    knows_object(ELVEN_MITHRIL_COAT);
	    knows_object(ELVEN_LEATHER_HELM);
	    knows_object(ELVEN_SHIELD);
	    knows_object(ELVEN_BOOTS);
	    knows_object(ELVEN_CLOAK);
	    break;

	case PM_DWARF:
	    /* Dwarves can recognize all dwarvish objects */
	    knows_object(DWARVISH_SPEAR);
	    knows_object(DWARVISH_SHORT_SWORD);
	    knows_object(DWARVISH_MATTOCK);
	    knows_object(DWARVISH_IRON_HELM);
	    knows_object(DWARVISH_MITHRIL_COAT);
	    knows_object(DWARVISH_CLOAK);
	    knows_object(DWARVISH_ROUNDSHIELD);
		 if (!rn2(4) && !Role_if(PM_ARCHEOLOGIST))
		 {
			 /* Wise dwarves bring their toy to the dungeons. */
			 ini_inv(Pickaxe);
		 }
	    break;

	case PM_GNOME:
		 /* Gnomes don't see how silly they really look */
		 knows_object(GNOMISH_HELM);
		 knows_object(GNOMISH_BOOTS);
		 knows_object(GNOMISH_SUIT);
		 knows_object(AKLYS);			  /* they're all carrying one! */
	    break;

	case PM_ORC:
	    /* compensate for generally inferior equipment */
	    if (!Role_if(PM_WIZARD))
			ini_inv(Xtra_food);
		 /* Orcs are naughty and carry poison */
		 ini_inv(Poison);
	    /* Orcs can recognize all orcish objects */
	    knows_object(ORCISH_SHORT_SWORD);
	    knows_object(ORCISH_ARROW);
	    knows_object(ORCISH_BOW);
	    knows_object(ORCISH_SPEAR);
	    knows_object(ORCISH_DAGGER);
	    knows_object(ORCISH_CHAIN_MAIL);
	    knows_object(ORCISH_GAMBESON);
	    knows_object(ORCISH_HELM);
	    knows_object(ORCISH_SHIELD);
	    knows_object(URUK_HAI_SHIELD);
	    knows_object(ORCISH_CLOAK);
		 knows_object(POT_SICKNESS);
	    break;

	default:	/* impossible */
		break;
	}

	if (discover)
		ini_inv(Wishing);

#ifdef WIZARD
	/* with rerolling enabled, u_init() reads the wizkit once the
	   player has settled on a character */
	if (wizard && !flags.reroll)
		read_wizkit();
#endif

#ifndef GOLDOBJ
	u.ugold0 += hidden_gold();	/* in case sack has gold in it */
#else
	if (u.umoney0) ini_inv(Money);
	u.umoney0 += hidden_gold();	/* in case sack has gold in it */
#endif

	find_ac();			/* get initial ac value */
	init_attr(Role_if(PM_CAVEMAN) ? 80 : 75);	/* init attribute values */
	/* racial adjustments to the starting attributes (never past the
	   race's maximum) */
	{
	    int radj[A_MAX], k;
	    for (k = 0; k < A_MAX; k++) radj[k] = 0;
	    if (Race_if(PM_HUMAN))	radj[rn2(A_MAX)] += 2;
	    else if (Race_if(PM_ELF))	radj[A_DEX]++, radj[A_INT]++;
	    else if (Race_if(PM_DWARF))	radj[A_CON]++, radj[A_WIS]++;
	    else if (Race_if(PM_GNOME))	radj[A_CHA]++, radj[A_CON]++;
	    else if (Race_if(PM_ORC))	radj[A_STR]++, radj[A_CON]++;
	    for (k = 0; k < A_MAX; k++)
		while (radj[k]-- > 0 && ABASE(k) < ATTRMAX(k)) {
		    ABASE(k)++;
		    AMAX(k)++;
		}
	}
	max_rank_sz();			/* set max str size for class ranks */
/*
 *	Do we really need this?
 */
	for(i = 0; i < A_MAX; i++)
	    if(!rn2(20)) {
		register int xd = rn2(7) - 2;	/* biased variation */
		(void) adjattrib(i, xd, TRUE);
		if (ABASE(i) < AMAX(i)) AMAX(i) = ABASE(i);
	    }

	fit_inventory();

	return;
}

/* make sure you can carry all you have - especially for Tourists */
STATIC_OVL void
fit_inventory()
{
	while (inv_weight() > 0) {
		if (adjattrib(A_STR, 1, TRUE)) continue;
		if (adjattrib(A_CON, 1, TRUE)) continue;
		/* only get here when didn't boost strength or constitution */
		break;
	}
}

/* what a horrible night to have a curse */
STATIC_OVL void
u_init_shambler()
{
	register int i;
	struct permonst* shambler = &mons[PM_SHAMBLING_HORROR];
	struct attack* attkptr;

	shambler->mlevel += rnd(6)-3;				/* shuffle level */
	shambler->mmove = rn2(10)+9;				/* slow to very fast */
	shambler->ac = rn2(21)-10;					/* any AC */
	shambler->mr = rn2(5)*25;					/* varying amounts of MR */
	shambler->maligntyp = rn2(21)-10;			/* any alignment */
	/* attacks...?  */
	for (i = 0; i < rnd(4); i++) {
		attkptr = &shambler->mattk[i];
		attkptr->aatyp = rn2(AT_GAZE);		/* limit it to semi-normal attacks for now */
		/* theoretically rnd(AT_GAZE)-3 should work since these are uchar, but
		 * let's not totally confuse the poor people browsing... */
		if (attkptr->aatyp == AT_BOOM) {
			attkptr->aatyp = AT_MAGC;
		}
		if (attkptr->aatyp == AT_EXPL) {
			attkptr->aatyp = AT_WEAP;
		}
		attkptr->adtyp = 0;
		/* Don't let the special Rider attacks be used here 
		 * ...everything else is fair game :D */
		while (attkptr->adtyp == 0 || attkptr->adtyp == AD_DETH ||
					attkptr->adtyp == AD_PEST || attkptr->adtyp == AD_FAMN ||
					attkptr->adtyp == AD_SPC1 || attkptr->adtyp == AD_SPC2) {
			attkptr->adtyp = rnd(AD_CORR);
		}
		if (attkptr->aatyp == AT_MAGC) {
			attkptr->adtyp = AD_CLRC + rn2(2);	 /* AT_MAGC must correspond to a spell type */
		}
		if (attkptr->aatyp == AT_BREA) {
			attkptr->adtyp == AD_RBRE;				 /* Tiamat's breath weapon if you're a breather at all :)  */
		}
		attkptr->damn = 2;							 /* we're almost sure to get this wrong first time */
		attkptr->damd = 10;							 /* either too high or too low */
	}
	shambler->msize = rn2(MZ_GIGANTIC+1);	/* any size */
	shambler->cwt = 20;							/* fortunately moot as it's flagged NOCORPSE */
	shambler->cnutrit = 20;						/* see above */
	shambler->msound = rn2(MS_HUMANOID);	/* any but the specials */
	shambler->mresists = 0;
	for (i = 0; i < rnd(6); i++) {
		shambler->mresists |= (1 << rn2(8));		/* physical resistances... */
	}
	for (i = 0; i < rnd(5); i++) {
		shambler->mresists |= (0x100 << rn2(7));	/* 'different' resistances, even clumsy */
	}
	shambler->mconveys = 0;						/* flagged NOCORPSE */
	/*
	 * now time for the random flags.  this will likely produce
	 * a number of complete trainwreck monsters at first, but
	 * every so often something will dial up nasty stuff
	 */
	shambler->mflags1 = 0;
	for (i = 0; i < rnd(17); i++) {
		shambler->mflags1 |= (1 << rn2(33));		/* trainwreck this way :D */
	}
	shambler->mflags1 &= ~M1_UNSOLID;				/* no ghosts */
	shambler->mflags1 &= ~M1_WALLWALK;				/* no wall-walkers */

	shambler->mflags2 = M2_NOPOLY | M2_HOSTILE;	/* Don't let the player be one of these yet. */
	for (i = 0; i < rnd(17); i++) {
		shambler->mflags2 |= (1 << rn2(33));
	}
	shambler->mflags2 &= ~M2_MERC;					/* no guards */
	shambler->mflags2 &= ~M2_PEACEFUL;				/* no peacefuls */
	shambler->mflags2 &= ~M2_WERE;					/* no lycanthropes */
	shambler->mflags2 &= ~M2_PNAME;					/* not a proper name */

	for (i = 0; i < rnd(5); i++) {
		shambler->mflags3 |= (0x100 << rn2(6));	/* no covetous, but any of the middle M3_ flags are OK */
	}
	if (rn2(2)) {
		shambler->mflags4 |= (1 << rn2(4));			/* don't overload it with vulnerabilities */
	}

}

/* Everything a reroll has to put back the way it was before the first
   character was made: the starting-inventory tables (ini_inv() uses them up
   and some roles overwrite entries), the object discoveries the role and the
   items made, and the random-item exclusions.  mode 1 = remember,
   0 = put back, 2 = forget again. */
static struct trobj_backup {
	struct trobj *tab;
	unsigned size;
	genericptr_t saved;
} trobj_tables[] = {
#define TT(t) { t, (unsigned) sizeof t, (genericptr_t) 0 }
	TT(Archeologist), TT(Barbarian), TT(Bard), TT(Cave_man), TT(Healer),
	TT(Knight), TT(Monk), TT(Pirate), TT(Priest), TT(Ranger), TT(Ninja),
	TT(Rogue), TT(Samurai), TT(Tourist), TT(Valkyrie), TT(Wizard),
	TT(Witch), TT(Tinopener), TT(Lamp), TT(Marker), TT(Blindfold),
	TT(Instrument), TT(Xtra_food), TT(Poison), TT(Pickaxe), TT(Leash),
	TT(Towel), TT(Wishing), TT(Money), TT(Cutlass),
#undef TT
	{ (struct trobj *) 0, 0, (genericptr_t) 0 }
};
STATIC_OVL void
reroll_state(mode)
int mode;
{
	struct trobj_backup *t;

	for (t = trobj_tables; t->tab; t++) {
	    if (mode == 1) {
		t->saved = alloc(t->size);
		(void) memcpy(t->saved, (genericptr_t) t->tab, t->size);
	    } else if (mode == 0) {
		(void) memcpy((genericptr_t) t->tab, t->saved, t->size);
	    } else if (t->saved) {
		free(t->saved);
		t->saved = (genericptr_t) 0;
	    }
	}
	/* object discoveries, then the random-item exclusions */
	remember_discoveries(mode);
	if (mode == 0)
	    nocreate = nocreate2 = nocreate3 = nocreate4 = STRANGE_OBJECT;
}

/* The menu for rerolling attributes and inventory (NetHack 5.0 option
   "reroll").  Returns TRUE, and counts the reroll, if the player asked for
   another character. */
STATIC_OVL boolean
reroll_menu()
{
	winid win;
	anything any;
	menu_item *pick_list = (menu_item *) 0;
	struct obj *otmp;
	char buf[BUFSZ];
	int choice = 0;

	if (program_state.done_hup) return FALSE;

	win = create_nhwindow(NHW_MENU);
	start_menu(win);
	any.a_void = 0;

	Sprintf(buf, "%s %s %s %s", aligns[flags.initalign].adj,
		genders[flags.initgend].adj, urace.adj,
		(flags.female && urole.name.f) ? urole.name.f : urole.name.m);
	*buf = highc(*buf);
	add_menu(win, NO_GLYPH, &any, 0, 0, ATR_BOLD, buf, MENU_UNSELECTED);

	/* the attributes go above the inventory so they stay on the first
	   page when a long inventory (Wizard, Tourist) needs more than one;
	   attributes (Dex) were rolled after the first find_ac() */
	find_ac();
	if (ACURR(A_STR) > 18) {
	    if (ACURR(A_STR) > STR18(100))
		Sprintf(buf, "St:%2d", ACURR(A_STR) - 100);
	    else if (ACURR(A_STR) < STR18(100))
		Sprintf(buf, "St:18/%02d", ACURR(A_STR) - 18);
	    else
		Strcpy(buf, "St:18/**");
	} else
	    Sprintf(buf, "St:%-1d", ACURR(A_STR));
	Sprintf(eos(buf), " Dx:%-1d Co:%-1d In:%-1d Wi:%-1d Ch:%-1d  HP:%d Pw:%d AC:%d",
		ACURR(A_DEX), ACURR(A_CON), ACURR(A_INT), ACURR(A_WIS),
		ACURR(A_CHA), u.uhp, u.uen, u.uac);
	add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, buf, MENU_UNSELECTED);

	any.a_int = 1;
	add_menu(win, NO_GLYPH, &any, 'p', 0, ATR_NONE,
		 "start the game with this character", MENU_UNSELECTED);
	any.a_int = 2;
	add_menu(win, NO_GLYPH, &any, 'r', 0, ATR_NONE,
		 "reroll another character", MENU_UNSELECTED);
	any.a_void = 0;
	add_menu(win, NO_GLYPH, &any, 0, 0, ATR_NONE, "", MENU_UNSELECTED);

	for (otmp = invent; otmp; otmp = otmp->nobj)
	    add_menu(win, obj_to_glyph(otmp), &any, 0, 0, ATR_NONE,
		     doname(otmp), MENU_UNSELECTED);

	/* the status lines belong to a game that has not begun; keep the
	   window system from drawing them under the menu */
	flags.botl = flags.botlx = 0;
	clear_nhwindow(WIN_STATUS);
	end_menu(win, "Reroll this character?");
	if (select_menu(win, PICK_ONE, &pick_list) > 0) {
	    choice = pick_list[0].item.a_int;
	    free((genericptr_t) pick_list);
	} else {
	    /* menu closed without choosing: ask again, but a second
	       cancel (or a hangup) means stop asking */
	    destroy_nhwindow(win);
	    clear_nhwindow(WIN_STATUS);
	    return (boolean) (yn("Reroll this character?") == 'y' &&
			      ++flags.numrerolls);
	}
	destroy_nhwindow(win);
	clear_nhwindow(WIN_STATUS);

	if (choice == 2) {
	    ++flags.numrerolls;
	    return TRUE;
	}
	return FALSE;
}

void
u_init()
{
	boolean rr = flags.reroll;

	flags.numrerolls = 0L;
	if (rr) reroll_state(1);
	u_init_roll();
	while (rr && reroll_menu()) {
	    while (invent) useupall(invent);
	    reroll_state(0);
	    u_init_roll();
	}
	if (rr) {
	    reroll_state(2);
#ifdef WIZARD
	    if (wizard) {
		read_wizkit();
		find_ac();
		fit_inventory();
	    }
#endif
	}
	u_init_shambler();
}

/* a witch's random starting spellbook: clerical, divination or healing */
STATIC_OVL boolean
witch_book_school(otyp)
int otyp;
{
    int s = spell_skilltype(otyp);

    return (s == P_CLERIC_SPELL || s == P_DIVINATION_SPELL ||
	    s == P_HEALING_SPELL);
}

/* skills aren't initialized, so we use the role-specific skill lists */
STATIC_OVL boolean
restricted_spell_discipline(otyp)
int otyp;
{
    const struct def_skill *skills;
    int this_skill = spell_skilltype(otyp);

    switch (Role_switch) {
     case PM_ARCHEOLOGIST:	skills = Skill_A; break;
     case PM_BARBARIAN:		skills = Skill_B; break;
     case PM_CAVEMAN:		skills = Skill_C; break;
     case PM_HEALER:		skills = Skill_H; break;
     case PM_KNIGHT:		skills = Skill_K; break;
     case PM_MONK:		skills = Skill_Mon; break;
     case PM_NINJA:		skills = Skill_N; break;
     case PM_PRIEST:		skills = Skill_P; break;
     case PM_RANGER:		skills = Skill_Ran; break;
     case PM_BARD:		skills = Skill_Bard; break;
     case PM_PIRATE:		skills = Skill_Pir; break;
     case PM_ROGUE:		skills = Skill_R; break;
     case PM_SAMURAI:		skills = Skill_S; break;
#ifdef TOURIST
     case PM_TOURIST:		skills = Skill_T; break;
#endif
     case PM_VALKYRIE:		skills = Skill_V; break;
     case PM_WITCH:		skills = Skill_Wit; break;
     case PM_WIZARD:		skills = Skill_W; break;
     default:			skills = 0; break;	/* lint suppression */
    }

    while (skills->skill != P_NONE) {
	if (skills->skill == this_skill) return FALSE;
	++skills;
    }
    return TRUE;
}

STATIC_OVL void
ini_inv(trop)
register struct trobj *trop;
{
	struct obj *obj;
	int otyp, i;

	while (trop->trclass) {
		if (trop->trotyp != UNDEF_TYP) {
			otyp = (int)trop->trotyp;
			if (urace.malenum != PM_HUMAN) {
			    /* substitute specific items for generic ones */
			    for (i = 0; inv_subs[i].race_pm != NON_PM; ++i)
				if (inv_subs[i].race_pm == urace.malenum &&
					otyp == inv_subs[i].item_otyp) {
				    otyp = inv_subs[i].subs_otyp;
				    break;
				}
			}
			obj = mksobj(otyp, TRUE, FALSE);
		} else {	/* UNDEF_TYP */
		/*
		 * For random objects, do not create certain overly powerful
		 * items: wand of wishing, ring of levitation, or the
		 * polymorph/polymorph control combination.  Specific objects,
		 * i.e. the discovery wishing, are still OK.
		 * Also, don't get a couple of really useless items.  (Punishment
		 * is left out too, for every role.)
		 */
			obj = mkobj(trop->trclass, FALSE);
			otyp = obj->otyp;
			while (otyp == WAN_WISHING
				|| otyp == nocreate
				|| otyp == nocreate2
				|| otyp == nocreate3
				|| otyp == nocreate4
#ifdef ELBERETH
				|| otyp == RIN_LEVITATION
#endif
				/* 'useless' items */
				|| otyp == POT_HALLUCINATION
				|| otyp == POT_ACID
				|| otyp == SCR_AMNESIA
				|| otyp == SCR_PUNISHMENT
				/* a witch has her own way with genocide */
				|| (otyp == SCR_GENOCIDE && Role_if(PM_WITCH))
				|| otyp == SCR_FIRE
				|| otyp == SCR_FLOOD
				|| otyp == SCR_BLANK_PAPER
				|| otyp == SPE_BLANK_PAPER
				|| otyp == RIN_AGGRAVATE_MONSTER
				|| otyp == RIN_HUNGER
				/* uncontrolled polymorph and teleportation are
				   a hazard to a starting hero: these rings
				   only come with the matching control ring,
				   which must already be in the inventory.
				   (A starting ring of polymorph control rules
				   out a ring of polymorph, so in practice only
				   teleportation can get through.) */
				|| (otyp == RIN_POLYMORPH &&
				    !carrying(RIN_POLYMORPH_CONTROL))
				|| (otyp == RIN_TELEPORTATION &&
				    !carrying(RIN_TELEPORT_CONTROL))
				/* orcs are already poison resistant
				   (NetHack 3.6.1 fix) */
				|| (otyp == RIN_POISON_RESISTANCE &&
				    Race_if(PM_ORC))
				|| otyp == WAN_NOTHING
				/* Monks don't use weapons */
				|| (otyp == SCR_ENCHANT_WEAPON &&
				    Role_if(PM_MONK))
				/* wizard patch -- they already have one
				   and the polymorph wand lets wizards go nuts with spellbooks too easily */
				|| ((otyp == SPE_FORCE_BOLT || otyp == SPE_PROTECTION ||
				     otyp == WAN_POLYMORPH) &&
				    Role_if(PM_WIZARD))
				/* never a second copy of a book already carried */
				|| (obj->oclass == SPBOOK_CLASS && carrying(otyp))
				/* powerful spells are either useless to
				   low level players or unbalancing; also
				   spells in restricted skill categories */
				|| (obj->oclass == SPBOOK_CLASS &&
				    (objects[otyp].oc_level > 3 ||
				    restricted_spell_discipline(otyp) ||
				    (Role_if(PM_WITCH) &&
				     !witch_book_school(otyp)) ||
				    /* a priest's two random books come
				       on top of the book of healing */
				    (Role_if(PM_PRIEST) &&
				     otyp == SPE_HEALING)))
							) {
				dealloc_obj(obj);
				obj = mkobj(trop->trclass, FALSE);
				otyp = obj->otyp;
			}

			/* Don't start with +0 or negative rings */
			if (objects[otyp].oc_charged && obj->spe <= 0)
				obj->spe = rne(3);
			/* Pirates' rings are always +1 to +3 */
			if (Role_if(PM_PIRATE) && obj->oclass == RING_CLASS &&
				objects[otyp].oc_charged)
				obj->spe = rnd(3);

			/* Heavily relies on the fact that 1) we create wands
			 * before rings, 2) that we create rings before
			 * spellbooks, and that 3) not more than 1 object of a
			 * particular symbol is to be prohibited.  (For more
			 * objects, we need more nocreate variables...)
			 */
			switch (otyp) {
			    case WAN_POLYMORPH:
			    case RIN_POLYMORPH:
			    case POT_POLYMORPH:
				nocreate = RIN_POLYMORPH_CONTROL;
				break;
			    case RIN_POLYMORPH_CONTROL:
				/* no ring of polymorph alongside it either
				   (so none is ever created: see above) */
				nocreate = RIN_POLYMORPH;
				nocreate2 = SPE_POLYMORPH_CREATURE;
				nocreate3 = POT_POLYMORPH;
			}
			/* Don't have 2 of the same ring or spellbook */
			if (obj->oclass == RING_CLASS ||
			    obj->oclass == SPBOOK_CLASS)
				nocreate4 = otyp;
		}

#ifdef GOLDOBJ
		if (trop->trclass == COIN_CLASS) {
			/* no "blessed" or "identified" money */
			obj->quan = u.umoney0;
		} else {
#endif
			obj->dknown = obj->bknown = obj->rknown = 1;
			if (objects[otyp].oc_uses_known) obj->known = 1;
			obj->oeroded = 0;
			obj->cursed = 0;
			if (obj->opoisoned && u.ualign.type != A_CHAOTIC)
			    obj->opoisoned = 0;
			if (obj->oclass == WEAPON_CLASS ||
				obj->oclass == TOOL_CLASS) {
			    obj->quan = (long) trop->trquan;
			    trop->trquan = 1;
			} else if (obj->oclass == GEM_CLASS &&
				is_graystone(obj) && obj->otyp != FLINT) {
			    obj->quan = 1L;
			}
			if (trop->trspe != UNDEF_SPE)
			    obj->spe = trop->trspe;
			/* a starting magic marker holds 19 to 22 charges */
			if (obj->otyp == MAGIC_MARKER)
			    obj->spe += rn2(4);
			if (trop->trbless != UNDEF_BLESS)
			    obj->blessed = trop->trbless;
#ifdef GOLDOBJ
		}
#endif
		/* defined after setting otyp+quan + blessedness */
		obj->owt = weight(obj);
		obj = addinv(obj);

		/* Make the type known if necessary */
		if (OBJ_DESCR(objects[otyp]) && obj->known)
			discover_object(otyp, TRUE, FALSE);
		if (otyp == OIL_LAMP)
			discover_object(POT_OIL, TRUE, FALSE);

		if(obj->oclass == ARMOR_CLASS){
			if (is_shield(obj) && !uarms) {
				setworn(obj, W_ARMS);
				if (uswapwep) setuswapwep((struct obj *) 0);
			} else if (is_helmet(obj) && !uarmh)
				setworn(obj, W_ARMH);
			else if (is_gloves(obj) && !uarmg)
				setworn(obj, W_ARMG);
#ifdef TOURIST
			else if (is_shirt(obj) && !uarmu)
				setworn(obj, W_ARMU);
#endif
			else if (is_cloak(obj) && !uarmc)
				setworn(obj, W_ARMC);
			else if (is_belt(obj) && !uarmb)
				setworn(obj, W_ARMB);
			else if (is_boots(obj) && !uarmf)
				setworn(obj, W_ARMF);
			else if (is_suit(obj) && !uarm)
				setworn(obj, W_ARM);
		}

		if (obj->oclass == WEAPON_CLASS || is_weptool(obj) ||
			otyp == TIN_OPENER || otyp == FLINT || otyp == ROCK) {
			/* In order: fill the quiver first if possible, then launcher;
			 * then the rest will sort themselves out later. */
			if (!uquiver && (is_ammo(obj) || is_missile(obj) || (is_thrown(obj) && obj->quan > 1))) setuqwep(obj);
			else if (!ulauncher && is_launcher(obj)) setulauncher(obj);
			/* don't put ammo in weapon slots */
			else if (!is_ammo(obj) && !is_missile(obj)) {
				if (!uwep) setuwep(obj);
				/* the Ninja's kaginawa is not a second weapon */
				else if (!uswapwep && otyp != GRAPPLING_HOOK) setuswapwep(obj);
			}
		}
		if (obj->oclass == SPBOOK_CLASS &&
				obj->otyp != SPE_BLANK_PAPER)
		    initialspell(obj);

#if !defined(PYRAMID_BUG) && !defined(MAC)
		if(--trop->trquan) continue;	/* make a similar object */
#else
		if(trop->trquan) {		/* check if zero first */
			--trop->trquan;
			if(trop->trquan)
				continue;	/* make a similar object */
		}
#endif
		trop++;
	}
}

/*u_init.c*/
