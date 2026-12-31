#include "ImaginePartyBabyz.h"
#include "DrPaths.h"

#include <QDir>
#include <QImage>
#include <QPainter>
#include <QRetro.h>

// 80260278
typedef struct
{
  uint32_t hair;
  uint32_t shoes;
  uint32_t pants;
  uint32_t shirt;
  uint32_t skin;
  const char *filename;
} ipb_baby_t;

static const ipb_baby_t dr_char_to_baby(dr_character character)
{
  switch (character)
  {
  case DR_CHARACTER_MARIO:
    return { 6, 13, 7, 0, 0, "tex1_512x512_2a2342f0fa612003_4.png" };
  case DR_CHARACTER_LUIGI:
    return { 6, 13, 7, 1, 0, "tex1_512x512_81e65992a6714ac5_4.png" };
  case DR_CHARACTER_PEACH:
    return { 53, 14, 35, 13, 0, "tex1_512x512_5f53588250e298f5_4.png" };
  case DR_CHARACTER_DAISY:
    return { 53, 14, 35, 14, 5, "tex1_512x512_7416b34fabe5d3b0_4.png" };
  case DR_CHARACTER_YOSHI:
    return { 1, 3, 14, 18, 0, "tex1_512x512_9856a14b43451b33_4.png" };
  case DR_CHARACTER_WARIO:
    return { 6, 13, 7, 2, 0, "tex1_512x512_2f44c0086b7794fc_4.png" };
  case DR_CHARACTER_WALUIGI:
    return { 6, 13, 7, 3, 0, "tex1_512x512_b245b205f78f9228_4.png" };
  case DR_CHARACTER_DONKEY_KONG:
    return { 0, 53, 42, 46, 4, "tex1_512x512_3943816ab07367e7_4.png" };
  case DR_CHARACTER_TOAD:
    return { 63, 3, 66, 4, 0, "tex1_512x512_d0aabe01dbebe11d_4.png" };
  case DR_CHARACTER_TOADETTE:
    return { 63, 3, 66, 15, 0, "tex1_512x512_419a9fb27961c8f4_4.png" };
  case DR_CHARACTER_KOOPA_KID:
    return { 54, 5, 14, 18, 6, "tex1_512x512_a7f741a9acdb4ce9_4.png" };
  case DR_CHARACTER_KOOPA_KID_R:
    return { 54, 0, 14, 18, 6, "tex1_512x512_b3b5d82abf2393cc_4.png" };
  case DR_CHARACTER_KOOPA_KID_G:
    return { 54, 1, 14, 18, 6, "tex1_512x512_4867f1055a2198b7_4.png" };
  case DR_CHARACTER_KOOPA_KID_B:
    return { 54, 2, 14, 18, 6, "tex1_512x512_f32eb45c48f9344b_4.png" };
  case DR_CHARACTER_BOO:
    return { 0, 53, 66, 70, 1, "tex1_512x512_f36a40b1a248df98_4.png" };
  case DR_CHARACTER_BIRDO:
    return { 42, 0, 14, 18, 2, "tex1_512x512_ee134f7c2bbc30fa_4.png" };
  case DR_CHARACTER_HAMMER_BRO:
    return { 58, 0, 25, 18, 6, "tex1_512x512_dfb8986852ce23e2_4.png" };
  case DR_CHARACTER_BLOOPER:
    return { 58, 12, 66, 17, 1, "tex1_512x512_8310dcbc37b572c5_4.png" };
  case DR_CHARACTER_DRY_BONES:
    return { 1, 0, 42, 18, 1, "tex1_512x512_337de44a82d805bb_4.png" };
  }

  return { 0, 0, 0, 0, 0, nullptr };
}

typedef enum
{
  IPB_SCENE_NONE = 0x00,
  IPB_SCENE_MENU = 0x01,
  IPB_SCENE_UNKNOWN_2 = 0x02,
  IPB_SCENE_STORY_INTRO = 0x03,
  IPB_SCENE_UNKNOWN_4 = 0x04,
  IPB_SCENE_PAIRS = 0x05,
  IPB_SCENE_BOULES = 0x06,
  IPB_SCENE_THE_BABY_DANCE = 0x07,
  IPB_SCENE_FREEZE = 0x08,
  IPB_SCENE_BABY_SUMO = 0x09,
  IPB_SCENE_THE_SWIMMING_POOL = 0x0A,
  IPB_SCENE_THE_SWING = 0x0B,
  IPB_SCENE_PIGEONS = 0x0C,
  IPB_SCENE_THE_MAD_DASH = 0x0D,
  IPB_SCENE_JIGSAW_PUZZLE = 0x0E,
  IPB_SCENE_THE_COMFORTERS = 0x0F,
  IPB_SCENE_BUBBLES = 0x10,
  IPB_SCENE_BABY_FOOD = 0x11,
  IPB_SCENE_COLORING_IN = 0x12,
  IPB_SCENE_CLOTHES = 0x13,
  IPB_SCENE_COUNTING_SHEEP = 0x14,
  IPB_SCENE_MONSTERS_IN_A_BOX = 0x15,
  IPB_SCENE_SNOWBALL_FIGHT = 0x16,
  IPB_SCENE_THE_BOTTLE = 0x17,
  IPB_SCENE_NAP_TIME = 0x18,
  IPB_SCENE_BRUSH_YOUR_TEETH = 0x19,
  IPB_SCENE_THE_BOUNCY_CASTLE = 0x1A,
  IPB_SCENE_HANDS_OFF_MY_COMFORTER = 0x1B,
  IPB_SCENE_RATTLES = 0x1C,
  IPB_SCENE_MONSTERS_IN_THE_CUPBOARD = 0x1D,
  IPB_SCENE_THE_COMFORTERS_TEA_TIME = 0x1E,
  IPB_SCENE_THE_TICKLES = 0x1F,
  IPB_SCENE_THE_SAND_PIT = 0x20,
  IPB_SCENE_PANIC_IN_THE_BATHROOM = 0x21,
  IPB_SCENE_CHANGING_DIAPERS = 0x22
} ipb_scene;

/* Location of the saving function to patch out */
static const dr_value_t IPB_SAVE_TO_NAND = { 0x800A6088, DR_VALUE_TYPE_U32 };

static const dr_value_t IPB_PLAYER_HAIR[4] =
{
  { 0x80260278, DR_VALUE_TYPE_S32 },
  { 0x80260290, DR_VALUE_TYPE_S32 },
  { 0x802602A8, DR_VALUE_TYPE_S32 },
  { 0x802602C0, DR_VALUE_TYPE_S32 }
};

static const dr_value_t IPB_PLAYER_SHOES[4] =
{
  { 0x8026027C, DR_VALUE_TYPE_S32 },
  { 0x80260294, DR_VALUE_TYPE_S32 },
  { 0x802602AC, DR_VALUE_TYPE_S32 },
  { 0x802602C4, DR_VALUE_TYPE_S32 }
};

static const dr_value_t IPB_PLAYER_PANTS[4] =
{
  { 0x80260280, DR_VALUE_TYPE_S32 },
  { 0x80260298, DR_VALUE_TYPE_S32 },
  { 0x802602B0, DR_VALUE_TYPE_S32 },
  { 0x802602C8, DR_VALUE_TYPE_S32 }
};

static const dr_value_t IPB_PLAYER_SHIRT[4] =
{
  { 0x80260284, DR_VALUE_TYPE_S32 },
  { 0x8026029C, DR_VALUE_TYPE_S32 },
  { 0x802602B4, DR_VALUE_TYPE_S32 },
  { 0x802602CC, DR_VALUE_TYPE_S32 }
};

static const dr_value_t IPB_PLAYER_SKIN[4] =
{
  { 0x80260288, DR_VALUE_TYPE_S32 },
  { 0x802602A0, DR_VALUE_TYPE_S32 },
  { 0x802602B8, DR_VALUE_TYPE_S32 },
  { 0x802602D0, DR_VALUE_TYPE_S32 }
};

#define IPB_PLAYER_NAME_LEN 16

/* Each baby's name on the results screen */
static const dr_value_t IPB_PLAYER_NAME[4] =
{
  { 0x80260338, DR_VALUE_TYPE_U8 },
  { 0x80260360, DR_VALUE_TYPE_U8 },
  { 0x80260388, DR_VALUE_TYPE_U8 },
  { 0x802603B0, DR_VALUE_TYPE_U8 }
};

/* Next scene to load, poked with our preferred minigame */
static const dr_value_t IPB_SCENE_NEXT = { 0x8028DB30, DR_VALUE_TYPE_U32 };

/* bool, nonzero if the player is a bot */
static const dr_value_t IPB_PLAYER_IS_BOT[4] =
{
  { 0x8028DB38, DR_VALUE_TYPE_S32 },
  { 0x8028DB3C, DR_VALUE_TYPE_S32 },
  { 0x8028DB40, DR_VALUE_TYPE_S32 },
  { 0x8028DB44, DR_VALUE_TYPE_S32 }
};

/* Pointers to each player's final score (highest is always best) */
static const dr_value_t IPB_PLAYER_SCORE[4] =
{
  { 0x80293C90, DR_VALUE_TYPE_U32, 1, { 0 } },
  { 0x80293C94, DR_VALUE_TYPE_U32, 1, { 0 } },
  { 0x80293C98, DR_VALUE_TYPE_U32, 1, { 0 } },
  { 0x80293C9C, DR_VALUE_TYPE_U32, 1, { 0 } },
};

/* Currently running scene */
static const dr_value_t IPB_SCENE_CURRENT = { 0x80348F0C, DR_VALUE_TYPE_U32 };

/* Last whole second counted by the running scene */
static const dr_value_t IPB_SCENE_SECONDS = { 0x80348F1C, DR_VALUE_TYPE_U32 };

/* Results screen frame counter */
static const dr_value_t IPB_RESULTS_FRAME = { 0x80348F58, DR_VALUE_TYPE_S32 };

/* Write all fields for 5sec continuously because loading a mini reloads them */
static const unsigned IPB_WRITE_FRAMES = 5 * 60;

static const dr_mp_minigame_t IPB_MINIGAMES[] =
{
  { "Pairs", DR_MINIGAME_4P, IPB_SCENE_PAIRS, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Boules", DR_MINIGAME_4P, IPB_SCENE_BOULES, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "The Baby Dance", DR_MINIGAME_INVALID, IPB_SCENE_THE_BABY_DANCE, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Freeze!", DR_MINIGAME_4P, IPB_SCENE_FREEZE, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Baby Sumo", DR_MINIGAME_4P, IPB_SCENE_BABY_SUMO, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "The Swimming Pool", DR_MINIGAME_4P, IPB_SCENE_THE_SWIMMING_POOL, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_WAGGLE), DR_NO_FLAGS },
  { "The Swing", DR_MINIGAME_4P, IPB_SCENE_THE_SWING, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Pigeons", DR_MINIGAME_4P, IPB_SCENE_PIGEONS, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "The Mad Dash!", DR_MINIGAME_4P, IPB_SCENE_THE_MAD_DASH, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Jigsaw Puzzle", DR_MINIGAME_4P, IPB_SCENE_JIGSAW_PUZZLE, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "The Comforters", DR_MINIGAME_4P, IPB_SCENE_THE_COMFORTERS, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Bubbles", DR_MINIGAME_4P, IPB_SCENE_BUBBLES, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Baby Food", DR_MINIGAME_INVALID, IPB_SCENE_BABY_FOOD, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Coloring-In", DR_MINIGAME_4P, IPB_SCENE_COLORING_IN, 0xFF, { DR_QUIRK_BITS_SAFE_TEXTURE_CACHE | DR_WII_CONTROL_BITS(DR_WII_CONTROL_POINTER) }, DR_FLAG_NO_NETPLAY },
  { "Clothes", DR_MINIGAME_4P, IPB_SCENE_CLOTHES, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Counting Sheep", DR_MINIGAME_4P, IPB_SCENE_COUNTING_SHEEP, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Monsters-in-a-Box", DR_MINIGAME_4P, IPB_SCENE_MONSTERS_IN_A_BOX, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_WAGGLE), DR_NO_FLAGS },
  { "Snowball Fight", DR_MINIGAME_4P, IPB_SCENE_SNOWBALL_FIGHT, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "The Bottle", DR_MINIGAME_INVALID, IPB_SCENE_THE_BOTTLE, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Nap Time", DR_MINIGAME_INVALID, IPB_SCENE_NAP_TIME, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_WAGGLE), DR_NO_FLAGS },
  { "Brush Your Teeth", DR_MINIGAME_INVALID, IPB_SCENE_BRUSH_YOUR_TEETH, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "The Bouncy Castle", DR_MINIGAME_4P, IPB_SCENE_THE_BOUNCY_CASTLE, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Hands Off My Comforter!", DR_MINIGAME_4P, IPB_SCENE_HANDS_OFF_MY_COMFORTER, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Rattles", DR_MINIGAME_4P, IPB_SCENE_RATTLES, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_SIDEWAYS_MOTION), DR_NO_FLAGS },
  { "Monsters in the Cupboard", DR_MINIGAME_4P, IPB_SCENE_MONSTERS_IN_THE_CUPBOARD, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "The Comforters' Tea Time", DR_MINIGAME_4P, IPB_SCENE_THE_COMFORTERS_TEA_TIME, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "The Tickles", DR_MINIGAME_4P, IPB_SCENE_THE_TICKLES, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "The Sand Pit", DR_MINIGAME_4P, IPB_SCENE_THE_SAND_PIT, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },
  { "Panic in the Bathroom", DR_MINIGAME_4P, IPB_SCENE_PANIC_IN_THE_BATHROOM, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_UPRIGHT), DR_NO_FLAGS },
  { "Changing Diapers", DR_MINIGAME_INVALID, IPB_SCENE_CHANGING_DIAPERS, 0xFF, DR_WII_CONTROL(DR_WII_CONTROL_POINTER), DR_FLAG_NO_NETPLAY },

  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
};

ImaginePartyBabyz::ImaginePartyBabyz(QObject *parent)
  : DrGuestWii("wii-ipb", (DrPaths::instance().romsDirectory() + "/Imagine - Party Babyz (USA) (En,Fr,Es)").toStdString(), parent)
{
}

const dr_mp_minigame_t *ImaginePartyBabyz::minigames(void) const
{
  return IPB_MINIGAMES;
}

void ImaginePartyBabyz::onPrepare(const DrGameData &data)
{
  (void)data;
  writeOutfitTextures();
}

void ImaginePartyBabyz::onLoad(const DrGameData &data)
{
  unsigned slot;
  unsigned player;

  m_retro->loadState(state());

  /* Patch out the saving functions so it doesn't whine */
  m_retro->writeValue(PPC_BLR, IPB_SAVE_TO_NAND);

  /* Set the minigame to play */
  m_retro->writeValue(m_minigame->minigame_id, IPB_SCENE_NEXT);

  /* Humans take the lowest slots in board order, as the game only reads
   * controllers for those, then CPUs fill the rest */
  slot = 0;
  for (player = 0; player < 4; player++)
    if (m_players[player].control_type != DR_CONTROL_TYPE_CPU)
      m_slotToPlayer[slot++] = player;
  for (player = 0; player < 4; player++)
    if (m_players[player].control_type == DR_CONTROL_TYPE_CPU)
      m_slotToPlayer[slot++] = player;

  /* Copy character names into baby names */
  for (slot = 0; slot < 4; slot++)
  {
    const char *name = dr_character_name(m_players[m_slotToPlayer[slot]].character);
    size_t i;

    /* Clear to NULL, cap name length to size-1 */
    for (i = 0; i < IPB_PLAYER_NAME_LEN; i++)
    {
      uint8_t c = 0;

      if (i < IPB_PLAYER_NAME_LEN - 1 && name && *name)
        c = static_cast<uint8_t>(*name++);
      m_retro->writeForFrames(IPB_PLAYER_NAME[slot].address + i, &c, sizeof(c), IPB_WRITE_FRAMES);
    }
  }

  /* Copy character outfits to babies */
  for (slot = 0; slot < 4; slot++)
  {
    const ipb_baby_t baby = dr_char_to_baby(m_players[m_slotToPlayer[slot]].character);

    m_retro->writeValueForFrames(baby.hair, IPB_PLAYER_HAIR[slot], IPB_WRITE_FRAMES);
    m_retro->writeValueForFrames(baby.shoes, IPB_PLAYER_SHOES[slot], IPB_WRITE_FRAMES);
    m_retro->writeValueForFrames(baby.pants, IPB_PLAYER_PANTS[slot], IPB_WRITE_FRAMES);
    m_retro->writeValueForFrames(baby.shirt, IPB_PLAYER_SHIRT[slot], IPB_WRITE_FRAMES);
    m_retro->writeValueForFrames(baby.skin, IPB_PLAYER_SKIN[slot], IPB_WRITE_FRAMES);
  }

  /* CPU flags, and each human slot reads its player's controller port */
  core()->input()->clearPortRoutes();
  for (slot = 0; slot < 4; slot++)
  {
    const dr_player_t &p = m_players[m_slotToPlayer[slot]];
    const bool cpu = p.control_type == DR_CONTROL_TYPE_CPU;

    m_retro->writeValue(cpu ? 1 : 0, IPB_PLAYER_IS_BOT[slot]);
    core()->input()->setPortRoute(slot,
      !cpu && p.control_port < DR_CONTROL_PORT_SIZE ? static_cast<int>(p.control_port) : -1);
    log(DR_LOG_INFO, qPrintable(QString("slot %1: P%2 %3, port %4")
      .arg(slot + 1).arg(m_slotToPlayer[slot] + 1).arg(cpu ? "CPU" : "human")
      .arg(cpu ? QString("none") : QString::number(p.control_port + 1))));
  }

  /* Mini-game's control layout */
  applyControlRemap(data.minigame->quirks, data.players);
}

void ImaginePartyBabyz::onFrame(void)
{
  if (!m_minigameActive)
  {
    unsigned scene = IPB_SCENE_NONE;
    unsigned seconds = 0;

    /* Wait for current scene to become that of the minigame */
    if (m_retro->readValue(&scene, IPB_SCENE_CURRENT) == DR_OK &&
        scene == static_cast<unsigned>(m_minigame->minigame_id) &&
        m_retro->readValue(&seconds, IPB_SCENE_SECONDS) == DR_OK &&
        seconds == 0)
      start();

    return;
  }
  else
  {
    signed results_frame = 0;

    /* Wait for result screen frametimer to start ticking up */
    if (m_retro->readValue(&results_frame, IPB_RESULTS_FRAME) == DR_OK &&
        results_frame != 0)
      finish(240);
  }
}

dr_minigame_result_t ImaginePartyBabyz::result(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };
  uint32_t best = 0;
  uint32_t mine = 0;
  unsigned slot;

  if (index >= 4)
    return result;

  for (slot = 0; slot < 4; slot++)
  {
    uint32_t score = 0;

    m_retro->readValue(&score, IPB_PLAYER_SCORE[slot]);
    if (score > best)
      best = score;
  }
  /* Board player's score from whichever slot they were packed into */
  for (slot = 0; slot < 4; slot++)
    if (m_slotToPlayer[slot] == index)
      m_retro->readValue(&mine, IPB_PLAYER_SCORE[slot]);

  /* Top score wins, ties included; nobody wins if nobody scored */
  if (best > 0 && mine == best)
    result.coins = DR_MINIGAME_RESULT_SUCCESS;
  result.score = mine;

  return result;
}

/**
 * ============================================================================
 * Image editing code follows:
 * ============================================================================
 */

/* Texture pack folder for the game, under the core's save directory */
static const char *IPB_TEXTURE_DIR = "/User/Load/Textures/R8BE41";

/* Outfit base images, named by `dr_character` value, whose shirt front gets the host's art */
static const char *IPB_OUTFIT_BASE_DIR = ":/assets/imaginepartybabyz/";

/* Chest of the shirt front within an outfit texture, fitting the 32px icon at 2x */
static const int IPB_SHIRT_ART_X = 72;
static const int IPB_SHIRT_ART_Y = 72;
static const int IPB_SHIRT_ART_SIZE = 64;

void ImaginePartyBabyz::writeOutfitTextures(void)
{
  const QString dest_dir =
    QString::fromUtf8(core()->directories()->get(QRetroDirectories::Save)) + IPB_TEXTURE_DIR;
  unsigned slot;

  QDir().mkpath(dest_dir);

  /* Each playing character's outfit, with the host's art on the shirt front */
  for (slot = 0; slot < 4; slot++)
  {
    const dr_character character = m_players[slot].character;
    const ipb_baby_t baby = dr_char_to_baby(character);
    QString base;
    QString dest;
    QImage outfit;
    QImage art;
    unsigned other;
    bool repeat = false;

    /* Once per character */
    for (other = 0; other < slot; other++)
      if (m_players[other].character == character)
        repeat = true;
    if (repeat || !baby.filename)
      continue;

    /* Characters without a base image keep the pack's texture */
    base = QString("%1%2.png").arg(IPB_OUTFIT_BASE_DIR).arg(static_cast<int>(character));
    outfit = QImage(base).convertToFormat(QImage::Format_ARGB32);
    if (outfit.isNull())
      continue;

    art = QImage(dr_player_icon_32px(m_hostPlatform, character));
    if (!art.isNull())
    {
      const QImage scaled = art.scaled(
        IPB_SHIRT_ART_SIZE, IPB_SHIRT_ART_SIZE, Qt::KeepAspectRatio, Qt::SmoothTransformation);
      QPainter painter(&outfit);

      painter.drawImage(IPB_SHIRT_ART_X + (IPB_SHIRT_ART_SIZE - scaled.width()) / 2,
                        IPB_SHIRT_ART_Y + (IPB_SHIRT_ART_SIZE - scaled.height()) / 2, scaled);
    }

    dest = dest_dir + "/" + QString::fromUtf8(baby.filename);
    if (!outfit.save(dest, "PNG"))
      log(DR_LOG_WARN, qPrintable(QString("failed to write %1").arg(dest)));
  }
}
