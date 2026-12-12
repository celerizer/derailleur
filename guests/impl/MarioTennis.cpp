#include "MarioTennis.h"
#include "DrRandom.h"

#include <QDir>
#include <QFile>
#include <QRetro.h>

static const char *MT_HIRES_DIR = "system/Mupen64plus/hires_texture/MarioTennis/GLideNHQ";

/* Frames, in timed Ring Shot modes */
static const dr_value_t MT_RING_SHOT_TIME = { 0x800650F0, DR_VALUE_TYPE_U32 };

/* The game's default Ring Shot target */
static const uint32_t MT_RING_SHOT_POINTS = 50;
static const dr_value_t MT_RING_SHOT_TARGET = { 0x800650F4, DR_VALUE_TYPE_U32 };

typedef enum
{
  MT_CHARACTER_YOSHI = 0x00,
  MT_CHARACTER_PEACH = 0x01,
  MT_CHARACTER_MARIO = 0x02,
  MT_CHARACTER_BOWSER = 0x03,
  MT_CHARACTER_BOO = 0x04,
  MT_CHARACTER_DONKEY_KONG = 0x05,
  MT_CHARACTER_BABY_MARIO = 0x06,
  MT_CHARACTER_TOAD = 0x07,
  MT_CHARACTER_WALUIGI = 0x08,
  MT_CHARACTER_WARIO = 0x09,
  MT_CHARACTER_LUIGI = 0x0A,
  MT_CHARACTER_DAISY = 0x0B,
  MT_CHARACTER_BIRDO = 0x0C,
  MT_CHARACTER_SHY_GUY = 0x0D,
  MT_CHARACTER_DONKEY_KONG_JR = 0x0E,
  MT_CHARACTER_PARATROOPA = 0x0F,

  /* Transfer Pak characters */
  MT_CHARACTER_ALEX = 0x10,
  MT_CHARACTER_HARRY = 0x11,
  MT_CHARACTER_KATE = 0x12,
  MT_CHARACTER_NINA = 0x13,

  MT_CHARACTER_EMPTY = 0x14
} mt_character_id;

static const dr_value_t MT_CHARACTER[4] = {
  { 0x80065214, DR_VALUE_TYPE_U32 },
  { 0x80065218, DR_VALUE_TYPE_U32 },
  { 0x8006521C, DR_VALUE_TYPE_U32 },
  { 0x80065220, DR_VALUE_TYPE_U32 }
};

/* u32 bool: 1 = alternate color */
static const dr_value_t MT_COLOR[4] = {
  { 0x80065224, DR_VALUE_TYPE_U32 },
  { 0x80065228, DR_VALUE_TYPE_U32 },
  { 0x8006522C, DR_VALUE_TYPE_U32 },
  { 0x80065230, DR_VALUE_TYPE_U32 }
};

/* Player index per court slot: [0] team 0, [1] team 1, [2] team 0 partner, [3] team 1 partner */
static const dr_value_t MT_SLOT[4] = {
  { 0x80065234, DR_VALUE_TYPE_U8 },
  { 0x80065235, DR_VALUE_TYPE_U8 },
  { 0x80065236, DR_VALUE_TYPE_U8 },
  { 0x80065237, DR_VALUE_TYPE_U8 }
};

/* 0x00-0x03 human port, 0xFF CPU */
static const dr_value_t MT_CONTROL[4] = {
  { 0x80065238, DR_VALUE_TYPE_U8 },
  { 0x80065239, DR_VALUE_TYPE_U8 },
  { 0x8006523A, DR_VALUE_TYPE_U8 },
  { 0x8006523B, DR_VALUE_TYPE_U8 }
};

static const dr_value_t MT_DIFFICULTY[4] = {
  { 0x8006523C, DR_VALUE_TYPE_U8 },
  { 0x8006523D, DR_VALUE_TYPE_U8 },
  { 0x8006523E, DR_VALUE_TYPE_U8 },
  { 0x8006523F, DR_VALUE_TYPE_U8 }
};

/* 0x00-0x0F random, 0x10 Bowser */
static const dr_value_t MT_COURT = { 0x80065240, DR_VALUE_TYPE_U8 };
static const dr_value_t MT_SETS = { 0x80065243, DR_VALUE_TYPE_U8 };
static const dr_value_t MT_GAMES = { 0x80065244, DR_VALUE_TYPE_U8 };

typedef enum
{
  MT_GAME_TYPE_TOURNAMENT = 0x00,
  MT_GAME_TYPE_PIRANHA_CHALLENGE = 0x01,
  MT_GAME_TYPE_EXHIBITION = 0x03,
  MT_GAME_TYPE_TIEBREAK_5 = 0x04,
  MT_GAME_TYPE_RING_SHOT = 0x05,
  MT_GAME_TYPE_BOWSER_STAGE = 0x06,
  MT_GAME_TYPE_TIEBREAK_7 = 0x07
} mt_game_type;

static const dr_value_t MT_GAME_TYPE = { 0x80065248, DR_VALUE_TYPE_U32 };

/* 1 = doubles */
static const dr_value_t MT_DOUBLES = { 0x8006524F, DR_VALUE_TYPE_U8 };

static const uint32_t MT_RING_SHOT_SOLO_RACE = 4; /* first player to the target */
static const uint32_t MT_RING_SHOT_TEAM_RACE = 5; /* first team to the target */
/* Copied to 0x80153424 */
static const dr_value_t MT_RING_SHOT_MODE = { 0x80065250, DR_VALUE_TYPE_U32 };

/* `G_SETPRIMCOLOR`, followed by RRGGBBAA */
static const uint32_t MT_SETPRIMCOLOR = 0xFA000000;
/* Models get loaded within this range */
static const size_t MT_MODEL_HEAP_START = 0x80100000;
static const size_t MT_MODEL_HEAP_SIZE = 0x200000;

/* Match overlay (ROM file 86) */
static const uint32_t MT_MATCH_OVERLAY_CODE = 0x26B587B0;
static const size_t MT_MATCH_OVERLAY = 0x8010C524;

static const uint32_t MT_MATCH_MODE_PLAYING = 1;
static const size_t MT_MATCH_MODE = 0x8015342C;

/* Per side: index 0 = team 0, index 1 = team 1 */
static const size_t MT_POINTS_ADDR[2] = { 0x8015344A, 0x8015344B };
static const size_t MT_GAMES_WON_ADDR[2] = { 0x8015344D, 0x8015344E };
static const dr_value_t MT_SETS_WON[2] = {
  { 0x8015344F, DR_VALUE_TYPE_U8 },
  { 0x80153450, DR_VALUE_TYPE_U8 }
};

/* u32 Ring Shot score per court slot */
static const size_t MT_RING_SHOT_SCORES = 0x80153508;

static const dr_value_t MT_SFX_VOLUME = { 0x802F621C, DR_VALUE_TYPE_U16 };
static const dr_value_t MT_SONG_VOLUME = { 0x802F621E, DR_VALUE_TYPE_U16 };

static const unsigned MT_RECOLOR_INTERVAL = 30;

/* Frames the explanation runs before it counts as started */
static const unsigned MT_EXPLANATION_START_FRAMES = 60;

typedef struct
{
  const char *source; /* qrc asset */
  const char *file; /* GLideN64 hires filename */
} mt_hires_texture_t;

typedef struct
{
  uint32_t from; /* original RRGGBBAA */
  uint32_t to; /* replacement RRGGBBAA */
  uint32_t after; /* only when the previous prim color is this, 0 for any */
} mt_prim_swap_t;

/* Character color mods */
typedef struct
{
  dr_character character;
  uint32_t anchor; /* color to replace */
  uint32_t anchor_recolored; /* color to replace it with */
  size_t before; /* display list bytes searched before the anchor */
  size_t after; /* and after it */
  const mt_prim_swap_t *swaps;
  const mt_hires_texture_t *textures;
  const char *cheat; /* a cheat to use while the character is active */
} mt_character_patch_t;

/* Toadette over yellow Toad */
static const mt_prim_swap_t MT_TOADETTE_SWAPS[] =
{
  { 0xF2CF08FF, 0x6B0021FF, 0 }, /* vest */
  { 0xFEFEFEFF, 0xFF69B4FF, 0xFEC58EFF }, /* band under the cap, after the face skin */
  { 0, 0, 0 }
};

static const mt_hires_texture_t MT_TOADETTE_TEXTURES[] =
{
  { ":/assets/mariotennis/toadette_spot.png", "MarioTennis#E0CCDD4E#2#1#398C7422_ciByRGBA.png" },
  { ":/assets/mariotennis/toadette_racket.png", "MarioTennis#C1EEF49F#2#1#CB31AD88_ciByRGBA.png" },
  { ":/assets/mariotennis/toadette_vest.png", "MarioTennis#95DA3E81#2#1#7FFA814A_ciByRGBA.png" },
  { ":/assets/mariotennis/toadette_sleeve.png", "MarioTennis#333D3BBD#2#1#4243FBD9_ciByRGBA.png" },
  { nullptr, nullptr }
};

/* Gives alt Toad Peach's heart particles */
static const char MT_CHEAT_ALT_TOAD_HEARTS[] =
  "D110C526 87B0+8110C566 001B"
  "+D110C526 87B0+8110C5D4 8E28+D110C526 87B0+8110C5D6 7E04"
  "+D110C526 87B0+8110C5D8 3869+D110C526 87B0+8110C5DA 0007"
  "+D110C526 87B0+8110C5DC 2D29+D110C526 87B0+8110C5DE 0001"
  "+D110C526 87B0+8110C5E0 0109+D110C526 87B0+8110C5E2 4024"
  "+D110C526 87B0+8110C5E4 5500+D110C526 87B0+8110C5E6 0001"
  "+D110C526 87B0+8110C5E8 3402+D110C526 87B0+8110C5EA 0080";

/* Dry Bones over red Paratroopa */
static const mt_prim_swap_t MT_DRY_BONES_SWAPS[] =
{
  { 0xEBAB22FF, 0xE0DCC4FF, 0 }, /* skin, yellow -> gray */
  { 0xFEFEFEFF, 0xE0DCC4FF, 0 }, /* eyes, white -> gray */
  { 0xE8A81FFF, 0xD2CEB6FF, 0 }, /* limbs, yellow-> gray */
  { 0, 0, 0 }
};

static const mt_hires_texture_t MT_DRY_BONES_TEXTURES[] =
{
  { ":/assets/mariotennis/drybones_shell.png", "MarioTennis#E4E53467#2#1#47E07054_ciByRGBA.png" },
  { ":/assets/mariotennis/drybones_belly.png", "MarioTennis#B23F09E8#2#1#09D389AA_ciByRGBA.png" },
  { ":/assets/mariotennis/drybones_eye.png", "MarioTennis#B03C12D4#2#1#95CA9019_ciByRGBA.png" },
  { ":/assets/mariotennis/drybones_eye.png", "MarioTennis#5049248E#2#1#95CA9019_ciByRGBA.png" },
  { ":/assets/mariotennis/drybones_eye.png", "MarioTennis#EE7CD65E#2#1#95CA9019_ciByRGBA.png" },
  { nullptr, nullptr }
};

/* Blooper over blue Shy Guy */
static const mt_prim_swap_t MT_BLOOPER_SWAPS[] =
{
  { 0x0C7AFEFF, 0xFFFFFFFF, 0 }, /* set every material to pure white */
  { 0x021328FF, 0xFFFFFFFF, 0 },
  { 0x985300FF, 0xFFFFFFFF, 0 },
  { 0xFE2661FF, 0xFFFFFFFF, 0 },
  { 0xFEFEFEFF, 0xFFFFFFFF, 0 },
  { 0, 0, 0 }
};

static const mt_hires_texture_t MT_BLOOPER_TEXTURES[] =
{
  { ":/assets/mariotennis/blooper_robe.png", "MarioTennis#4C6867D0#2#1#8891F7AF_ciByRGBA.png" },
  { ":/assets/mariotennis/blooper_racket.png", "MarioTennis#473301F4#2#1#B46D9611_ciByRGBA.png" },
  { ":/assets/mariotennis/blooper_mask.png", "MarioTennis#6FD4B117#2#1#E406B9E9_ciByRGBA.png" },
  { ":/assets/mariotennis/blooper_mouth.png", "MarioTennis#3905E355#2#1#E406B9E9_ciByRGBA.png" },
  { ":/assets/mariotennis/blooper_belt.png", "MarioTennis#ADDFEDBD#2#1#089DB555_ciByRGBA.png" },
  { nullptr, nullptr }
};

static const mt_character_patch_t MT_CHARACTER_PATCHES[] =
{
  { DR_CHARACTER_TOADETTE, 0xF2CF08FF, 0x6B0021FF, 0x100, 0x400, MT_TOADETTE_SWAPS,
    MT_TOADETTE_TEXTURES, MT_CHEAT_ALT_TOAD_HEARTS },
  { DR_CHARACTER_DRY_BONES, 0x337B22FF, 0, 0x40, 0x1000, MT_DRY_BONES_SWAPS,
    MT_DRY_BONES_TEXTURES, nullptr },
  { DR_CHARACTER_BLOOPER, 0x021328FF, 0, 0xAA0, 0x340, MT_BLOOPER_SWAPS, MT_BLOOPER_TEXTURES,
    nullptr },
};

static const unsigned MT_CHARACTER_PATCH_COUNT =
  sizeof(MT_CHARACTER_PATCHES) / sizeof(*MT_CHARACTER_PATCHES);

static const char MT_CHEAT_SKIP_INTRO[] =
  "D110C526 87B0+"
  "811057B8 3410+"
  "D110C526 87B0+"
  "811057BA 0001";

/* Cheat slots: the intro skip, then one per character patch */
static const unsigned MT_CHEAT_INDEX_SKIP_INTRO = 0;
static const unsigned MT_CHEAT_INDEX_PATCHES = 1;

typedef struct
{
  mt_character_id id;
  uint32_t color;
} mt_character_t;

static mt_character_t mt_character(dr_character character)
{
  switch (character)
  {
  case DR_CHARACTER_MARIO:
    return { MT_CHARACTER_MARIO, 0x00 };
  case DR_CHARACTER_LUIGI:
    return { MT_CHARACTER_LUIGI, 0x00 };
  case DR_CHARACTER_PEACH:
    return { MT_CHARACTER_PEACH, 0x00 };
  case DR_CHARACTER_YOSHI:
    return { MT_CHARACTER_YOSHI, 0x00 };
  case DR_CHARACTER_WARIO:
    return { MT_CHARACTER_WARIO, 0x00 };
  case DR_CHARACTER_DONKEY_KONG:
    return { MT_CHARACTER_DONKEY_KONG, 0x00 };
  case DR_CHARACTER_WALUIGI:
    return { MT_CHARACTER_WALUIGI, 0x00 };
  case DR_CHARACTER_DAISY:
    return { MT_CHARACTER_DAISY, 0x00 };
  case DR_CHARACTER_TOAD:
    return { MT_CHARACTER_TOAD, 0x00 };
  case DR_CHARACTER_BOO:
    return { MT_CHARACTER_BOO, 0x00 };
  case DR_CHARACTER_KOOPA_KID:
  case DR_CHARACTER_KOOPA_KID_R:
  case DR_CHARACTER_KOOPA_KID_G:
    return { MT_CHARACTER_BOWSER, 0x00 };
  case DR_CHARACTER_KOOPA_KID_B:
    return { MT_CHARACTER_BOWSER, 0x01 }; /* alternate */
  case DR_CHARACTER_TOADETTE:
    return { MT_CHARACTER_TOAD, 0x01 }; /* yellow Toad */
  case DR_CHARACTER_BIRDO:
    return { MT_CHARACTER_BIRDO, 0x00 };
  case DR_CHARACTER_DRY_BONES:
    return { MT_CHARACTER_PARATROOPA, 0x00 }; /* red Paratroopa */
  case DR_CHARACTER_BLOOPER:
    return { MT_CHARACTER_SHY_GUY, 0x01 }; /* blue Shy Guy */
  case DR_CHARACTER_HAMMER_BRO:
    return { MT_CHARACTER_PARATROOPA, 0x01 }; /* green Paratroopa */
  case DR_CHARACTER_INVALID:
  case DR_CHARACTER_SIZE:
    break;
  }

  /* No character */
  return { MT_CHARACTER_SHY_GUY, 0x00 };
}

typedef enum
{
  MT_MINIGAME_EXHIBITION = 0x03,
  MT_MINIGAME_RING_SHOT_DOUBLES = 0x05,
  MT_MINIGAME_BOWSER_STAGE = 0x06,
  MT_MINIGAME_TIEBREAKER = 0x07,
  MT_MINIGAME_RING_SHOT = 0x08
} mt_minigame;

static const dr_mp_minigame_t MT_MINIGAMES[] =
{
  { "Tennis Exhibition", DR_MINIGAME_2V2, MT_MINIGAME_EXHIBITION, MT_GAME_TYPE_EXHIBITION, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Tennis Bowser Stage", DR_MINIGAME_2V2, MT_MINIGAME_BOWSER_STAGE, MT_GAME_TYPE_BOWSER_STAGE, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Tennis Tiebreaker", DR_MINIGAME_DUEL, MT_MINIGAME_TIEBREAKER, MT_GAME_TYPE_TIEBREAK_7, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Tennis Doubles Ring Shot", DR_MINIGAME_2V2, MT_MINIGAME_RING_SHOT_DOUBLES, MT_GAME_TYPE_RING_SHOT, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Tennis Ring Shot", DR_MINIGAME_4P, MT_MINIGAME_RING_SHOT, MT_GAME_TYPE_RING_SHOT, DR_NO_QUIRKS, DR_NO_FLAGS },
  
  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
};

MarioTennis::MarioTennis(QObject *parent)
  : DrGuestN64(parent)
{
  unsigned port;

  m_retro->init(coreId(), rom());

  /* Y = A + B */
  for (port = 0; port < 4; port++)
  {
    QRetroInputJoypad &joypad = core()->input()->joypads()[port];

    joypad.setButtonRemap(RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_B);
    joypad.addButtonRemap(RETRO_DEVICE_ID_JOYPAD_Y, RETRO_DEVICE_ID_JOYPAD_Y);
  }
}

void MarioTennis::onFrame(void)
{
  unsigned slot, team, i;

  /* Mute music on explanation, and sound effects too until it starts */
  if (isExplanation())
  {
    m_retro->writeValue(0, MT_SONG_VOLUME);

    if (!m_minigameActive)
    {
      int64_t sfx_volume = 0;

      if (m_retro->readValue(&sfx_volume, MT_SFX_VOLUME) == DR_OK && sfx_volume != 0)
        m_sfxVolume = sfx_volume;
      if (++m_explanationFrames >= MT_EXPLANATION_START_FRAMES)
      {
        m_retro->writeValue(m_sfxVolume, MT_SFX_VOLUME);
        start();
      }
      else
        m_retro->writeValue(0, MT_SFX_VOLUME);
    }
  }

  /* Models reload between scenes, so keep recoloring them */
  if (m_patches && ++m_recolorFrames >= MT_RECOLOR_INTERVAL)
  {
    m_recolorFrames = 0;
    recolorModels();
  }

  if (!m_minigame || !m_minigameActive)
    return;

  if (finishPending())
    return;

  /* Free-for-all: each player has their own court slot and score */
  if (m_minigame->minigame_id == MT_MINIGAME_RING_SHOT)
  {
    for (slot = 0; slot < 4; slot++)
    {
      uint32_t score;

      if (!ringShotScore(slot, &score) || score < MT_RING_SHOT_POINTS)
        continue;
      m_winners = 1u << slot;
      log(DR_LOG_INFO,
        qPrintable(
          QString("P%1 wins: %2").arg(slot + 1).arg(dr_character_name(m_players[slot].character))));
      finish(5 * 60);
      break;
    }
    return;
  }

  for (team = 0; team < 2; team++)
  {
    QString winners;

    if (!teamWon(team))
      continue;

    for (i = 0; i < 4; i++)
    {
      if (m_players[i].team_id == team)
      {
        m_winners |= (1u << i);
        if (!winners.isEmpty())
          winners += ", ";
        winners += dr_character_name(m_players[i].character);
      }
    }
    log(DR_LOG_INFO, qPrintable(QString("team %1 wins: %2").arg(team).arg(winners)));

    finish(5 * 60);
    break;
  }
}

/* A court slot's Ring Shot score, only while a match is playing */
bool MarioTennis::ringShotScore(unsigned slot, uint32_t *score)
{
  uint32_t code, mode;

  return m_retro->readu32(&code, MT_MATCH_OVERLAY) == DR_OK && code == MT_MATCH_OVERLAY_CODE &&
         m_retro->readu32(&mode, MT_MATCH_MODE) == DR_OK && mode == MT_MATCH_MODE_PLAYING &&
         m_retro->readu32(score, MT_RING_SHOT_SCORES + slot * 4) == DR_OK;
}

/* Whether court team 0 or 1 (slots `team` and `team` + 2) has won the match */
bool MarioTennis::teamWon(unsigned team)
{
  int64_t sets_won = 0;
  uint32_t score, partner_score;

  if (m_minigame->scene_id != MT_GAME_TYPE_RING_SHOT)
    return m_retro->readValue(&sets_won, MT_SETS_WON[team]) == DR_OK && sets_won >= 1;

  /* Ring Shot never wins sets: the team's combined score reaches the target */
  return ringShotScore(team, &score) && ringShotScore(team + 2, &partner_score) &&
         score + partner_score >= MT_RING_SHOT_POINTS;
}

/* Writes the hires textures before the core boots */
void MarioTennis::onPrepare(const DrGameData &data)
{
  const QString dest_dir = QString::fromUtf8(MT_HIRES_DIR);
  unsigned patch;

  (void)data;
  QDir().mkpath(dest_dir);
  for (patch = 0; patch < MT_CHARACTER_PATCH_COUNT; patch++)
  {
    const mt_hires_texture_t *texture;

    for (texture = MT_CHARACTER_PATCHES[patch].textures; texture->source; texture++)
    {
      const QString dest = dest_dir + "/" + QString::fromUtf8(texture->file);

      QFile::remove(dest);
      if (QFile::copy(QString::fromUtf8(texture->source), dest))
        QFile::setPermissions(
          dest, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
      else
        log(DR_LOG_WARN, qPrintable(QString("failed to write %1").arg(dest)));
    }
  }
}

/* Whether a prim color anchors a patch */
static bool mt_is_anchor(const mt_character_patch_t *patch, uint32_t color)
{
  return color == patch->anchor || (patch->anchor_recolored && color == patch->anchor_recolored);
}

/* Swaps prim colors in heap words [first, last) */
static void mt_swap_prim_colors(
  DrRetro *retro, const uint32_t *words, size_t first, size_t last, const mt_prim_swap_t *swaps)
{
  size_t i;
  uint32_t previous = 0;
  const mt_prim_swap_t *swap;

  for (i = first & ~static_cast<size_t>(1); i + 1 < last; i += 2)
  {
    if (words[i] != MT_SETPRIMCOLOR)
      continue;
    for (swap = swaps; swap->from; swap++)
      if (words[i + 1] == swap->from && (!swap->after || previous == swap->after))
        retro->writeu32(swap->to, MT_MODEL_HEAP_START + (i + 1) * sizeof(uint32_t));
    previous = words[i + 1];
  }
}

/* Applies a patch's swaps in a window around each of its anchors */
static void mt_apply_patch(
  DrRetro *retro, const uint32_t *words, size_t word_count, const mt_character_patch_t *patch)
{
  size_t i, first, last;

  for (i = 0; i + 1 < word_count; i += 2)
  {
    if (words[i] != MT_SETPRIMCOLOR || !mt_is_anchor(patch, words[i + 1]))
      continue;
    first = i > patch->before / 4 ? i - patch->before / 4 : 0;
    last = qMin(word_count, i + patch->after / 4);
    mt_swap_prim_colors(retro, words, first, last, patch->swaps);
  }
}

void MarioTennis::recolorModels(void)
{
  QByteArray heap(MT_MODEL_HEAP_SIZE, 0);
  const uint32_t *words;
  size_t word_count;
  unsigned patch;

  if (!core() || core()->memory().readBuffer(heap.data(), MT_MODEL_HEAP_START, heap.size()) !=
                   static_cast<size_t>(heap.size()))
    return;
  words = reinterpret_cast<const uint32_t *>(heap.constData());
  word_count = heap.size() / sizeof(uint32_t);

  for (patch = 0; patch < MT_CHARACTER_PATCH_COUNT; patch++)
    if (m_patches & (1u << patch))
      mt_apply_patch(m_retro, words, word_count, &MT_CHARACTER_PATCHES[patch]);
}

const dr_mp_minigame_t *MarioTennis::minigames(void) const
{
  return MT_MINIGAMES;
}

static uint8_t mt_difficulty(dr_difficulty difficulty)
{
  switch (difficulty)
  {
  case DR_DIFFICULTY_VERY_EASY:
  case DR_DIFFICULTY_EASY:
    return 0x00;
  case DR_DIFFICULTY_NORMAL:
    return 0x01;
  case DR_DIFFICULTY_HARD:
    return 0x02;
  case DR_DIFFICULTY_VERY_HARD:
    return 0x03;
  default:
    return 0x01;
  }
}

void MarioTennis::onLoad(const DrGameData &data)
{
  const dr_mp_minigame_t *minigame = data.minigame;
  const bool doubles = minigame->type == DR_MINIGAME_2V2 || minigame->type == DR_MINIGAME_4P;
  bool all_cpu = true;
  unsigned long random_count;
  uint8_t court;
  unsigned i, patch;

  m_winners = 0;
  m_recolorFrames = 0;
  m_explanationFrames = 0;
  m_patches = 0;
  for (i = 0; i < 4; i++)
    for (patch = 0; patch < MT_CHARACTER_PATCH_COUNT; patch++)
      if (data.players[i].character == MT_CHARACTER_PATCHES[patch].character)
        m_patches |= 1u << patch;
  m_retro->loadState(state());

  /* Cheats are set every load; the intro is skipped for explanations and all-CPU matches */
  if (core())
  {
    for (i = 0; i < 4; i++)
      if (data.players[i].team_type != DR_TEAM_TYPE_NONPARTICIPANT &&
          data.players[i].control_type == DR_CONTROL_TYPE_HUMAN)
        all_cpu = false;
    core()->cheatSet(MT_CHEAT_INDEX_SKIP_INTRO, isExplanation() || all_cpu, MT_CHEAT_SKIP_INTRO);
    for (patch = 0; patch < MT_CHARACTER_PATCH_COUNT; patch++)
      if (MT_CHARACTER_PATCHES[patch].cheat)
        core()->cheatSet(MT_CHEAT_INDEX_PATCHES + patch, (m_patches >> patch) & 1,
          MT_CHARACTER_PATCHES[patch].cheat);
  }

  random_count = DrRandom::instance().count();
  court = (minigame->minigame_id == MT_MINIGAME_BOWSER_STAGE)
            ? 0x10
            : static_cast<uint8_t>(DrRandom::instance().next() % 16);

  /* Explanations use the first court, except on Bowser Stage */
  if (isExplanation() && minigame->minigame_id != MT_MINIGAME_BOWSER_STAGE)
    court = 0;
  log(DR_LOG_INFO, qPrintable(QString("MT court=%1 id=0x%2 randcount=%3")
                       .arg(court)
                       .arg(minigame->minigame_id, 2, 16, QChar('0'))
                       .arg(random_count)));
  m_retro->writeValue(court, MT_COURT);
  m_retro->writeValue(0x01, MT_SETS);
  m_retro->writeValue(0x01, MT_GAMES);
  m_retro->writeValue(minigame->scene_id, MT_GAME_TYPE);
  m_retro->writeValue(doubles ? 0x01 : 0x00, MT_DOUBLES);
  if (minigame->scene_id == MT_GAME_TYPE_RING_SHOT)
  {
    m_retro->writeValue(minigame->minigame_id == MT_MINIGAME_RING_SHOT ? MT_RING_SHOT_SOLO_RACE
                                                                       : MT_RING_SHOT_TEAM_RACE,
      MT_RING_SHOT_MODE);
    m_retro->writeValue(0, MT_RING_SHOT_TIME);
    m_retro->writeValue(MT_RING_SHOT_POINTS, MT_RING_SHOT_TARGET);
  }

  /* Each player's character and difficulty */
  for (i = 0; i < 4; i++)
  {
    const dr_player_t &player = data.players[i];
    const mt_character_t character = mt_character(player.character);

    m_retro->writeValue(character.id, MT_CHARACTER[i]);
    m_retro->writeValue(character.color, MT_COLOR[i]);
    m_retro->writeValue(mt_difficulty(player.difficulty), MT_DIFFICULTY[i]);
  }
  applyTeams(minigame->minigame_id == MT_MINIGAME_RING_SHOT);

  log(DR_LOG_INFO,
    qPrintable(
      QString("starting %1: court 0x%2").arg(minigame->name).arg(court, 2, 16, QChar('0'))));
  for (i = 0; i < 4; i++)
  {
    const dr_player_t &player = m_players[i];

    log(DR_LOG_INFO, qPrintable(QString("  P%1: %2 | port %3 | team %4")
                         .arg(i + 1)
                         .arg(dr_character_name(player.character))
                         .arg(static_cast<int>(player.control_port) + 1)
                         .arg(player.team_id)));
  }

  /* Explanations start after a delay */
  if (!isExplanation())
    start();
}

dr_minigame_result_t MarioTennis::result(unsigned index)
{
  return { (m_winners & (1u << index)) ? 10 : 0, 0 };
}

void MarioTennis::applyTeams(bool solo)
{
  unsigned team[2][2] = {};
  unsigned count[2] = {};
  unsigned slot_count = 0;
  unsigned slot_player[4] = { 0xFF, 0xFF, 0xFF, 0xFF };
  unsigned i, slot;

  for (i = 0; i < 4; i++)
  {
    const unsigned team_id = m_players[i].team_id;

    if (team_id < 2 && count[team_id] < 2)
      team[team_id][count[team_id]++] = i;
  }

  /* Free-for-all: player i in court slot i */
  if (solo)
  {
    for (slot = 0; slot < 4; slot++)
      slot_player[slot] = slot;
    slot_count = 4;
  }
  else if (count[0] == 2 && count[1] == 2)
  {
    slot_player[0] = team[0][0];
    slot_player[1] = team[1][0];
    slot_player[2] = team[0][1];
    slot_player[3] = team[1][1];
    slot_count = 4;
  }
  else if (count[0] >= 1 && count[1] >= 1)
  {
    slot_player[0] = team[0][0];
    slot_player[1] = team[1][0];
    slot_count = 2;
  }

  for (slot = 0; slot < slot_count; slot++)
  {
    const unsigned player = slot_player[slot];
    const uint8_t control = (m_players[player].control_type == DR_CONTROL_TYPE_CPU)
                              ? 0xFF
                              : static_cast<uint8_t>(m_players[player].control_port);

    m_retro->writeValue(static_cast<uint8_t>(player), MT_SLOT[slot]);
    m_retro->writeValue(control, MT_CONTROL[slot]);
  }
}
