#include "ConkersBadFurDay.h"

#include <QStringList>
#include <cstdint>

typedef enum
{
  CBFD_GAME_HEIST = 0x00,
  CBFD_GAME_TANK = 0x01,
  CBFD_GAME_RAPTOR = 0x02,
  CBFD_GAME_DEATHMATCH_TOTAL_WAR = 0x03,
  CBFD_GAME_DEATHMATCH_BUNKER = 0x04,
  CBFD_GAME_DEATHMATCH_COLORS = 0x05,
  CBFD_GAME_DEATHMATCH_THE_VAULT = 0x06,
  CBFD_GAME_DEATHMATCH_TEMPLE = 0x07,
  CBFD_GAME_BEACH = 0x08,
  CBFD_GAME_WAR_TOTAL_WAR = 0x09,
  CBFD_GAME_WAR_COLORS = 0x0A,
  CBFD_GAME_RACE_A = 0x0B,
  CBFD_GAME_RACE_B = 0x0C
} cbfd_game_type;

static const dr_value_t CBFD_GAME_TYPE = { 0x800E0B32, DR_VALUE_TYPE_U8 };

/* Set by the win check once a team hits the score limit or fewer than 2 teams remain */
static const dr_value_t CBFD_ROUND_OVER = { 0x800E0C20, DR_VALUE_TYPE_U8 };

/* Team index that won the round, 0xFF if none */
static const dr_value_t CBFD_WINNING_TEAM = { 0x800E0AAA, DR_VALUE_TYPE_U8 };

/* Scene uptime, in frames */
static const dr_value_t CBFD_UPTIME = { 0x800894B0, DR_VALUE_TYPE_S32 };

/* Match time limit, in frames */
static const dr_value_t CBFD_MATCH_TIME_LIMIT = { 0x8008FD78, DR_VALUE_TYPE_S32 };

static const dr_value_t CBFD_RNG_SEED = { 0x80091970, DR_VALUE_TYPE_U32 };

/* Uptime on the first frame of the match scene */
static const int32_t CBFD_UPTIME_STARTED = 1;

typedef enum
{
  CBFD_SCORING_INVALID = 0,

  /* Last team standing wins; no time limit */
  CBFD_SCORING_SURVIVAL,

  /* Top score wins when the time limit runs out */
  CBFD_SCORING_POINTS
} cbfd_scoring;

/* Frames given to each points mini-game */
static const int32_t CBFD_MINIGAME_TIME_LIMIT = (60 * 60 * 1.5);

typedef enum
{
  CBFD_DIFFICULTY_INBRED = 0,
  CBFD_DIFFICULTY_CRAP = 1,
  CBFD_DIFFICULTY_NORMAL = 2,
  CBFD_DIFFICULTY_BASTARD = 3,
  CBFD_DIFFICULTY_EINSTEIN = 4
} cbfd_difficulty;

/* Bot difficulty, as a `cbfd_difficulty` */
static const dr_value_t CBFD_MENU_BOT_DIFFICULTY = { 0x8008FE64, DR_VALUE_TYPE_U8 };

/* Lives, 1-5 */
static const dr_value_t CBFD_MENU_LIVES = { 0x8008FE56, DR_VALUE_TYPE_U8 };

/* Time setting, 2-10; under 3 skips the time limit */
static const dr_value_t CBFD_MENU_TIME = { 0x8008FE57, DR_VALUE_TYPE_U8 };

/* Round copies of the lives and time settings, copied from the menu copies and read by the round itself */
static const dr_value_t CBFD_ROUND_LIVES = { 0x800E0BE2, DR_VALUE_TYPE_U8 };
static const dr_value_t CBFD_ROUND_TIME = { 0x800E0BE3, DR_VALUE_TYPE_U8 };

/* Lives given in survival, so a single death eliminates */
static const uint8_t CBFD_SURVIVAL_LIVES = 1;

/* Time setting for no time limit */
static const uint8_t CBFD_MENU_TIME_INFINITE = 2;

/* Current scene; differs per map once a match has loaded */
static const dr_value_t CBFD_SCENE = { 0x800B0DD0, DR_VALUE_TYPE_U32 };
static const uint32_t CBFD_SCENE_MENU = 0x53;

/* Score of each team, checked against the score limit by the win check */
static const dr_value_t CBFD_TEAM_SCORE[4] =
{
  { 0x800E0B36, DR_VALUE_TYPE_S16 },
  { 0x800E0B38, DR_VALUE_TYPE_S16 },
  { 0x800E0B3A, DR_VALUE_TYPE_S16 },
  { 0x800E0B3C, DR_VALUE_TYPE_S16 }
};

/* Finishing place of each team as it gets eliminated, 0xFF while still alive */
static const dr_value_t CBFD_TEAM_PLACEMENT[4] =
{
  { 0x800E0AB0, DR_VALUE_TYPE_U8 },
  { 0x800E0AB1, DR_VALUE_TYPE_U8 },
  { 0x800E0AB2, DR_VALUE_TYPE_U8 },
  { 0x800E0AB3, DR_VALUE_TYPE_U8 }
};

typedef enum
{
  CBFD_CHARACTER_INVALID = 0x00,

  CBFD_CHARACTER_THIEF_WEASEL = 0x01,
  CBFD_CHARACTER_WEASEL_GUARD = 0x02,
  CBFD_CHARACTER_TEDIZ = 0x03,
  CBFD_CHARACTER_SHC_SQUIRREL = 0x04,
  CBFD_CHARACTER_CONKER = 0x05,

  // no 67

  CBFD_CHARACTER_TANK = 0x08, // !
  CBFD_CHARACTER_RAPTOR = 0x09, // !

  // The gunner when "turret" mode is ON in Tank
  CBFD_CHARACTER_TANK_GUNNER = 0x0A,

  /* Only work in Raptor, Race, and Temple Deathmatch */
  CBFD_CHARACTER_CAVEMAN = 0x0B,
  CBFD_CHARACTER_CAVEMAN_SUNGLASSES = 0x0C,
  CBFD_CHARACTER_CAVEMAN_AFRO = 0x0D,
  CBFD_CHARACTER_CAVEMAN_MOHAWK = 0x0E,
  CBFD_CHARACTER_CAVEMAN_RAINBOW = 0x0F,

  CBFD_CHARACTER_NEO_CONKER = 0x10,
  CBFD_CHARACTER_VILLAGER_MALE = 0x11,
  CBFD_CHARACTER_VILLAGER_MALE_GLASSES = 0x12,
  CBFD_CHARACTER_VILLAGER_MALE_MUSTACHE = 0x13,
  CBFD_CHARACTER_VILLAGER_MALE_GLASSES_MUSTACHE = 0x14,
  CBFD_CHARACTER_VILLAGER_MALE_HAT1 = 0x15,
  CBFD_CHARACTER_VILLAGER_MALE_HAT1_GLASSES = 0x16,
  CBFD_CHARACTER_VILLAGER_MALE_HAT1_MUSTACHE = 0x17,
  CBFD_CHARACTER_VILLAGER_MALE_HAT1_GLASSES_MUSTACHE = 0x18,
  CBFD_CHARACTER_VILLAGER_MALE_HAT2 = 0x19,
  CBFD_CHARACTER_VILLAGER_MALE_HAT2_GLASSES = 0x1A,
  CBFD_CHARACTER_VILLAGER_MALE_HAT2_MUSTACHE = 0x1B,
  CBFD_CHARACTER_VILLAGER_MALE_HAT2_GLASSES_MUSTACHE = 0x1C,
  CBFD_CHARACTER_VILLAGER_FEMALE_HAT3 = 0x1D,
  CBFD_CHARACTER_VILLAGER_FEMALE_HAT4 = 0x1E,
  CBFD_CHARACTER_VILLAGER_FEMALE_KILT_HAT = 0x1F,
  CBFD_CHARACTER_VILLAGER_FEMALE_KILT_HAT_GLASSES = 0x20,
  CBFD_CHARACTER_ZOMBIE_MALE = 0x21,
  CBFD_CHARACTER_ZOMBIE_FEMALE = 0x22,
  CBFD_CHARACTER_ENEMY_BAT = 0x23, // !
  CBFD_CHARACTER_CONKER_BAT = 0x24, // !
  CBFD_CHARACTER_SHC_SARGE = 0x25,
  CBFD_CHARACTER_TEDIZ_SARGE = 0x26,
  CBFD_CHARACTER_GRIM = 0x27,
  CBFD_CHARACTER_NAKED_GRIM = 0x28
} cbfd_character;

static const dr_value_t CBFD_CHARACTER[12] =
{
  { 0x800D213C, DR_VALUE_TYPE_U32 },
  { 0x800D2158, DR_VALUE_TYPE_U32 },
  { 0x800D2174, DR_VALUE_TYPE_U32 },
  { 0x800D2190, DR_VALUE_TYPE_U32 },
  { 0x800D21AC, DR_VALUE_TYPE_U32 },
  { 0x800D21C8, DR_VALUE_TYPE_U32 },
  { 0x800D21E4, DR_VALUE_TYPE_U32 },
  { 0x800D2200, DR_VALUE_TYPE_U32 },
  { 0x800D221C, DR_VALUE_TYPE_U32 },
  { 0x800D2238, DR_VALUE_TYPE_U32 },
  { 0x800D2254, DR_VALUE_TYPE_U32 },
  { 0x800D2270, DR_VALUE_TYPE_U32 }
};

/* Number of participants, humans and bots, packed from record 0 */
static const dr_value_t CBFD_PLAYER_COUNT = { 0x8008FD8C, DR_VALUE_TYPE_S8 };

/* One bit per record in use */
static const dr_value_t CBFD_ACTIVE_RECORDS = { 0x800D2340, DR_VALUE_TYPE_U16 };

/* Number of humans */
static const dr_value_t CBFD_LOBBY_HUMANS = { 0x8008FE40, DR_VALUE_TYPE_S8 };

static const dr_value_t CBFD_LOBBY_ENTRY[4] =
{
  { 0x8008FE44, DR_VALUE_TYPE_U8 },
  { 0x8008FE45, DR_VALUE_TYPE_U8 },
  { 0x8008FE46, DR_VALUE_TYPE_U8 },
  { 0x8008FE47, DR_VALUE_TYPE_U8 }
};

/* Lobby entry values other than a controller port */
static const uint8_t CBFD_LOBBY_BOT = 0xFE;
static const uint8_t CBFD_LOBBY_EMPTY = 0xFF;

/* Team the win check groups each record by, `+0x128` in its player object; free-for-all uses the controller port */
static const dr_value_t CBFD_TEAM[12] =
{
  { 0x800CC3F8, DR_VALUE_TYPE_U8 },
  { 0x800CC724, DR_VALUE_TYPE_U8 },
  { 0x800CCA50, DR_VALUE_TYPE_U8 },
  { 0x800CCD7C, DR_VALUE_TYPE_U8 },
  { 0x800CD0A8, DR_VALUE_TYPE_U8 },
  { 0x800CD3D4, DR_VALUE_TYPE_U8 },
  { 0x800CD700, DR_VALUE_TYPE_U8 },
  { 0x800CDA2C, DR_VALUE_TYPE_U8 },
  { 0x800CDD58, DR_VALUE_TYPE_U8 },
  { 0x800CE084, DR_VALUE_TYPE_U8 },
  { 0x800CE3B0, DR_VALUE_TYPE_U8 },
  { 0x800CE6DC, DR_VALUE_TYPE_U8 }
};

/* Team each lobby slot picked on character select, given to its record's player object at spawn */
static const dr_value_t CBFD_TEAM_SELECT[4] =
{
  { 0x800E0C00, DR_VALUE_TYPE_S8 },
  { 0x800E0C01, DR_VALUE_TYPE_S8 },
  { 0x800E0C02, DR_VALUE_TYPE_S8 },
  { 0x800E0C03, DR_VALUE_TYPE_S8 }
};

/* Teams in Raptor and Beach: cavemen or Frenchies, and the raptor or Tediz */
static const uint8_t CBFD_TEAM_GROUP = 0;
static const uint8_t CBFD_TEAM_SOLO = 1;

/* Non-zero if player is a bot; reads 0 for bots in Raptor, so not reliable in every game type */
static const dr_value_t CBFD_IS_BOT[12] =
{
  { 0x800CC354, DR_VALUE_TYPE_U8 },
  { 0x800CC680, DR_VALUE_TYPE_U8 },
  { 0x800CC9AC, DR_VALUE_TYPE_U8 },
  { 0x800CCCD8, DR_VALUE_TYPE_U8 },
  { 0x800CD004, DR_VALUE_TYPE_U8 },
  { 0x800CD330, DR_VALUE_TYPE_U8 },
  { 0x800CD65C, DR_VALUE_TYPE_U8 },
  { 0x800CD988, DR_VALUE_TYPE_U8 },
  { 0x800CDCB4, DR_VALUE_TYPE_U8 },
  { 0x800CDFE0, DR_VALUE_TYPE_U8 },
  { 0x800CE30C, DR_VALUE_TYPE_U8 },
  { 0x800CE638, DR_VALUE_TYPE_U8 }
};

cbfd_character dr_char_to_cbfd(dr_character character)
{
  switch (character)
  {
  case DR_CHARACTER_MARIO:
    return CBFD_CHARACTER_VILLAGER_MALE_HAT2_MUSTACHE;
  case DR_CHARACTER_LUIGI:
    return CBFD_CHARACTER_VILLAGER_MALE_HAT2_MUSTACHE;
  case DR_CHARACTER_PEACH:
    return CBFD_CHARACTER_ZOMBIE_FEMALE;
  case DR_CHARACTER_YOSHI:
    return CBFD_CHARACTER_TEDIZ;
  case DR_CHARACTER_WARIO:
    return CBFD_CHARACTER_SHC_SARGE;
  case DR_CHARACTER_DONKEY_KONG:
    return CBFD_CHARACTER_TEDIZ_SARGE;
  case DR_CHARACTER_WALUIGI:
    return CBFD_CHARACTER_WEASEL_GUARD;
  case DR_CHARACTER_DAISY:
    return CBFD_CHARACTER_VILLAGER_FEMALE_HAT3;
  case DR_CHARACTER_TOAD:
    return CBFD_CHARACTER_SHC_SQUIRREL;
  case DR_CHARACTER_BOO:
    return CBFD_CHARACTER_ZOMBIE_MALE;
  case DR_CHARACTER_KOOPA_KID:
  case DR_CHARACTER_KOOPA_KID_G:
  case DR_CHARACTER_KOOPA_KID_R:
  case DR_CHARACTER_KOOPA_KID_B:
    return CBFD_CHARACTER_GRIM;
  case DR_CHARACTER_TOADETTE:
    return CBFD_CHARACTER_ZOMBIE_FEMALE;
  case DR_CHARACTER_BIRDO:
    return CBFD_CHARACTER_ZOMBIE_FEMALE;
  case DR_CHARACTER_DRY_BONES:
    return CBFD_CHARACTER_NAKED_GRIM;
  case DR_CHARACTER_HAMMER_BRO:
    return CBFD_CHARACTER_SHC_SQUIRREL;
  case DR_CHARACTER_BLOOPER:
    return CBFD_CHARACTER_VILLAGER_FEMALE_KILT_HAT_GLASSES;
  }

  return CBFD_CHARACTER_TEDIZ;
}

/* Whether the game type runs on our time limit; races keep no match timer, so a limit ends them at once */
static bool cbfd_game_timed(unsigned game)
{
  return game != CBFD_GAME_RACE_A && game != CBFD_GAME_RACE_B;
}

static cbfd_scoring cbfd_game_scoring(unsigned game)
{
  switch (game)
  {
  case CBFD_GAME_DEATHMATCH_TOTAL_WAR:
  case CBFD_GAME_DEATHMATCH_BUNKER:
  case CBFD_GAME_DEATHMATCH_COLORS:
  case CBFD_GAME_DEATHMATCH_THE_VAULT:
  case CBFD_GAME_DEATHMATCH_TEMPLE:
    return CBFD_SCORING_SURVIVAL;
  default:
    return CBFD_SCORING_POINTS;
  }
}

static cbfd_difficulty dr_difficulty_to_cbfd(dr_difficulty difficulty)
{
  switch (difficulty)
  {
  case DR_DIFFICULTY_VERY_EASY:
    return CBFD_DIFFICULTY_INBRED;
  case DR_DIFFICULTY_EASY:
    return CBFD_DIFFICULTY_CRAP;
  case DR_DIFFICULTY_HARD:
    return CBFD_DIFFICULTY_BASTARD;
  case DR_DIFFICULTY_VERY_HARD:
    return CBFD_DIFFICULTY_EINSTEIN;
  default:
    return CBFD_DIFFICULTY_NORMAL;
  }
}

static const dr_mp_minigame_t CBFD_MINIGAMES[] =
{
  { "Heist", DR_MINIGAME_4P, CBFD_GAME_HEIST, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Tank", DR_MINIGAME_4P, CBFD_GAME_TANK, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Raptor", DR_MINIGAME_1V3, CBFD_GAME_RAPTOR, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Deathmatch: Total War", DR_MINIGAME_4P, CBFD_GAME_DEATHMATCH_TOTAL_WAR, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Deathmatch: Bunker", DR_MINIGAME_4P, CBFD_GAME_DEATHMATCH_BUNKER, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Deathmatch: Colors", DR_MINIGAME_4P, CBFD_GAME_DEATHMATCH_COLORS, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Deathmatch: The Vault", DR_MINIGAME_4P, CBFD_GAME_DEATHMATCH_THE_VAULT, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Deathmatch: Temple", DR_MINIGAME_4P, CBFD_GAME_DEATHMATCH_TEMPLE, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Beach", DR_MINIGAME_1V3, CBFD_GAME_BEACH, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "War: Total War", DR_MINIGAME_2V2, CBFD_GAME_WAR_TOTAL_WAR, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "War: Colors", DR_MINIGAME_2V2, CBFD_GAME_WAR_COLORS, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Race A", DR_MINIGAME_4P, CBFD_GAME_RACE_A, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Race B", DR_MINIGAME_4P, CBFD_GAME_RACE_B, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },

  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
};

ConkersBadFurDay::ConkersBadFurDay(QObject *parent)
  : DrGuestN64(parent)
{
  m_retro->init(coreId(), rom());
}

const dr_mp_minigame_t *ConkersBadFurDay::minigames(void) const
{
  return CBFD_MINIGAMES;
}

dr_sync_validator_t ConkersBadFurDay::syncValidator(void)
{
  dr_sync_validator_t sync = { 0, 0 };
  uint32_t rng = 0;
  uint32_t timer = 0;

  if (m_retro->readValue(&rng, CBFD_RNG_SEED) == DR_OK)
    sync.rng = rng;
  if (m_retro->readValue(&timer, CBFD_UPTIME) == DR_OK)
    sync.timer = timer;

  return sync;
}

void ConkersBadFurDay::onLoad(const DrGameData &data)
{
  unsigned record = 0;
  unsigned humans = 0;
  unsigned pass, port, i;
  const bool teams = m_minigame && m_minigame->type == DR_MINIGAME_2V2;
  const bool one_vs_three = m_minigame && m_minigame->type == DR_MINIGAME_1V3;
  bool any_bot = false;
  cbfd_difficulty bot_difficulty = CBFD_DIFFICULTY_INBRED;

  (void)data;
  m_minigameFrames = 0;

  m_retro->loadState(state());

  /* One difficulty covers every bot, so use the hardest CPU's */
  for (i = 0; i < 4; i++)
  {
    if (m_players[i].control_type == DR_CONTROL_TYPE_CPU)
    {
      const cbfd_difficulty difficulty = dr_difficulty_to_cbfd(m_players[i].difficulty);

      if (difficulty > bot_difficulty)
        bot_difficulty = difficulty;
      any_bot = true;
    }
  }
  if (any_bot)
    m_retro->writeValueForFrames(static_cast<uint8_t>(bot_difficulty), CBFD_MENU_BOT_DIFFICULTY, 60);

  /* The game packs humans into the first records in port order, then bots */
  for (pass = 0; pass < 2; pass++)
  {
    for (port = 0; port < 4; port++)
    {
      for (i = 0; i < 4; i++)
      {
        const dr_player_t &player = m_players[i];
        const bool is_bot = player.control_type == DR_CONTROL_TYPE_CPU;
        const bool is_solo = player.team_type == DR_TEAM_TYPE_1V3_SOLO;
        uint8_t team;
        uint32_t character;

        /* Humans on the first pass, bots on the second */
        if (player.control_port != port || is_bot != (pass == 1))
          continue;

        /* The solo player is the raptor or Tediz, on team 1 against the rest on team 0 */
        if (one_vs_three)
          team = is_solo ? CBFD_TEAM_SOLO : CBFD_TEAM_GROUP;
        else if (teams)
          team = player.team_id < 2 ? player.team_id : 0;
        else
          team = port;

        /* Setup game-specific characters */
        switch (m_minigame->minigame_id)
        {
        case CBFD_GAME_TANK:
          character = CBFD_CHARACTER_TANK;
          break;
        case CBFD_GAME_RAPTOR:
          character = is_solo ? CBFD_CHARACTER_RAPTOR : CBFD_CHARACTER_CAVEMAN;
          break;
        case CBFD_GAME_BEACH:
          /* Beach picks each player's character from their team */
          character = CBFD_CHARACTER_INVALID;
          break;
        default:
          character = dr_char_to_cbfd(player.character);
        }

        m_slotToIndex[record] = i;
        m_teams[record] = team;
        if (character != CBFD_CHARACTER_INVALID)
          m_retro->writeValueForFrames(character, CBFD_CHARACTER[record], 60);
        m_retro->writeValueForFrames(team, CBFD_TEAM[record], 60);
        m_retro->writeValueForFrames(static_cast<uint8_t>(is_bot), CBFD_IS_BOT[record], 60);
        m_retro->writeValueForFrames(is_bot ? CBFD_LOBBY_BOT : static_cast<uint8_t>(port), CBFD_LOBBY_ENTRY[record], 60);
        if (!is_bot)
          humans++;
        record++;
      }
    }
  }

  m_records = record;
  writeRules();

  for (i = record; i < 4; i++)
    m_retro->writeValueForFrames(CBFD_LOBBY_EMPTY, CBFD_LOBBY_ENTRY[i], 60);
  m_retro->writeValueForFrames(static_cast<int8_t>(humans), CBFD_LOBBY_HUMANS, 60);
  m_retro->writeValueForFrames(static_cast<int8_t>(record), CBFD_PLAYER_COUNT, 60);
  m_retro->writeValueForFrames(static_cast<uint16_t>((1u << record) - 1), CBFD_ACTIVE_RECORDS, 60);
  m_retro->writeValue(static_cast<uint8_t>(m_minigame->minigame_id), CBFD_GAME_TYPE);
}

void ConkersBadFurDay::writeRules(void)
{
  unsigned record;

  if (!m_minigame)
    return;

  for (record = 0; record < m_records; record++)
    m_retro->writeValue(static_cast<int8_t>(m_teams[record]), CBFD_TEAM_SELECT[record]);

  /* Survival runs on one life */
  if (cbfd_game_scoring(m_minigame->minigame_id) == CBFD_SCORING_SURVIVAL)
  {
    m_retro->writeValue(CBFD_SURVIVAL_LIVES, CBFD_MENU_LIVES);
    m_retro->writeValue(CBFD_SURVIVAL_LIVES, CBFD_ROUND_LIVES);
  }

  /* Infinite time skips the win check's time-up test, which would otherwise end untimed games at once */
  if (cbfd_game_scoring(m_minigame->minigame_id) == CBFD_SCORING_SURVIVAL ||
      !cbfd_game_timed(m_minigame->minigame_id))
  {
    m_retro->writeValue(CBFD_MENU_TIME_INFINITE, CBFD_MENU_TIME);
    m_retro->writeValue(CBFD_MENU_TIME_INFINITE, CBFD_ROUND_TIME);
  }
}

void ConkersBadFurDay::onFrame(void)
{
  uint8_t round_over = 0;
  uint8_t winning_team = 0xFF;
  int32_t uptime = 0;
  QStringList winners;
  unsigned i;

  /* Start on the first frame of the match scene */
  if (!m_minigameActive)
  {
    /* The menu can copy its settings into the round and spawn players at any point before the match, so hold them */
    writeRules();
    if (m_retro->readValue(&uptime, CBFD_UPTIME) != DR_OK || uptime != CBFD_UPTIME_STARTED)
      return;

    /* Points games end on our own time limit */
    if (m_minigame && cbfd_game_scoring(m_minigame->minigame_id) == CBFD_SCORING_POINTS &&
        cbfd_game_timed(m_minigame->minigame_id))
      m_retro->writeValue(CBFD_MINIGAME_TIME_LIMIT, CBFD_MATCH_TIME_LIMIT);
    start();

    return;
  }

  m_minigameFrames++;

  if (m_retro->readValue(&round_over, CBFD_ROUND_OVER) != DR_OK || !round_over)
    return;

  /* An elimination win leaves the winning team unset, so name the winners from the results */
  for (i = 0; i < 4; i++)
    if (result(i).coins == DR_MINIGAME_RESULT_SUCCESS)
      winners.append(dr_character_name(m_players[i].character));

  m_retro->readValue(&winning_team, CBFD_WINNING_TEAM);
  log(DR_LOG_INFO, qPrintable(QString("CBFD round over after %1 frames, winning team %2, won by %3")
                     .arg(m_minigameFrames).arg(winning_team)
                     .arg(winners.isEmpty() ? QString("nobody") : winners.join(", "))));
  finish();
}

dr_minigame_result_t ConkersBadFurDay::result(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };
  uint8_t winning_team = 0xFF;
  uint8_t placement = 0;
  uint8_t team = 0xFF;
  int16_t best_score = INT16_MIN;
  int16_t score = 0;
  unsigned record;

  /* Find the record this board player was written to */
  for (record = 0; record < 4; record++)
    if (m_slotToIndex[record] == static_cast<int>(index))
      break;
  if (record == 4)
    return result;

  /* The win check groups players into teams by this byte */
  if (m_retro->readValue(&team, CBFD_TEAM[record]) != DR_OK || team >= 4)
    return result;

  /* A score win names the team */
  m_retro->readValue(&winning_team, CBFD_WINNING_TEAM);
  if (winning_team != 0xFF)
  {
    if (team == winning_team)
      result.coins = DR_MINIGAME_RESULT_SUCCESS;
    return result;
  }

  /* Survival: the teams never eliminated win */
  if (m_minigame && cbfd_game_scoring(m_minigame->minigame_id) == CBFD_SCORING_SURVIVAL)
  {
    if (m_retro->readValue(&placement, CBFD_TEAM_PLACEMENT[team]) == DR_OK && placement == 0xFF)
      result.coins = DR_MINIGAME_RESULT_SUCCESS;
    return result;
  }

  /* Points: the top score among the teams in play wins, ties included */
  for (record = 0; record < 4; record++)
  {
    uint8_t other = 0xFF;

    if (m_retro->readValue(&other, CBFD_TEAM[record]) == DR_OK && other < 4 &&
        m_retro->readValue(&score, CBFD_TEAM_SCORE[other]) == DR_OK && score > best_score)
      best_score = score;
  }
  if (m_retro->readValue(&score, CBFD_TEAM_SCORE[team]) == DR_OK && score == best_score)
    result.coins = DR_MINIGAME_RESULT_SUCCESS;

  return result;
}
