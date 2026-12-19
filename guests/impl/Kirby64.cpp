#include "Kirby64.h"
#include "DrRandom.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QRetro.h>

// u32 timer
static const dr_value_t K64_TIMER = { 0x8003DCA4, DR_VALUE_TYPE_U32 };

// u16 RNG access count
static const dr_value_t K64_RNG_COUNT = { 0x8003E320, DR_VALUE_TYPE_U16 };

// u32 RNG seed
static const dr_value_t K64_RNG_SEED = { 0x8003E324, DR_VALUE_TYPE_U32 };

typedef enum
{
  K64_MINIGAME_100_YARD_HOP = 0x1d,
  K64_MINIGAME_BUMPER_CROP_BUMP = 0x1f,
  K64_MINIGAME_CHECKERBOARD_CHASE = 0x1e,
} k64_minigame_id;

// Currently selected minigame
static const dr_value_t K64_MINIGAME_ID = { 0x800D71BC, DR_VALUE_TYPE_S32 };

// u32 wins for each player
static const dr_value_t K64_WINS[4] =
{
  { 0x800D71C0, DR_VALUE_TYPE_U32 },
  { 0x800D71C4, DR_VALUE_TYPE_U32 },
  { 0x800D71C8, DR_VALUE_TYPE_U32 },
  { 0x800D71CC, DR_VALUE_TYPE_U32 }
};

// u32: stage selection when every player is human (0-3); randomized then
static const dr_value_t K64_HUMAN_STAGE = { 0x8018ED0C, DR_VALUE_TYPE_U32 };

// u32: single shared CPU difficulty (0/1/2/3 = easy/normal/hard/very hard),
// which also picks the stage when there are CPUs. Use the highest CPU difficulty.
static const dr_value_t K64_CPU_DIFFICULTY = { 0x8018ED10, DR_VALUE_TYPE_U32 };

typedef enum
{
  K64_CHARACTER_KIRBY = 0,
  K64_CHARACTER_DEDEDE = 1,
  K64_CHARACTER_WADDLEDEE = 2,
  K64_CHARACTER_ADO = 3,
} k64_character;

// The character index of each player
static const dr_value_t K64_CHARACTER[4] =
{
  { 0x8018ED18, DR_VALUE_TYPE_U32 },
  { 0x8018ED1C, DR_VALUE_TYPE_U32 },
  { 0x8018ED20, DR_VALUE_TYPE_U32 },
  { 0x8018ED24, DR_VALUE_TYPE_U32 }
};

// The palette index of each player
static const dr_value_t K64_COLOR[4] =
{
  { 0x8018ED28, DR_VALUE_TYPE_U32 },
  { 0x8018ED2C, DR_VALUE_TYPE_U32 },
  { 0x8018ED30, DR_VALUE_TYPE_U32 },
  { 0x8018ED34, DR_VALUE_TYPE_U32 }
};

// bool, Whether each player is a bot
static const dr_value_t K64_IS_BOT[4] =
{
  { 0x8018ED38, DR_VALUE_TYPE_U8 },
  { 0x8018ED39, DR_VALUE_TYPE_U8 },
  { 0x8018ED3A, DR_VALUE_TYPE_U8 },
  { 0x8018ED3B, DR_VALUE_TYPE_U8 }
};

typedef struct
{
  k64_character character;
  unsigned color;
} k64_character_mapping;

#define K64_KIRBY_PINK { K64_CHARACTER_KIRBY, 0 }
#define K64_KIRBY_YELLOW { K64_CHARACTER_KIRBY, 1 }
#define K64_KIRBY_GREEN { K64_CHARACTER_KIRBY, 2 }
#define K64_KIRBY_BLUE { K64_CHARACTER_KIRBY, 3 }

#define K64_DEDEDE_RED { K64_CHARACTER_DEDEDE, 0 }
#define K64_DEDEDE_PINK { K64_CHARACTER_DEDEDE, 1 }
#define K64_DEDEDE_ORANGE { K64_CHARACTER_DEDEDE, 2 }
#define K64_DEDEDE_BLUE { K64_CHARACTER_DEDEDE, 3 }

#define K64_WADDLEDEE_ORANGE { K64_CHARACTER_WADDLEDEE, 0 }
#define K64_WADDLEDEE_PINK { K64_CHARACTER_WADDLEDEE, 1 }
#define K64_WADDLEDEE_GREEN { K64_CHARACTER_WADDLEDEE, 2 }
#define K64_WADDLEDEE_BLUE { K64_CHARACTER_WADDLEDEE, 3 }

#define K64_ADO_GREEN { K64_CHARACTER_ADO, 0 }
#define K64_ADO_PINK { K64_CHARACTER_ADO, 1 }
#define K64_ADO_YELLOW { K64_CHARACTER_ADO, 2 }
#define K64_ADO_BLUE { K64_CHARACTER_ADO, 3 }

static k64_character_mapping dr_character_to_k64(dr_character character)
{
  switch (character)
  {
  case DR_CHARACTER_MARIO:
    return K64_KIRBY_PINK;
  case DR_CHARACTER_LUIGI:
    return K64_KIRBY_GREEN;
  case DR_CHARACTER_PEACH:
    return K64_ADO_PINK;
  case DR_CHARACTER_YOSHI:
    return K64_WADDLEDEE_GREEN;
  case DR_CHARACTER_WARIO:
    return K64_KIRBY_YELLOW;
  case DR_CHARACTER_DONKEY_KONG:
    return K64_DEDEDE_ORANGE;
  case DR_CHARACTER_WALUIGI:
    return K64_KIRBY_BLUE;
  case DR_CHARACTER_DAISY:
    return K64_ADO_YELLOW;

  case DR_CHARACTER_TOAD:
    return K64_WADDLEDEE_ORANGE;
  case DR_CHARACTER_BOO:
    return K64_DEDEDE_PINK;
  case DR_CHARACTER_KOOPA_KID:
    return K64_DEDEDE_RED;
  case DR_CHARACTER_TOADETTE:
    return K64_WADDLEDEE_PINK;
  case DR_CHARACTER_BIRDO:
    return K64_DEDEDE_PINK;
  case DR_CHARACTER_DRY_BONES:
    return K64_DEDEDE_BLUE;
  case DR_CHARACTER_BLOOPER:
    return K64_ADO_BLUE;
  case DR_CHARACTER_HAMMER_BRO:
    return K64_DEDEDE_ORANGE;

  case DR_CHARACTER_KOOPA_KID_R:
    return K64_WADDLEDEE_ORANGE;
  case DR_CHARACTER_KOOPA_KID_G:
    return K64_WADDLEDEE_GREEN;
  case DR_CHARACTER_KOOPA_KID_B:
    return K64_WADDLEDEE_BLUE;
  }

  return K64_WADDLEDEE_ORANGE;
}

static uint32_t dr_difficulty_to_k64(dr_difficulty d)
{
  switch (d)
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

static const dr_mp_minigame_t K64_MINIGAMES[] =
{
  { "100-Yard Hop", DR_MINIGAME_4P, K64_MINIGAME_100_YARD_HOP, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Bumper Crop Bump", DR_MINIGAME_4P, K64_MINIGAME_BUMPER_CROP_BUMP, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
  { "Checkerboard Chase", DR_MINIGAME_4P, K64_MINIGAME_CHECKERBOARD_CHASE, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },

  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_NO_FLAGS },
};

Kirby64::Kirby64(QObject *parent)
  : DrGuestN64(parent)
{
  m_retro->init(coreId(), rom());

  /* Let stick act as +Control Pad */
  for (unsigned port = 0; port < 4; port++)
    core()->input()->joypads()[port].setAnalogStickToDigitalPad(true);
}

const dr_mp_minigame_t *Kirby64::minigames(void) const
{
  return K64_MINIGAMES;
}

void Kirby64::onPrepare(const DrGameData &data)
{
  /* Crop flashing garbage */
  core()->options()->setOptionValue("mupen64plus-OverscanLeft", "8");
  core()->options()->setOptionValue("mupen64plus-OverscanRight", "8");
  core()->options()->setOptionValue("mupen64plus-OverscanTop", "8");
  core()->options()->setOptionValue("mupen64plus-OverscanBottom", "8");

  writePlayerIcons(data);
}

void Kirby64::onLoad(const DrGameData &data)
{
  (void)data;

  m_winnerIndex = -1;
  m_aPressDelay = 0;
  m_aReleaseDelay = 0;

  for (unsigned i = 0; i < 4; i++)
    m_slotToIndex[m_players[i].control_port] = i;

  m_retro->loadState(state());

  /* Reseed RNG */
  const uint32_t seed = (static_cast<uint32_t>(DrRandom::instance().next() & 0xFFFF) << 16) |
    static_cast<uint32_t>(DrRandom::instance().next() & 0xFFFF);
  const uint16_t count = static_cast<uint16_t>(DrRandom::instance().next());
  m_retro->writeValue(seed, K64_RNG_SEED);
  m_retro->writeValue(count, K64_RNG_COUNT);
  log(DR_LOG_INFO, qPrintable(QString("RNG seed: 0x%1, count: %2")
    .arg(seed, 8, 16, QChar('0')).arg(count)));

  /* Write minigame */
  m_retro->writeValueForFrames(m_minigame->minigame_id, K64_MINIGAME_ID, 120);

  uint32_t difficulty = 0;
  bool hasCpu = false;
  for (unsigned i = 0; i < 4; i++)
  {
    if (m_players[i].control_type == DR_CONTROL_TYPE_CPU)
    {
      difficulty = qMax(difficulty, dr_difficulty_to_k64(m_players[i].difficulty));
      hasCpu = true;
    }

    /* Write each player into the in-game slot matching their controller port. */
    const unsigned slot = m_players[i].control_port;
    const k64_character_mapping mapping = dr_character_to_k64(m_players[i].character);
    const uint32_t character = static_cast<uint32_t>(mapping.character);
    const uint32_t color = static_cast<uint32_t>(mapping.color);

    m_retro->writeValueForFrames(character, K64_CHARACTER[slot], 120);
    m_retro->writeValueForFrames(color, K64_COLOR[slot], 120);

    uint8_t bot = (m_players[i].control_type == DR_CONTROL_TYPE_CPU) ? 1 : 0;
    m_retro->writeValueForFrames(bot, K64_IS_BOT[slot], 120);
  }

  /* Determine map/difficulty */
  m_retro->writeValueForFrames(difficulty, K64_CPU_DIFFICULTY, 120);
  if (hasCpu)
    log(DR_LOG_INFO, qPrintable(QString("stage (CPU difficulty): %1").arg(difficulty)));
  else
  {
    /* No CPUs: the game takes the stage from its own selection, so randomize it */
    const uint32_t stage = static_cast<uint32_t>(DrRandom::instance().next() % 4);
    m_retro->writeValueForFrames(stage, K64_HUMAN_STAGE, 120);
    log(DR_LOG_INFO, qPrintable(QString("stage (random, no CPUs): %1").arg(stage)));
  }

  /* Ready the A press */
  m_aPressDelay = 16;
}

void Kirby64::onFrame(void)
{
  /* Forced A press to proceed in the menu */
  if (m_aPressDelay > 0 && --m_aPressDelay == 0)
  {
    /* Press A */
    core()->input()->joypads()[0].setForcedButton(RETRO_DEVICE_ID_JOYPAD_A, true);
    m_aReleaseDelay = 40;
  }
  else if (m_aReleaseDelay > 0 && --m_aReleaseDelay == 0)
  {
    /* Release A and start */
    core()->input()->joypads()[0].setForcedButton(RETRO_DEVICE_ID_JOYPAD_A, false);
    start();
  }

  /* Detect winner by whoever gets the star on the win screen */
  if (m_winnerIndex < 0)
  {
    unsigned wins[4] = { 0, 0, 0, 0 };
    unsigned i;

    for (i = 0; i < 4; i++)
      m_retro->readValue(&wins[i], K64_WINS[i]);

    /* Translate player to MP index */
    for (i = 0; i < 4; i++)
    {
      if (wins[i] == 1)
      {
        m_winnerIndex = m_slotToIndex[i];
        break;
      }
    }

    if (m_winnerIndex >= 0)
      finish(150);
  }
}

dr_minigame_result_t Kirby64::result(unsigned index)
{
  dr_minigame_result_t result = { 0, 0 };

  if ((int)index == m_winnerIndex)
    result.coins = 10;

  return result;
}

dr_sync_validator_t Kirby64::syncValidator(void)
{
  dr_sync_validator_t sync = { 0, 0 };
  int64_t value = 0;

  if (m_retro->readValue(&value, K64_RNG_COUNT) == DR_OK)
    sync.rng = static_cast<uint32_t>(value);
  if (m_retro->readValue(&value, K64_TIMER) == DR_OK)
    sync.timer = static_cast<uint32_t>(value);

  return sync;
}

/**
 * ============================================================================
 * Asset replacement stuff follows
 * ============================================================================
 */

static const char *K64_HIRES_DIR = "system/Mupen64plus/hires_texture/Kirby64/GLideNHQ";

/* Scale textures by this factor */
static const int K64_HIRES_SCALE = 4;

/* 288x18 status bar which has every player's face icon */
static const char *K64_HOP_FILE = "Kirby64#BDA2812C#2#0#02D5828F_ciByRGBA.png";

/* 32x18 infobox that follows the players -- put their heads to the left */
static const char *K64_BUMPER_FILES[4] = {
  "Kirby64#6B87909B#2#0#0E6D972E_ciByRGBA.png",
  "Kirby64#CC5A87F4#2#0#0E6D972E_ciByRGBA.png",
  "Kirby64#CD5FF294#2#0#0E6D972E_ciByRGBA.png",
  "Kirby64#2D775291#2#0#0E6D972E_ciByRGBA.png"
};

static const char *K64_CHASE_NORMAL_FILES[4] = {
  "Kirby64#04F57859#3#0_all.png",
  "Kirby64#B005E461#3#0_all.png",
  "Kirby64#8EA6034C#3#0_all.png",
  "Kirby64#C5D837E7#3#0_all.png"
};

static const char *K64_CHASE_MIRROR_FILES[4] = {
  "Kirby64#4164B671#3#0_all.png",
  "Kirby64#EC107223#3#0_all.png",
  "Kirby64#1FB8AFC2#3#0_all.png",
  "Kirby64#F046A365#3#0_all.png"
};

void Kirby64::writePlayerIcons(const DrGameData &data)
{
  const QString destDir = QString::fromUtf8(K64_HIRES_DIR);
  QDir().mkpath(destDir);

  auto saveImage = [&](const QImage &img, const QString &filename)
  {
    if (img.isNull())
      return;
    const QString fullPath = destDir + "/" + filename;
    if (!img.save(fullPath, "PNG"))
    {
      log(DR_LOG_WARN, qPrintable(QString("failed to write %1").arg(fullPath)));
      return;
    }
    log(DR_LOG_INFO,
      qPrintable(QString("wrote hires %1 (%2x%3)").arg(filename).arg(img.width()).arg(img.height())));
  };

  // Pre-load all 4 source 32px player character sprites, indexed by in-game slot
  // (controller port) so each HUD indicator matches the player it controls.
  QImage srcImages[4];
  for (unsigned i = 0; i < 4; i++)
  {
    const unsigned slot = data.players[i].control_port;
    int characterId = static_cast<int>(data.players[i].character);
    srcImages[slot] = QImage(dr_player_icon_32px(data.host_platform, data.players[i].character));
    if (srcImages[slot].isNull())
      log(DR_LOG_WARN, qPrintable(QString("no 32px player icon for character %1").arg(characterId)));
  }

  const int S = K64_HIRES_SCALE;

  // --- 1. 100-Yard Hop ---
  // This core renders the hop bar as a single 288x18 texture; inject at S x
  // (1152x72). Base art is a clean integer upscale, so use nearest-neighbour.
  const int hopW = 288 * S;
  const int hopH = 18 * S;
  QImage hopCanvas(":/assets/ui/hop_base.png");
  if (hopCanvas.isNull())
  {
    log(DR_LOG_WARN, "Failed to load 100-Yard Hop base asset, falling back to transparent canvas.");
    hopCanvas = QImage(hopW, hopH, QImage::Format_ARGB32);
    hopCanvas.fill(Qt::transparent);
  }
  else
  {
    hopCanvas = hopCanvas.scaled(hopW, hopH, Qt::IgnoreAspectRatio, Qt::FastTransformation);
  }

  QPainter hopPainter(&hopCanvas);
  // Head left-edge x positions, relative to the original 288px-wide asset.
  const int hopHeadX[4] = { 0, 70, 140, 210 };
  for (unsigned i = 0; i < 4; i++)
  {
    if (srcImages[i].isNull())
      continue;

    // Scale the head to the full bar height, preserving its aspect ratio.
    int headW = qRound(srcImages[i].width() * (double(hopH) / srcImages[i].height()));
    QImage scaledHop = srcImages[i].scaled(headW, hopH, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);

    hopPainter.drawImage(hopHeadX[i] * S, 0, scaledHop);
  }
  hopPainter.end();

  saveImage(hopCanvas, QString::fromUtf8(K64_HOP_FILE));


  // --- 2. Bumper Crop Bump ---
  // Native 32x18 per player; inject at S x (128x72).
  const int bumperW = 32 * S;
  const int bumperH = 18 * S;
  for (unsigned i = 0; i < 4; i++)
  {
    QImage bumperCanvas(":/assets/ui/bumper_base.png");
    if (bumperCanvas.isNull())
    {
      log(DR_LOG_WARN, "Failed to load Bumper base asset, using transparent fallback.");
      bumperCanvas = QImage(bumperW, bumperH, QImage::Format_ARGB32);
      bumperCanvas.fill(Qt::transparent);
    }
    else
    {
      bumperCanvas = bumperCanvas.scaled(bumperW, bumperH, Qt::IgnoreAspectRatio, Qt::FastTransformation);
    }

    if (!srcImages[i].isNull())
    {
      QPainter bumperPainter(&bumperCanvas);
      // 8x8 (native) head superimposed at the top-left of the base asset.
      QImage scaledBumper =
        srcImages[i].scaled(8 * S, 8 * S, Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
      bumperPainter.drawImage(0, 0, scaledBumper);
      bumperPainter.end();
    }

    saveImage(bumperCanvas, QString::fromUtf8(K64_BUMPER_FILES[i]));
  }


  // --- 3. Checkerboard Chase ---
  const int chaseNormalW = 16 * S;
  const int chaseNormalH = 12 * S;
  const int chaseMirrorW = 32 * S;
  const int chaseMirrorH = 20 * S;
  for (unsigned i = 0; i < 4; i++)
  {
    if (srcImages[i].isNull())
      continue;

    // Normal: preserve the head's aspect ratio, then squish ~12% thinner so the
    // in-game horizontal stretch renders it at the right proportions. Centered.
    QImage normalIcon =
      srcImages[i].scaled(chaseNormalW, chaseNormalH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    normalIcon = normalIcon.scaled(qRound(normalIcon.width() * 0.88), normalIcon.height(),
      Qt::IgnoreAspectRatio, Qt::SmoothTransformation);
    QImage normalChase(chaseNormalW, chaseNormalH, QImage::Format_ARGB32);
    normalChase.fill(Qt::transparent);
    {
      QPainter p(&normalChase);
      p.drawImage((chaseNormalW - normalIcon.width()) / 2, (chaseNormalH - normalIcon.height()) / 2,
        normalIcon);
    }
    saveImage(normalChase, QString::fromUtf8(K64_CHASE_NORMAL_FILES[i]));

    // Mirror: preserve the head's aspect ratio, centered, then flip both axes.
    QImage mirrorIcon =
      srcImages[i].scaled(chaseMirrorW, chaseMirrorH, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    QImage mirrorChase(chaseMirrorW, chaseMirrorH, QImage::Format_ARGB32);
    mirrorChase.fill(Qt::transparent);
    {
      QPainter p(&mirrorChase);
      p.drawImage((chaseMirrorW - mirrorIcon.width()) / 2, (chaseMirrorH - mirrorIcon.height()) / 2,
        mirrorIcon);
    }
#if QT_VERSION >= QT_VERSION_CHECK(6, 9, 0)
    mirrorChase = mirrorChase.flipped(Qt::Vertical);
#else
    mirrorChase = mirrorChase.mirrored(false, true);
#endif
    saveImage(mirrorChase, QString::fromUtf8(K64_CHASE_MIRROR_FILES[i]));
  }
}
