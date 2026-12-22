#ifndef DR_COMMON_H
#define DR_COMMON_H

#include <QFile>
#include <QString>

static const char *const DERAILLEUR_DATE_STRING = "December 13, 2026";
static const char *const DERAILLEUR_RELEASE_STRING = "r16";

#define DR_CONTROL_PORT_P1 0
#define DR_CONTROL_PORT_P2 1
#define DR_CONTROL_PORT_P3 2
#define DR_CONTROL_PORT_P4 3
#define DR_CONTROL_PORT_SIZE 4

#define DR_DEFAULT_WINDOW_WIDTH 1040
#define DR_DEFAULT_WINDOW_HEIGHT 585

/* Enums */

/**
 * A character, as decided by the board context
 * If you create a `switch` against this type, make sure not to include a
 * `default`, so we can easily identify fixes to make if we add new characters.
 */
typedef enum
{
  DR_CHARACTER_MARIO = 1,
  DR_CHARACTER_LUIGI,
  DR_CHARACTER_PEACH,
  DR_CHARACTER_YOSHI,
  DR_CHARACTER_WARIO,
  DR_CHARACTER_DONKEY_KONG,

  DR_CHARACTER_WALUIGI,
  DR_CHARACTER_DAISY,

  DR_CHARACTER_TOAD,
  DR_CHARACTER_BOO,
  DR_CHARACTER_KOOPA_KID,
  DR_CHARACTER_KOOPA_KID_R,
  DR_CHARACTER_KOOPA_KID_G,
  DR_CHARACTER_KOOPA_KID_B,

  DR_CHARACTER_TOADETTE,

  DR_CHARACTER_BIRDO,
  DR_CHARACTER_DRY_BONES,

  DR_CHARACTER_BLOOPER,
  DR_CHARACTER_HAMMER_BRO,

/*
  DR_CHARACTER_KOOPA_TROOPA,
  DR_CHARACTER_SHY_GUY,
  DR_CHARACTER_MAGIKOOPA,

  DR_CHARACTER_BOWSER_JR,

  DR_CHARACTER_ROSALINA,
  DR_CHARACTER_SPIKE,

  DR_CHARACTER_DIDDY_KONG,

  DR_CHARACTER_BOWSER,
  DR_CHARACTER_GOOMBA,
  DR_CHARACTER_MONTY_MOLE,
  DR_CHARACTER_POM_POM,

  DR_CHARACTER_PAULINE,
  DR_CHARACTER_NINJI,
*/
} dr_character;

#define DR_CHARACTER_INVALID ((dr_character)0)
#define DR_CHARACTER_SIZE (DR_CHARACTER_HAMMER_BRO + 1)

static constexpr const char *dr_character_name(dr_character c)
{
  switch (c)
  {
  case DR_CHARACTER_MARIO:
    return "Mario";
  case DR_CHARACTER_LUIGI:
    return "Luigi";
  case DR_CHARACTER_PEACH:
    return "Peach";
  case DR_CHARACTER_YOSHI:
    return "Yoshi";
  case DR_CHARACTER_WARIO:
    return "Wario";
  case DR_CHARACTER_DONKEY_KONG:
    return "Donkey Kong";
  case DR_CHARACTER_DAISY:
    return "Daisy";
  case DR_CHARACTER_WALUIGI:
    return "Waluigi";
  case DR_CHARACTER_TOAD:
    return "Toad";
  case DR_CHARACTER_BOO:
    return "Boo";
  case DR_CHARACTER_KOOPA_KID:
    return "Koopa Kid";
  case DR_CHARACTER_KOOPA_KID_R:
    return "Red K. Kid";
  case DR_CHARACTER_KOOPA_KID_G:
    return "Green K. Kid";
  case DR_CHARACTER_KOOPA_KID_B:
    return "Blue K. Kid";
  case DR_CHARACTER_TOADETTE:
    return "Toadette";
  case DR_CHARACTER_BIRDO:
    return "Birdo";
  case DR_CHARACTER_DRY_BONES:
    return "Dry Bones";
  case DR_CHARACTER_BLOOPER:
    return "Blooper";
  case DR_CHARACTER_HAMMER_BRO:
    return "Hammer Bro";
/*
  case DR_CHARACTER_KOOPA_TROOPA:
    return "Koopa Troopa";
  case DR_CHARACTER_SHY_GUY:
    return "Shy Guy";
  case DR_CHARACTER_MAGIKOOPA:
    return "Magikoopa";
  case DR_CHARACTER_BOWSER_JR:
    return "Bowser Jr.";
  case DR_CHARACTER_ROSALINA:
    return "Rosalina";
  case DR_CHARACTER_SPIKE:
    return "Spike";
  case DR_CHARACTER_DIDDY_KONG:
    return "Diddy Kong";
  case DR_CHARACTER_BOWSER:
    return "Bowser";
  case DR_CHARACTER_GOOMBA:
    return "Goomba";
  case DR_CHARACTER_MONTY_MOLE:
    return "Monty Mole";
  case DR_CHARACTER_POM_POM:
    return "Pom Pom";
  case DR_CHARACTER_PAULINE:
    return "Pauline";
  case DR_CHARACTER_NINJI:
    return "Ninji";
*/
  }

  return "Unknown";
}

typedef enum
{
  DR_CONTROL_TYPE_INVALID = 0,

  DR_CONTROL_TYPE_HUMAN,
  DR_CONTROL_TYPE_CPU,

  DR_CONTROL_TYPE_SIZE
} dr_control_type;

typedef enum
{
  DR_CORE_INVALID = 0,

  /// Mupen64Plus-Next, Nintendo 64 emulator
  DR_CORE_MUPEN64PLUSNEXT,

  /// Dolphin, GameCube/Wii emulator
  DR_CORE_DOLPHIN,

  /// mGBA, Game Boy Advance emulator
  DR_CORE_MGBA,

  /// Flycast, Sega Dreamcast emulator
  DR_CORE_FLYCAST,

  /// FCEUmm, Nintendo Entertainment System emulator
  DR_CORE_FCEUMM,

  /// Snes9x, Super Nintendo Entertainment System emulator
  DR_CORE_SNES9X,

  /// Genesis Plus GX, Sega SG-1000, Master System, Mega Drive/Genesis, Sega/Mega CD emulator
  DR_CORE_GENESISPLUSGX,

  /// melonDS DS, Nintendo DS emulator
  DR_CORE_MELONDSDS,

  DR_CORE_SIZE
} dr_core;

/// Display name of a libretro core, e.g. "Mupen64Plus-Next".
static inline const char *dr_core_name(dr_core core)
{
  switch (core)
  {
  case DR_CORE_MUPEN64PLUSNEXT:
    return "Mupen64Plus-Next";
  case DR_CORE_DOLPHIN:
    return "Dolphin";
  case DR_CORE_MGBA:
    return "mGBA";
  case DR_CORE_FLYCAST:
    return "Flycast";
  case DR_CORE_FCEUMM:
    return "FCEUmm";
  case DR_CORE_SNES9X:
    return "Snes9x";
  case DR_CORE_GENESISPLUSGX:
    return "Genesis Plus GX";
  case DR_CORE_MELONDSDS:
    return "melonDS DS";
  default:
    return "Unknown";
  }
}

typedef enum
{
  DR_DIFFICULTY_INVALID = 0,

  DR_DIFFICULTY_VERY_EASY,
  DR_DIFFICULTY_EASY,
  DR_DIFFICULTY_NORMAL,
  DR_DIFFICULTY_HARD,
  DR_DIFFICULTY_VERY_HARD,

  DR_DIFFICULTY_SIZE
} dr_difficulty;

static inline const char *dr_difficulty_name(dr_difficulty d)
{
  switch (d)
  {
  case DR_DIFFICULTY_VERY_EASY:
    return "Very Easy";
  case DR_DIFFICULTY_EASY:
    return "Easy";
  case DR_DIFFICULTY_NORMAL:
    return "Normal";
  case DR_DIFFICULTY_HARD:
    return "Hard";
  case DR_DIFFICULTY_VERY_HARD:
    return "Very Hard";
  default:
    return "Unknown";
  }
}

typedef enum
{
  DR_ENDIANNESS_INVALID = 0,

  DR_ENDIANNESS_LITTLE,
  DR_ENDIANNESS_BIG,

  /// For Mupen64 -- treat every access as a series of 32bit words flipped
  /// from big to little
  DR_ENDIANNESS_WORDFLIPPED,

  DR_ENDIANNESS_SIZE
} dr_endianness;

typedef enum
{
  DR_OK = 0,

  DR_ERR_INVALID_PARAMETER,
  DR_ERR_MEMORY_ACCESS_CORE,

  DR_ERROR_SIZE
} dr_error;

typedef enum
{
  DR_GAME_INVALID = 0,

  DR_GAME_MARIOPARTY1,
  DR_GAME_MARIOPARTY2,
  DR_GAME_MARIOPARTY3,
  DR_GAME_MARIOPARTY4,
  DR_GAME_MARIOPARTY5,
  DR_GAME_MARIOPARTY6,
  DR_GAME_MARIOPARTY7,
  DR_GAME_MARIOPARTY8,
  DR_GAME_MARIOPARTYDS,
  DR_GAME_MARIOPARTY9,
  DR_GAME_SONICSHUFFLE,

  DR_GAME_SIZE
} dr_game;

typedef enum
{
  DR_GUEST_INVALID = 0,

  DR_GUEST_DOLPHIN,
  DR_GUEST_MARIOPARTY1,
  DR_GUEST_MARIOPARTY2,
  DR_GUEST_MARIOPARTY3,
  DR_GUEST_MARIOPARTY4,
  DR_GUEST_MARIOPARTY5,
  DR_GUEST_MARIOPARTY6,
  DR_GUEST_MARIOPARTY7,
  DR_GUEST_KIRBYAIRRIDE,
  DR_GUEST_SMASHREMIX,
  DR_GUEST_MARIOTENNIS,
  DR_GUEST_MARIOKART64,
  DR_GUEST_MARIOPARTYADVANCE,
  DR_GUEST_MARIOPARTYE,
  DR_GUEST_MARIOKARTDOUBLEDASH,
  DR_GUEST_POKEMONSTADIUM2,
  DR_GUEST_KIRBY64,
  DR_GUEST_BANJOTOOIE,
  DR_GUEST_MARIOPARTY9,
  DR_GUEST_SONICSHUFFLE,
  DR_GUEST_MARIOPARTY8,
  DR_GUEST_SUPERMARIOBROS3,
  DR_GUEST_YOSHISISLAND,
  DR_GUEST_MARIOGOLF,
  DR_GUEST_STARFOX64,
  DR_GUEST_MARIOKARTWII,
  DR_GUEST_POKEMONSTADIUM,
  DR_GUEST_WIIPARTY,
  DR_GUEST_MARYKATEANDASHLEYSWEET16LICENSEDTODRIVE,
  DR_GUEST_SONICSECRETRINGS,
  DR_GUEST_DONKEYKONG64,
  DR_GUEST_FAMILYPARTY30GREATGAMES,
  DR_GUEST_DRROBOTNIKSMEANBEANMACHINE,
  DR_GUEST_DRMARIO64,
  DR_GUEST_MARIOSUPERSTARBASEBALL,
  DR_GUEST_CONKERSBADFURDAY,
  DR_GUEST_IMAGINEPARTYBABYZ,

  DR_GUEST_SIZE
} dr_guest;

/**
 * Which console family a host game belongs to. The player artwork ships in one
 * set per family (assets/player-32px/n64, .../gcwii and .../nds), so a guest drawing the
 * board's players picks the set that matches the host it was launched from.
 */
typedef enum
{
  DR_HOST_PLATFORM_INVALID = 0,

  DR_HOST_PLATFORM_N64,
  DR_HOST_PLATFORM_GCWII,
  DR_HOST_PLATFORM_DS,

  DR_HOST_PLATFORM_SIZE
} dr_host_platform;

/// The art-set directory name for `platform`. Anything else uses the
/// GameCube/Wii set, which is the one that covers every dr_character.
static inline const char *dr_host_platform_dir(dr_host_platform platform)
{
  switch (platform)
  {
  case DR_HOST_PLATFORM_N64:
    return "n64";
  case DR_HOST_PLATFORM_DS:
    return "nds";
  default:
    return "gcwii";
  }
}

/// Resource path for a player's 32px icon in `platform`'s art set. The N64 and
/// DS sets only draw the characters those games have, so anyone they are
/// missing falls back to the GameCube/Wii art rather than coming out blank.
static inline QString dr_player_icon_32px(dr_host_platform platform, dr_character character)
{
  const QString path = QString(":/assets/player-32px/%1/%2.png")
    .arg(QString::fromUtf8(dr_host_platform_dir(platform)))
    .arg(static_cast<int>(character));

  if (QFile::exists(path))
    return path;

  return QString(":/assets/player-32px/gcwii/%1.png").arg(static_cast<int>(character));
}

/// Resource path for a player's panel portrait in `platform`'s art set (N64
/// 28x28, DS 24x24, GameCube/Wii 64x64). A character missing from that set
/// falls back to the GameCube/Wii panel, then to the 32px icon.
static inline QString dr_player_panel(dr_host_platform platform, dr_character character)
{
  const QString path = QString(":/assets/player-panel/%1/%2.png")
    .arg(QString::fromUtf8(dr_host_platform_dir(platform)))
    .arg(static_cast<int>(character));
  const QString gcwii_path = QString(":/assets/player-panel/gcwii/%1.png")
    .arg(static_cast<int>(character));

  if (QFile::exists(path))
    return path;
  if (QFile::exists(gcwii_path))
    return gcwii_path;

  return dr_player_icon_32px(platform, character);
}

typedef enum
{
  DR_LOG_INFO = 0,
  DR_LOG_WARN,
  DR_LOG_ERROR,

  DR_LOG_SIZE
} dr_log_level;

/// What a host wants done about mic mini-games when candidates are rolled. MP6 and
/// MP7 build separate mic and non-mic roulette lists and say which through
/// dr_host_state_t::mic, so they ask for one or the other; every other board has
/// no such split and takes whatever comes.
typedef enum
{
  DR_MIC_ANY = 0, /* mic mini-games are eligible alongside the rest */
  DR_MIC_OFF,     /* never roll a mic mini-game */
  DR_MIC_ONLY,    /* roll nothing but mic mini-games */

  DR_MIC_SIZE
} dr_mic_mode;

typedef enum
{
  DR_MINIGAME_INVALID = 0,

  /**
   * Mini-game where all 4 players are against each other
   * Used in all games
   */
  DR_MINIGAME_4P,

  /**
   * Mini-game where 1 player is against the other three
   * Used in all games
   */
  DR_MINIGAME_1V3,

  /**
   * Mini-game where 2 groups of two are against each other
   * Used in all games
   */
  DR_MINIGAME_2V2,

  /**
   * Mini-game where a single player receives coins
   * Used in: 1
   */
  DR_MINIGAME_1P,

  /**
   * Slightly longer 4P mini-game which ends in a different results scene
   * Used in: 2 3
   */
  DR_MINIGAME_BATTLE,

  /**
   * Mini-game where a single player receives an item
   * Used in: 2 3
   */
  DR_MINIGAME_ITEM,

  DR_MINIGAME_DUEL,

  /**
   * Mini-game where one player bets coins to play a gambling game
   * Used in: 3
   */
  DR_MINIGAME_GAME_GUY,

  /**
   * Mini-game where players compete to survive, losers are punished
   * Used in: 4 5 6 7
   * @see `DR_MINIGAME_RESULT_BOWSER_FAILURE` and
   *   `DR_MINIGAME_RESULT_BOWSER_SUCCESS`
   */
  DR_MINIGAME_BOWSER,

  /**
   * Mini-game where players are rewarded coins with a multiplier
   * Used in: 5 6 7
   */
  DR_MINIGAME_DK,

  /**
   * Mini-game where two players work together to clear a challenge
   * Used in: Wii Party, 9
   */
  DR_MINIGAME_PAIR,

  /**
   * A special mini-game that doesn't fit any of the categories and will
   * probably stay unsupported
   */
  DR_MINIGAME_SPECIAL,

  DR_MINIGAME_SIZE
} dr_minigame_type;

static inline const char *dr_minigame_type_name(dr_minigame_type t)
{
  switch (t)
  {
  case DR_MINIGAME_4P:
    return "4P";
  case DR_MINIGAME_1V3:
    return "1v3";
  case DR_MINIGAME_2V2:
    return "2v2";
  case DR_MINIGAME_1P:
    return "1P";
  case DR_MINIGAME_BATTLE:
    return "Battle";
  case DR_MINIGAME_ITEM:
    return "Item";
  case DR_MINIGAME_DUEL:
    return "Duel";
  case DR_MINIGAME_GAME_GUY:
    return "Game Guy";
  case DR_MINIGAME_BOWSER:
    return "Bowser";
  case DR_MINIGAME_DK:
    return "DK";
  case DR_MINIGAME_PAIR:
    return "Pair";
  case DR_MINIGAME_SPECIAL:
    return "Special";
  default:
    return "Unknown";
  }
}

/// Result coin count for player coming 1st in a `DR_MINIGAME_BATTLE`
#define DR_MINIGAME_RESULT_BATTLE_1ST 0

/// Result coin count for player coming 2nd in a `DR_MINIGAME_BATTLE`
#define DR_MINIGAME_RESULT_BATTLE_2ND 1

/// Result coin count for player coming 3rd in a `DR_MINIGAME_BATTLE`
#define DR_MINIGAME_RESULT_BATTLE_3RD 2

/// Result coin count for player coming 4th in a `DR_MINIGAME_BATTLE`
#define DR_MINIGAME_RESULT_BATTLE_4TH 3

/// Result coin count for player failing a `DR_MINIGAME_BOWSER`
#define DR_MINIGAME_RESULT_BOWSER_FAILURE 0

/// Result coin count for player winning a `DR_MINIGAME_BOWSER`
#define DR_MINIGAME_RESULT_BOWSER_SUCCESS 1

/// Result coin count for player failing a singleplayer `DR_MINIGAME_DK`
#define DR_MINIGAME_RESULT_DK_FAILURE 0

/// Result coin count for player winning a singleplayer `DR_MINIGAME_DK`
/// Multiplayer DK games instead return a variable coin count.
#define DR_MINIGAME_RESULT_DK_SUCCESS 10

/// Result coin count for a generic mini-game success
#define DR_MINIGAME_RESULT_SUCCESS 10

/// Result coin count for player failing a `DR_MINIGAME_1P`
#define DR_MINIGAME_RESULT_1P_FAILURE -5

typedef enum
{
  DR_TEAM_COLOR_INVALID = 0,

  DR_TEAM_COLOR_BLUE,
  DR_TEAM_COLOR_RED,
  DR_TEAM_COLOR_YELLOW,
  DR_TEAM_COLOR_GREEN,

  DR_TEAM_COLOR_SIZE
} dr_team_color;

static inline const char *dr_team_color_name(dr_team_color c)
{
  switch (c)
  {
  case DR_TEAM_COLOR_BLUE:
    return "Blue";
  case DR_TEAM_COLOR_RED:
    return "Red";
  case DR_TEAM_COLOR_GREEN:
    return "Green";
  case DR_TEAM_COLOR_YELLOW:
    return "Yellow";
  default:
    return "Unknown";
  }
}

typedef enum
{
  DR_TEAM_TYPE_INVALID = 0,

  DR_TEAM_TYPE_4P,
  DR_TEAM_TYPE_2V2,
  DR_TEAM_TYPE_1V3_SOLO,
  DR_TEAM_TYPE_1V3_GROUP,

  /* Entirely solo -- used for 1P mini-games, item games, etc. */
  DR_TEAM_TYPE_SOLO,

  /* Duel-board roles: the two duelists -- the initiator who landed on the duel
   * space and the target they challenged. */
  DR_TEAM_TYPE_DUEL_TARGET,
  DR_TEAM_TYPE_DUEL_INITIATOR,

  /* Sits the mini-game out -- duel bystanders, non-players in 1P/item games, etc. */
  DR_TEAM_TYPE_NONPARTICIPANT,

  DR_TEAM_TYPE_SIZE
} dr_team_type;

typedef enum
{
  DR_VALUE_TYPE_INVALID = 0,

  DR_VALUE_TYPE_S8,
  DR_VALUE_TYPE_U8,
  DR_VALUE_TYPE_S16,
  DR_VALUE_TYPE_U16,
  DR_VALUE_TYPE_S32,
  DR_VALUE_TYPE_U32,
  DR_VALUE_TYPE_S64,
  DR_VALUE_TYPE_U64,
  DR_VALUE_TYPE_FLOAT,
  DR_VALUE_TYPE_DOUBLE,
  DR_VALUE_TYPE_POINTER,

  DR_VALUE_TYPE_SIZE
} dr_value_type;

static inline unsigned dr_value_type_size(dr_value_type type)
{
  switch (type)
  {
  case DR_VALUE_TYPE_S8:
  case DR_VALUE_TYPE_U8:
    return 1;
  case DR_VALUE_TYPE_S16:
  case DR_VALUE_TYPE_U16:
    return 2;
  case DR_VALUE_TYPE_S32:
  case DR_VALUE_TYPE_U32:
  case DR_VALUE_TYPE_FLOAT:
  case DR_VALUE_TYPE_POINTER:
    return 4;
  case DR_VALUE_TYPE_S64:
  case DR_VALUE_TYPE_U64:
  case DR_VALUE_TYPE_DOUBLE:
    return 8;
  default:
    return 0;
  }
}

typedef enum
{
  DR_WII_CONTROL_INVALID = 0,

  /// Default control profile
  DR_WII_CONTROL_UPRIGHT,

  /// For games where the Wii Remote is held sideways and only uses buttons
  /// Left stick -> + Control Pad
  /// A -> 2, B -> 1
  /// + Control Pad is rotated 90 degrees
  DR_WII_CONTROL_SIDEWAYS_BUTTONS,
  
  /// For games where the Wii Remote is held sideways and tilted
  /// Left stick -> Wii Remote tilt
  /// A -> 2, B -> 1
  /// Motion axis and + Control Pad are rotates 90 degrees
  DR_WII_CONTROL_SIDEWAYS_MOTION,
  
  /// For games where the player uses IR to point at the screen
  /// Left stick -> relative IR input
  DR_WII_CONTROL_POINTER,

  /// For games where the player is just meant to waggle
  /// A -> R2 (shake)
  DR_WII_CONTROL_WAGGLE,

  DR_WII_CONTROL_SIZE
} dr_wii_control;

static inline const char *dr_wii_control_name(dr_wii_control c)
{
  switch (c)
  {
  case DR_WII_CONTROL_INVALID:
    return "Default";
  case DR_WII_CONTROL_UPRIGHT:
    return "Upright";
  case DR_WII_CONTROL_SIDEWAYS_BUTTONS:
    return "Sideways Buttons";
  case DR_WII_CONTROL_SIDEWAYS_MOTION:
    return "Sideways Motion";
  case DR_WII_CONTROL_POINTER:
    return "Pointer";
  case DR_WII_CONTROL_WAGGLE:
    return "Waggle";
  default:
    return "Unknown";
  }
}

/* Structs and unions */

/// The most characters any one game's roster can hold
#define DR_ROSTER_MAX 32

typedef struct
{
  unsigned id;
  bool supported;
} dr_character_id_t;

typedef struct
{
  unsigned red;
  unsigned green;
  unsigned blue;
} dr_color_t;

/* An RGB color representing a particular character, to recolor assets */
static inline dr_color_t dr_character_color(dr_character character)
{
  switch (character)
  {
  case DR_CHARACTER_MARIO:
    return { 0xFF, 0x00, 0x00 };
  case DR_CHARACTER_LUIGI:
    return { 0x00, 0x00, 0xFF };
  case DR_CHARACTER_PEACH:
    return { 0xFF, 0x6B, 0xAD };
  case DR_CHARACTER_YOSHI:
    return { 0x00, 0x8C, 0x00 };
  case DR_CHARACTER_WARIO:
    return { 0x94, 0x00, 0x94 };
  case DR_CHARACTER_DONKEY_KONG:
    return { 0xDE, 0x7B, 0x00 };
  case DR_CHARACTER_WALUIGI:
    return { 0x40, 0x40, 0x40 };
  case DR_CHARACTER_DAISY:
    return { 0xFF, 0xBD, 0x00 };
  case DR_CHARACTER_TOAD:
    return { 0xFF, 0xAD, 0xB5 };
  case DR_CHARACTER_BOO:
    return { 0x10, 0xF7, 0xFF };
  case DR_CHARACTER_KOOPA_KID:
    return { 0xEF, 0x84, 0x08 };
  case DR_CHARACTER_KOOPA_KID_R:
    return { 0xFF, 0x00, 0x00 };
  case DR_CHARACTER_KOOPA_KID_G:
    return { 0x00, 0xFF, 0x00 };
  case DR_CHARACTER_KOOPA_KID_B:
    return { 0x00, 0x00, 0xFF };
  case DR_CHARACTER_TOADETTE:
    return { 0xF7, 0x94, 0xBD };
  case DR_CHARACTER_BIRDO:
    return { 0xC0, 0x57, 0xA4 };
  case DR_CHARACTER_DRY_BONES:
    return { 0xB2, 0xAF, 0xB8 };
  case DR_CHARACTER_BLOOPER:
    return { 0xDD, 0xDD, 0xDD };
  case DR_CHARACTER_HAMMER_BRO:
    return { 0xCE, 0xB9, 0x71 };
/*
  case DR_CHARACTER_KOOPA_TROOPA:
    return { 0xFF, 0xAA, 0x47 };
  case DR_CHARACTER_SHY_GUY:
    return { 0xF7, 0x39, 0x10 };
  case DR_CHARACTER_MAGIKOOPA:
    return { 0xF7, 0x39, 0x10 };
  case DR_CHARACTER_BOWSER_JR:
    return { 0x69, 0xB0, 0x2E };
  case DR_CHARACTER_ROSALINA:
    return { 0x72, 0xDC, 0xD2 };
  case DR_CHARACTER_SPIKE:
    return { 0xD9, 0xFD, 0x9D };
  case DR_CHARACTER_DIDDY_KONG:
    return { 0x72, 0x4B, 0x3C };
  case DR_CHARACTER_BOWSER:
    return { 0x44, 0x44, 0x44 };
  case DR_CHARACTER_GOOMBA:
    return { 0xBA, 0x61, 0x11 };
  case DR_CHARACTER_MONTY_MOLE:
    return { 0xFF, 0xD9, 0xB2 };
  case DR_CHARACTER_POM_POM:
    return { 0xFF, 0xD9, 0xB2 };
  case DR_CHARACTER_PAULINE:
    return { 0xFF, 0xD9, 0xB2 };
  case DR_CHARACTER_NINJI:
    return { 0xFF, 0xD9, 0xB2 };
*/
  default:
    return { 0xDA, 0xDA, 0xDA };
  }
}

/// One libretro core option to force, as a { key, value } pair. Tables of these
/// end in a row with a null key.
typedef struct
{
  const char *key;
  const char *value;
} dr_core_option_t;

typedef union
{
  /* The bits as a raw integer */
  unsigned raw;

  struct
  {
    unsigned needs_efb_to_texture : 1;
    unsigned needs_safe_texture_cache : 1;
    unsigned needs_native_resolution : 1;
    
    /// The control type used 
    /// @see dr_wii_control
    unsigned control : 3;

    /// In 1v3 mini-games, the Wii control type used by the team
    /// @see dr_wii_control
    unsigned control_team : 3;
  } dolphin;

  struct
  {
    unsigned needs_native_boundaries : 1;

    /// mupen64plus-EnableN64DepthCompare=Compatible
    unsigned needs_depth_compare : 1;

    unsigned no_widescreen : 1;
  } mupen64plus;
} dr_emulation_quirk_t;

static_assert(DR_WII_CONTROL_SIZE < 8,
  "Wii control profiles need to fit dr_emulation_quirk_t! Increase size?");

#define DR_QUIRK_BITS_EFB_TO_TEXTURE 0x1u // dolphin.needs_efb_to_texture
#define DR_QUIRK_BITS_SAFE_TEXTURE_CACHE 0x2u // dolphin.needs_safe_texture_cache
#define DR_QUIRK_BITS_NATIVE_RESOLUTION 0x4u // dolphin.needs_native_resolution
#define DR_WII_CONTROL_BITS(primary) ((unsigned)(primary) << 3)
#define DR_WII_CONTROL_SPLIT_BITS(primary, team) \
  (((unsigned)(primary) << 3) | ((unsigned)(team) << 6))

#define DR_QUIRK_BITS_NATIVE_BOUNDARIES 0x1u // mupen64plus.needs_native_boundaries
#define DR_QUIRK_BITS_DEPTH_COMPARE 0x2u // mupen64plus.needs_depth_compare
#define DR_QUIRK_BITS_NO_WIDESCREEN 0x4u // mupen64plus.no_widescreen

#define DR_NO_QUIRKS { 0u }
#define DR_QUIRK_EFB_TO_TEXTURE { DR_QUIRK_BITS_EFB_TO_TEXTURE }
#define DR_QUIRK_SAFE_TEXTURE_CACHE { DR_QUIRK_BITS_SAFE_TEXTURE_CACHE }
#define DR_QUIRK_NATIVE_RESOLUTION { DR_QUIRK_BITS_NATIVE_RESOLUTION }
#define DR_QUIRK_NATIVE_BOUNDARIES { DR_QUIRK_BITS_NATIVE_BOUNDARIES }
#define DR_QUIRK_DEPTH_COMPARE { DR_QUIRK_BITS_DEPTH_COMPARE }
#define DR_QUIRK_NO_WIDESCREEN { DR_QUIRK_BITS_NO_WIDESCREEN }
#define DR_WII_CONTROL(primary) { DR_WII_CONTROL_BITS(primary) }
#define DR_WII_CONTROL_SPLIT(primary, team) { DR_WII_CONTROL_SPLIT_BITS(primary, team) }

typedef union
{
  unsigned raw;

  struct
  {
    /// A mini-game with no winners or losers where coins are collected, ie.
    /// Paratroopa Plunge
    unsigned lucky : 1;

    /// A mini-game that is disastrous to one or more players, ie.
    /// Bash 'n' Cash
    unsigned unlucky : 1;

    /// A mini-game that desyncs on netplay. Hint to reroll it during a
    /// netplay session.
    unsigned no_netplay : 1;

    /// A mini-game that does not support bots. Hint to not choose it as a
    /// candidiate in one-player or zero-player games.
    unsigned no_bots : 1;

    /// A mini-game that does not support dynamic difficulty
    unsigned no_difficulty : 1;

    /// A mini-game that uses the GameCube microphone
    unsigned mic : 1;

    /// A mini-game that relies on controller rumble. Hint to not choose it
    /// unless all players have rumble-supported controllers.
    unsigned rumble : 1;

    /// A mini-game that only supports one player. Used as a hint when
    /// choosing DK or Bowser mini-games.
    unsigned solo : 1;
  } flags;
} dr_minigame_flags_t;

#define DR_FLAG_BITS_LUCKY 0x01u
#define DR_FLAG_BITS_UNLUCKY 0x02u
#define DR_FLAG_BITS_NO_NETPLAY 0x04u
#define DR_FLAG_BITS_NO_BOTS 0x08u
#define DR_FLAG_BITS_NO_DIFFICULTY 0x10u
#define DR_FLAG_BITS_MIC 0x20u
#define DR_FLAG_BITS_RUMBLE 0x40u
#define DR_FLAG_BITS_SOLO 0x80u

#define DR_NO_FLAGS { 0u }
#define DR_FLAG_LUCKY { DR_FLAG_BITS_LUCKY }
#define DR_FLAG_UNLUCKY { DR_FLAG_BITS_UNLUCKY }
#define DR_FLAG_NO_NETPLAY { DR_FLAG_BITS_NO_NETPLAY }
#define DR_FLAG_NO_BOTS { DR_FLAG_BITS_NO_BOTS }
#define DR_FLAG_NO_DIFFICULTY { DR_FLAG_BITS_NO_DIFFICULTY }
#define DR_FLAG_MIC { DR_FLAG_BITS_MIC }
#define DR_FLAG_RUMBLE { DR_FLAG_BITS_RUMBLE }
#define DR_FLAG_SOLO { DR_FLAG_BITS_SOLO }

typedef enum
{
  DR_PLACEMENT_INVALID = 0,

  DR_PLACEMENT_1ST,
  DR_PLACEMENT_2ND,
  DR_PLACEMENT_3RD,
  DR_PLACEMENT_4TH,

  DR_PLACEMENT_SIZE
} dr_placement;

typedef struct dr_minigame_result_t
{
  /// A raw number of coins to give the player
  signed coins = 0;

  /// A raw number of "bonus" coins to give the player, think the pink bubble in MP2
  signed bonus_coins = 0;

  /// The placement of the character in Battle Mini-Games, ie. `DR_PLACEMENT_1ST`
  /// @see `dr_placement`
  dr_placement placement = DR_PLACEMENT_INVALID;

  /// A generic score value, for tracking high scores
  int64_t score = 0;

  /// A generic time value, for tracking highest/lowest times
  double time = 0.0;
} dr_minigame_result_t;

typedef struct
{
  const char *name;
  dr_minigame_type type;
  signed minigame_id;
  signed scene_id;
  dr_emulation_quirk_t quirks;
  dr_minigame_flags_t flags;
} dr_mp_minigame_t;

/* A player, as defined by the board context and passed to the guest games */
typedef struct
{
  /// The character this player is represented by in the board context
  /// @see `dr_character`
  dr_character character;

  /// The emulated controller port this player is using (0 = P1)
  unsigned control_port;

  /// Whether the player is a human or controlled by the CPU
  /// @see `dr_control_type`
  dr_control_type control_type;

  /// The selected difficulty of the player, if CPU-controlled
  /// @see `dr_difficulty`
  dr_difficulty difficulty;

  /// The "team color" received from the board context, if available
  /// ie. whether this team is grouped because its players landed on blue or
  /// red spaces
  /// @see `dr_team_color`
  dr_team_color team_color;

  /// The type of team this player is on for the mini-game
  /// @see `dr_team_type`
  dr_team_type team_type;

  /// The raw "team ID" received from the board context. This could mean
  /// anything, so generally it is preferable to use `team_type` instead.
  unsigned team_id;

  /// The number of coins the player has in the board context
  signed coins;

  /// The number of stars the player has in the board context
  signed stars;

  /// The placement of the player in the overall board context, including
  /// ties. Used for mini-games where behavior changes based on how well the
  /// player is doing.
  /// @see `dr_placement`
  dr_placement placement_canonical;

  /// The placement of the player in the overall board context, with ties
  /// resolved randomly. Used for mini-games where players take turns based on
  /// their placement.
  /// @see `dr_placement`
  dr_placement placement_unique;
} dr_player_t;

/**
 * Resolves the four players' characters to the native ids to write.
 *
 * Players whose character the game really has come in as themselves and claim
 * that id first. Everyone else takes their preferred stand-in if it is still
 * free, and otherwise the first free id in roster order, so two players never
 * turn up wearing the same face. `roster_size` is how many
 * characters the game has, numbered from 0.
 */
static inline void dr_resolve_characters(dr_character_id_t (*char_from_dr)(dr_character),
  const dr_player_t players[4], unsigned roster_size, unsigned out[4])
{
  bool taken[DR_ROSTER_MAX] = { false };
  unsigned i, n;

  if (!char_from_dr || !roster_size)
    return;
  else if (roster_size > DR_ROSTER_MAX)
    roster_size = DR_ROSTER_MAX;

  /* Everyone the game has, first: their id is theirs and nobody may borrow it. */
  for (i = 0; i < 4; i++)
  {
    const dr_character_id_t native = char_from_dr(players[i].character);

    out[i] = native.id;
    if (native.supported && native.id < roster_size)
      taken[native.id] = true;
  }

  for (i = 0; i < 4; i++)
  {
    const dr_character_id_t native = char_from_dr(players[i].character);

    /* A slot with nobody in it keeps its fallback and claims nothing, so an
     * empty seat can't push a real player off their stand-in. */
    if (native.supported || players[i].character == DR_CHARACTER_INVALID)
      continue;

    /* Preferred stand-in if it's free, else the first free id in roster order */
    if (native.id < roster_size && !taken[native.id])
    {
      out[i] = native.id;
      taken[native.id] = true;
      continue;
    }

    for (n = 0; n < roster_size; n++)
    {
      if (!taken[n])
      {
        out[i] = n;
        taken[n] = true;
        break;
      }
    }
  }
}

/// One entry in a host's scene-name table. Tables are terminated by an entry
/// whose scene_id is -1 (scene_id is signed so the sentinel can't collide with
/// any real 0x00-0xFF scene).
typedef struct
{
  int scene_id;
  const char *name;
  bool ignore;
} dr_scene_name_t;

/// Returns the descriptive name for `scene_id` by scanning `scenes` until a
/// match or the -1 terminator, or nullptr if there is no table or no match.
static inline const char *dr_scene_name(const dr_scene_name_t *scenes, int scene_id)
{
  if (!scenes)
    return nullptr;
  for (; scenes->scene_id != -1; scenes++)
    if (scenes->scene_id == scene_id)
      return scenes->name;
  return nullptr;
}

/// Per-frame emulator state to check for desyncs
typedef struct
{
  /// The current state of the rng seed
  uint32_t rng;

  /// Any relevant free-running timer
  uint32_t timer;
} dr_sync_validator_t;

/// The most pointers a `dr_value_t` can follow
#define DR_VALUE_MAX_DEPTH 4

/// A typed location in emulated memory
typedef struct dr_value_t
{
  size_t address;

  dr_value_type type;
  
  /// Number of times to follow a pointer, or 0 if a static address
  unsigned depth = 0;
  
  /// Offsets to use after each step of `depth`
  int32_t offsets[DR_VALUE_MAX_DEPTH] = { 0, 0, 0, 0 };
} dr_value_t;

/// The dynamic library extension for the current platform (".dll" or ".so").
static inline QString dr_os_extension(void)
{
#if defined(Q_OS_WIN)
  return ".dll";
#else
  return ".so";
#endif
}

#endif
