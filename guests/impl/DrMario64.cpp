#include "DrMario64.h"
#include "DrRandom.h"

typedef enum
{
  DM_MODE_ONEPLAYER = 0,
  DM_MODE_TWOPLAYER = 1,
  DM_MODE_MULTIPLAYER = 2,
  DM_MODE_OPTIONS = 3
} dm64_mode;

static const dr_value_t DM64_MODE = { 0x800EFCB0, DR_VALUE_TYPE_S32 };

static const dr_value_t DM64_PLAYER_COUNT = { 0x800EFCB4, DR_VALUE_TYPE_S32 };

typedef enum
{
  DM64_MODE_VERSUS = 0,
  DM64_MODE_TEAM = 1,
  DM64_MODE_FLASH = 2
} dm64_submode_multi;

static const dr_value_t DM64_SUBMODE = { 0x800EFCB8, DR_VALUE_TYPE_S32 };

static const dr_value_t DM64_UNKNOWN = { 0x800EFCBC, DR_VALUE_TYPE_S32 };

typedef enum
{
  DM64_CHARACTER_DRMARIO = 0,
  DM64_CHARACTER_WARIO = 1,
  DM64_CHARACTER_SPEARHEAD = 3,
  DM64_CHARACTER_WEBBER = 9,
  DM64_CHARACTER_SILKY = 2,
  DM64_CHARACTER_APPLEBY = 4,
  DM64_CHARACTER_JELLYBOB = 7,
  DM64_CHARACTER_OCTO = 8,
  DM64_CHARACTER_HELIO = 5,
  DM64_CHARACTER_LUMP = 6,
  DM64_CHARACTER_HAMMERBOT = 10,
  DM64_CHARACTER_MADSCIENSTAIN = 11,
  DM64_CHARACTER_RUDY = 12,
  DM64_CHARACTER_VAMPIREWARIO = 13,
  DM64_CHARACTER_METALMARIO = 14,
  
  DM64_CHARACTER_DRMARIO_1P = 15,
  DM64_CHARACTER_REDVIRUS_1P = 16,
  DM64_CHARACTER_YELLOWVIRUS_1P = 17,
  DM64_CHARACTER_BLUEVIRUS_1P = 18
} dm64_character;

static const dr_value_t DM64_CHARACTER_P1 = { 0x80123790, DR_VALUE_TYPE_S32 };
static const dr_value_t DM64_CHARACTER_P2 = { 0x80123B54, DR_VALUE_TYPE_S32 };
static const dr_value_t DM64_CHARACTER_P3 = { 0x80123F18, DR_VALUE_TYPE_S32 };
static const dr_value_t DM64_CHARACTER_P4 = { 0x801242DC, DR_VALUE_TYPE_S32 };

typedef enum
{
  DM64_SPEED_LOW = 0,
  DM64_SPEED_MED,
  DM64_SPEED_HI
} dm64_speed;

static const dr_value_t DM64_SPEED_P1 = { 0x80127384, DR_VALUE_TYPE_S32 };

typedef enum
{
  DM64_GAMESEL_1PLAY = 0,
  DM64_GAMESEL_2PLAY,
  DM64_GAMESEL_4PLAY,
  DM64_GAMESEL_VSCPU,
  DM64_GAMESEL_1DEMO,
  DM64_GAMESEL_2DEMO,
  DM64_GAMESEL_4DEMO
} dm64_gamesel;

/* s32 which game type is running, see dm64_gamesel */
static const dr_value_t DM64_GAMESEL = { 0x800EFCD0, DR_VALUE_TYPE_S32 };

/* u8 number of controllers/players */
static const dr_value_t DM64_PLAYMAX = { 0x800F1CE0, DR_VALUE_TYPE_U8 };

/* s32 round wins needed to take the match (1-3, default 3) */
static const dr_value_t DM64_VS_COUNT = { 0x80088418, DR_VALUE_TYPE_S32 };

/* s8 nonzero in story mode */
static const dr_value_t DM64_STORY_FLAG = { 0x80088408, DR_VALUE_TYPE_S8 };

typedef enum
{
  DM64_MAIN_11 = 0,
  DM64_MAIN_12 = 1, /* applies match settings, then DM64_MAIN_GAME */
  DM64_MAIN_STORY = 2,
  DM64_MAIN_TITLE = 3,
  DM64_MAIN_MANUAL = 4,
  DM64_MAIN_GAME = 5,
  DM64_MAIN_MENU = 6
} dm64_main;

/* s32 top-level game loop state, see dm64_main */
static const dr_value_t DM64_MAIN_NO = { 0x800EBCF0, DR_VALUE_TYPE_S32 };

typedef enum
{
  DM64_GAMEMODE_NORMAL = 0,
  DM64_GAMEMODE_FLASH = 1,
  DM64_GAMEMODE_ENDURANCE = 2,
  DM64_GAMEMODE_TIME_ATTACK = 3
} dm64_gamemode;

/* s32 game mode, see dm64_gamemode */
static const dr_value_t DM64_GAMEMODE = { 0x801236F0, DR_VALUE_TYPE_S32 };

/* u8 music menu selection 0-3, 4 = off */
static const dr_value_t DM64_MUSIC = { 0x80088402, DR_VALUE_TYPE_U8 };

/* u8 music enabled */
static const dr_value_t DM64_MUSIC_ON = { 0x80088401, DR_VALUE_TYPE_U8 };

static const int32_t DM64_BACKGROUNDS[10] =
{
  2,  /* stage 1 */
  4,  /* stage 2 */
  1,  /* stage 3 */
  18, /* stage 4 */
  6,  /* stage 5 */
  5,  /* stage 6 */
  17, /* stage 7 */
  3,  /* stage 8 */
  7,  /* stage 9 */
  8   /* stage 10 */
};

/* s32 background index, a value from DM64_BACKGROUNDS */
static const dr_value_t DM64_BACKGROUND = { 0x800AACEC, DR_VALUE_TYPE_S32 };

/* u8 team */
static const dr_value_t DM64_CFG_4P_TEAM[4] =
{
  { 0x800F7470, DR_VALUE_TYPE_U8 },
  { 0x800F7471, DR_VALUE_TYPE_U8 },
  { 0x800F7472, DR_VALUE_TYPE_U8 },
  { 0x800F7473, DR_VALUE_TYPE_U8 }
};

/* u8 virus level */
static const dr_value_t DM64_CFG_4P_LEVEL[4] =
{
  { 0x800F7474, DR_VALUE_TYPE_U8 },
  { 0x800F7475, DR_VALUE_TYPE_U8 },
  { 0x800F7476, DR_VALUE_TYPE_U8 },
  { 0x800F7477, DR_VALUE_TYPE_U8 }
};

/* u8 flash mode level */
static const dr_value_t DM64_CFG_4P_FLASH_LV[4] =
{
  { 0x800F7478, DR_VALUE_TYPE_U8 },
  { 0x800F7479, DR_VALUE_TYPE_U8 },
  { 0x800F747A, DR_VALUE_TYPE_U8 },
  { 0x800F747B, DR_VALUE_TYPE_U8 }
};

/* u8 character */
static const dr_value_t DM64_CFG_4P_CHAR[4] =
{
  { 0x800F747C, DR_VALUE_TYPE_U8 },
  { 0x800F747D, DR_VALUE_TYPE_U8 },
  { 0x800F747E, DR_VALUE_TYPE_U8 },
  { 0x800F747F, DR_VALUE_TYPE_U8 }
};

/* u8 capsule speed */
static const dr_value_t DM64_CFG_4P_SPEED[4] =
{
  { 0x800F7480, DR_VALUE_TYPE_U8 },
  { 0x800F7481, DR_VALUE_TYPE_U8 },
  { 0x800F7482, DR_VALUE_TYPE_U8 },
  { 0x800F7483, DR_VALUE_TYPE_U8 }
};

/* s32 round wins per team (= per player in free-for-all) */
static const dr_value_t DM64_WIN_COUNT[4] =
{
  { 0x80124EAC, DR_VALUE_TYPE_S32 },
  { 0x80124EB0, DR_VALUE_TYPE_S32 },
  { 0x80124EB4, DR_VALUE_TYPE_S32 },
  { 0x80124EB8, DR_VALUE_TYPE_S32 }
};

/* s32 nonzero if teams are active */
static const dr_value_t DM64_TEAM_FLAG = { 0x80124ED0, DR_VALUE_TYPE_S32 };

/* u32 score */
static const dr_value_t DM64_SCORE[4] =
{
  { 0x80123700, DR_VALUE_TYPE_U32 },
  { 0x80123AC4, DR_VALUE_TYPE_U32 },
  { 0x80123E88, DR_VALUE_TYPE_U32 },
  { 0x8012424C, DR_VALUE_TYPE_U32 }
};

typedef enum
{
  DM64_CND_NULL = 0x00,
  DM64_CND_WAIT = 0x01,
  DM64_CND_INIT = 0x02,
  DM64_CND_STAGE_CLEAR = 0x03,
  DM64_CND_GAME_OVER = 0x04,
  DM64_CND_WIN = 0x05,
  DM64_CND_WIN_RETRY = 0x06,
  DM64_CND_WIN_RETRY_SC = 0x07,
  DM64_CND_LOSE = 0x08,
  DM64_CND_LOSE_RETRY = 0x09,
  DM64_CND_LOSE_RETRY_SC = 0x0A,
  DM64_CND_DRAW = 0x0B,
  DM64_CND_DRAW_RETRY = 0x0C,
  DM64_CND_PAUSE = 0x0D,
  DM64_CND_RETIRE = 0x10,
  DM64_CND_TRAINING = 0x12
} dm64_cnd;

/* s32 current condition, see dm64_cnd */
static const dr_value_t DM64_CND_NOW[4] =
{
  { 0x80123714, DR_VALUE_TYPE_S32 },
  { 0x80123AD8, DR_VALUE_TYPE_S32 },
  { 0x80123E9C, DR_VALUE_TYPE_S32 },
  { 0x80124260, DR_VALUE_TYPE_S32 }
};

/* s32 round outcome; set to WIN/LOSE/DRAW for every player at once when a round ends */
static const dr_value_t DM64_CND_STATIC[4] =
{
  { 0x80123720, DR_VALUE_TYPE_S32 },
  { 0x80123AE4, DR_VALUE_TYPE_S32 },
  { 0x80123EA8, DR_VALUE_TYPE_S32 },
  { 0x8012426C, DR_VALUE_TYPE_S32 }
};

/* u8 viruses left in the bottle */
static const dr_value_t DM64_VIRUS_COUNT[4] =
{
  { 0x80123725, DR_VALUE_TYPE_U8 },
  { 0x80123AE9, DR_VALUE_TYPE_U8 },
  { 0x80123EAD, DR_VALUE_TYPE_U8 },
  { 0x80124271, DR_VALUE_TYPE_U8 }
};

/* u8 virus level (in-game copy) */
static const dr_value_t DM64_VIRUS_LEVEL[4] =
{
  { 0x80123726, DR_VALUE_TYPE_U8 },
  { 0x80123AEA, DR_VALUE_TYPE_U8 },
  { 0x80123EAE, DR_VALUE_TYPE_U8 },
  { 0x80124272, DR_VALUE_TYPE_U8 }
};

/* u8 capsule speed, dm64_speed (in-game copy) */
static const dr_value_t DM64_CAP_SPEED[4] =
{
  { 0x8012372C, DR_VALUE_TYPE_U8 },
  { 0x80123AF0, DR_VALUE_TYPE_U8 },
  { 0x80123EB4, DR_VALUE_TYPE_U8 },
  { 0x80124278, DR_VALUE_TYPE_U8 }
};

/* u8 bool: player topped out / was eliminated this round */
static const dr_value_t DM64_RETIRED[4] =
{
  { 0x80123748, DR_VALUE_TYPE_U8 },
  { 0x80123B0C, DR_VALUE_TYPE_U8 },
  { 0x80123ED0, DR_VALUE_TYPE_U8 },
  { 0x80124294, DR_VALUE_TYPE_U8 }
};

/* u8 bool: game over */
static const dr_value_t DM64_GAME_OVER[4] =
{
  { 0x80123749, DR_VALUE_TYPE_U8 },
  { 0x80123B0D, DR_VALUE_TYPE_U8 },
  { 0x80123ED1, DR_VALUE_TYPE_U8 },
  { 0x80124295, DR_VALUE_TYPE_U8 }
};

/* u8 0 = human, 1 = CPU */
static const dr_value_t DM64_IS_CPU[4] =
{
  { 0x8012374C, DR_VALUE_TYPE_U8 },
  { 0x80123B10, DR_VALUE_TYPE_U8 },
  { 0x80123ED4, DR_VALUE_TYPE_U8 },
  { 0x80124298, DR_VALUE_TYPE_U8 }
};

/* u8 CPU difficulty 0-2 */
static const dr_value_t DM64_CPU_LEVEL[4] =
{
  { 0x8012374E, DR_VALUE_TYPE_U8 },
  { 0x80123B12, DR_VALUE_TYPE_U8 },
  { 0x80123ED6, DR_VALUE_TYPE_U8 },
  { 0x8012429A, DR_VALUE_TYPE_U8 }
};

/* u8 which team the player is on -- team A or B */
static const dr_value_t DM64_TEAM[4] =
{
  { 0x8012374F, DR_VALUE_TYPE_U8 },
  { 0x80123B13, DR_VALUE_TYPE_U8 },
  { 0x80123ED7, DR_VALUE_TYPE_U8 },
  { 0x8012429B, DR_VALUE_TYPE_U8 }
};

/* s32 total viruses erased this round */
static const dr_value_t DM64_TOTAL_ERASED[4] =
{
  { 0x80123870, DR_VALUE_TYPE_S32 },
  { 0x80123C34, DR_VALUE_TYPE_S32 },
  { 0x80123FF8, DR_VALUE_TYPE_S32 },
  { 0x801243BC, DR_VALUE_TYPE_S32 }
};

/* u8 CPU AI style; DM64_MAIN_12 only derives it from the character in 4P */
static const dr_value_t DM64_THINK_TYPE[4] =
{
  { 0x8012374D, DR_VALUE_TYPE_U8 },
  { 0x80123B11, DR_VALUE_TYPE_U8 },
  { 0x80123ED5, DR_VALUE_TYPE_U8 },
  { 0x80124299, DR_VALUE_TYPE_U8 }
};

/* s32 flash / score attack level 0-2 (menu "LOW/MED/HI") */
static const dr_value_t DM64_GAME_LEVEL[4] =
{
  { 0x8012386C, DR_VALUE_TYPE_S32 },
  { 0x80123C30, DR_VALUE_TYPE_S32 },
  { 0x80123FF4, DR_VALUE_TYPE_S32 },
  { 0x801243B8, DR_VALUE_TYPE_S32 }
};

/* u8 controller port read by each in-game player slot */
static const dr_value_t DM64_MAIN_JOY[4] =
{
  { 0x800EBD16, DR_VALUE_TYPE_U8 },
  { 0x800EBD17, DR_VALUE_TYPE_U8 },
  { 0x800EBD18, DR_VALUE_TYPE_U8 },
  { 0x800EBD19, DR_VALUE_TYPE_U8 }
};

/* u32 frames elapsed in game -- 2P score attack ends at 10800 (3 minutes) */
static const dr_value_t DM64_GAME_TIME = { 0x800FB3A4, DR_VALUE_TYPE_U32 };

static const dr_value_t DM64_RNG = { 0x800E4640, DR_VALUE_TYPE_U32 };

/* CPU AI style for each dm64_character 0-14 */
static const uint8_t DM64_CHAR_TO_AI[15] = { 0, 0, 3, 1, 3, 6, 7, 4, 5, 2, 8, 9, 10, 11, 11 };

/* Normal mode virus level; (level + 1) * 4 viruses, kept low for a short round */
static const uint8_t DM64_DEFAULT_VIRUS_LEVEL = 5;

/* Flash / score attack virus level for DM64_GAME_LEVEL 0 */
static const uint8_t DM64_TIMED_VIRUS_LEVEL = 6;

static const uint8_t DM64_1V3_SOLO_VIRUS_LEVEL = 3;
static const uint8_t DM64_1V3_GROUP_VIRUS_LEVEL = 12;

typedef enum
{
  DM64_MINIGAME_4P_VERSUS = 0,
  DM64_MINIGAME_4P_TEAM,
  DM64_MINIGAME_4P_FLASH,
  DM64_MINIGAME_2P_VERSUS,
  DM64_MINIGAME_2P_FLASH,
  DM64_MINIGAME_2P_SCORE_ATTACK,
  DM64_MINIGAME_1V3_VERSUS
} dm64_minigame;

/* scene_id is the dm64_gamemode to run */
static const dr_mp_minigame_t DRM64_MINIGAMES[] =
{
  { "Dr. Mario Versus", DR_MINIGAME_4P, DM64_MINIGAME_4P_VERSUS, DM64_GAMEMODE_NORMAL, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Dr. Mario Team Battle", DR_MINIGAME_2V2, DM64_MINIGAME_4P_TEAM, DM64_GAMEMODE_NORMAL, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Dr. Mario Flash", DR_MINIGAME_4P, DM64_MINIGAME_4P_FLASH, DM64_GAMEMODE_FLASH, DR_NO_QUIRKS, DR_NO_FLAGS },

  { "Dr. Mario 1-vs-3", DR_MINIGAME_1V3, DM64_MINIGAME_1V3_VERSUS, DM64_GAMEMODE_NORMAL, DR_NO_QUIRKS, DR_NO_FLAGS },

  { "Dr. Mario Duel", DR_MINIGAME_DUEL, DM64_MINIGAME_2P_VERSUS, DM64_GAMEMODE_NORMAL, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Dr. Mario Flash Duel", DR_MINIGAME_DUEL, DM64_MINIGAME_2P_FLASH, DM64_GAMEMODE_FLASH, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Dr. Mario Score Attack", DR_MINIGAME_DUEL, DM64_MINIGAME_2P_SCORE_ATTACK, DM64_GAMEMODE_TIME_ATTACK, DR_NO_QUIRKS, DR_NO_FLAGS },
  
  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
};

static dm64_character dm64_char_from_dr(dr_character character)
{
  switch (character)
  {
  case DR_CHARACTER_MARIO:
    return DM64_CHARACTER_DRMARIO;
  case DR_CHARACTER_LUIGI:
    return DM64_CHARACTER_SPEARHEAD;
  case DR_CHARACTER_PEACH:
    return DM64_CHARACTER_JELLYBOB;
  case DR_CHARACTER_YOSHI:
    return DM64_CHARACTER_SILKY;
  case DR_CHARACTER_WARIO:
    return DM64_CHARACTER_WARIO;
  case DR_CHARACTER_DONKEY_KONG:
    return DM64_CHARACTER_WEBBER;
  case DR_CHARACTER_WALUIGI:
    return DM64_CHARACTER_VAMPIREWARIO;
  case DR_CHARACTER_DAISY:
    return DM64_CHARACTER_APPLEBY;
  case DR_CHARACTER_TOAD:
    return DM64_CHARACTER_LUMP;
  case DR_CHARACTER_BOO:
    return DM64_CHARACTER_HELIO;
  case DR_CHARACTER_KOOPA_KID:
    return DM64_CHARACTER_RUDY;
  case DR_CHARACTER_TOADETTE:
    return DM64_CHARACTER_JELLYBOB;
  case DR_CHARACTER_BIRDO:
    return DM64_CHARACTER_APPLEBY;
  case DR_CHARACTER_DRY_BONES:
    return DM64_CHARACTER_MADSCIENSTAIN;
  case DR_CHARACTER_BLOOPER:
    return DM64_CHARACTER_OCTO;
  case DR_CHARACTER_HAMMER_BRO:
    return DM64_CHARACTER_HAMMERBOT;

  case DR_CHARACTER_KOOPA_KID_R:
    return DM64_CHARACTER_REDVIRUS_1P;
  case DR_CHARACTER_KOOPA_KID_G:
    return DM64_CHARACTER_YELLOWVIRUS_1P;
  case DR_CHARACTER_KOOPA_KID_B:
    return DM64_CHARACTER_BLUEVIRUS_1P;

  default:
    return DM64_CHARACTER_SPEARHEAD;
  }
}

static uint8_t dm64_cpu_level(dr_difficulty difficulty)
{
  switch (difficulty)
  {
  case DR_DIFFICULTY_VERY_EASY:
  case DR_DIFFICULTY_EASY:
    return 0;
  case DR_DIFFICULTY_HARD:
  case DR_DIFFICULTY_VERY_HARD:
    return 2;
  default:
    return 1;
  }
}

DrMario64::DrMario64(QObject *parent)
  : DrGuestN64(parent)
{
  m_retro->init(coreId(), rom());
}

const dr_mp_minigame_t *DrMario64::minigames(void) const
{
  return DRM64_MINIGAMES;
}

void DrMario64::onPrepare(const DrGameData &data)
{
  (void)data;

  core()->options()->setOptionValue("mupen64plus-GLideN64IniBehaviour", "disabled");
  core()->options()->setOptionValue("mupen64plus-EnableCopyColorToRDRAM", "Sync");
  core()->options()->setOptionValue("mupen64plus-EnableCopyColorFromRDRAM", "True");
  core()->options()->setOptionValue("mupen64plus-EnableCopyAuxToRDRAM", "True");
}

void DrMario64::onLoad(const DrGameData &data)
{
  unsigned background;
  unsigned player;
  unsigned slot;
  unsigned next_slot = 0;
  bool is_duel;
  bool is_team;
  bool is_1v3;
  uint8_t virus_level;
  uint32_t rng_seed;

  (void)data;

  m_retro->loadState(state());

  /* Reseed random */
  rng_seed = (static_cast<uint32_t>(DrRandom::instance().next() & 0xFFFF) << 16) |
    static_cast<uint32_t>(DrRandom::instance().next() & 0xFFFF);
  m_retro->writeValue(rng_seed, DM64_RNG);
  
  /* Mute briefly */
  muteForFrames(30);

  /* Reset state */
  m_winners = 0;
  m_finished = false;
  m_started = false;
  m_round_live = false;

  is_duel = m_minigame && m_minigame->type == DR_MINIGAME_DUEL;
  is_team = m_minigame && m_minigame->type == DR_MINIGAME_2V2;
  is_1v3 = m_minigame && m_minigame->type == DR_MINIGAME_1V3;

  m_settings = {};
  m_settings.gamemode = m_minigame ? m_minigame->scene_id : DM64_GAMEMODE_NORMAL;
  m_settings.player_count = is_duel ? 2 : 4;
  virus_level = m_settings.gamemode != DM64_GAMEMODE_NORMAL ?
    DM64_TIMED_VIRUS_LEVEL : DM64_DEFAULT_VIRUS_LEVEL;

  for (slot = 0; slot < 4; slot++)
  {
    m_slot_to_index[slot] = -1;
    m_settings.controller[slot] = slot;
    m_settings.team[slot] = slot;
    m_settings.virus_level[slot] = virus_level;
  }

  /* Setup players */
  for (player = 0; player < 4; player++)
  {
    const dr_player_t *board_player = &m_players[player];

    if (is_duel)
    {
      if (board_player->team_type == DR_TEAM_TYPE_NONPARTICIPANT || next_slot >= 2)
        continue;
      slot = next_slot++;
    }
    else
      slot = board_player->control_port;

    if (slot >= 4)
      continue;

    m_slot_to_index[slot] = player;
    m_settings.controller[slot] = board_player->control_port;
    m_settings.character[slot] = dm64_char_from_dr(board_player->character);
    m_settings.think_type[slot] = DM64_CHAR_TO_AI[m_settings.character[slot]];
    m_settings.is_cpu[slot] = board_player->control_type == DR_CONTROL_TYPE_CPU ? 1 : 0;
    m_settings.cpu_level[slot] = dm64_cpu_level(board_player->difficulty);
    if (is_team)
      m_settings.team[slot] = board_player->team_id < 2 ? board_player->team_id : 0;
    else if (is_1v3)
    {
      const bool is_solo = board_player->team_type == DR_TEAM_TYPE_1V3_SOLO;

      m_settings.team[slot] = is_solo ? 0 : 1;
      m_settings.virus_level[slot] = is_solo ? DM64_1V3_SOLO_VIRUS_LEVEL : DM64_1V3_GROUP_VIRUS_LEVEL;
    }
  }

  /* Randomize background and music */
  background = static_cast<unsigned>(DrRandom::instance().next()) % 10;
  m_settings.background = DM64_BACKGROUNDS[background];
  m_settings.music = static_cast<uint8_t>(static_cast<unsigned>(DrRandom::instance().next()) % 4);

  writeSettings();
}

/* Match setup -- written continuously until ingame so menu doesn't trample it */
void DrMario64::writeSettings(void)
{
  static const dr_value_t *character[4] =
  {
    &DM64_CHARACTER_P1, &DM64_CHARACTER_P2, &DM64_CHARACTER_P3, &DM64_CHARACTER_P4
  };
  unsigned slot;

  m_retro->writeValue(m_settings.player_count == 2 ? DM64_GAMESEL_2PLAY : DM64_GAMESEL_4PLAY, DM64_GAMESEL);
  m_retro->writeValue(m_settings.gamemode, DM64_GAMEMODE);
  m_retro->writeValue(0, DM64_STORY_FLAG);
  m_retro->writeValue(1, DM64_VS_COUNT);
  m_retro->writeValue(0, DM64_GAME_TIME);
  m_retro->writeValue(m_settings.background, DM64_BACKGROUND);
  m_retro->writeValue(m_settings.music, DM64_MUSIC);

  /* Mute music on explanation */
  if (isExplanation())
    m_retro->writeValue(0, DM64_MUSIC_ON);

  for (slot = 0; slot < 4; slot++)
  {
    m_retro->writeValue(m_settings.controller[slot], DM64_MAIN_JOY[slot]);
    m_retro->writeValue(m_settings.character[slot], *character[slot]);
    m_retro->writeValue(m_settings.think_type[slot], DM64_THINK_TYPE[slot]);
    m_retro->writeValue(m_settings.is_cpu[slot], DM64_IS_CPU[slot]);
    m_retro->writeValue(m_settings.cpu_level[slot], DM64_CPU_LEVEL[slot]);
    m_retro->writeValue(m_settings.team[slot], DM64_TEAM[slot]);
    m_retro->writeValue(m_settings.virus_level[slot], DM64_VIRUS_LEVEL[slot]);
    m_retro->writeValue(0, DM64_GAME_LEVEL[slot]);
    m_retro->writeValue(DM64_SPEED_MED, DM64_CAP_SPEED[slot]);
  }
}

static bool dm64_is_round_result(int64_t cnd)
{
  return cnd == DM64_CND_WIN || cnd == DM64_CND_LOSE || cnd == DM64_CND_DRAW;
}

void DrMario64::onFrame(void)
{
  signed main_no = 0;
  signed cnd[4] = { 0, 0, 0, 0 };
  unsigned slot;
  bool all_result = true;
  bool any_result = false;

  if (!m_minigame || m_finished)
    return;

  m_retro->readValue(&main_no, DM64_MAIN_NO);
  for (slot = 0; slot < m_settings.player_count; slot++)
  {
    m_retro->readValue(&cnd[slot], DM64_CND_STATIC[slot]);
    if (dm64_is_round_result(cnd[slot]))
      any_result = true;
    else
      all_result = false;
  }

  /* Write settings until match start */
  if (!m_round_live)
  {
    writeSettings();
    if (main_no == DM64_MAIN_GAME && !any_result)
      m_round_live = true;
  }

  if (!m_started && main_no == DM64_MAIN_GAME)
  {
    m_started = true;
    start();
  }

  if (!m_round_live || !all_result)
    return;

  for (slot = 0; slot < m_settings.player_count; slot++)
    if (cnd[slot] == DM64_CND_WIN && m_slot_to_index[slot] >= 0)
      m_winners |= 1 << m_slot_to_index[slot];
  m_finished = true;

  log(DR_LOG_INFO, qPrintable(QString("round over: results %1/%2/%3/%4, winners 0x%5")
    .arg(cnd[0]).arg(cnd[1]).arg(cnd[2]).arg(cnd[3]).arg(m_winners, 1, 16)));

  finish(60 * 7);
}

dr_sync_validator_t DrMario64::syncValidator(void)
{
  dr_sync_validator_t sync = { 0, 0 };
  uint32_t value = 0;

  if (m_retro->readValue(&value, DM64_RNG) == DR_OK)
    sync.rng = value;
  if (m_retro->readValue(&value, DM64_GAME_TIME) == DR_OK)
    sync.timer = value;

  return sync;
}

dr_minigame_result_t DrMario64::result(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };

  if (index < 4 && (m_winners & (1 << index)))
    result.coins = 10;

  return result;
}
