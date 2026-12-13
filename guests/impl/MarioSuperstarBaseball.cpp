#include "MarioSuperstarBaseball.h"
#include "DrPaths.h"
#include <cstring>

typedef enum
{
  MSB_MODE_EXHIBITION = 0,
  MSB_MODE_PRACTICE = 2,
  MSB_MODE_DEMO = 4,
  MSB_MODE_CHALLENGE = 5,
  MSB_MODE_TOY_FIELD = 6,
  MSB_MODE_MINIGAMES = 7
} msb_mode;

typedef enum
{
  MSB_SUBMODE_NONE = 0x00,
  MSB_SUBMODE_TOY_FIELD = 0x01,
  MSB_SUBMODE_MINIGAME_MENU = 0x02,
  MSB_SUBMODE_BOBOMB_DERBY = 0x03,
  MSB_SUBMODE_WALLBALL = 0x04,
  MSB_SUBMODE_BARREL_BATTER = 0x05,
  MSB_SUBMODE_CHAIN_CHOMP_SPRINT = 0x06,
  MSB_SUBMODE_PIRANHA_PANIC = 0x07,
  MSB_SUBMODE_STAR_DASH = 0x08
} msb_submode;

typedef enum
{
  MSB_STATUS_MINIGAME_END = 0x0E,
  MSB_STATUS_MINIGAME_NEW_ROUND = 0x19,
  MSB_STATUS_MINIGAME_SELECT = 0x1C,
  MSB_STATUS_CHARACTER_SELECT = 0x1E,
  MSB_STATUS_MINIGAME_READY = 0x21,
  MSB_STATUS_MINIGAME_POST_MENU = 0x22,
  MSB_STATUS_MINIGAME_RESULTS = 0x24 /* reached instead of 0x22 in some modes */
} msb_status;

typedef enum
{
  MSB_MINIGAME_NONE = 0,
  MSB_MINIGAME_BOBOMB_DERBY = 1,
  MSB_MINIGAME_WALLBALL = 2,
  MSB_MINIGAME_BARREL_BATTER = 3,
  MSB_MINIGAME_CHAIN_CHOMP_SPRINT = 4,
  MSB_MINIGAME_PIRANHA_PANIC = 5,
  MSB_MINIGAME_STAR_DASH = 6,
  MSB_MINIGAME_MARIO_GRAND_PRIX = 7
} msb_minigame;

typedef enum
{
  MSB_DIFFICULTY_EASY = 0, /* also multiplayer */
  MSB_DIFFICULTY_NORMAL = 1,
  MSB_DIFFICULTY_HARD = 2,
  MSB_DIFFICULTY_SOLO = 3
} msb_difficulty;

/* Patch `AISetStreamVolLeft` and `AISetStreamVolRight` to volume 0 */
static const dr_value_t MSB_MUSIC_VOL_LEFT = { 0x8007F334, DR_VALUE_TYPE_U32 };
static const dr_value_t MSB_MUSIC_VOL_RIGHT = { 0x8007F360, DR_VALUE_TYPE_U32 };

static const dr_value_t MSB_MODE = { 0x800E8703, DR_VALUE_TYPE_U8 };

/* Sequenced music volume */
static const dr_value_t MSB_MUSIC_VOL = { 0x8030EBCC, DR_VALUE_TYPE_FLOAT };

/* Baseball team characters -- mini-games use team 1 */
static const dr_value_t MSB_ROSTER_CHAR_ID[4] =
{
  { 0x80353C04, DR_VALUE_TYPE_S16 },
  { 0x80353CA4, DR_VALUE_TYPE_S16 },
  { 0x80353D44, DR_VALUE_TYPE_S16 },
  { 0x80353DE4, DR_VALUE_TYPE_S16 }
};

static const dr_value_t MSB_RNG = { 0x803CBA80, DR_VALUE_TYPE_U32 };

static const dr_value_t MSB_ROUND = { 0x808928A0, DR_VALUE_TYPE_U32 };
static const dr_value_t MSB_ROUND_LIMIT = { 0x8089294A, DR_VALUE_TYPE_U8 };

static const dr_value_t MSB_STATUS_FRAMES = { 0x80892A88, DR_VALUE_TYPE_U16 };
static const dr_value_t MSB_STATUS_FRAMES2 = { 0x80892A8A, DR_VALUE_TYPE_U16 };
static const dr_value_t MSB_GAME_STATUS = { 0x80892AAA, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_GAME_STATUS_PREV = { 0x80892AAB, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_SUBMODE = { 0x80892AAD, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_SUBSTEP = { 0x80892AB1, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_END_OF_GAME = { 0x80892AB3, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_PRE_POST_MINIGAME = { 0x80892AB7, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_LAST_TURN_SUCCESS = { 0x80892AB8, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_GAME_OVER = { 0x80892AC7, DR_VALUE_TYPE_U8 };

static const dr_value_t MSB_MINIGAME_CURSOR_COPY = { 0x808938BD, DR_VALUE_TYPE_U8 };

static const dr_value_t MSB_POINTS_CURRENT[4] =
{
  { 0x80897F44, DR_VALUE_TYPE_S16 },
  { 0x80897F46, DR_VALUE_TYPE_S16 },
  { 0x80897F48, DR_VALUE_TYPE_S16 },
  { 0x80897F4A, DR_VALUE_TYPE_S16 }
};

static const dr_value_t MSB_POINTS_LATEST[4] =
{
  { 0x80897F4C, DR_VALUE_TYPE_S16 },
  { 0x80897F4E, DR_VALUE_TYPE_S16 },
  { 0x80897F50, DR_VALUE_TYPE_S16 },
  { 0x80897F52, DR_VALUE_TYPE_S16 }
};

/// Mini-game score
static const dr_value_t MSB_POINTS[4] =
{
  { 0x80897F70, DR_VALUE_TYPE_S32 },
  { 0x80897F74, DR_VALUE_TYPE_S32 },
  { 0x80897F78, DR_VALUE_TYPE_S32 },
  { 0x80897F7C, DR_VALUE_TYPE_S32 }
};

/// Turn order for turn-based mini-games
static const dr_value_t MSB_TURN_SLOT[4] =
{
  { 0x80897F80, DR_VALUE_TYPE_S8 },
  { 0x80897F81, DR_VALUE_TYPE_S8 },
  { 0x80897F82, DR_VALUE_TYPE_S8 },
  { 0x80897F83, DR_VALUE_TYPE_S8 }
};

/* Character ID per turn */
static const dr_value_t MSB_TURN_CHAR_ID[4] =
{
  { 0x80897F84, DR_VALUE_TYPE_S8 },
  { 0x80897F85, DR_VALUE_TYPE_S8 },
  { 0x80897F86, DR_VALUE_TYPE_S8 },
  { 0x80897F87, DR_VALUE_TYPE_S8 }
};

/* bool Whether or not each port is a CPU */
static const dr_value_t MSB_IS_CPU[4] =
{
  { 0x80897F8C, DR_VALUE_TYPE_U8 },
  { 0x80897F8D, DR_VALUE_TYPE_U8 },
  { 0x80897F8E, DR_VALUE_TYPE_U8 },
  { 0x80897F8F, DR_VALUE_TYPE_U8 }
};

/* CPU difficulty, 0-3 */
static const dr_value_t MSB_CPU_LEVEL[4] =
{
  { 0x80897F90, DR_VALUE_TYPE_U8 },
  { 0x80897F91, DR_VALUE_TYPE_U8 },
  { 0x80897F92, DR_VALUE_TYPE_U8 },
  { 0x80897F93, DR_VALUE_TYPE_U8 }
};

/* Final placement per player (ties share) */
static const dr_value_t MSB_RANK[4] =
{
  { 0x80897F9C, DR_VALUE_TYPE_U8 },
  { 0x80897F9D, DR_VALUE_TYPE_U8 },
  { 0x80897F9E, DR_VALUE_TYPE_U8 },
  { 0x80897F9F, DR_VALUE_TYPE_U8 }
};

typedef enum
{
  MSB_RANK_FIRST = 1
} msb_rank;

static const dr_value_t MSB_CURRENT_TURN = { 0x80897FB9, DR_VALUE_TYPE_S8 };
static const dr_value_t MSB_PARTICIPANTS = { 0x80897FBA, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_HUMAN_COUNT = { 0x80897FBB, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_MULTIPLAYER = { 0x80897FBD, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_LEVEL_DISABLE = { 0x80897FBE, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_TURN_OVER = { 0x80897FBF, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_TURN_IN_ROUND = { 0x80897FC0, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_TARGET_REACHED = { 0x80897FC6, DR_VALUE_TYPE_U8 };

typedef enum
{
  MSB_SLOT_NONPARTICIPANT = -1,
  MSB_SLOT_HUMAN = 0,
  MSB_SLOT_CPU = 1
} msb_slot_type;

static const dr_value_t MSB_SLOT_TYPE[4] =
{
  { 0x8089808E, DR_VALUE_TYPE_S8 },
  { 0x8089808F, DR_VALUE_TYPE_S8 },
  { 0x80898090, DR_VALUE_TYPE_S8 },
  { 0x80898091, DR_VALUE_TYPE_S8 }
};

static const dr_value_t MSB_MINIGAME_CURSOR = { 0x80898095, DR_VALUE_TYPE_S8 };
static const dr_value_t MSB_MINIGAME_LEVEL = { 0x80898098, DR_VALUE_TYPE_U8 };

/* Chosen character per player */
static const dr_value_t MSB_CHOSEN_CHAR[4] =
{
  { 0x8089809C, DR_VALUE_TYPE_S8 },
  { 0x808980A5, DR_VALUE_TYPE_S8 },
  { 0x808980AE, DR_VALUE_TYPE_S8 },
  { 0x808980B7, DR_VALUE_TYPE_S8 }
};

/* bool - Whether mini-game menu is ready to begin */
static const dr_value_t MSB_READY_CHOICE = { 0x808980D1, DR_VALUE_TYPE_U8 };

typedef enum
{
  MSB_READY_CHOICE_START = 1
} msb_ready_choice;

/* `MSB_SUBSTEP` values, per game status */
typedef enum
{
  /* Ready screen: past its first sub-step, which resets `MSB_READY_CHOICE` */
  MSB_SUBSTEP_READY_MENU = 1,

  /* Character select: final sub-step, which builds the roster */
  MSB_SUBSTEP_CHARACTER_SELECT_FINISH = 7
} msb_substep;

static const dr_value_t MSB_POINTS_TO_WIN = { 0x808980DA, DR_VALUE_TYPE_S16 };
static const dr_value_t MSB_MINIGAME_ID = { 0x808980DE, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_DIFFICULTY = { 0x808980DF, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_TURN_COUNTER = { 0x808980E1, DR_VALUE_TYPE_U8 };
static const dr_value_t MSB_GRAND_PRIX = { 0x808980F0, DR_VALUE_TYPE_U8 };

typedef enum
{
  MSB_CHAR_NONE = -1,
  MSB_CHAR_MARIO = 0x00,
  MSB_CHAR_LUIGI = 0x01,
  MSB_CHAR_DK = 0x02,
  MSB_CHAR_DIDDY = 0x03,
  MSB_CHAR_PEACH = 0x04,
  MSB_CHAR_DAISY = 0x05,
  MSB_CHAR_YOSHI = 0x06,
  MSB_CHAR_BABY_MARIO = 0x07,
  MSB_CHAR_BABY_LUIGI = 0x08,
  MSB_CHAR_BOWSER = 0x09,
  MSB_CHAR_WARIO = 0x0A,
  MSB_CHAR_WALUIGI = 0x0B,
  MSB_CHAR_KOOPA_GREEN = 0x0C,
  MSB_CHAR_TOAD_RED = 0x0D,
  MSB_CHAR_BOO = 0x0E,
  MSB_CHAR_TOADETTE = 0x0F,
  MSB_CHAR_SHYGUY_RED = 0x10,
  MSB_CHAR_BIRDO = 0x11,
  MSB_CHAR_MONTY = 0x12,
  MSB_CHAR_BOWSER_JR = 0x13,
  MSB_CHAR_PARATROOPA_RED = 0x14,
  MSB_CHAR_PIANTA_BLUE = 0x15,
  MSB_CHAR_PIANTA_RED = 0x16,
  MSB_CHAR_PIANTA_YELLOW = 0x17,
  MSB_CHAR_NOKI_BLUE = 0x18,
  MSB_CHAR_NOKI_RED = 0x19,
  MSB_CHAR_NOKI_GREEN = 0x1A,
  MSB_CHAR_HAMMER_BRO = 0x1B,
  MSB_CHAR_TOADSWORTH = 0x1C,
  MSB_CHAR_TOAD_BLUE = 0x1D,
  MSB_CHAR_TOAD_YELLOW = 0x1E,
  MSB_CHAR_TOAD_GREEN = 0x1F,
  MSB_CHAR_TOAD_PURPLE = 0x20,
  MSB_CHAR_MAGIKOOPA_BLUE = 0x21,
  MSB_CHAR_MAGIKOOPA_RED = 0x22,
  MSB_CHAR_MAGIKOOPA_GREEN = 0x23,
  MSB_CHAR_MAGIKOOPA_YELLOW = 0x24,
  MSB_CHAR_KING_BOO = 0x25,
  MSB_CHAR_PETEY = 0x26,
  MSB_CHAR_DIXIE = 0x27,
  MSB_CHAR_GOOMBA = 0x28,
  MSB_CHAR_PARAGOOMBA = 0x29,
  MSB_CHAR_KOOPA_RED = 0x2A,
  MSB_CHAR_PARATROOPA_GREEN = 0x2B,
  MSB_CHAR_SHYGUY_BLUE = 0x2C,
  MSB_CHAR_SHYGUY_YELLOW = 0x2D,
  MSB_CHAR_SHYGUY_GREEN = 0x2E,
  MSB_CHAR_SHYGUY_BLACK = 0x2F,
  MSB_CHAR_DRYBONES_GRAY = 0x30,
  MSB_CHAR_DRYBONES_GREEN = 0x31,
  MSB_CHAR_DRYBONES_RED = 0x32,
  MSB_CHAR_DRYBONES_BLUE = 0x33,
  MSB_CHAR_BRO_FIRE = 0x34,
  MSB_CHAR_BRO_BOOMERANG = 0x35
} msb_character;

static msb_character msb_character_for(dr_character character)
{
  switch (character)
  {
  case DR_CHARACTER_MARIO:
    return MSB_CHAR_MARIO;
  case DR_CHARACTER_LUIGI:
    return MSB_CHAR_LUIGI;
  case DR_CHARACTER_PEACH:
    return MSB_CHAR_PEACH;
  case DR_CHARACTER_YOSHI:
    return MSB_CHAR_YOSHI;
  case DR_CHARACTER_WARIO:
    return MSB_CHAR_WARIO;
  case DR_CHARACTER_DONKEY_KONG:
    return MSB_CHAR_DK;
  case DR_CHARACTER_WALUIGI:
    return MSB_CHAR_WALUIGI;
  case DR_CHARACTER_DAISY:
    return MSB_CHAR_DAISY;
  case DR_CHARACTER_TOAD:
    return MSB_CHAR_TOAD_RED;
  case DR_CHARACTER_BOO:
    return MSB_CHAR_BOO;
  case DR_CHARACTER_KOOPA_KID:
    return MSB_CHAR_BOWSER_JR;
  case DR_CHARACTER_KOOPA_KID_R:
    return MSB_CHAR_MAGIKOOPA_RED;
  case DR_CHARACTER_KOOPA_KID_G:
    return MSB_CHAR_MAGIKOOPA_GREEN;
  case DR_CHARACTER_KOOPA_KID_B:
    return MSB_CHAR_MAGIKOOPA_BLUE;
  case DR_CHARACTER_TOADETTE:
    return MSB_CHAR_TOADETTE;
  case DR_CHARACTER_BIRDO:
    return MSB_CHAR_BIRDO;
  case DR_CHARACTER_DRY_BONES:
    return MSB_CHAR_DRYBONES_GRAY;
  case DR_CHARACTER_BLOOPER:
    return MSB_CHAR_NOKI_BLUE;
  case DR_CHARACTER_HAMMER_BRO:
    return MSB_CHAR_HAMMER_BRO;
  case DR_CHARACTER_INVALID:
  case DR_CHARACTER_SIZE:
    return MSB_CHAR_GOOMBA;
  }

  return MSB_CHAR_GOOMBA;
}

static const dr_mp_minigame_t MSB_MINIGAMES[] =
{
  { "Barrel Batter", DR_MINIGAME_4P, MSB_MINIGAME_BARREL_BATTER, 0, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Chain Chomp Sprint", DR_MINIGAME_4P, MSB_MINIGAME_CHAIN_CHOMP_SPRINT, 0, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Piranha Panic", DR_MINIGAME_4P, MSB_MINIGAME_PIRANHA_PANIC, 0, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Star Dash", DR_MINIGAME_4P, MSB_MINIGAME_STAR_DASH, 0, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Bob-omb Derby", DR_MINIGAME_4P, MSB_MINIGAME_BOBOMB_DERBY, 0, DR_NO_QUIRKS, DR_NO_FLAGS },

  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
};

MarioSuperstarBaseball::MarioSuperstarBaseball(QObject *parent)
  : DrGuestGcn("gcn-msb",
      (DrPaths::instance().romsDirectory() + "/Mario Superstar Baseball (USA)").toStdString(),
      parent)
{
}

const dr_mp_minigame_t *MarioSuperstarBaseball::minigames(void) const
{
  return MSB_MINIGAMES;
}

/* Turn-based mini-games, which play several rounds by default */
static bool msb_is_turn_based(int minigame)
{
  return minigame == MSB_MINIGAME_BOBOMB_DERBY || minigame == MSB_MINIGAME_BARREL_BATTER ||
         minigame == MSB_MINIGAME_WALLBALL;
}

/* Frames to keep showing the result before finishing */
#define MSB_FINISH_DELAY (60 * 5)

static int msb_cpu_level_for(dr_difficulty difficulty)
{
  switch (difficulty)
  {
  case DR_DIFFICULTY_VERY_EASY:
  case DR_DIFFICULTY_EASY:
    return 0;
  case DR_DIFFICULTY_NORMAL:
    return 1;
  case DR_DIFFICULTY_HARD:
    return 2;
  case DR_DIFFICULTY_VERY_HARD:
    return 3;
  default:
    return 1;
  }
}

/* Mini-game select cursor position for each `msb_minigame` */
static int msb_cursor_for(int minigame)
{
  switch (minigame)
  {
  case MSB_MINIGAME_BOBOMB_DERBY:
    return 0;
  case MSB_MINIGAME_WALLBALL:
    return 1;
  case MSB_MINIGAME_CHAIN_CHOMP_SPRINT:
    return 2;
  case MSB_MINIGAME_PIRANHA_PANIC:
    return 3;
  case MSB_MINIGAME_BARREL_BATTER:
    return 4;
  case MSB_MINIGAME_STAR_DASH:
    return 5;
  case MSB_MINIGAME_MARIO_GRAND_PRIX:
    return 6;
  default:
    return 0;
  }
}

void MarioSuperstarBaseball::onLoad(const DrGameData &data)
{
  m_retro->loadState(state());

  m_minigame = data.minigame ? data.minigame->minigame_id : MSB_MINIGAME_BOBOMB_DERBY;
  m_loaded = false;
  m_started = false;
  m_readySeen = false;
  m_startChosen = false;
  m_turnOrderApplied = false;
  m_golfAuthority = -1;
  m_finished = false;
  memset(m_ranks, 0, sizeof(m_ranks));
}

/* One-shot writes that replace the mini-game and character select menus */
void MarioSuperstarBaseball::loadMinigame(void)
{
  bool humans_only = false;
  unsigned index;

  /* Explanation practice: only humans join, unless there are none */
  if (isExplanation())
    for (index = 0; index < 4; index++)
      if (m_players[index].control_port < DR_CONTROL_PORT_SIZE &&
          m_players[index].control_type != DR_CONTROL_TYPE_CPU)
        humans_only = true;

  /* What the mini-game select screen sets on confirm */
  m_retro->writeValue(m_minigame, MSB_MINIGAME_ID);
  m_retro->writeValue(msb_cursor_for(m_minigame), MSB_MINIGAME_CURSOR);
  m_retro->writeValue(msb_cursor_for(m_minigame), MSB_MINIGAME_CURSOR_COPY);
  m_retro->writeValue(0, MSB_GRAND_PRIX);

  /* What the character select screen sets per player */
  for (index = 0; index < 4; index++)
    m_retro->writeValue(MSB_SLOT_NONPARTICIPANT, MSB_SLOT_TYPE[index]);
  for (index = 0; index < 4; index++)
  {
    const dr_player_t &player = m_players[index];
    const unsigned slot = player.control_port;

    if (slot >= DR_CONTROL_PORT_SIZE)
      continue;
    if (humans_only && player.control_type == DR_CONTROL_TYPE_CPU)
      continue;
    /* Every slot joins as human: the racing mini-games re-roll the character
     * of any CPU slot. CPUs are switched to AI once the mini-game starts */
    m_retro->writeValue(MSB_SLOT_HUMAN, MSB_SLOT_TYPE[slot]);
    m_retro->writeValue(msb_character_for(player.character), MSB_CHOSEN_CHAR[slot]);
  }

  /* `setGameStatus(0x1E)`, then skip to the character select's final sub-step */
  m_retro->writeValue(MSB_STATUS_MINIGAME_SELECT, MSB_GAME_STATUS_PREV);
  m_retro->writeValue(MSB_STATUS_CHARACTER_SELECT, MSB_GAME_STATUS);
  m_retro->writeValue(0, MSB_STATUS_FRAMES);
  m_retro->writeValue(0, MSB_STATUS_FRAMES2);
  m_retro->writeValue(MSB_SUBSTEP_CHARACTER_SELECT_FINISH, MSB_SUBSTEP);
}

/* Flags the CPU players as AI once the mini-game has set up its characters.
 * Mirrors what the character select's final sub-step does from the slot type:
 * per-player AI flag (indexed by join order, which is slot order here) and
 * the human count */
void MarioSuperstarBaseball::applyCpus(void)
{
  unsigned humans = 0;
  unsigned turn;
  unsigned index;

  /* `MSB_IS_CPU` is per turn, `MSB_CPU_LEVEL` per slot (= control port) */
  for (turn = 0; turn < 4; turn++)
  {
    int64_t slot = -1;

    if (m_retro->readValue(&slot, MSB_TURN_SLOT[turn]) != DR_OK || slot < 0 || slot >= 4)
      continue;
    for (index = 0; index < 4; index++)
    {
      const dr_player_t &player = m_players[index];
      bool cpu;

      if (player.control_port != static_cast<unsigned>(slot))
        continue;
      cpu = player.control_type == DR_CONTROL_TYPE_CPU;
      m_retro->writeValue(cpu ? 1 : 0, MSB_IS_CPU[turn]);
      m_retro->writeValue(msb_cpu_level_for(player.difficulty), MSB_CPU_LEVEL[slot]);
      if (!cpu)
        humans++;
    }
  }
  m_retro->writeValue(humans, MSB_HUMAN_COUNT);
}

/* Reorders the turns character select built in slot order so the board
 * leader goes first. Turn-indexed arrays (points, ranks, `MSB_IS_CPU`) are
 * still empty here, so only the slot and character per turn need moving */
void MarioSuperstarBaseball::applyTurnOrder(void)
{
  int turn_slots[4] = { -1, -1, -1, -1 };
  int char_ids[4] = { -1, -1, -1, -1 };
  int placements[4] = { 0, 0, 0, 0 };
  unsigned count = 0;
  unsigned turn;
  unsigned index;

  for (turn = 0; turn < 4; turn++)
  {
    int64_t slot = -1;
    int64_t char_id = -1;

    if (m_retro->readValue(&slot, MSB_TURN_SLOT[turn]) != DR_OK || slot < 0 || slot >= 4)
      break;
    m_retro->readValue(&char_id, MSB_TURN_CHAR_ID[turn]);
    turn_slots[count] = static_cast<int>(slot);
    char_ids[count] = static_cast<int>(char_id);
    placements[count] = DR_PLACEMENT_SIZE;
    for (index = 0; index < 4; index++)
      if (m_players[index].control_port == static_cast<unsigned>(slot) &&
          m_players[index].placement_unique != DR_PLACEMENT_INVALID)
        placements[count] = m_players[index].placement_unique;
    count++;
  }

  /* Stable insertion sort by placement, so ties keep slot order */
  for (turn = 1; turn < count; turn++)
  {
    int slot = turn_slots[turn];
    int char_id = char_ids[turn];
    int placement = placements[turn];

    index = turn;
    while (index > 0 && placements[index - 1] > placement)
    {
      turn_slots[index] = turn_slots[index - 1];
      char_ids[index] = char_ids[index - 1];
      placements[index] = placements[index - 1];
      index--;
    }
    turn_slots[index] = slot;
    char_ids[index] = char_id;
    placements[index] = placement;
  }

  for (turn = 0; turn < count; turn++)
  {
    m_retro->writeValue(turn_slots[turn], MSB_TURN_SLOT[turn]);
    m_retro->writeValue(char_ids[turn], MSB_TURN_CHAR_ID[turn]);
  }
}

void MarioSuperstarBaseball::onFrame(void)
{
  int64_t status = 0;

  if (m_retro->booting())
    return;

  /* Mute music on explanation */
  if (isExplanation())
  {
    m_retro->writeValue(0.0f, MSB_MUSIC_VOL);
    m_retro->writeValue(PPC_NOP, MSB_MUSIC_VOL_LEFT);
    m_retro->writeValue(PPC_NOP, MSB_MUSIC_VOL_RIGHT);
  }

  if (m_finished)
    return;

  if (!m_loaded)
  {
    m_loaded = true;
    loadMinigame();
    return;
  }

  if (m_retro->readValue(&status, MSB_GAME_STATUS) != DR_OK)
    return;

  if (m_started)
  {
    /* One round only (99 for explanation practice): hold the limit over the
     * mini-game's own setup */
    if (msb_is_turn_based(m_minigame))
    {
      m_retro->writeValue(isExplanation() ? 99 : 1, MSB_ROUND_LIMIT);
      updateGolfMode();
    }

    if (status == MSB_STATUS_MINIGAME_END || status == MSB_STATUS_MINIGAME_POST_MENU ||
        status == MSB_STATUS_MINIGAME_RESULTS)
    {
      m_finished = true;
      if (m_golfAuthority >= 0)
      {
        m_golfAuthority = -1;
        emit golfModeRequested(-1);
      }
      cacheRanks();
      finish(MSB_FINISH_DELAY);
    }
    return;
  }

  /* The character select has built the roster and handed off to the mini-game */
  if (status == MSB_STATUS_MINIGAME_READY)
  {
    m_readySeen = true;

    /* Turn-based games: leader bats first */
    if (!m_turnOrderApplied && msb_is_turn_based(m_minigame))
    {
      m_turnOrderApplied = true;
      applyTurnOrder();
    }
  }

  /* Choose START GAME on the ready screen once its first sub-step has reset it */
  if (!m_startChosen && status == MSB_STATUS_MINIGAME_READY)
  {
    int64_t substep = 0;

    if (m_retro->readValue(&substep, MSB_SUBSTEP) == DR_OK && substep >= MSB_SUBSTEP_READY_MENU)
    {
      m_startChosen = true;
      m_retro->writeValue(MSB_READY_CHOICE_START, MSB_READY_CHOICE);
    }
  }

  /* Leaving the ready status: the mini-game has picked its characters and begins */
  if (m_readySeen && status != MSB_STATUS_MINIGAME_READY)
  {
    m_started = true;
    applyCpus();
    start();
  }
}

/* Gives the player whose turn it is 0 input delay via netplay golf mode. The
 * turn is deterministic game state, so every peer switches on the same frame.
 * Netplay peer N drives control port N, which is also the slot. CPU turns
 * turn it off */
void MarioSuperstarBaseball::updateGolfMode(void)
{
  int64_t turn = -1;
  int64_t slot = -1;
  int authority = -1;
  unsigned index;

  if (isExplanation())
    return;
  if (m_retro->readValue(&turn, MSB_CURRENT_TURN) != DR_OK || turn < 0 || turn >= 4)
    return;
  if (m_retro->readValue(&slot, MSB_TURN_SLOT[turn]) != DR_OK || slot < 0 || slot >= 4)
    return;
  for (index = 0; index < 4; index++)
    if (m_players[index].control_port == static_cast<unsigned>(slot) &&
        m_players[index].control_type != DR_CONTROL_TYPE_CPU)
      authority = static_cast<int>(slot);

  if (authority != m_golfAuthority)
  {
    m_golfAuthority = authority;
    emit golfModeRequested(authority);
  }
}

/* Reads each turn's final placement and stores it by that turn's slot
 * (= control port), since the turns may have been reordered by board placement */
void MarioSuperstarBaseball::cacheRanks(void)
{
  unsigned turn;

  memset(m_ranks, 0, sizeof(m_ranks));
  for (turn = 0; turn < 4; turn++)
  {
    int64_t slot = -1;
    int64_t rank = 0;

    if (m_retro->readValue(&slot, MSB_TURN_SLOT[turn]) != DR_OK || slot < 0 || slot >= 4)
      continue;
    if (m_retro->readValue(&rank, MSB_RANK[turn]) == DR_OK)
      m_ranks[slot] = static_cast<int>(rank);
  }
}

dr_sync_validator_t MarioSuperstarBaseball::syncValidator(void)
{
  dr_sync_validator_t sync = { 0, 0 };
  uint32_t value = 0;

  if (m_retro->readValue(&value, MSB_RNG) == DR_OK)
    sync.rng = value;
  if (m_retro->readValue(&value, MSB_STATUS_FRAMES) == DR_OK)
    sync.timer = value;

  return sync;
}

dr_minigame_result_t MarioSuperstarBaseball::result(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };

  if (index >= 4 || m_players[index].control_port >= DR_CONTROL_PORT_SIZE)
    return result;

  /* Ranks may not have been written yet when the end was detected */
  if (m_ranks[0] != MSB_RANK_FIRST && m_ranks[1] != MSB_RANK_FIRST &&
      m_ranks[2] != MSB_RANK_FIRST && m_ranks[3] != MSB_RANK_FIRST)
    cacheRanks();
  if (m_ranks[m_players[index].control_port] == MSB_RANK_FIRST)
    result.coins = DR_MINIGAME_RESULT_SUCCESS;

  return result;
}
