#include "BanjoTooie.h"

#include <QColor>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QPainter>
#include <QRetro.h>

/* Per-player score */
static const dr_value_t BT_SCORE[4] =
{
  { 0x8012778C, DR_VALUE_TYPE_S16 },
  { 0x8012778E, DR_VALUE_TYPE_S16 },
  { 0x80127790, DR_VALUE_TYPE_S16 },
  { 0x80127792, DR_VALUE_TYPE_S16 }
};

/**
 * Two pointers to heap-allocated state, used to track start/finish timing
 * When becoming non-NULL, the game has started.
 * When becoming NULL, the game has ended.
 */
static const dr_value_t BT_HEAP_PTR[2] =
{
  { 0x80127730, DR_VALUE_TYPE_POINTER },
  { 0x80127734, DR_VALUE_TYPE_POINTER }
};

typedef enum
{
  BT_MINIGAME_TARGITZANS_TEMPLE_SHOOTOUT = 0,
  BT_MINIGAME_MAYAN_KICKBALL_CHALLENGE = 1,
  BT_MINIGAME_ORDINANCE_STORAGE_SHOOTOUT = 2,
  BT_MINIGAME_DODGEMS_CHALLENGE = 3,
  BT_MINIGAME_HOOP_HURRY_CHALLENGE = 4,
  BT_MINIGAME_BALLOON_BURST_CHALLENGE = 5,
  BT_MINIGAME_MINI_SUB_SHOOTOUT = 6,
  BT_MINIGAME_CHOMPAS_BELLY_CHALLENGE = 7,
  BT_MINIGAME_CLINKERS_CAVERN_SHOOTOUT = 8,
  BT_MINIGAME_PACKING_ROOM_CHALLENGE = 9,
  BT_MINIGAME_COLOSSEUM_KICKBALL_CHALLENGE = 10,
  BT_MINIGAME_TRASH_CAN_CHALLENGE = 11,
  BT_MINIGAME_ZUBBAS_NEST_SHOOTOUT = 12,
  BT_MINIGAME_TOWER_OF_TRAGEDY_QUIZ = 13,
} banjotooie_minigame_id;

/**
 * @warning If the state data changes this needs to be updated,
 * it's heap-allocated -mgmt
 */
static const dr_value_t BT_MINIGAME_ID = { 0x80191646, DR_VALUE_TYPE_U16 };

static const char *BT_HIRES_DIR =
  "system/Mupen64plus/hires_texture/BANJO TOOIE/GLideNHQ";

/* Kickball icons, 32x32px */
static const char *BT_PLAYER_ICON_FILES[4] =
{
  "BANJO TOOIE#124F578A#2#1#B17CA06D_ciByRGBA.png",
  "BANJO TOOIE#EB14DCFF#2#1#870FD8D2_ciByRGBA.png",
  "BANJO TOOIE#BCF739DC#2#1#789E4EF4_ciByRGBA.png",
  "BANJO TOOIE#F3AC9DD5#2#1#10841D23_ciByRGBA.png",
};

/* Dodgems icons, 32x32px */
static const char *BT_DODGEMS_ICON_FILES[4] =
{
  "BANJO TOOIE#1CC3185F#2#0#380D39B4_ciByRGBA.png",
  "BANJO TOOIE#3E08CB4E#2#0#C9F51662_ciByRGBA.png",
  "BANJO TOOIE#E772519A#2#0#2AD2E337_ciByRGBA.png",
  "BANJO TOOIE#0803CDBC#2#0#4B7E736F_ciByRGBA.png",
};

/* Packing Room Challenge icons, top half: 64x32px */
static const char *BT_PACKING_TOP_FILES[4] =
{
  "BANJO TOOIE#1E2DDE58#2#1#32E49D27_ciByRGBA.png",
  "BANJO TOOIE#DF3F9E54#2#1#F9284F0F_ciByRGBA.png",
  "BANJO TOOIE#F649DEC8#2#1#181BD64A_ciByRGBA.png",
  "BANJO TOOIE#1DFDABB4#2#1#404435BD_ciByRGBA.png",
};

/* Packing Room Challenge icons, bottom half: 40x9px offset right by 12px */
static const char *BT_PACKING_BOTTOM_FILES[4] =
{
  "BANJO TOOIE#FB25B668#2#1#81BA6FA3_ciByRGBA.png",
  "BANJO TOOIE#4F9993BB#2#1#0CEB7241_ciByRGBA.png",
  "BANJO TOOIE#37A72EAC#2#1#D5E5B93F_ciByRGBA.png",
  "BANJO TOOIE#239E71D0#2#1#404435BD_ciByRGBA.png",
};

static const int BT_ICON_W = 64;
static const int BT_ICON_H = 64;

/* Per-slot outline colors: P1 blue, P2 red, P3 yellow, P4 purple. */
static const QColor BT_SLOT_COLORS[4] =
{
  QColor(0x33, 0x66, 0xFF),
  QColor(0xE2, 0x2B, 0x2B),
  QColor(0xF2, 0xC5, 0x1D),
  QColor(0x9B, 0x51, 0xE0),
};

/* Packing Room uses its own per-slot colors: brown, blue, green, yellow. */
static const QColor BT_PACKING_COLORS[4] =
{
  QColor(0x8B, 0x5A, 0x2B),
  QColor(0x33, 0x66, 0xFF),
  QColor(0x3A, 0xA8, 0x3A),
  QColor(0xF2, 0xC5, 0x1D),
};

/* Thickness (in injected pixels) of the colored outline around the head. */
static const int BT_OUTLINE = 3;

/* Loads srcPath, scales the head to fit within w x h (leaving room for the
 * outline), then draws a solid colored outline hugging its silhouette. Returns a
 * null image if the source is missing. */
static QImage bt_outlined_icon(const QString &srcPath, int w, int h, const QColor &color)
{
  QImage art(srcPath);
  int head_x;
  int head_y;
  int offset_x;
  int offset_y;

  if (art.isNull())
    return QImage();

  const QImage head = art.scaled(
    w - 2 * BT_OUTLINE, h - 2 * BT_OUTLINE, Qt::KeepAspectRatio, Qt::FastTransformation);

  /* A solid-color copy of the head shape (color wherever the head is opaque). */
  QImage silhouette(head.size(), QImage::Format_ARGB32);
  silhouette.fill(Qt::transparent);
  {
    QPainter silhouette_painter(&silhouette);
    silhouette_painter.drawImage(0, 0, head);
    silhouette_painter.setCompositionMode(QPainter::CompositionMode_SourceIn);
    silhouette_painter.fillRect(silhouette.rect(), color);
  }

  QImage icon(w, h, QImage::Format_ARGB32);
  icon.fill(Qt::transparent);
  QPainter painter(&icon);
  head_x = (w - head.width()) / 2;
  head_y = (h - head.height()) / 2;
  /* Stamp the silhouette all around the head to grow a solid outline, then the
   * head itself on top. */
  for (offset_y = -BT_OUTLINE; offset_y <= BT_OUTLINE; offset_y++)
    for (offset_x = -BT_OUTLINE; offset_x <= BT_OUTLINE; offset_x++)
      if (offset_x || offset_y)
        painter.drawImage(head_x + offset_x, head_y + offset_y, silhouette);
  painter.drawImage(head_x, head_y, head);

  return icon;
}

static const dr_mp_minigame_t BT_MINIGAMES[] =
{
  { "Targitzan's Temple Shootout", DR_MINIGAME_INVALID, BT_MINIGAME_TARGITZANS_TEMPLE_SHOOTOUT, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Mayan Kickball Challenge", DR_MINIGAME_4P, BT_MINIGAME_MAYAN_KICKBALL_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Ordinance Storage Shootout", DR_MINIGAME_INVALID, BT_MINIGAME_ORDINANCE_STORAGE_SHOOTOUT, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Dodgems Challenge", DR_MINIGAME_4P, BT_MINIGAME_DODGEMS_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Hoop Hurry Challenge", DR_MINIGAME_4P, BT_MINIGAME_HOOP_HURRY_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Balloon Burst Challenge", DR_MINIGAME_4P, BT_MINIGAME_BALLOON_BURST_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Mini-Sub Shootout", DR_MINIGAME_INVALID, BT_MINIGAME_MINI_SUB_SHOOTOUT, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Chompa's Belly Challenge", DR_MINIGAME_4P, BT_MINIGAME_CHOMPAS_BELLY_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Clinker's Cavern Shootout", DR_MINIGAME_INVALID, BT_MINIGAME_CLINKERS_CAVERN_SHOOTOUT, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Packing Room Challenge", DR_MINIGAME_4P, BT_MINIGAME_PACKING_ROOM_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Colosseum Kickball Challenge", DR_MINIGAME_4P, BT_MINIGAME_COLOSSEUM_KICKBALL_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Trash Can Challenge", DR_MINIGAME_4P, BT_MINIGAME_TRASH_CAN_CHALLENGE, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Zubba's Nest Shootout", DR_MINIGAME_INVALID, BT_MINIGAME_ZUBBAS_NEST_SHOOTOUT, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
  { "Tower of Tragedy Quiz", DR_MINIGAME_INVALID, BT_MINIGAME_TOWER_OF_TRAGEDY_QUIZ, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },

  { nullptr, DR_MINIGAME_INVALID, 0xFF, 0xFF, DR_NO_QUIRKS, DR_FLAG_NO_BOTS },
};

BanjoTooie::BanjoTooie(QObject *parent)
  : DrGuestN64(parent)
{
  m_retro->init(coreId(), rom());
}

void BanjoTooie::onFrame(void)
{
  int64_t heap_ptr[2] = {};
  bool ok;

  /* Press A after the delay, then release it to progress the menu */
  if (m_aPressDelay > 0 && --m_aPressDelay == 0)
  {
    core()->input()->joypads()[0].setForcedButton(RETRO_DEVICE_ID_JOYPAD_A, true);
    m_aReleaseDelay = 8;
  }
  else if (m_aReleaseDelay > 0 && --m_aReleaseDelay == 0)
    core()->input()->joypads()[0].setForcedButton(RETRO_DEVICE_ID_JOYPAD_A, false);

  if (finishPending())
    return;

  /* Wait for things to be allocated on heap that signify the mini is ready */
  ok = m_retro->readValue(&heap_ptr[0], BT_HEAP_PTR[0]) == DR_OK
    && m_retro->readValue(&heap_ptr[1], BT_HEAP_PTR[1]) == DR_OK;
  if (!ok)
    return;

  if (!m_pointersSeen)
  {
    if (heap_ptr[0] && heap_ptr[1])
    {
      m_pointersSeen = true;
      start();
    }
  }
  else if (!heap_ptr[0] && !heap_ptr[1])
  {
    int64_t score[4] = {};
    unsigned i;

    for (i = 0; i < 4; i++)
      m_retro->readValue(&score[i], BT_SCORE[i]);
    log(DR_LOG_INFO, qPrintable(QString("BT final scores (by port): %1, %2, %3, %4")
                       .arg(score[0]).arg(score[1]).arg(score[2]).arg(score[3])));
    finish();
  }
}

const dr_mp_minigame_t *BanjoTooie::minigames(void) const
{
  return BT_MINIGAMES;
}

unsigned BanjoTooie::computeWinners(void)
{
  /* Colosseum Kickball is scored in reverse: the lowest score wins. */
  const bool lowest_wins =
    m_minigame && m_minigame->minigame_id == BT_MINIGAME_COLOSSEUM_KICKBALL_CHALLENGE;
  int64_t score[4] = { 0, 0, 0, 0 };
  unsigned winners = 0;
  unsigned slot;
  unsigned i;

  for (i = 0; i < 4; i++)
    m_retro->readValue(&score[i], BT_SCORE[i]);

  /* Remap scores back to board index */
  if (lowest_wins)
  {
    int16_t best = score[0];
    for (i = 1; i < 4; i++)
      if (score[i] < best)
        best = score[i];
    for (slot = 0; slot < 4; slot++)
      if (score[slot] == best)
        winners |= (1u << m_slotToIndex[slot]);
  }
  else
  {
    int16_t best = 0;
    for (i = 0; i < 4; i++)
      if (score[i] > best)
        best = score[i];
    if (best > 0)
      for (slot = 0; slot < 4; slot++)
        if (score[slot] == best)
          winners |= (1u << m_slotToIndex[slot]);
  }

  return winners;
}

void BanjoTooie::writePlayerIcon(unsigned slot, dr_character character)
{
  const int character_id = static_cast<int>(character);
  const int scale = 2;
  const QString dest_dir = QString::fromUtf8(BT_HIRES_DIR);
  const QString src = dr_player_icon_32px(m_hostPlatform, character);

  if (slot >= 4)
    return;

  /* Replace player-indicator textures */
  QDir().mkpath(dest_dir);

  auto save_to = [&](const QImage &image, const char *file) {
    if (image.isNull())
      return;
    const QString dest = dest_dir + "/" + QString::fromUtf8(file);
    if (!image.save(dest, "PNG"))
      log(DR_LOG_WARN, qPrintable(QString("failed to write %1").arg(dest)));
  };

  /* Kickball + dodgems: one outlined icon (blue/red/yellow/purple). */
  const QImage icon = bt_outlined_icon(src, BT_ICON_W, BT_ICON_H, BT_SLOT_COLORS[slot]);
  if (icon.isNull())
    log(DR_LOG_WARN, qPrintable(QString("no 32px player icon for character %1").arg(character_id)));
  save_to(icon, BT_PLAYER_ICON_FILES[slot]);
  save_to(icon, BT_DODGEMS_ICON_FILES[slot]);

  /**
   * Packing Room: render the outlined head (brown/blue/green/yellow) across the
   * combined 64x32-over-40x9 shape, then slice it into the two textures. The 40x9
   * sits directly under the 64x32, offset right by 12px. Injected at 2x native.
   */
  const QImage packing = bt_outlined_icon(src, 64 * scale, (32 + 9) * scale, BT_PACKING_COLORS[slot]);
  save_to(packing.copy(0, 0, 64 * scale, 32 * scale), BT_PACKING_TOP_FILES[slot]);
  save_to(packing.copy(11 * scale, 32 * scale, 40 * scale, 9 * scale), BT_PACKING_BOTTOM_FILES[slot]);
}

void BanjoTooie::onPrepare(const DrGameData &data)
{
  unsigned i;

  /* Setup player icons */
  for (i = 0; i < 4; i++)
  {
    const unsigned slot = m_players[i].control_port;
    m_slotToIndex[slot] = i;
    writePlayerIcon(slot, data.players[i].character);
  }
}

void BanjoTooie::onLoad(const DrGameData &data)
{
  m_minigameFrames = 0;
  m_pointersSeen = false;
  m_aPressDelay = 0;
  m_aReleaseDelay = 0;
  (void)data;

  m_retro->loadState(state());

  m_retro->writeValueForFrames(m_minigame ? m_minigame->minigame_id : 0, BT_MINIGAME_ID, 60);
  m_aPressDelay = 60;
}

dr_minigame_result_t BanjoTooie::result(unsigned index)
{
  const unsigned winners = computeWinners();
  return { (winners & (1u << index)) ? DR_MINIGAME_RESULT_SUCCESS : 0, 0 };
}
